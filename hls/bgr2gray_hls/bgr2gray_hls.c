#include <stdint.h>

uint8_t bgr2gray_hls(
    uint8_t blue,
    uint8_t green,
    uint8_t red
) {
#pragma HLS PIPELINE II=1

    uint32_t gray_sum;

    gray_sum = 29U  * blue
             + 150U * green
             + 77U  * red
             + 128U;

    return (uint8_t)(gray_sum >> 8);
}