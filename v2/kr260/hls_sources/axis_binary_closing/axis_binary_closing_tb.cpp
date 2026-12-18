#include "axis_binary_closing.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>


// ==================================================
// 소프트웨어 기준 3×3 Morphology
// ==================================================
static std::vector<unsigned char> reference_morphology(
    const std::vector<unsigned char>& input_mask,
    unsigned int width,
    unsigned int height,
    bool dilation
) {
    std::vector<unsigned char> output_mask(
        width * height,
        0
    );

    for (
        unsigned int y = 0;
        y < height;
        ++y
    ) {
        for (
            unsigned int x = 0;
            x < width;
            ++x
        ) {
            unsigned char result =
                dilation ? 0 : 1;

            for (int offset_y = -1; offset_y <= 1; ++offset_y) {
                for (int offset_x = -1; offset_x <= 1; ++offset_x) {
                    const int sample_x =
                        static_cast<int>(x) + offset_x;

                    const int sample_y =
                        static_cast<int>(y) + offset_y;

                    unsigned char sample_value;

                    if (
                        sample_x >= 0
                        && sample_x < static_cast<int>(width)
                        && sample_y >= 0
                        && sample_y < static_cast<int>(height)
                    ) {
                        sample_value = input_mask[
                            sample_y * width + sample_x
                        ];
                    }
                    else {
                        // FPGA 코드와 동일한 Border 정책
                        sample_value =
                            dilation ? 0 : 1;
                    }

                    if (dilation) {
                        result =
                            static_cast<unsigned char>(
                                result | sample_value
                            );
                    }
                    else {
                        result =
                            static_cast<unsigned char>(
                                result & sample_value
                            );
                    }
                }
            }

            output_mask[y * width + x] = result;
        }
    }

    return output_mask;
}


// ==================================================
// 소프트웨어 기준 3×3 Closing
// ==================================================
static std::vector<unsigned char> reference_closing(
    const std::vector<unsigned char>& input_mask,
    unsigned int width,
    unsigned int height
) {
    const std::vector<unsigned char> dilated_mask =
        reference_morphology(
            input_mask,
            width,
            height,
            true
        );

    return reference_morphology(
        dilated_mask,
        width,
        height,
        false
    );
}


// ==================================================
// FPGA 함수 한 번 실행 및 비교
// ==================================================
static int run_closing_test(
    const std::string& test_name,
    const std::vector<unsigned char>& input_mask,
    unsigned int width,
    unsigned int height
) {
    hls::stream<closing_axis_word_t> input_stream;
    hls::stream<closing_axis_word_t> output_stream;

    const unsigned int pixel_count =
        width * height;

    const std::vector<unsigned char> expected_mask =
        reference_closing(
            input_mask,
            width,
            height
        );


    // --------------------------------------------------
    // 입력 AXI Stream 생성
    // --------------------------------------------------
    for (
        unsigned int index = 0;
        index < pixel_count;
        ++index
    ) {
        closing_axis_word_t input_word;

        input_word.data = 0;

        // Difference 영역에도 임의의 값을 넣는다.
        // Closing IP는 Motion bit만 사용해야 한다.
        input_word.data.range(7, 0) =
            static_cast<unsigned int>(
                (index * 13U + 7U) & 0xFFU
            );

        input_word.data[8] =
            input_mask[index] ? 1 : 0;

        input_word.keep = 0xF;
        input_word.strb = 0xF;

        input_word.last =
            (index == pixel_count - 1)
            ? ap_uint<1>(1)
            : ap_uint<1>(0);

        input_stream.write(input_word);
    }


    // --------------------------------------------------
    // FPGA HLS 함수 실행
    // --------------------------------------------------
    axis_binary_closing(
        input_stream,
        output_stream,
        width,
        height
    );


    // --------------------------------------------------
    // 출력 비교
    // --------------------------------------------------
    int errors = 0;
    unsigned int output_count = 0;

    for (
        unsigned int index = 0;
        index < pixel_count;
        ++index
    ) {
        if (output_stream.empty()) {
            std::cout
                << "ERROR: output stream ended early at pixel "
                << index
                << std::endl;

            ++errors;
            break;
        }

        const closing_axis_word_t output_word =
            output_stream.read();

        ++output_count;

        const unsigned char actual_mask =
            output_word.data[8] ? 1 : 0;

        const unsigned char expected_value =
            expected_mask[index];

        if (actual_mask != expected_value) {
            if (errors < 20) {
                const unsigned int x =
                    index % width;

                const unsigned int y =
                    index / width;

                std::cout
                    << "MASK ERROR"
                    << " x=" << x
                    << " y=" << y
                    << " expected="
                    << static_cast<unsigned int>(
                        expected_value
                    )
                    << " actual="
                    << static_cast<unsigned int>(
                        actual_mask
                    )
                    << std::endl;
            }

            ++errors;
        }


        // 출력에서는 Motion bit 이외의 데이터 비트를 0으로 만든다.
        if (
            output_word.data.range(7, 0) != 0
            || output_word.data.range(31, 9) != 0
        ) {
            if (errors < 20) {
                std::cout
                    << "TDATA ERROR at pixel "
                    << index
                    << std::endl;
            }

            ++errors;
        }


        if (
            output_word.keep != 0xF
            || output_word.strb != 0xF
        ) {
            if (errors < 20) {
                std::cout
                    << "KEEP/STRB ERROR at pixel "
                    << index
                    << std::endl;
            }

            ++errors;
        }


        const bool expected_last =
            (index == pixel_count - 1);

        const bool actual_last =
            static_cast<bool>(
                output_word.last
            );

        if (actual_last != expected_last) {
            if (errors < 20) {
                std::cout
                    << "TLAST ERROR at pixel "
                    << index
                    << " expected="
                    << expected_last
                    << " actual="
                    << actual_last
                    << std::endl;
            }

            ++errors;
        }
    }


    // 정해진 픽셀 수보다 출력이 더 많이 나왔는지 확인
    if (!output_stream.empty()) {
        std::cout
            << "ERROR: extra output words detected"
            << std::endl;

        ++errors;

        while (!output_stream.empty()) {
            output_stream.read();
            ++output_count;
        }
    }


    std::cout
        << test_name
        << ": width=" << width
        << ", height=" << height
        << ", output=" << output_count
        << ", errors=" << errors
        << std::endl;

    return errors;
}


// ==================================================
// Testbench Main
// ==================================================
int main() {
    int total_errors = 0;


    // --------------------------------------------------
    // TEST 1: 완전한 배경
    // --------------------------------------------------
    {
        const unsigned int width = 16;
        const unsigned int height = 12;

        std::vector<unsigned char> mask(
            width * height,
            0
        );

        total_errors += run_closing_test(
            "TEST 1 - ALL BACKGROUND",
            mask,
            width,
            height
        );
    }


    // --------------------------------------------------
    // TEST 2: 가운데가 1픽셀 간격으로 끊어진 물체
    // --------------------------------------------------
    {
        const unsigned int width = 32;
        const unsigned int height = 24;

        std::vector<unsigned char> mask(
            width * height,
            0
        );

        // 하나의 사각형을 만든다.
        for (unsigned int y = 7; y <= 16; ++y) {
            for (unsigned int x = 8; x <= 23; ++x) {
                mask[y * width + x] = 1;
            }
        }

        // 가운데 세로 방향으로 1픽셀 틈을 만든다.
        for (unsigned int y = 7; y <= 16; ++y) {
            mask[y * width + 15] = 0;
        }

        const std::vector<unsigned char> expected =
            reference_closing(
                mask,
                width,
                height
            );

        // 물체 중앙의 틈이 메워지는지 별도로 확인
        if (expected[11 * width + 15] != 1) {
            std::cout
                << "REFERENCE ERROR: center gap was not closed"
                << std::endl;

            ++total_errors;
        }

        total_errors += run_closing_test(
            "TEST 2 - ONE PIXEL GAP",
            mask,
            width,
            height
        );
    }


    // --------------------------------------------------
    // TEST 3: 물체 내부에 작은 구멍이 있는 경우
    // --------------------------------------------------
    {
        const unsigned int width = 40;
        const unsigned int height = 30;

        std::vector<unsigned char> mask(
            width * height,
            0
        );

        for (unsigned int y = 8; y <= 21; ++y) {
            for (unsigned int x = 10; x <= 29; ++x) {
                mask[y * width + x] = 1;
            }
        }

        // 내부에 1픽셀 구멍을 만든다.
        mask[14 * width + 19] = 0;

        total_errors += run_closing_test(
            "TEST 3 - INTERNAL HOLE",
            mask,
            width,
            height
        );
    }


    // --------------------------------------------------
    // TEST 4: 영상 경계에 붙어 있는 물체
    // --------------------------------------------------
    {
        const unsigned int width = 48;
        const unsigned int height = 32;

        std::vector<unsigned char> mask(
            width * height,
            0
        );

        // 왼쪽 경계
        for (unsigned int y = 4; y <= 12; ++y) {
            for (unsigned int x = 0; x <= 5; ++x) {
                mask[y * width + x] = 1;
            }
        }

        // 오른쪽 아래 경계
        for (
            unsigned int y = height - 7;
            y < height;
            ++y
        ) {
            for (
                unsigned int x = width - 6;
                x < width;
                ++x
            ) {
                mask[y * width + x] = 1;
            }
        }

        total_errors += run_closing_test(
            "TEST 4 - IMAGE BORDERS",
            mask,
            width,
            height
        );
    }


    // --------------------------------------------------
    // TEST 5: 실제 최대 해상도 640×360
    // --------------------------------------------------
    {
        const unsigned int width =
            CLOSING_MAX_WIDTH;

        const unsigned int height =
            CLOSING_MAX_HEIGHT;

        std::vector<unsigned char> mask(
            width * height,
            0
        );

        std::uint32_t random_state =
            0x13579BDFU;

        for (
            unsigned int index = 0;
            index < width * height;
            ++index
        ) {
            // 고정 Seed를 사용하는 재현 가능한 난수
            random_state =
                random_state * 1664525U
                + 1013904223U;

            // 약 4.7%의 픽셀을 Motion으로 만든다.
            mask[index] =
                (
                    ((random_state >> 24) & 0xFFU)
                    < 12U
                )
                ? 1
                : 0;
        }

        // 끊어진 사람 형태의 세로 물체들을 추가한다.
        for (unsigned int y = 100; y < 180; ++y) {
            for (unsigned int x = 200; x < 218; ++x) {
                mask[y * width + x] = 1;
            }
        }

        for (unsigned int y = 100; y < 180; ++y) {
            mask[y * width + 208] = 0;
        }

        for (unsigned int y = 220; y < 330; ++y) {
            for (unsigned int x = 560; x < 585; ++x) {
                mask[y * width + x] = 1;
            }
        }

        mask[270 * width + 572] = 0;

        total_errors += run_closing_test(
            "TEST 5 - FULL 640x360",
            mask,
            width,
            height
        );
    }


    // --------------------------------------------------
    // 최종 결과
    // --------------------------------------------------
    std::cout << std::endl;
    std::cout
        << "Total comparison errors: "
        << total_errors
        << std::endl;

    if (total_errors == 0) {
        std::cout
            << "AXIS_BINARY_CLOSING_TEST: PASS"
            << std::endl;

        return 0;
    }

    std::cout
        << "AXIS_BINARY_CLOSING_TEST: FAIL"
        << std::endl;

    return 1;
}
