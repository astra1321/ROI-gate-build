#include <stdint.h>
#include "ap_axi_sdata.h"
#include "hls_stream.h"

/*
 * 기존 순수 C Gray 연산 코어
 */
extern "C" uint8_t bgr2gray_hls(
    uint8_t blue,
    uint8_t green,
    uint8_t red
);

/*
 * 기존 AXI DMA의 Stream Data Width가 32비트이므로
 * 입력과 출력 모두 32비트로 구성한다.
 *
 * 입력 TDATA:
 *   [7:0]   = B
 *   [15:8]  = G
 *   [23:16] = R
 *   [31:24] = 사용하지 않음
 *
 * 출력 TDATA:
 *   [7:0]   = Gray
 *   [31:8]  = 0
 */
typedef ap_axiu<32, 0, 0, 0> axis_word_t;

void axis_bgr2gray(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis
) {
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=m_axis
#pragma HLS INTERFACE s_axilite port=return bundle=control

    axis_word_t input_word;
    axis_word_t output_word;

    do {
#pragma HLS PIPELINE II=1

        input_word = s_axis.read();

        uint8_t blue =
            (uint8_t)input_word.data.range(7, 0);

        uint8_t green =
            (uint8_t)input_word.data.range(15, 8);

        uint8_t red =
            (uint8_t)input_word.data.range(23, 16);

        uint8_t gray =
            bgr2gray_hls(blue, green, red);

        output_word.data = (ap_uint<32>)gray;
        output_word.keep = 0xF;
        output_word.strb = 0xF;
        output_word.last = input_word.last;

        m_axis.write(output_word);

    } while (input_word.last == 0);
}