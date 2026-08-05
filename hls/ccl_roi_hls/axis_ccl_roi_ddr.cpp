#include <stdint.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"

#include "ccl_roi_ref.h"

typedef ap_axiu<32, 0, 0, 0> axis_word_t;


/*
 * 출력 Header 형식
 *
 * [7:0]   ROI count
 * [15:8]  Status
 *          bit 0: Label Overflow
 *          bit 1: CCL Error
 * [31:16] Min Area를 통과한 전체 Component 수
 *
 * ROI Descriptor: ROI마다 4개의 32비트 Word
 *
 * Word 0:
 *   [15:0]  x
 *   [31:16] y
 *
 * Word 1:
 *   [15:0]  width
 *   [31:16] height
 *
 * Word 2:
 *   [31:0]  area
 *
 * Word 3:
 *   [15:0]  label
 *   [31:16] reserved
 */


static void write_stream_word(
    hls::stream<axis_word_t> &m_axis,
    uint32_t data,
    uint8_t last
)
{
#pragma HLS INLINE

    axis_word_t output_word;

    output_word.data = data;
    output_word.keep = 0xFU;
    output_word.strb = 0xFU;
    output_word.last = last;

    m_axis.write(output_word);
}


void axis_ccl_roi_ddr(
    hls::stream<axis_word_t> &s_axis,
    hls::stream<axis_word_t> &m_axis,

    uint16_t *label_image_ddr,

    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count
)
{
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=m_axis

#pragma HLS INTERFACE m_axi \
    port=label_image_ddr \
    offset=slave \
    bundle=gmem \
    depth=82944 \
    max_read_burst_length=64 \
    max_write_burst_length=64 \
    num_read_outstanding=4 \
    num_write_outstanding=4

#pragma HLS INTERFACE s_axilite \
    port=label_image_ddr bundle=control

#pragma HLS INTERFACE s_axilite port=width         bundle=control
#pragma HLS INTERFACE s_axilite port=height        bundle=control
#pragma HLS INTERFACE s_axilite port=min_area      bundle=control
#pragma HLS INTERFACE s_axilite port=max_roi_count bundle=control
#pragma HLS INTERFACE s_axilite port=return        bundle=control

    static uint8_t motion_mask[CCL_MAX_PIXELS];

#pragma HLS BIND_STORAGE \
    variable=motion_mask type=ram_t2p impl=bram

    roi_descriptor_t rois[CCL_MAX_ROIS];

#pragma HLS ARRAY_PARTITION \
    variable=rois complete dim=1

    ccl_result_t result;

    uint32_t pixel_count;
    uint32_t index;
    uint16_t roi_index;

    uint8_t status_flags;
    uint32_t header_word;

    int ccl_status;

    result.roi_count = 0U;
    result.qualified_component_count = 0U;
    result.provisional_label_count = 0U;
    result.overflow = 0U;

    /*
     * 잘못된 설정이면 Error Header 하나만 출력한다.
     */
    if ((label_image_ddr == 0) ||
        (width == 0U) ||
        (height == 0U) ||
        (width > CCL_MAX_WIDTH) ||
        (height > CCL_MAX_HEIGHT) ||
        (max_roi_count == 0U) ||
        (max_roi_count > CCL_MAX_ROIS)) {

        status_flags = 0x02U;

        header_word =
            ((uint32_t)status_flags << 8);

        write_stream_word(
            m_axis,
            header_word,
            1U
        );

        return;
    }

    pixel_count =
        (uint32_t)width * (uint32_t)height;

    /*
     * FrameDiff 출력:
     * TDATA[8] = Motion
     */
    for (index = 0U;
         index < pixel_count;
         ++index) {
#pragma HLS PIPELINE II=1

        axis_word_t input_word;

        input_word = s_axis.read();

        motion_mask[index] =
            (uint8_t)input_word.data[8];
    }

    /*
     * C 정답지와 동일한 CCL/ROI 연산 실행
     */
    ccl_status = ccl_roi_ddr_core(
    motion_mask,
    label_image_ddr,
    width,
    height,
    min_area,
    max_roi_count,
    rois,
    &result
    );

    status_flags = 0U;

    if (result.overflow != 0U) {
        status_flags |= 0x01U;
    }

    if (ccl_status != CCL_STATUS_OK) {
        status_flags |= 0x02U;
    }

    header_word =
        ((uint32_t)
            result.qualified_component_count << 16)
        | ((uint32_t)status_flags << 8)
        | (uint32_t)result.roi_count;

    /*
     * ROI가 0개면 Header가 마지막 Word다.
     */
    write_stream_word(
        m_axis,
        header_word,
        (result.roi_count == 0U) ? 1U : 0U
    );

    /*
     * ROI Descriptor 출력
     */
    for (roi_index = 0U;
         roi_index < result.roi_count;
         ++roi_index) {

        uint32_t word0;
        uint32_t word1;
        uint32_t word2;
        uint32_t word3;

        word0 =
            (uint32_t)rois[roi_index].x
            | ((uint32_t)rois[roi_index].y << 16);

        word1 =
            (uint32_t)rois[roi_index].width
            | ((uint32_t)rois[roi_index].height << 16);

        word2 =
            rois[roi_index].area;

        word3 =
            (uint32_t)rois[roi_index].label;

        write_stream_word(
            m_axis,
            word0,
            0U
        );

        write_stream_word(
            m_axis,
            word1,
            0U
        );

        write_stream_word(
            m_axis,
            word2,
            0U
        );

        write_stream_word(
            m_axis,
            word3,
            (roi_index ==
             result.roi_count - 1U)
                ? 1U
                : 0U
        );
    }
}