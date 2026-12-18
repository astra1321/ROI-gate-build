#include "axis_binary_closing.h"


// ==================================================
// 외부 AXI Stream에서 Motion bit 읽기
// ==================================================
static ap_uint<1> read_motion_pixel(
    hls::stream<closing_axis_word_t>& input_stream
) {
#pragma HLS INLINE

    const closing_axis_word_t input_word =
        input_stream.read();

    return input_word.data[8];
}


// ==================================================
// 내부 1비트 Stream에서 Motion bit 읽기
// ==================================================
static ap_uint<1> read_motion_pixel(
    hls::stream<ap_uint<1> >& input_stream
) {
#pragma HLS INLINE

    return input_stream.read();
}


// ==================================================
// 내부 1비트 Stream으로 쓰기
// ==================================================
static void write_motion_pixel(
    hls::stream<ap_uint<1> >& output_stream,
    ap_uint<1> motion_value,
    bool last_pixel
) {
#pragma HLS INLINE

    (void)last_pixel;

    output_stream.write(motion_value);
}


// ==================================================
// 외부 AXI Stream으로 쓰기
// ==================================================
static void write_motion_pixel(
    hls::stream<closing_axis_word_t>& output_stream,
    ap_uint<1> motion_value,
    bool last_pixel
) {
#pragma HLS INLINE

    closing_axis_word_t output_word;

    output_word.data = 0;
    output_word.data[8] = motion_value;

    output_word.keep = 0xF;
    output_word.strb = 0xF;

    output_word.last =
        last_pixel
        ? ap_uint<1>(1)
        : ap_uint<1>(0);

    output_stream.write(output_word);
}


// ==================================================
// 3×3 Morphology 공통 처리
// ==================================================
template <
    bool IS_DILATION,
    typename INPUT_STREAM,
    typename OUTPUT_STREAM
>
static void morphology_3x3(
    INPUT_STREAM& input_stream,
    OUTPUT_STREAM& output_stream,
    unsigned int width,
    unsigned int height
) {
#pragma HLS INLINE off

    ap_uint<1> line_buffer_0[CLOSING_MAX_WIDTH];
    ap_uint<1> line_buffer_1[CLOSING_MAX_WIDTH];

#pragma HLS BIND_STORAGE variable=line_buffer_0 type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=line_buffer_1 type=ram_t2p impl=bram

    const ap_uint<1> border_value =
        IS_DILATION
        ? ap_uint<1>(0)
        : ap_uint<1>(1);


    // --------------------------------------------------
    // 두 개의 Line Buffer 초기화
    // --------------------------------------------------
    INITIALIZE_LINE_BUFFERS:
    for (
        unsigned int column = 0;
        column < width;
        ++column
    ) {
#pragma HLS PIPELINE II=1

        line_buffer_0[column] = border_value;
        line_buffer_1[column] = border_value;
    }


    // --------------------------------------------------
    // 전체 영상 스트리밍 처리
    // --------------------------------------------------
    ROW_LOOP:
    for (
        unsigned int row = 0;
        row <= height;
        ++row
    ) {
        ap_uint<1> window_00 = border_value;
        ap_uint<1> window_01 = border_value;
        ap_uint<1> window_02 = border_value;

        ap_uint<1> window_10 = border_value;
        ap_uint<1> window_11 = border_value;
        ap_uint<1> window_12 = border_value;

        ap_uint<1> window_20 = border_value;
        ap_uint<1> window_21 = border_value;
        ap_uint<1> window_22 = border_value;


        COLUMN_LOOP:
        for (
            unsigned int column = 0;
            column <= width;
            ++column
        ) {
#pragma HLS PIPELINE II=1

            ap_uint<1> new_top;
            ap_uint<1> new_middle;
            ap_uint<1> new_bottom;


            if (column < width) {
                new_top =
                    line_buffer_0[column];

                new_middle =
                    line_buffer_1[column];


                if (row < height) {
                    new_bottom =
                        read_motion_pixel(
                            input_stream
                        );
                }
                else {
                    new_bottom =
                        border_value;
                }


                line_buffer_0[column] =
                    new_middle;

                line_buffer_1[column] =
                    new_bottom;
            }
            else {
                new_top = border_value;
                new_middle = border_value;
                new_bottom = border_value;
            }


            // 3×3 Window를 한 픽셀 이동한다.
            window_00 = window_01;
            window_01 = window_02;
            window_02 = new_top;

            window_10 = window_11;
            window_11 = window_12;
            window_12 = new_middle;

            window_20 = window_21;
            window_21 = window_22;
            window_22 = new_bottom;


            if (
                row >= 1
                && column >= 1
            ) {
                ap_uint<1> morphology_result;


                if (IS_DILATION) {
                    morphology_result =
                        window_00
                        | window_01
                        | window_02
                        | window_10
                        | window_11
                        | window_12
                        | window_20
                        | window_21
                        | window_22;
                }
                else {
                    morphology_result =
                        window_00
                        & window_01
                        & window_02
                        & window_10
                        & window_11
                        & window_12
                        & window_20
                        & window_21
                        & window_22;
                }


                const bool last_pixel =
                    (
                        row == height
                        && column == width
                    );


                write_motion_pixel(
                    output_stream,
                    morphology_result,
                    last_pixel
                );
            }
        }
    }
}


// ==================================================
// HLS Top Function
// ==================================================
void axis_binary_closing(
    hls::stream<closing_axis_word_t>& input_stream,
    hls::stream<closing_axis_word_t>& output_stream,
    unsigned int width,
    unsigned int height
) {
#pragma HLS INTERFACE axis port=input_stream
#pragma HLS INTERFACE axis port=output_stream

#pragma HLS INTERFACE s_axilite port=width bundle=control
#pragma HLS INTERFACE s_axilite port=height bundle=control
#pragma HLS INTERFACE s_axilite port=return bundle=control

    // 반드시 함수 수준에서 Dataflow를 적용한다.
#pragma HLS DATAFLOW

    // Dilation과 Erosion 사이의 1비트 FIFO
    hls::stream<ap_uint<1> > dilation_stream;

#pragma HLS STREAM variable=dilation_stream depth=64


    // Dilation과 Erosion이 동시에 스트리밍 실행된다.
    morphology_3x3<true>(
        input_stream,
        dilation_stream,
        width,
        height
    );

    morphology_3x3<false>(
        dilation_stream,
        output_stream,
        width,
        height
    );
}