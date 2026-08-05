#include <stdint.h>
#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"

#define FD_MAX_WIDTH   384U
#define FD_MAX_HEIGHT  216U
#define FD_MAX_PIXELS  (FD_MAX_WIDTH * FD_MAX_HEIGHT)

typedef ap_axiu<32, 0, 0, 0> axis_word_t;

void axis_frame_diff(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis,
    uint16_t                  width,
    uint16_t                  height,
    uint8_t                   threshold,
    uint8_t                   reset_history
)
{
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=m_axis

#pragma HLS INTERFACE s_axilite port=width         bundle=control
#pragma HLS INTERFACE s_axilite port=height        bundle=control
#pragma HLS INTERFACE s_axilite port=threshold     bundle=control
#pragma HLS INTERFACE s_axilite port=reset_history bundle=control
#pragma HLS INTERFACE s_axilite port=return        bundle=control

    /*
     * 최대 384×216 크기의 이전 Gray 프레임 전체 저장.
     * True Dual-Port BRAM으로 구현해 매 클럭 읽기와 쓰기를 수행한다.
     */
    static uint8_t previous_frame[FD_MAX_PIXELS];

#pragma HLS BIND_STORAGE variable=previous_frame type=ram_t2p impl=bram

    static uint8_t  history_valid  = 0U;
    static uint16_t history_width  = 0U;
    static uint16_t history_height = 0U;

    uint32_t pixel_count;
    uint8_t initialize_history;

    if ((width == 0U) || (height == 0U) ||
        (width > FD_MAX_WIDTH) ||
        (height > FD_MAX_HEIGHT)) {
        history_valid = 0U;
        return;
    }

    pixel_count = (uint32_t)width * (uint32_t)height;

    initialize_history =
        ((reset_history != 0U) ||
         (history_valid == 0U) ||
         (width != history_width) ||
         (height != history_height))
        ? 1U
        : 0U;

    for (uint32_t index = 0U; index < pixel_count; ++index) {
#pragma HLS PIPELINE II=1

        axis_word_t input_word;
        axis_word_t output_word;

        uint8_t current_pixel;
        uint8_t previous_pixel;
        uint8_t difference;
        uint8_t motion;

        input_word = s_axis.read();

        /*
         * Resize IP 출력 형식:
         * TDATA[7:0] = Gray
         */
        current_pixel =
            (uint8_t)input_word.data.range(7, 0).to_uint();

        if (initialize_history != 0U) {
            difference = 0U;
            motion = 0U;
        } else {
            previous_pixel = previous_frame[index];

            if (current_pixel >= previous_pixel) {
                difference =
                    (uint8_t)(current_pixel - previous_pixel);
            } else {
                difference =
                    (uint8_t)(previous_pixel - current_pixel);
            }

            motion = (difference >= threshold) ? 1U : 0U;
        }

        /*
         * 현재 픽셀을 다음 프레임 비교용으로 저장한다.
         */
        previous_frame[index] = current_pixel;

        /*
         * 출력 형식:
         * TDATA[7:0]  = difference
         * TDATA[8]    = motion
         * TDATA[31:9] = 0
         */
        output_word.data = 0U;
        output_word.data.range(7, 0) = difference;
        output_word.data[8] = motion;

        output_word.keep = 0xFU;
        output_word.strb = 0xFU;

        /*
         * 픽셀 수는 변하지 않으므로 입력 TLAST를 그대로 전달한다.
         */
        output_word.last = input_word.last;

        m_axis.write(output_word);
    }

    history_width = width;
    history_height = height;
    history_valid = 1U;
}