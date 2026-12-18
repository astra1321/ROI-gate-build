#include <stdint.h>
#include "ap_axi_sdata.h"
#include "ap_int.h"
#include "hls_stream.h"

typedef ap_axiu<32, 0, 0, 0> axis_pixel_t;

#define MAX_SRC_WIDTH   1920
#define MAX_SRC_HEIGHT  1080
#define MAX_DST_WIDTH   640
#define MAX_DST_HEIGHT  360

#define FP_SHIFT 16
#define FP_ONE   (1U << FP_SHIFT)
#define FP_HALF  (1U << (FP_SHIFT - 1))

static void calculate_source_coordinate(
    int dst_coordinate,
    int src_size,
    int dst_size,
    ap_uint<16> *index0,
    ap_uint<16> *index1,
    ap_uint<16> *weight
) {
    int64_t source_fp;
    int source_index;

    source_fp =
        (((int64_t)(2 * dst_coordinate + 1)
          * src_size
          * FP_ONE)
         / (2 * dst_size))
        - FP_HALF;

    if (source_fp < 0) {
        source_fp = 0;
    }

    source_index = (int)(source_fp >> FP_SHIFT);

    if (source_index >= src_size - 1) {
        *index0 = (ap_uint<16>)(src_size - 1);
        *index1 = (ap_uint<16>)(src_size - 1);
        *weight = 0;
    } else {
        *index0 = (ap_uint<16>)source_index;
        *index1 = (ap_uint<16>)(source_index + 1);
        *weight = (ap_uint<16>)(
            source_fp & (FP_ONE - 1U)
        );
    }
}

void axis_resize_gray(
    hls::stream<axis_pixel_t> &s_axis,
    hls::stream<axis_pixel_t> &m_axis,

    int src_width,
    int src_height,
    int dst_width,
    int dst_height
) {
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=m_axis

#pragma HLS INTERFACE s_axilite port=src_width  bundle=control
#pragma HLS INTERFACE s_axilite port=src_height bundle=control
#pragma HLS INTERFACE s_axilite port=dst_width  bundle=control
#pragma HLS INTERFACE s_axilite port=dst_height bundle=control
#pragma HLS INTERFACE s_axilite port=return     bundle=control

    /*
     * 전체 프레임을 저장하지 않고 현재 행과 이전 행만 저장한다.
     */
    static ap_uint<8>
        line_buffer[2][MAX_SRC_WIDTH];

#pragma HLS ARRAY_PARTITION \
    variable=line_buffer complete dim=1

#pragma HLS BIND_STORAGE \
    variable=line_buffer type=ram_t2p impl=bram

    ap_uint<16> x0_map[MAX_DST_WIDTH];
    ap_uint<16> x1_map[MAX_DST_WIDTH];
    ap_uint<16> wx_map[MAX_DST_WIDTH];

    ap_uint<16> y0_map[MAX_DST_HEIGHT];
    ap_uint<16> y1_map[MAX_DST_HEIGHT];
    ap_uint<16> wy_map[MAX_DST_HEIGHT];

    int dst_x;
    int dst_y;
    int src_x_word;
    int src_y;
    int next_dst_y;

    if (src_width <= 0 ||
        src_height <= 0 ||
        dst_width <= 0 ||
        dst_height <= 0 ||
        src_width > MAX_SRC_WIDTH ||
        src_height > MAX_SRC_HEIGHT ||
        dst_width > MAX_DST_WIDTH ||
        dst_height > MAX_DST_HEIGHT ||
        (src_width & 0x3) != 0) {
        return;
    }

    for (dst_x = 0; dst_x < dst_width; ++dst_x) {
        calculate_source_coordinate(
            dst_x, src_width, dst_width,
            &x0_map[dst_x], &x1_map[dst_x], &wx_map[dst_x]
        );
    }

    for (dst_y = 0; dst_y < dst_height; ++dst_y) {
        calculate_source_coordinate(
            dst_y, src_height, dst_height,
            &y0_map[dst_y], &y1_map[dst_y], &wy_map[dst_y]
        );
    }

    next_dst_y = 0;
    int words_per_row = src_width >> 2;

    for (src_y = 0; src_y < src_height; ++src_y) {
        int write_bank;

        write_bank = src_y & 1;

        // ---- y_unpack이 하던 일: 워드 하나(4픽셀)를 한 번에 처리 ----
        for (src_x_word = 0; src_x_word < words_per_row; ++src_x_word) {
#pragma HLS PIPELINE II=1

            axis_pixel_t input_word;
            input_word = s_axis.read();

            ap_uint<32> packed = input_word.data;
            int base = src_x_word << 2;

            line_buffer[write_bank][base + 0] = packed.range(7, 0);
            line_buffer[write_bank][base + 1] = packed.range(15, 8);
            line_buffer[write_bank][base + 2] = packed.range(23, 16);
            line_buffer[write_bank][base + 3] = packed.range(31, 24);
        }

        while (next_dst_y < dst_height &&
               (int)y1_map[next_dst_y] == src_y) {

            ap_uint<16> y0;
            ap_uint<16> y1;
            ap_uint<16> weight_y;

            y0 = y0_map[next_dst_y];
            y1 = y1_map[next_dst_y];
            weight_y = wy_map[next_dst_y];

            for (dst_x = 0;
                 dst_x < dst_width;
                 ++dst_x) {
#pragma HLS PIPELINE II=1

                ap_uint<16> x0;
                ap_uint<16> x1;
                ap_uint<16> weight_x;

                ap_uint<8> pixel00;
                ap_uint<8> pixel01;
                ap_uint<8> pixel10;
                ap_uint<8> pixel11;

                uint64_t top;
                uint64_t bottom;
                uint64_t interpolated;
                uint32_t gray_result;

                axis_pixel_t output_pixel;

                x0 = x0_map[dst_x];
                x1 = x1_map[dst_x];
                weight_x = wx_map[dst_x];

                pixel00 =
                    line_buffer[(int)y0 & 1][(int)x0];

                pixel01 =
                    line_buffer[(int)y0 & 1][(int)x1];

                if (y0 == y1) {
                    pixel10 = pixel00;
                    pixel11 = pixel01;
                } else {
                    pixel10 =
                        line_buffer[(int)y1 & 1][(int)x0];

                    pixel11 =
                        line_buffer[(int)y1 & 1][(int)x1];
                }

                top =
                    (uint64_t)pixel00
                    * (FP_ONE - (uint32_t)weight_x)
                    + (uint64_t)pixel01
                    * (uint32_t)weight_x;

                bottom =
                    (uint64_t)pixel10
                    * (FP_ONE - (uint32_t)weight_x)
                    + (uint64_t)pixel11
                    * (uint32_t)weight_x;

                interpolated =
                    top
                    * (FP_ONE - (uint32_t)weight_y)
                    + bottom
                    * (uint32_t)weight_y;

                gray_result = (uint32_t)(
                    (interpolated + (1ULL << 31)) >> 32
                );

                if (gray_result > 255U) {
                    gray_result = 255U;
                }

                output_pixel.data = 0;
                output_pixel.data.range(7, 0) =
                    (ap_uint<8>)gray_result;

                output_pixel.keep = 0xF;
                output_pixel.strb = 0xF;

                output_pixel.last =
                    (next_dst_y == dst_height - 1) &&
                    (dst_x == dst_width - 1);

                m_axis.write(output_pixel);
            }

            ++next_dst_y;
        }
    }
}
