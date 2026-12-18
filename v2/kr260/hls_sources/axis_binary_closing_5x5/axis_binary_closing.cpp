#include "axis_binary_closing.h"

// --------------------------------------------------
// 외부 AXI Stream에서 Motion bit 읽기
// --------------------------------------------------
static ap_uint<1> read_motion_pixel(
    hls::stream<closing_axis_word_t>& input_stream
) {
#pragma HLS INLINE

    const closing_axis_word_t input_word =
        input_stream.read();

    return input_word.data[8];
}

// --------------------------------------------------
// 내부 Dilation Stream에서 Motion bit 읽기
// --------------------------------------------------
static ap_uint<1> read_motion_pixel(
    hls::stream<ap_uint<1> >& input_stream
) {
#pragma HLS INLINE

    return input_stream.read();
}

// --------------------------------------------------
// 내부 Dilation Stream으로 쓰기
// --------------------------------------------------
static void write_motion_pixel(
    hls::stream<ap_uint<1> >& output_stream,
    ap_uint<1> motion_value,
    bool last_pixel
) {
#pragma HLS INLINE

    (void)last_pixel;

    output_stream.write(motion_value);
}

// --------------------------------------------------
// 외부 AXI Stream으로 쓰기
// --------------------------------------------------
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

// --------------------------------------------------
// OpenCV MORPH_ELLIPSE 5×5와 같은 커널
//
// 0 0 1 0 0
// 1 1 1 1 1
// 1 1 1 1 1
// 1 1 1 1 1
// 0 0 1 0 0
// --------------------------------------------------
static bool ellipse_kernel_enabled(
    int row,
    int column
) {
#pragma HLS INLINE

    return
        (row != 0 && row != 4)
        || column == 2;
}

// --------------------------------------------------
// 5×5 타원형 Dilation / Erosion 공통 처리
// --------------------------------------------------
template <
    bool IS_DILATION,
    typename INPUT_STREAM,
    typename OUTPUT_STREAM
>
static void morphology_5x5(
    INPUT_STREAM& input_stream,
    OUTPUT_STREAM& output_stream,
    unsigned int width,
    unsigned int height
) {
#pragma HLS INLINE off

    // 이전 4개 행과 현재 입력 행으로 5×5 Window를 만든다.
    ap_uint<1> line_buffer[4][CLOSING_MAX_WIDTH];

#pragma HLS ARRAY_PARTITION variable=line_buffer complete dim=1
#pragma HLS BIND_STORAGE variable=line_buffer type=ram_t2p impl=bram

    // 영상 밖의 값:
    // Dilation은 OR의 항등원 0
    // Erosion은 AND의 항등원 1
    const ap_uint<1> border_value =
        IS_DILATION
        ? ap_uint<1>(0)
        : ap_uint<1>(1);

    // 프레임마다 Line Buffer를 초기화한다.
    INITIALIZE_LINE_BUFFERS:
    for (
        unsigned int column = 0;
        column < width;
        ++column
    ) {
#pragma HLS PIPELINE II=1

        for (int row_index = 0; row_index < 4; ++row_index) {
#pragma HLS UNROLL

            line_buffer[row_index][column] =
                border_value;
        }
    }

    // 아래쪽 2픽셀 경계 처리를 위해 height+2행 처리
    ROW_LOOP:
    for (
        unsigned int row = 0;
        row < height + 2U;
        ++row
    ) {
        ap_uint<1> window[5][5];

#pragma HLS ARRAY_PARTITION variable=window complete dim=0

        // 각 행 시작 시 왼쪽 경계를 초기화한다.
        INITIALIZE_WINDOW:
        for (int window_row = 0; window_row < 5; ++window_row) {
#pragma HLS UNROLL

            for (
                int window_column = 0;
                window_column < 5;
                ++window_column
            ) {
#pragma HLS UNROLL

                window[window_row][window_column] =
                    border_value;
            }
        }

        // 오른쪽 2픽셀 경계 처리를 위해 width+2열 처리
        COLUMN_LOOP:
        for (
            unsigned int column = 0;
            column < width + 2U;
            ++column
        ) {
#pragma HLS PIPELINE II=1

            ap_uint<1> new_column[5];

#pragma HLS ARRAY_PARTITION variable=new_column complete dim=1

            for (
                int row_index = 0;
                row_index < 5;
                ++row_index
            ) {
#pragma HLS UNROLL

                new_column[row_index] =
                    border_value;
            }

            if (column < width) {
                // 이전 4개 행 읽기
                for (
                    int row_index = 0;
                    row_index < 4;
                    ++row_index
                ) {
#pragma HLS UNROLL

                    new_column[row_index] =
                        line_buffer[row_index][column];
                }

                // 실제 영상 범위에서만 입력 Stream을 읽는다.
                if (row < height) {
                    new_column[4] =
                        read_motion_pixel(input_stream);
                }

                // Line Buffer를 한 행 이동한다.
                for (
                    int row_index = 0;
                    row_index < 4;
                    ++row_index
                ) {
#pragma HLS UNROLL

                    line_buffer[row_index][column] =
                        new_column[row_index + 1];
                }
            }

            // 5×5 Window를 왼쪽으로 이동한다.
            SHIFT_WINDOW:
            for (
                int window_row = 0;
                window_row < 5;
                ++window_row
            ) {
#pragma HLS UNROLL

                for (
                    int window_column = 0;
                    window_column < 4;
                    ++window_column
                ) {
#pragma HLS UNROLL

                    window[window_row][window_column] =
                        window[window_row][window_column + 1];
                }

                window[window_row][4] =
                    new_column[window_row];
            }

            // 중심 좌표는 현재 처리 좌표에서 각각 2를 뺀 위치다.
            if (
                row >= 2U
                && column >= 2U
            ) {
                ap_uint<1> morphology_result =
                    border_value;

                APPLY_ELLIPSE_KERNEL:
                for (
                    int kernel_row = 0;
                    kernel_row < 5;
                    ++kernel_row
                ) {
#pragma HLS UNROLL

                    for (
                        int kernel_column = 0;
                        kernel_column < 5;
                        ++kernel_column
                    ) {
#pragma HLS UNROLL

                        const bool enabled =
                            ellipse_kernel_enabled(
                                kernel_row,
                                kernel_column
                            );

                        if (enabled) {
                            if (IS_DILATION) {
                                morphology_result |=
                                    window[kernel_row]
                                          [kernel_column];
                            } else {
                                morphology_result &=
                                    window[kernel_row]
                                          [kernel_column];
                            }
                        }
                    }
                }

                const bool last_pixel =
                    row == height + 1U
                    && column == width + 1U;

                write_motion_pixel(
                    output_stream,
                    morphology_result,
                    last_pixel
                );
            }
        }
    }
}

// --------------------------------------------------
// HLS Top Function
// --------------------------------------------------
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

#pragma HLS DATAFLOW

    // Dilation과 Erosion 사이의 1비트 Stream
    hls::stream<ap_uint<1> > dilation_stream;

#pragma HLS STREAM variable=dilation_stream depth=64

    morphology_5x5<true>(
        input_stream,
        dilation_stream,
        width,
        height
    );

    morphology_5x5<false>(
        dilation_stream,
        output_stream,
        width,
        height
    );
}