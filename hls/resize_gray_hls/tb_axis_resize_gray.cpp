#include <stdio.h>
#include "ap_axi_sdata.h"
#include "ap_int.h"
#include "hls_stream.h"

typedef ap_axiu<32, 0, 0, 0> axis_pixel_t;

void axis_resize_gray(
    hls::stream<axis_pixel_t> &s_axis,
    hls::stream<axis_pixel_t> &m_axis,
    int src_width,
    int src_height,
    int dst_width,
    int dst_height
);

static int run_resize_test(
    int test_number,
    int src_width,
    int src_height,
    int dst_width,
    int dst_height,
    const unsigned char *expected
) {
    hls::stream<axis_pixel_t> input_stream;
    hls::stream<axis_pixel_t> output_stream;

    int src_pixel_count;
    int dst_pixel_count;
    int index;
    int error_count;

    src_pixel_count = src_width * src_height;
    dst_pixel_count = dst_width * dst_height;
    error_count = 0;

    /*
     * 입력 Gray 값은 0, 1, 2, ... 순서로 생성한다.
     */
    for (index = 0;
         index < src_pixel_count;
         ++index) {

        axis_pixel_t input_pixel;

        input_pixel.data = 0;
        input_pixel.data.range(7, 0) =
            (ap_uint<8>)index;

        input_pixel.keep = 0xF;
        input_pixel.strb = 0xF;

        input_pixel.last =
            (index == src_pixel_count - 1);

        input_stream.write(input_pixel);
    }

    axis_resize_gray(
        input_stream,
        output_stream,
        src_width,
        src_height,
        dst_width,
        dst_height
    );

    for (index = 0;
         index < dst_pixel_count;
         ++index) {

        axis_pixel_t output_pixel;
        unsigned int actual;
        unsigned int expected_last;
        unsigned int actual_last;

        if (output_stream.empty()) {
            printf(
                "TEST%d FAIL: output stream empty "
                "at index %d\n",
                test_number,
                index
            );

            return 1;
        }

        output_pixel = output_stream.read();

        actual = (unsigned int)
            output_pixel.data.range(7, 0);

        expected_last =
            (index == dst_pixel_count - 1)
            ? 1U
            : 0U;

        actual_last =
            (unsigned int)output_pixel.last;

        printf(
            "TEST%d[%d]: output=%u "
            "expected=%u last=%u\n",
            test_number,
            index,
            actual,
            (unsigned int)expected[index],
            actual_last
        );

        if (actual != (unsigned int)expected[index]) {
            printf(
                "TEST%d FAIL: pixel mismatch "
                "at index %d\n",
                test_number,
                index
            );

            ++error_count;
        }

        if (actual_last != expected_last) {
            printf(
                "TEST%d FAIL: TLAST mismatch "
                "at index %d\n",
                test_number,
                index
            );

            ++error_count;
        }

        if ((unsigned int)output_pixel.keep != 0xFU) {
            printf(
                "TEST%d FAIL: TKEEP mismatch "
                "at index %d\n",
                test_number,
                index
            );

            ++error_count;
        }

        if ((unsigned int)output_pixel.strb != 0xFU) {
            printf(
                "TEST%d FAIL: TSTRB mismatch "
                "at index %d\n",
                test_number,
                index
            );

            ++error_count;
        }

        if ((unsigned int)
            output_pixel.data.range(31, 8) != 0U) {

            printf(
                "TEST%d FAIL: upper output bits "
                "are not zero at index %d\n",
                test_number,
                index
            );

            ++error_count;
        }
    }

    if (!output_stream.empty()) {
        printf(
            "TEST%d FAIL: unexpected extra output\n",
            test_number
        );

        ++error_count;
    }

    if (error_count == 0) {
        printf(
            "TEST%d: PASS\n",
            test_number
        );

        return 0;
    }

    printf(
        "TEST%d: FAIL, errors=%d\n",
        test_number,
        error_count
    );

    return 1;
}

int main(void)
{
    /*
     * TEST 1
     * 8×4 → 4×2
     */
    static const unsigned char expected_test1[8] = {
         5,  7,  9, 11,
        21, 23, 25, 27
    };

    /*
     * TEST 2
     * 7×5 → 4×3
     *
     * OpenCV INTER_LINEAR_EXACT 결과와 동일하다.
     */
    static const unsigned char expected_test2[12] = {
         3,  4,  6,  8,
        14, 16, 18, 20,
        26, 28, 30, 31
    };

    int error_count;

    error_count = 0;

    error_count += run_resize_test(
        1,
        8,
        4,
        4,
        2,
        expected_test1
    );

    error_count += run_resize_test(
        2,
        7,
        5,
        4,
        3,
        expected_test2
    );

    if (error_count != 0) {
        printf(
            "AXIS_RESIZE_GRAY_TEST: FAIL\n"
        );

        return 1;
    }

    printf(
        "AXIS_RESIZE_GRAY_TEST: PASS\n"
    );

    return 0;
}