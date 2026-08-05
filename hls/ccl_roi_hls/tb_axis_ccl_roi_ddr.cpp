#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"

#include "ccl_roi_ref.h"

typedef ap_axiu<32, 0, 0, 0> axis_word_t;

#define TEST_WIDTH   8U
#define TEST_HEIGHT  6U
#define TEST_PIXELS  (TEST_WIDTH * TEST_HEIGHT)

static uint8_t motion_mask[TEST_PIXELS];
/* 보드에서는 외부 DDR에 할당될 CCL Label 작업 버퍼 */
static uint16_t label_image_ddr[CCL_MAX_PIXELS];
static uint32_t error_count = 0U;


void axis_ccl_roi_ddr(
    hls::stream<axis_word_t> &s_axis,
    hls::stream<axis_word_t> &m_axis,
    uint16_t *label_image_ddr,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count
);


static void clear_mask(void)
{
    memset(motion_mask, 0, sizeof(motion_mask));
}


static void set_pixel(
    uint16_t x,
    uint16_t y
)
{
    motion_mask[
        (uint32_t)y * TEST_WIDTH + x
    ] = 1U;
}


static void set_rectangle(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height
)
{
    uint16_t px;
    uint16_t py;

    for (py = y; py < y + height; ++py) {
        for (px = x; px < x + width; ++px) {
            set_pixel(px, py);
        }
    }
}


static void build_component_mask(void)
{
    /*
     * Component A
     * x=1, y=1, width=2, height=2, area=4
     */
    set_rectangle(1U, 1U, 2U, 2U);

    /*
     * Component B
     * 8-connected diagonal component
     * x=5, y=1, width=3, height=3, area=3
     */
    set_pixel(5U, 1U);
    set_pixel(6U, 2U);
    set_pixel(7U, 3U);

    /*
     * Area 1 Noise
     */
    set_pixel(0U, 5U);
}


static void push_input_stream(
    hls::stream<axis_word_t> &input_stream
)
{
    uint32_t index;

    for (index = 0U;
         index < TEST_PIXELS;
         ++index) {

        axis_word_t word;

        word.data = 0U;

        /*
         * FrameDiff 출력과 동일하게
         * TDATA[8]에 Motion bit를 넣는다.
         */
        word.data[8] =
            (motion_mask[index] != 0U)
                ? 1U
                : 0U;

        word.keep = 0xFU;
        word.strb = 0xFU;

        word.last =
            (index == TEST_PIXELS - 1U)
                ? 1U
                : 0U;

        input_stream.write(word);
    }
}


static uint32_t read_word(
    hls::stream<axis_word_t> &output_stream,
    uint8_t expected_last,
    const char *name
)
{
    axis_word_t word;
    uint32_t data;
    uint8_t actual_last;

    word = output_stream.read();

    data = word.data.to_uint();
    actual_last = word.last.to_uint();

    printf(
        "%s: data=0x%08X last=%u\n",
        name,
        data,
        actual_last
    );

    if (actual_last != expected_last) {
        printf(
            "FAIL: %s TLAST actual=%u expected=%u\n",
            name,
            actual_last,
            expected_last
        );

        ++error_count;
    }

    return data;
}


static void check_u32(
    const char *name,
    uint32_t actual,
    uint32_t expected
)
{
    if (actual != expected) {
        printf(
            "FAIL: %s actual=%u expected=%u\n",
            name,
            actual,
            expected
        );

        ++error_count;
    } else {
        printf(
            "PASS: %s = %u\n",
            name,
            actual
        );
    }
}


static void check_header(
    uint32_t header,
    uint8_t expected_roi_count,
    uint8_t expected_status,
    uint16_t expected_qualified_count
)
{
    uint8_t roi_count;
    uint8_t status;
    uint16_t qualified_count;

    roi_count =
        (uint8_t)(header & 0xFFU);

    status =
        (uint8_t)((header >> 8) & 0xFFU);

    qualified_count =
        (uint16_t)((header >> 16) & 0xFFFFU);

    check_u32(
        "Header ROI count",
        roi_count,
        expected_roi_count
    );

    check_u32(
        "Header status",
        status,
        expected_status
    );

    check_u32(
        "Header qualified count",
        qualified_count,
        expected_qualified_count
    );
}


static void check_roi_words(
    uint16_t roi_index,
    uint32_t word0,
    uint32_t word1,
    uint32_t word2,
    uint32_t word3,
    uint16_t expected_x,
    uint16_t expected_y,
    uint16_t expected_width,
    uint16_t expected_height,
    uint32_t expected_area
)
{
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t label;

    x = (uint16_t)(word0 & 0xFFFFU);
    y = (uint16_t)((word0 >> 16) & 0xFFFFU);

    width = (uint16_t)(word1 & 0xFFFFU);
    height = (uint16_t)((word1 >> 16) & 0xFFFFU);

    label = (uint16_t)(word3 & 0xFFFFU);

    printf(
        "ROI[%u]: x=%u y=%u w=%u h=%u "
        "area=%u label=%u\n",
        roi_index,
        x,
        y,
        width,
        height,
        word2,
        label
    );

    check_u32("ROI x", x, expected_x);
    check_u32("ROI y", y, expected_y);
    check_u32("ROI width", width, expected_width);
    check_u32("ROI height", height, expected_height);
    check_u32("ROI area", word2, expected_area);

    if (label == 0U) {
        printf("FAIL: ROI label must not be zero\n");
        ++error_count;
    } else {
        printf("PASS: ROI label = %u\n", label);
    }
}


static void test_empty_mask(void)
{
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    uint32_t header;

    printf("\nTEST 1: EMPTY MASK\n");

    clear_mask();
    push_input_stream(input_stream);

    axis_ccl_roi_ddr(
    input_stream,
    output_stream,
    label_image_ddr,
    TEST_WIDTH,
    TEST_HEIGHT,
    1U,
    CCL_MAX_ROIS
    );

    /*
     * ROI가 없으므로 Header 하나에 TLAST가 발생한다.
     */
    header = read_word(
        output_stream,
        1U,
        "Header"
    );

    check_header(
        header,
        0U,
        0U,
        0U
    );

    if (!output_stream.empty()) {
        printf("FAIL: unexpected output data\n");
        ++error_count;
    }
}


static void test_two_rois(void)
{
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    uint32_t header;

    uint32_t word0;
    uint32_t word1;
    uint32_t word2;
    uint32_t word3;

    printf("\nTEST 2: TWO ROI DESCRIPTORS\n");

    clear_mask();
    build_component_mask();
    push_input_stream(input_stream);

    axis_ccl_roi_ddr(
    input_stream,
    output_stream,
    label_image_ddr,
    TEST_WIDTH,
    TEST_HEIGHT,
    2U,
    CCL_MAX_ROIS
    );

    header = read_word(
        output_stream,
        0U,
        "Header"
    );

    check_header(
        header,
        2U,
        0U,
        2U
    );

    /*
     * ROI 0
     */
    word0 = read_word(output_stream, 0U, "ROI0 Word0");
    word1 = read_word(output_stream, 0U, "ROI0 Word1");
    word2 = read_word(output_stream, 0U, "ROI0 Word2");
    word3 = read_word(output_stream, 0U, "ROI0 Word3");

    check_roi_words(
        0U,
        word0,
        word1,
        word2,
        word3,
        1U, 1U,
        2U, 2U,
        4U
    );

    /*
     * ROI 1의 마지막 Word에서 TLAST 발생
     */
    word0 = read_word(output_stream, 0U, "ROI1 Word0");
    word1 = read_word(output_stream, 0U, "ROI1 Word1");
    word2 = read_word(output_stream, 0U, "ROI1 Word2");
    word3 = read_word(output_stream, 1U, "ROI1 Word3");

    check_roi_words(
        1U,
        word0,
        word1,
        word2,
        word3,
        5U, 1U,
        3U, 3U,
        3U
    );

    if (!output_stream.empty()) {
        printf("FAIL: unexpected output data\n");
        ++error_count;
    }
}


static void test_top_one(void)
{
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    uint32_t header;

    uint32_t word0;
    uint32_t word1;
    uint32_t word2;
    uint32_t word3;

    printf("\nTEST 3: TOP-1\n");

    clear_mask();
    build_component_mask();
    push_input_stream(input_stream);

    axis_ccl_roi_ddr(
    input_stream,
    output_stream,
    label_image_ddr,
    TEST_WIDTH,
    TEST_HEIGHT,
    2U,
    1U
    );

    header = read_word(
        output_stream,
        0U,
        "Header"
    );

    /*
     * 조건 통과 Component는 2개지만
     * 출력 ROI는 Top-1 하나다.
     */
    check_header(
        header,
        1U,
        0U,
        2U
    );

    word0 = read_word(output_stream, 0U, "ROI0 Word0");
    word1 = read_word(output_stream, 0U, "ROI0 Word1");
    word2 = read_word(output_stream, 0U, "ROI0 Word2");
    word3 = read_word(output_stream, 1U, "ROI0 Word3");

    check_roi_words(
        0U,
        word0,
        word1,
        word2,
        word3,
        1U, 1U,
        2U, 2U,
        4U
    );

    if (!output_stream.empty()) {
        printf("FAIL: unexpected output data\n");
        ++error_count;
    }
}


int main(void)
{
    test_empty_mask();
    test_two_rois();
    test_top_one();

    printf("\n");

    if (error_count == 0U) {
        printf("\nAXIS_CCL_ROI_DDR_TEST: PASS\n");
        return 0;
    }

    printf(
        "AXIS_CCL_ROI_TEST: FAIL errors=%u\n",
        error_count
    );

    return 1;
}