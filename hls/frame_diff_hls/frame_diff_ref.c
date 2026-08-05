#include <stdint.h>

#define FD_MAX_WIDTH   384U
#define FD_MAX_HEIGHT  216U
#define FD_MAX_PIXELS  (FD_MAX_WIDTH * FD_MAX_HEIGHT)

int frame_diff_threshold_ref(
    const uint8_t *current_frame,
    uint8_t       *difference_frame,
    uint8_t       *motion_frame,
    uint16_t       width,
    uint16_t       height,
    uint8_t        threshold,
    uint8_t        reset_history
)
{
    static uint8_t  previous_frame[FD_MAX_PIXELS];
    static uint8_t  history_valid = 0U;
    static uint16_t history_width = 0U;
    static uint16_t history_height = 0U;

    uint32_t pixel_count;
    uint32_t index;

    if ((current_frame == 0) ||
        (difference_frame == 0) ||
        (motion_frame == 0)) {
        return -1;
    }

    if ((width == 0U) || (height == 0U) ||
        (width > FD_MAX_WIDTH) ||
        (height > FD_MAX_HEIGHT)) {
        return -2;
    }

    pixel_count = (uint32_t)width * (uint32_t)height;

    /*
     * reset_history가 1이거나 프레임 크기가 바뀌면
     * 다음 입력 프레임을 새로운 기준 프레임으로 저장한다.
     */
    if ((reset_history != 0U) ||
        (width != history_width) ||
        (height != history_height)) {
        history_valid = 0U;
    }

    for (index = 0U; index < pixel_count; ++index) {
        uint8_t current_pixel;
        uint8_t previous_pixel;
        uint8_t difference;

        current_pixel = current_frame[index];

        if (history_valid == 0U) {
            /*
             * 첫 프레임은 비교 대상이 없으므로
             * difference와 motion을 모두 0으로 출력한다.
             */
            difference_frame[index] = 0U;
            motion_frame[index] = 0U;
        } else {
            previous_pixel = previous_frame[index];

            if (current_pixel >= previous_pixel) {
                difference =
                    (uint8_t)(current_pixel - previous_pixel);
            } else {
                difference =
                    (uint8_t)(previous_pixel - current_pixel);
            }

            difference_frame[index] = difference;

            /*
             * 기존 RTL과 동일하게 difference >= threshold 사용
             */
            motion_frame[index] =
                (difference >= threshold) ? 1U : 0U;
        }

        /*
         * 현재 픽셀을 다음 프레임의 previous pixel로 저장
         */
        previous_frame[index] = current_pixel;
    }

    history_width = width;
    history_height = height;
    history_valid = 1U;

    return 0;
}