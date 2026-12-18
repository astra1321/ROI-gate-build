#ifndef AXIS_BINARY_CLOSING_H
#define AXIS_BINARY_CLOSING_H

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>


// --------------------------------------------------
// AXI4-Stream 데이터 형식
// --------------------------------------------------
// FrameDiff 출력 형식과 동일한 32비트 AXI Stream을 사용한다.
//
// TDATA[7:0] : Difference 값
// TDATA[8]   : Motion mask
// 나머지 비트: 사용하지 않음
//
typedef ap_axiu<32, 0, 0, 0> closing_axis_word_t;


// --------------------------------------------------
// 지원하는 최대 영상 크기
// --------------------------------------------------
#define CLOSING_MAX_WIDTH   640
#define CLOSING_MAX_HEIGHT  360


// --------------------------------------------------
// Top function
// --------------------------------------------------
// 처리 순서:
//
// FrameDiff motion mask
//     → 3×3 Dilation
//     → 3×3 Erosion
//     → Closing motion mask
//
// 입력과 출력 모두 width × height개의 AXI Stream word를 사용한다.
//
void axis_binary_closing(
    hls::stream<closing_axis_word_t>& input_stream,
    hls::stream<closing_axis_word_t>& output_stream,
    unsigned int width,
    unsigned int height
);


#endif
