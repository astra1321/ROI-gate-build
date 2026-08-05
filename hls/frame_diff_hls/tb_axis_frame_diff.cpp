#include <stdint.h>
#include <stdio.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"

typedef ap_axiu<32, 0, 0, 0> axis_word_t;

void axis_frame_diff(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis,
    uint16_t                  width,
    uint16_t                  height,
    uint8_t                   threshold,
    uint8_t                   reset_history
);

extern "C" int frame_diff_threshold_ref(
    const uint8_t *current_frame,
    uint8_t       *difference_frame,
    uint8_t       *motion_frame,
    uint16_t       width,
    uint16_t       height,
    uint8_t        threshold,
    uint8_t        reset_history
);

#define TEST_WIDTH        4U
#define TEST_HEIGHT       2U
#define TEST_PIXEL_COUNT  (TEST_WIDTH * TEST_HEIGHT)
#define TEST_THRESHOLD    20U

static int run_frame_test(
    const char    *test_name,
    const uint8_t *current_frame,
    uint8_t        reset_history
)
{
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    uint8_t expected_difference[TEST_PIXEL_COUNT];
    uint8_t expected_motion[TEST_PIXEL_COUNT];

    int error_count = 0;

    /*
     * C Golden Model로 이번 프레임의 정답 생성
     */
    int status = frame_diff_threshold_ref(
        current_frame,
        expected_difference,
        expected_motion,
        TEST_WIDTH,
        TEST_HEIGHT,
        TEST_THRESHOLD,
        reset_history
    );

    if (status != 0) {
        printf(
            "ERROR: Golden Model returned status=%d\n",
            status
        );
        return 1;
    }

    /*
     * Gray 픽셀을 32-bit AXI4-Stream 형식으로 입력
     */
    for (uint32_t index = 0U;
         index < TEST_PIXEL_COUNT;
         ++index) {

        axis_word_t input_word;

        input_word.data = 0U;
        input_word.data.range(7, 0) = current_frame[index];

        input_word.keep = 0xFU;
        input_word.strb = 0xFU;

        input_word.last =
            (index == (TEST_PIXEL_COUNT - 1U)) ? 1U : 0U;

        input_stream.write(input_word);
    }

    /*
     * AXI4-Stream HLS DUT 실행
     */
    axis_frame_diff(
        input_stream,
        output_stream,
        TEST_WIDTH,
        TEST_HEIGHT,
        TEST_THRESHOLD,
        reset_history
    );

    printf("\n%s\n", test_name);

    for (uint32_t index = 0U;
         index < TEST_PIXEL_COUNT;
         ++index) {

        if (output_stream.empty()) {
            printf(
                "FAIL[%lu]: output stream is empty\n",
                (unsigned long)index
            );

            ++error_count;
            break;
        }

        axis_word_t output_word = output_stream.read();

        uint32_t output_data = output_word.data.to_uint();
        uint8_t actual_difference =
            (uint8_t)(output_data & 0xFFU);
        uint8_t actual_motion =
            (uint8_t)((output_data >> 8) & 0x1U);
        uint8_t actual_last =
            (uint8_t)output_word.last.to_uint();

        uint8_t expected_last =
            (index == (TEST_PIXEL_COUNT - 1U)) ? 1U : 0U;

        printf(
            "[%lu] diff=%u expected_diff=%u "
            "motion=%u expected_motion=%u "
            "last=%u expected_last=%u "
            "output=0x%08lX\n",
            (unsigned long)index,
            actual_difference,
            expected_difference[index],
            actual_motion,
            expected_motion[index],
            actual_last,
            expected_last,
            (unsigned long)output_data
        );

        if (actual_difference != expected_difference[index]) {
            printf("  FAIL: difference mismatch\n");
            ++error_count;
        }

        if (actual_motion != expected_motion[index]) {
            printf("  FAIL: motion mismatch\n");
            ++error_count;
        }

        if (actual_last != expected_last) {
            printf("  FAIL: TLAST mismatch\n");
            ++error_count;
        }

        if ((output_data & 0xFFFFFE00U) != 0U) {
            printf("  FAIL: reserved output bits are not zero\n");
            ++error_count;
        }

        if (output_word.keep.to_uint() != 0xFU) {
            printf("  FAIL: TKEEP mismatch\n");
            ++error_count;
        }

        if (output_word.strb.to_uint() != 0xFU) {
            printf("  FAIL: TSTRB mismatch\n");
            ++error_count;
        }
    }

    if (!output_stream.empty()) {
        printf("FAIL: unexpected extra output data\n");
        ++error_count;
    }

    return error_count;
}

int main(void)
{
    const uint8_t frame_0[TEST_PIXEL_COUNT] = {
        10U, 20U, 30U, 40U,
        50U, 60U, 70U, 80U
    };

    const uint8_t frame_1[TEST_PIXEL_COUNT] = {
        10U, 45U, 5U, 40U,
        100U, 40U, 90U, 0U
    };

    const uint8_t reset_frame[TEST_PIXEL_COUNT] = {
        255U, 200U, 150U, 100U,
        50U, 25U, 10U, 0U
    };

    int error_count = 0;

    /*
     * 첫 프레임: History 초기화 및 저장
     */
    error_count += run_frame_test(
        "TEST 1: FIRST FRAME",
        frame_0,
        1U
    );

    /*
     * 두 번째 프레임: frame_1과 frame_0 비교
     */
    error_count += run_frame_test(
        "TEST 2: FRAME DIFFERENCE",
        frame_1,
        0U
    );

    /*
     * 동일한 frame_1 재입력: 모든 difference가 0
     */
    error_count += run_frame_test(
        "TEST 3: SAME FRAME",
        frame_1,
        0U
    );

    /*
     * History reset: 새로운 첫 프레임으로 처리
     */
    error_count += run_frame_test(
        "TEST 4: HISTORY RESET",
        reset_frame,
        1U
    );

    if (error_count == 0) {
        printf("\nAXIS_FRAME_DIFF_TEST: PASS\n");
        return 0;
    }

    printf(
        "\nAXIS_FRAME_DIFF_TEST: FAIL (%d errors)\n",
        error_count
    );

    return 1;
}