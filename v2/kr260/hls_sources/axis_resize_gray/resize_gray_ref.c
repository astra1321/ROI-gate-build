#include <stdint.h>

#define FP_SHIFT 16
#define FP_ONE   (1U << FP_SHIFT)
#define FP_HALF  (1U << (FP_SHIFT - 1))

void resize_gray_bilinear_ref(
    const uint8_t *src,
    int src_width,
    int src_height,
    uint8_t *dst,
    int dst_width,
    int dst_height
) {
    int dst_x;
    int dst_y;

    for (dst_y = 0; dst_y < dst_height; ++dst_y) {
        int64_t src_y_fp;
        int y0;
        int y1;
        uint32_t weight_y;

        /*
         * OpenCV INTER_LINEAR과 같은 half-pixel 좌표:
         *
         * src_y =
         * ((dst_y + 0.5) * src_height / dst_height) - 0.5
         */
        src_y_fp =
            (((int64_t)(2 * dst_y + 1)
              * src_height
              * FP_ONE)
             / (2 * dst_height))
            - FP_HALF;

        if (src_y_fp < 0) {
            src_y_fp = 0;
        }

        y0 = (int)(src_y_fp >> FP_SHIFT);
        weight_y = (uint32_t)(
            src_y_fp & (FP_ONE - 1U)
        );

        if (y0 >= src_height - 1) {
            y0 = src_height - 1;
            y1 = y0;
            weight_y = 0U;
        } else {
            y1 = y0 + 1;
        }

        for (dst_x = 0; dst_x < dst_width; ++dst_x) {
            int64_t src_x_fp;
            int x0;
            int x1;
            uint32_t weight_x;

            uint8_t pixel00;
            uint8_t pixel01;
            uint8_t pixel10;
            uint8_t pixel11;

            uint64_t top;
            uint64_t bottom;
            uint64_t interpolated;
            uint32_t result;

            src_x_fp =
                (((int64_t)(2 * dst_x + 1)
                  * src_width
                  * FP_ONE)
                 / (2 * dst_width))
                - FP_HALF;

            if (src_x_fp < 0) {
                src_x_fp = 0;
            }

            x0 = (int)(src_x_fp >> FP_SHIFT);
            weight_x = (uint32_t)(
                src_x_fp & (FP_ONE - 1U)
            );

            if (x0 >= src_width - 1) {
                x0 = src_width - 1;
                x1 = x0;
                weight_x = 0U;
            } else {
                x1 = x0 + 1;
            }

            pixel00 = src[y0 * src_width + x0];
            pixel01 = src[y0 * src_width + x1];
            pixel10 = src[y1 * src_width + x0];
            pixel11 = src[y1 * src_width + x1];

            /*
             * X 방향 선형 보간
             */
            top =
                (uint64_t)pixel00
                * (FP_ONE - weight_x)
                + (uint64_t)pixel01
                * weight_x;

            bottom =
                (uint64_t)pixel10
                * (FP_ONE - weight_x)
                + (uint64_t)pixel11
                * weight_x;

            /*
             * Y 방향 선형 보간.
             * 최종 결과는 Q32 형식이므로 32비트 시프트한다.
             * 1ULL << 31은 반올림을 위한 값이다.
             */
            interpolated =
                top * (FP_ONE - weight_y)
                + bottom * weight_y;

            result = (uint32_t)(
                (interpolated + (1ULL << 31)) >> 32
            );

            if (result > 255U) {
                result = 255U;
            }

            dst[dst_y * dst_width + dst_x] =
                (uint8_t)result;
        }
    }
}