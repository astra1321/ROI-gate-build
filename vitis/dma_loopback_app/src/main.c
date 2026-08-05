#include "xaxidma.h"
#include "xaxis_bgr2gray_hw.h"
#include "xaxis_resize_gray_hw.h"
#include "xaxis_frame_diff_hw.h"
#include "xaxis_ccl_roi_ddr_hw.h"

#include "xparameters.h"
#include "xil_cache.h"
#include "xil_io.h"
#include "xil_printf.h"
#include "xstatus.h"


#define SRC_WIDTH       8U
#define SRC_HEIGHT      4U
#define DST_WIDTH       4U
#define DST_HEIGHT      2U

#define TX_PIXEL_COUNT  (SRC_WIDTH * SRC_HEIGHT)
#define DST_PIXEL_COUNT (DST_WIDTH * DST_HEIGHT)

#define TX_BYTE_COUNT \
    (TX_PIXEL_COUNT * sizeof(u32))

/*
 * CCL 출력:
 * Header 1개 + ROI당 4개 Word
 */
#define MAX_ROI_COUNT       16U
#define ROI_WORD_COUNT      4U
#define RX_MAX_WORD_COUNT \
    (1U + (MAX_ROI_COUNT * ROI_WORD_COUNT))

#define RX_MAX_BYTE_COUNT \
    (RX_MAX_WORD_COUNT * sizeof(u32))

/*
 * CCL Label DDR 작업 버퍼
 * 384 × 216 × 16bit
 */
#define CCL_MAX_WIDTH       384U
#define CCL_MAX_HEIGHT      216U
#define CCL_LABEL_COUNT \
    (CCL_MAX_WIDTH * CCL_MAX_HEIGHT)

#define CCL_LABEL_BYTE_COUNT \
    (CCL_LABEL_COUNT * sizeof(u16))

#define MOTION_THRESHOLD    20U
#define CCL_MIN_AREA        2U

#define TIMEOUT_COUNT       10000000U

#define BGR2GRAY_BASE_ADDRESS \
    XPAR_XAXIS_BGR2GRAY_0_BASEADDR

#define RESIZE_BASE_ADDRESS \
    XPAR_XAXIS_RESIZE_GRAY_0_BASEADDR

#define FRAME_DIFF_BASE_ADDRESS \
    XPAR_XAXIS_FRAME_DIFF_0_BASEADDR

#define CCL_BASE_ADDRESS \
    XPAR_XAXIS_CCL_ROI_DDR_0_BASEADDR

#define IP_START_MASK       0x01U
#define IP_DONE_MASK        0x02U

#define PATTERN_BASE        0U
#define PATTERN_CHANGED     1U
#define PATTERN_RESET       2U


static XAxiDma AxiDma;

static u32 TxBuffer[TX_PIXEL_COUNT]
    __attribute__((aligned(64)));

static u32 RxBuffer[RX_MAX_WORD_COUNT]
    __attribute__((aligned(64)));

static u16 LabelImageDdr[CCL_LABEL_COUNT]
    __attribute__((aligned(64)));


/*
 * 8×4 입력에서 2×2 블록별로 더할 값이다.
 *
 * Resize 결과는 4×2이며, 두 번째 프레임의 Motion Mask는:
 *
 * 0 0 1 0
 * 1 1 0 1
 *
 * 8-connected CCL 기준으로 네 픽셀은 하나의 Component다.
 *
 * 예상 ROI:
 * x=0, y=0, width=4, height=2, area=4
 */
static const u8 BlockDelta[DST_PIXEL_COUNT] = {
     0U, 10U, 20U, 19U,
    25U, 30U,  5U, 40U
};


static inline void hw_reg_write32(
    UINTPTR base,
    u32 offset,
    u32 value
)
{
    Xil_Out32(base + offset, value);
}


static inline u32 hw_reg_read32(
    UINTPTR base,
    u32 offset
)
{
    return Xil_In32(base + offset);
}


static u32 make_bgr_word(u8 gray_value)
{
    /*
     * B = G = R이면 Gray 결과도 같은 값이다.
     *
     * TDATA[7:0]   = B
     * TDATA[15:8]  = G
     * TDATA[23:16] = R
     */
    return ((u32)gray_value << 16)
         | ((u32)gray_value << 8)
         | (u32)gray_value;
}


static void build_input_frame(u32 pattern)
{
    u32 index;
    u32 x;
    u32 y;
    u32 block_index;
    u8 pixel_value;

    for (index = 0U;
         index < TX_PIXEL_COUNT;
         ++index) {

        if (pattern == PATTERN_BASE) {
            pixel_value = (u8)index;
        }
        else if (pattern == PATTERN_CHANGED) {
            x = index % SRC_WIDTH;
            y = index / SRC_WIDTH;

            block_index =
                ((y / 2U) * DST_WIDTH)
                + (x / 2U);

            pixel_value =
                (u8)(
                    index
                    + BlockDelta[block_index]
                );
        }
        else {
            /*
             * History Reset 검증용 입력
             */
            pixel_value = (u8)(index + 7U);
        }

        TxBuffer[index] =
            make_bgr_word(pixel_value);
    }
}


static void clear_rx_buffer(void)
{
    u32 index;

    for (index = 0U;
         index < RX_MAX_WORD_COUNT;
         ++index) {

        RxBuffer[index] = 0U;
    }
}


static int wait_for_dma(
    int direction,
    const char *dma_name
)
{
    u32 timeout;

    timeout = TIMEOUT_COUNT;

    while (XAxiDma_Busy(
               &AxiDma,
               direction)) {

        if (--timeout == 0U) {
            xil_printf(
                "ERROR: %s timeout\r\n",
                dma_name
            );

            return XST_FAILURE;
        }
    }

    return XST_SUCCESS;
}


static int wait_for_ip_done(
    UINTPTR base,
    u32 control_offset,
    const char *ip_name
)
{
    u32 timeout;
    u32 control_value;

    timeout = TIMEOUT_COUNT;

    do {
        control_value =
            hw_reg_read32(
                base,
                control_offset
            );

        if ((control_value & IP_DONE_MASK) != 0U) {
            return XST_SUCCESS;
        }

        --timeout;

    } while (timeout != 0U);

    xil_printf(
        "ERROR: %s timeout\r\n",
        ip_name
    );

    return XST_FAILURE;
}


static void configure_pipeline(
    u8 reset_history
)
{
    u64 label_address;

    /*
     * Resize 설정
     */
    hw_reg_write32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_WIDTH_DATA,
        SRC_WIDTH
    );

    hw_reg_write32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_HEIGHT_DATA,
        SRC_HEIGHT
    );

    hw_reg_write32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_WIDTH_DATA,
        DST_WIDTH
    );

    hw_reg_write32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_HEIGHT_DATA,
        DST_HEIGHT
    );

    /*
     * Frame Difference 설정
     */
    hw_reg_write32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_WIDTH_DATA,
        DST_WIDTH
    );

    hw_reg_write32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_HEIGHT_DATA,
        DST_HEIGHT
    );

    hw_reg_write32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_THRESHOLD_DATA,
        MOTION_THRESHOLD
    );

    hw_reg_write32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_RESET_HISTORY_DATA,
        reset_history
    );

    /*
     * CCL DDR Label Buffer 주소 설정
     */
    label_address =
        (u64)(UINTPTR)LabelImageDdr;

    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_LABEL_IMAGE_DDR_DATA,
        (u32)(label_address & 0xFFFFFFFFULL)
    );

    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_LABEL_IMAGE_DDR_DATA
            + 4U,
        (u32)(label_address >> 32)
    );

    /*
     * CCL 입력 크기는 Resize 출력 크기다.
     */
    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_WIDTH_DATA,
        DST_WIDTH
    );

    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_HEIGHT_DATA,
        DST_HEIGHT
    );

    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_MIN_AREA_DATA,
        CCL_MIN_AREA
    );

    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_MAX_ROI_COUNT_DATA,
        MAX_ROI_COUNT
    );
}


static void clear_previous_done_states(void)
{
    /*
     * ap_done은 Read/Clear 방식이다.
     */
    (void)hw_reg_read32(
        BGR2GRAY_BASE_ADDRESS,
        XAXIS_BGR2GRAY_CONTROL_ADDR_AP_CTRL
    );

    (void)hw_reg_read32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL
    );

    (void)hw_reg_read32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_AP_CTRL
    );

    (void)hw_reg_read32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_AP_CTRL
    );
}


static int check_ccl_output(
    u8 expected_roi_count,
    u16 expected_qualified_count,
    u8 check_expected_roi
)
{
    u32 header;
    u8 roi_count;
    u8 status_flags;
    u16 qualified_count;

    u32 word0;
    u32 word1;
    u32 word2;
    u32 word3;

    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u16 label;

    header = RxBuffer[0];

    roi_count =
        (u8)(header & 0xFFU);

    status_flags =
        (u8)((header >> 8) & 0xFFU);

    qualified_count =
        (u16)((header >> 16) & 0xFFFFU);

    xil_printf(
        "Header: ROI count=%u status=0x%02x "
        "qualified=%u raw=0x%08lx\r\n",
        (unsigned int)roi_count,
        (unsigned int)status_flags,
        (unsigned int)qualified_count,
        (unsigned long)header
    );

    if (status_flags != 0U) {
        xil_printf(
            "FAIL: CCL status=0x%02x\r\n",
            (unsigned int)status_flags
        );

        return XST_FAILURE;
    }

    if (roi_count != expected_roi_count) {
        xil_printf(
            "FAIL: ROI count actual=%u expected=%u\r\n",
            (unsigned int)roi_count,
            (unsigned int)expected_roi_count
        );

        return XST_FAILURE;
    }

    if (qualified_count !=
        expected_qualified_count) {

        xil_printf(
            "FAIL: qualified count actual=%u "
            "expected=%u\r\n",
            (unsigned int)qualified_count,
            (unsigned int)expected_qualified_count
        );

        return XST_FAILURE;
    }

    if (check_expected_roi == 0U) {
        return XST_SUCCESS;
    }

    if (roi_count == 0U) {
        xil_printf(
            "FAIL: ROI descriptor is missing\r\n"
        );

        return XST_FAILURE;
    }

    /*
     * 첫 번째 ROI는 Header 다음의 네 Word다.
     */
    word0 = RxBuffer[1];
    word1 = RxBuffer[2];
    word2 = RxBuffer[3];
    word3 = RxBuffer[4];

    x = (u16)(word0 & 0xFFFFU);
    y = (u16)((word0 >> 16) & 0xFFFFU);

    width = (u16)(word1 & 0xFFFFU);
    height = (u16)((word1 >> 16) & 0xFFFFU);

    label = (u16)(word3 & 0xFFFFU);

    xil_printf(
        "ROI[0]: x=%u y=%u width=%u height=%u "
        "area=%lu label=%u\r\n",
        (unsigned int)x,
        (unsigned int)y,
        (unsigned int)width,
        (unsigned int)height,
        (unsigned long)word2,
        (unsigned int)label
    );

    /*
     * 예상 Motion Mask:
     *
     * 0 0 1 0
     * 1 1 0 1
     *
     * 8-connected CCL 결과:
     * x=0, y=0, width=4, height=2, area=4
     */
    if ((x != 0U) ||
        (y != 0U) ||
        (width != 4U) ||
        (height != 2U) ||
        (word2 != 4U) ||
        (label == 0U)) {

        xil_printf(
            "FAIL: unexpected ROI descriptor\r\n"
        );

        return XST_FAILURE;
    }

    return XST_SUCCESS;
}


static int run_pipeline_frame(
    const char *test_name,
    u32 pattern,
    u8 reset_history,
    u8 expected_roi_count,
    u16 expected_qualified_count,
    u8 check_expected_roi
)
{
    int status;

    xil_printf("\r\n%s\r\n", test_name);

    build_input_frame(pattern);
    clear_rx_buffer();

    configure_pipeline(reset_history);
    clear_previous_done_states();

    /*
     * CPU Cache의 이전 데이터를 DDR에 반영한다.
     */
    Xil_DCacheFlushRange(
        (UINTPTR)TxBuffer,
        TX_BYTE_COUNT
    );

    Xil_DCacheFlushRange(
        (UINTPTR)RxBuffer,
        RX_MAX_BYTE_COUNT
    );

    Xil_DCacheFlushRange(
        (UINTPTR)LabelImageDdr,
        CCL_LABEL_BYTE_COUNT
    );

    /*
     * Downstream DMA를 먼저 시작한다.
     * 실제 출력 크기는 TLAST로 종료된다.
     */
    status = XAxiDma_SimpleTransfer(
        &AxiDma,
        (UINTPTR)RxBuffer,
        RX_MAX_BYTE_COUNT,
        XAXIDMA_DEVICE_TO_DMA
    );

    if (status != XST_SUCCESS) {
        xil_printf(
            "ERROR: S2MM start failed, status=%d\r\n",
            status
        );

        return XST_FAILURE;
    }

    /*
     * Downstream IP부터 역순으로 시작한다.
     */
    hw_reg_write32(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_AP_CTRL,
        IP_START_MASK
    );

    hw_reg_write32(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_AP_CTRL,
        IP_START_MASK
    );

    hw_reg_write32(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL,
        IP_START_MASK
    );

    hw_reg_write32(
        BGR2GRAY_BASE_ADDRESS,
        XAXIS_BGR2GRAY_CONTROL_ADDR_AP_CTRL,
        IP_START_MASK
    );

    /*
     * 마지막으로 입력 DMA를 시작한다.
     */
    status = XAxiDma_SimpleTransfer(
        &AxiDma,
        (UINTPTR)TxBuffer,
        TX_BYTE_COUNT,
        XAXIDMA_DMA_TO_DEVICE
    );

    if (status != XST_SUCCESS) {
        xil_printf(
            "ERROR: MM2S start failed, status=%d\r\n",
            status
        );

        return XST_FAILURE;
    }

    status = wait_for_dma(
        XAXIDMA_DMA_TO_DEVICE,
        "MM2S"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    status = wait_for_dma(
        XAXIDMA_DEVICE_TO_DMA,
        "S2MM"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    status = wait_for_ip_done(
        BGR2GRAY_BASE_ADDRESS,
        XAXIS_BGR2GRAY_CONTROL_ADDR_AP_CTRL,
        "BGR2GRAY IP"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    status = wait_for_ip_done(
        RESIZE_BASE_ADDRESS,
        XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL,
        "RESIZE IP"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    status = wait_for_ip_done(
        FRAME_DIFF_BASE_ADDRESS,
        XAXIS_FRAME_DIFF_CONTROL_ADDR_AP_CTRL,
        "FRAME DIFF IP"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    status = wait_for_ip_done(
        CCL_BASE_ADDRESS,
        XAXIS_CCL_ROI_DDR_CONTROL_ADDR_AP_CTRL,
        "CCL IP"
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    Xil_DCacheInvalidateRange(
        (UINTPTR)RxBuffer,
        RX_MAX_BYTE_COUNT
    );

    status = check_ccl_output(
        expected_roi_count,
        expected_qualified_count,
        check_expected_roi
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    xil_printf("%s: PASS\r\n", test_name);

    return XST_SUCCESS;
}


int main(void)
{
    XAxiDma_Config *config;
    u32 index;
    int status;

    xil_printf("\r\n");
    xil_printf(
        "=== BGR2GRAY + RESIZE + FRAME DIFF "
        "+ DDR CCL ROI TEST ===\r\n"
    );

    xil_printf(
        "BGR2GRAY base = 0x%08lx\r\n",
        (unsigned long)BGR2GRAY_BASE_ADDRESS
    );

    xil_printf(
        "RESIZE base   = 0x%08lx\r\n",
        (unsigned long)RESIZE_BASE_ADDRESS
    );

    xil_printf(
        "FRAME DIFF base = 0x%08lx\r\n",
        (unsigned long)FRAME_DIFF_BASE_ADDRESS
    );

    xil_printf(
        "CCL base      = 0x%08lx\r\n",
        (unsigned long)CCL_BASE_ADDRESS
    );

    xil_printf(
        "Label DDR address = 0x%08lx\r\n",
        (unsigned long)(UINTPTR)LabelImageDdr
    );

    xil_printf(
        "Threshold=%u MinArea=%u MaxROI=%u\r\n",
        (unsigned int)MOTION_THRESHOLD,
        (unsigned int)CCL_MIN_AREA,
        (unsigned int)MAX_ROI_COUNT
    );

    /*
     * Label Buffer 초기화 및 Cache 정리
     */
    for (index = 0U;
         index < CCL_LABEL_COUNT;
         ++index) {

        LabelImageDdr[index] = 0U;
    }

    Xil_DCacheFlushRange(
        (UINTPTR)LabelImageDdr,
        CCL_LABEL_BYTE_COUNT
    );

    config = XAxiDma_LookupConfig(
        XPAR_XAXIDMA_0_BASEADDR
    );

    if (config == NULL) {
        xil_printf(
            "ERROR: DMA configuration not found\r\n"
        );

        return XST_FAILURE;
    }

    status = XAxiDma_CfgInitialize(
        &AxiDma,
        config
    );

    if (status != XST_SUCCESS) {
        xil_printf(
            "ERROR: DMA initialization failed\r\n"
        );

        return XST_FAILURE;
    }

    if (XAxiDma_HasSg(&AxiDma)) {
        xil_printf(
            "ERROR: DMA is in Scatter-Gather mode\r\n"
        );

        return XST_FAILURE;
    }

    XAxiDma_IntrDisable(
        &AxiDma,
        XAXIDMA_IRQ_ALL_MASK,
        XAXIDMA_DMA_TO_DEVICE
    );

    XAxiDma_IntrDisable(
        &AxiDma,
        XAXIDMA_IRQ_ALL_MASK,
        XAXIDMA_DEVICE_TO_DMA
    );

    /*
     * 첫 프레임은 History 초기화.
     * Motion과 ROI가 없어야 한다.
     */
    status = run_pipeline_frame(
        "TEST 1: FIRST FRAME",
        PATTERN_BASE,
        1U,
        0U,
        0U,
        0U
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    /*
     * 변경 프레임.
     * 8-connected Component 1개가 생성돼야 한다.
     */
    status = run_pipeline_frame(
        "TEST 2: MOTION ROI",
        PATTERN_CHANGED,
        0U,
        1U,
        1U,
        1U
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    /*
     * 동일 프레임 재입력.
     * Difference와 ROI가 없어야 한다.
     */
    status = run_pipeline_frame(
        "TEST 3: SAME FRAME",
        PATTERN_CHANGED,
        0U,
        0U,
        0U,
        0U
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    /*
     * History Reset.
     * 새로운 프레임을 History로만 저장한다.
     */
    status = run_pipeline_frame(
        "TEST 4: HISTORY RESET",
        PATTERN_RESET,
        1U,
        0U,
        0U,
        0U
    );

    if (status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    xil_printf("\r\n");
    xil_printf(
        "BGR2GRAY + RESIZE + FRAME DIFF "
        "+ DDR CCL ROI HARDWARE TEST: PASS\r\n"
    );

    return XST_SUCCESS;
}