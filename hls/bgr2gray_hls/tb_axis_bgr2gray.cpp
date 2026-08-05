#include <stdint.h>
#include <stdio.h>
#include "ap_axi_sdata.h"
#include "hls_stream.h"

typedef ap_axiu<32, 0, 0, 0> axis_word_t;

void axis_bgr2gray(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis
);

typedef struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
    uint8_t expected_gray;
} test_vector_t;

int main()
{
    const test_vector_t tests[] = {
        {  0,   0,   0,   0},
        {255, 255, 255, 255},
        {  0,   0, 255,  77},
        {  0, 255,   0, 149},
        {255,   0,   0,  29},
        { 30,  20,  10,  18},
        {100, 150, 200, 159}
    };

    const unsigned int test_count =
        sizeof(tests) / sizeof(tests[0]);

    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    unsigned int error_count = 0;

    /*
     * 입력 프레임 생성
     */
    for (unsigned int i = 0; i < test_count; ++i) {
        axis_word_t input_word;

        input_word.data =
              ((ap_uint<32>)tests[i].blue)
            | ((ap_uint<32>)tests[i].green << 8)
            | ((ap_uint<32>)tests[i].red << 16);

        input_word.keep = 0xF;
        input_word.strb = 0xF;
        input_word.last = (i == test_count - 1) ? 1 : 0;

        input_stream.write(input_word);
    }

    /*
     * 한 프레임 처리
     */
    axis_bgr2gray(input_stream, output_stream);

    /*
     * 출력 검증
     */
    for (unsigned int i = 0; i < test_count; ++i) {
        if (output_stream.empty()) {
            printf("FAIL[%u]: output stream is empty\n", i);
            ++error_count;
            break;
        }

        axis_word_t output_word = output_stream.read();

        uint32_t actual_data = output_word.data.to_uint();
        uint8_t actual_gray =
            (uint8_t)(actual_data & 0xFFU);

        uint8_t actual_last =
            (uint8_t)output_word.last.to_uint();

        uint8_t expected_last =
            (i == test_count - 1) ? 1 : 0;

        if (actual_gray != tests[i].expected_gray ||
            (actual_data & 0xFFFFFF00U) != 0 ||
            output_word.keep.to_uint() != 0xF ||
            output_word.strb.to_uint() != 0xF ||
            actual_last != expected_last) {

            printf(
                "FAIL[%u]: expected_gray=%u actual=0x%08X "
                "expected_last=%u actual_last=%u\n",
                i,
                tests[i].expected_gray,
                actual_data,
                expected_last,
                actual_last
            );

            ++error_count;
        } else {
            printf(
                "PASS[%u]: B=%u G=%u R=%u "
                "Gray=%u Last=%u\n",
                i,
                tests[i].blue,
                tests[i].green,
                tests[i].red,
                actual_gray,
                actual_last
            );
        }
    }

    if (!output_stream.empty()) {
        printf("FAIL: unexpected extra output data\n");
        ++error_count;
    }

    if (error_count == 0) {
        printf("AXIS_BGR2GRAY_TEST: PASS\n");
        return 0;
    }

    printf(
        "AXIS_BGR2GRAY_TEST: FAIL (%u errors)\n",
        error_count
    );

    return 1;
}