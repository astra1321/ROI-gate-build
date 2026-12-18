#include <stdint.h>
#include <stdio.h>

void resize_gray_bilinear_ref(
    const uint8_t *src,
    int src_width,
    int src_height,
    uint8_t *dst,
    int dst_width,
    int dst_height
);

#define SRC_WIDTH   8
#define SRC_HEIGHT  4
#define DST_WIDTH   4
#define DST_HEIGHT  2

int main(void)
{
    uint8_t src[SRC_WIDTH * SRC_HEIGHT];
    uint8_t dst[DST_WIDTH * DST_HEIGHT];

    const uint8_t expected[DST_WIDTH * DST_HEIGHT] = {
         5,  7,  9, 11,
        21, 23, 25, 27
    };

    int index;
    int error_count = 0;

    /*
     * 입력 영상:
     *
     *   0  1  2  3  4  5  6  7
     *   8  9 10 11 12 13 14 15
     *  16 17 18 19 20 21 22 23
     *  24 25 26 27 28 29 30 31
     */
    for (index = 0;
         index < SRC_WIDTH * SRC_HEIGHT;
         ++index) {
        src[index] = (uint8_t)index;
    }

    resize_gray_bilinear_ref(
        src,
        SRC_WIDTH,
        SRC_HEIGHT,
        dst,
        DST_WIDTH,
        DST_HEIGHT
    );

    for (index = 0;
         index < DST_WIDTH * DST_HEIGHT;
         ++index) {

        printf(
            "[%d] output=%u expected=%u\n",
            index,
            (unsigned int)dst[index],
            (unsigned int)expected[index]
        );

        if (dst[index] != expected[index]) {
            ++error_count;
        }
    }

    if (error_count != 0) {
        printf(
            "RESIZE_GRAY_C_TEST: FAIL "
            "(errors=%d)\n",
            error_count
        );

        return 1;
    }

    printf("RESIZE_GRAY_C_TEST: PASS\n");

    return 0;
}