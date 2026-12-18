#include <stdint.h>
#include <stdio.h>

#include "ap_axi_sdata.h"
#include "ap_int.h"
#include "hls_stream.h"


typedef ap_axiu<32, 0, 0, 0> axis_pixel_t;


/*
 * FPGA Resize 블록
 */
void axis_resize_gray(
    hls::stream<axis_pixel_t> &s_axis,
    hls::stream<axis_pixel_t> &m_axis,
    int src_width,
    int src_height,
    int dst_width,
    int dst_height
);


/*
 * 소프트웨어 기준 Bilinear Resize
 * resize_gray_ref.c에 구현되어 있다.
 */
extern "C" void resize_gray_bilinear_ref(
    const uint8_t *src,
    int src_width,
    int src_height,
    uint8_t *dst,
    int dst_width,
    int dst_height
);


#define SRC_WIDTH       1920
#define SRC_HEIGHT      1080

#define DST_WIDTH       640
#define DST_HEIGHT      360

#define SRC_PIXELS      (SRC_WIDTH * SRC_HEIGHT)
#define DST_PIXELS      (DST_WIDTH * DST_HEIGHT)


/*
 * 큰 배열은 Stack이 아니라 정적 영역에 배치한다.
 * 이 배열들은 테스트벤치 전용이며 FPGA 자원으로 합성되지 않는다.
 */
static uint8_t source_image[SRC_PIXELS];
static uint8_t reference_image[DST_PIXELS];


int main(void)
{
    hls::stream<axis_pixel_t> input_stream;
    hls::stream<axis_pixel_t> output_stream;

    int x;
    int y;
    int index;

    int pixel_errors;
    int protocol_errors;
    int printed_errors;

    pixel_errors = 0;
    protocol_errors = 0;
    printed_errors = 0;


    printf("RESIZE 1920x1080 TO 640x360 FULL-SIZE TEST (PACKED INPUT)\n");
    printf(
        "Input resolution: %d x %d\n",
        SRC_WIDTH,
        SRC_HEIGHT
    );
    printf(
        "Output resolution: %d x %d\n",
        DST_WIDTH,
        DST_HEIGHT
    );
    printf(
        "Input pixels: %d\n",
        SRC_PIXELS
    );
    printf(
        "Output pixels: %d\n",
        DST_PIXELS
    );


    /*
     * 단순 증가 패턴보다 다양한 밝기 변화를 만들기 위한
     * 결정론적 Gray 테스트 영상이다.
     */
    for (y = 0; y < SRC_HEIGHT; ++y) {
        for (x = 0; x < SRC_WIDTH; ++x) {
            index = y * SRC_WIDTH + x;

            source_image[index] =
                (uint8_t)(
                    (
                        x * 13
                        + y * 7
                        + (x * y) % 251
                    )
                    & 0xFF
                );
        }
    }


    /*
     * 동일한 입력으로 소프트웨어 기준 결과를 생성한다.
     */
    resize_gray_bilinear_ref(
        source_image,
        SRC_WIDTH,
        SRC_HEIGHT,
        reference_image,
        DST_WIDTH,
        DST_HEIGHT
    );


    /*
     * FPGA 입력 AXI Stream 생성 (4픽셀씩 32비트 워드로 압축, byte0=첫 픽셀).
     * SRC_WIDTH가 4의 배수이므로 행마다 정확히 나뉜다.
     */
    for (index = 0; index < SRC_PIXELS / 4; ++index) {
        const int base = index * 4;

        axis_pixel_t input_word;

        input_word.data = 0;
        input_word.data.range(7, 0)   = (ap_uint<8>)source_image[base + 0];
        input_word.data.range(15, 8)  = (ap_uint<8>)source_image[base + 1];
        input_word.data.range(23, 16) = (ap_uint<8>)source_image[base + 2];
        input_word.data.range(31, 24) = (ap_uint<8>)source_image[base + 3];

        input_word.keep = 0xF;
        input_word.strb = 0xF;

        input_word.last =
            (index == (SRC_PIXELS / 4) - 1)
                ? 1
                : 0;

        input_stream.write(input_word);
    }


    /*
     * DUT 실행
     */
    axis_resize_gray(
        input_stream,
        output_stream,
        SRC_WIDTH,
        SRC_HEIGHT,
        DST_WIDTH,
        DST_HEIGHT
    );


    /*
     * 출력 개수, 픽셀값, AXI Sideband를 전부 검사한다.
     * (출력은 여전히 픽셀당 워드 1개 — 다운스트림 규약은 안 바뀜)
     */
    for (index = 0; index < DST_PIXELS; ++index) {
        axis_pixel_t output_pixel;

        uint32_t actual_value;
        uint32_t expected_value;

        uint32_t actual_last;
        uint32_t expected_last;


        if (output_stream.empty()) {
            printf(
                "FAIL: output stream became empty "
                "at output index %d\n",
                index
            );

            ++protocol_errors;
            break;
        }


        output_pixel = output_stream.read();

        actual_value =
            (uint32_t)
                output_pixel.data.range(7, 0);

        expected_value =
            (uint32_t)
                reference_image[index];


        if (actual_value != expected_value) {
            ++pixel_errors;

            if (printed_errors < 10) {
                printf(
                    "PIXEL MISMATCH index=%d "
                    "actual=%u expected=%u\n",
                    index,
                    actual_value,
                    expected_value
                );

                ++printed_errors;
            }
        }


        expected_last =
            (index == DST_PIXELS - 1)
                ? 1U
                : 0U;

        actual_last =
            (uint32_t)output_pixel.last;


        if (actual_last != expected_last) {
            printf(
                "TLAST MISMATCH index=%d "
                "actual=%u expected=%u\n",
                index,
                actual_last,
                expected_last
            );

            ++protocol_errors;
        }


        if ((uint32_t)output_pixel.keep != 0xFU) {
            printf(
                "TKEEP MISMATCH index=%d value=0x%x\n",
                index,
                (unsigned int)output_pixel.keep
            );

            ++protocol_errors;
        }


        if ((uint32_t)output_pixel.strb != 0xFU) {
            printf(
                "TSTRB MISMATCH index=%d value=0x%x\n",
                index,
                (unsigned int)output_pixel.strb
            );

            ++protocol_errors;
        }


        if (
            (uint32_t)
                output_pixel.data.range(31, 8)
            != 0U
        ) {
            printf(
                "UPPER DATA BITS ARE NOT ZERO "
                "at index=%d\n",
                index
            );

            ++protocol_errors;
        }
    }


    /*
     * 정확히 640×360개보다 더 많은 출력이 생성됐는지 검사한다.
     */
    if (!output_stream.empty()) {
        printf(
            "FAIL: unexpected extra output words\n"
        );

        ++protocol_errors;
    }


    printf("\n");
    printf("Pixel comparison errors: %d\n", pixel_errors);
    printf("AXI protocol errors: %d\n", protocol_errors);


    if (
        pixel_errors != 0
        || protocol_errors != 0
    ) {
        printf(
            "AXIS_RESIZE_GRAY_640X360_TEST: FAIL\n"
        );

        return 1;
    }


    printf(
        "AXIS_RESIZE_GRAY_640X360_TEST: PASS\n"
    );

    return 0;
}
