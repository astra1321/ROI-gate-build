#ifndef AXIS_BINARY_CLOSING_5X5_H
#define AXIS_BINARY_CLOSING_5X5_H

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

typedef ap_axiu<32, 0, 0, 0> closing_axis_word_t;

#define CLOSING_MAX_WIDTH   640
#define CLOSING_MAX_HEIGHT  360

// 5×5 Dilation → 5×5 Erosion
//
// 입력: data[8] = foreground
// 출력: data[8] = closing 결과, 나머지 data 비트는 0
// 프레임당 width × height words
// 출력 TLAST는 프레임의 마지막 word에서 1
void axis_binary_closing(
    hls::stream<closing_axis_word_t>& input_stream,
    hls::stream<closing_axis_word_t>& output_stream,
    unsigned int width,
    unsigned int height
);

#endif