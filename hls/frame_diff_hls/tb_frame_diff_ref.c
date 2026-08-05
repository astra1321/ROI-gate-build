#include <stdint.h>
#include <stdio.h>

int frame_diff_threshold_ref(
    const uint8_t *current_frame,
    uint8_t       *difference_frame,
    uint8_t       *motion_frame,
    uint16_t       width,
    uint16_t       height,
    uint8_t        threshold,
    uint8_t        reset_history
);

#define WIDTH        4U
#define HEIGHT       2U
#define PIXEL_COUNT  (WIDTH * HEIGHT)
#define THRESHOLD    20U

static int check_frame(
    const char    *test_name,
    const uint8_t *actual_difference,
    const uint8_t *actual_motion,
    const uint8_t *expected_difference,
    const uint8_t *expected_motion
)
{
    uint32_t index;
    int error_count = 0;

    printf("\n%s\n", test_name);

    for (index = 0U; index < PIXEL_COUNT; ++index) {
        printf(
            "[%lu] difference=%u expected_diff=%u "
            "motion=%u expected_motion=%u\n",
            (unsigned long)index,
            actual_difference[index],
            expected_difference[index],
            actual_motion[index],
            expected_motion[index]
        );

        if ((actual_difference[index] !=
             expected_difference[index]) ||
            (actual_motion[index] !=
             expected_motion[index])) {
            ++error_count;
        }
    }

    return error_count;
}

int main(void)
{
    const uint8_t frame_0[PIXEL_COUNT] = {
        10U, 20U, 30U, 40U,
        50U, 60U, 70U, 80U
    };

    const uint8_t frame_1[PIXEL_COUNT] = {
        10U, 45U, 5U, 40U,
        100U, 40U, 90U, 0U
    };

    const uint8_t reset_frame[PIXEL_COUNT] = {
        255U, 200U, 150U, 100U,
        50U, 25U, 10U, 0U
    };

    const uint8_t expected_zero[PIXEL_COUNT] = {
        0U, 0U, 0U, 0U,
        0U, 0U, 0U, 0U
    };

    const uint8_t expected_difference[PIXEL_COUNT] = {
        0U, 25U, 25U, 0U,
        50U, 20U, 20U, 80U
    };

    const uint8_t expected_motion[PIXEL_COUNT] = {
        0U, 1U, 1U, 0U,
        1U, 1U, 1U, 1U
    };

    uint8_t difference[PIXEL_COUNT];
    uint8_t motion[PIXEL_COUNT];

    int error_count = 0;
    int status;

    /*
     * Test 1: 첫 프레임
     * History가 없으므로 모든 출력은 0
     */
    status = frame_diff_threshold_ref(
        frame_0,
        difference,
        motion,
        WIDTH,
        HEIGHT,
        THRESHOLD,
        1U
    );

    if (status != 0) {
        printf("ERROR: first frame status=%d\n", status);
        return 1;
    }

    error_count += check_frame(
        "TEST 1: FIRST FRAME",
        difference,
        motion,
        expected_zero,
        expected_zero
    );

    /*
     * Test 2: 두 번째 프레임
     * frame_1과 frame_0 비교
     */
    status = frame_diff_threshold_ref(
        frame_1,
        difference,
        motion,
        WIDTH,
        HEIGHT,
        THRESHOLD,
        0U
    );

    if (status != 0) {
        printf("ERROR: second frame status=%d\n", status);
        return 1;
    }

    error_count += check_frame(
        "TEST 2: FRAME DIFFERENCE",
        difference,
        motion,
        expected_difference,
        expected_motion
    );

    /*
     * Test 3: 동일한 프레임을 다시 입력
     * 직전 프레임으로 history가 갱신됐으므로 차이는 0
     */
    status = frame_diff_threshold_ref(
        frame_1,
        difference,
        motion,
        WIDTH,
        HEIGHT,
        THRESHOLD,
        0U
    );

    if (status != 0) {
        printf("ERROR: repeated frame status=%d\n", status);
        return 1;
    }

    error_count += check_frame(
        "TEST 3: SAME FRAME",
        difference,
        motion,
        expected_zero,
        expected_zero
    );

    /*
     * Test 4: History reset
     * 새로운 첫 프레임으로 처리되므로 모든 출력은 0
     */
    status = frame_diff_threshold_ref(
        reset_frame,
        difference,
        motion,
        WIDTH,
        HEIGHT,
        THRESHOLD,
        1U
    );

    if (status != 0) {
        printf("ERROR: reset frame status=%d\n", status);
        return 1;
    }

    error_count += check_frame(
        "TEST 4: HISTORY RESET",
        difference,
        motion,
        expected_zero,
        expected_zero
    );

    if (error_count == 0) {
        printf("\nFRAME_DIFF_C_TEST: PASS\n");
        return 0;
    }

    printf(
        "\nFRAME_DIFF_C_TEST: FAIL (%d errors)\n",
        error_count
    );

    return 1;
}