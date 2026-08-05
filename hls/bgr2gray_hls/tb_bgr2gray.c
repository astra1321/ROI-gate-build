#include <stdint.h>
#include <stdio.h>

uint8_t bgr2gray_hls(
    uint8_t blue,
    uint8_t green,
    uint8_t red
);

typedef struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
    uint8_t expected_gray;
} test_vector_t;

int main(void)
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

    unsigned int error_count = 0;

    for (unsigned int i = 0; i < test_count; ++i) {
        uint8_t actual = bgr2gray_hls(
            tests[i].blue,
            tests[i].green,
            tests[i].red
        );

        if (actual != tests[i].expected_gray) {
            printf(
                "FAIL[%u]: B=%u G=%u R=%u expected=%u actual=%u\n",
                i,
                tests[i].blue,
                tests[i].green,
                tests[i].red,
                tests[i].expected_gray,
                actual
            );
            ++error_count;
        } else {
            printf(
                "PASS[%u]: B=%u G=%u R=%u Gray=%u\n",
                i,
                tests[i].blue,
                tests[i].green,
                tests[i].red,
                actual
            );
        }
    }

    if (error_count == 0) {
        printf("BGR2GRAY_C_TEST: PASS\n");
        return 0;
    }

    printf("BGR2GRAY_C_TEST: FAIL (%u errors)\n", error_count);
    return 1;
}