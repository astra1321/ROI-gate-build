#include "axis_binary_closing.h"

#include <vector>
#include <cstdio>
#include <cstdint>

// --------------------------------------------------
// OpenCV MORPH_ELLIPSE 5×5와 같은 커널
//
// 0 0 1 0 0
// 1 1 1 1 1
// 1 1 1 1 1
// 1 1 1 1 1
// 0 0 1 0 0
// --------------------------------------------------
static bool reference_kernel_enabled(
    int dx,
    int dy
) {
    return
        (dy != -2 && dy != 2)
        || dx == 0;
}

// --------------------------------------------------
// 독립적인 소프트웨어 기준 모델
//
// 영상 밖의 픽셀은 연산에서 제외한다.
// 이는 Dilation 경계=0, Erosion 경계=1과 같다.
// --------------------------------------------------
static std::vector<unsigned char> reference_morphology(
    const std::vector<unsigned char>& input,
    int width,
    int height,
    bool is_dilation
) {
    std::vector<unsigned char> output(
        width * height,
        0
    );

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            bool result = !is_dilation;

            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    if (!reference_kernel_enabled(dx, dy)) {
                        continue;
                    }

                    const int nx = x + dx;
                    const int ny = y + dy;

                    if (
                        nx < 0
                        || nx >= width
                        || ny < 0
                        || ny >= height
                    ) {
                        continue;
                    }

                    const bool pixel =
                        input[ny * width + nx] != 0;

                    if (is_dilation) {
                        result = result || pixel;
                    } else {
                        result = result && pixel;
                    }
                }
            }

            output[y * width + x] =
                result ? 1U : 0U;
        }
    }

    return output;
}

static std::vector<unsigned char> reference_closing(
    const std::vector<unsigned char>& input,
    int width,
    int height
) {
    const std::vector<unsigned char> dilated =
        reference_morphology(
            input,
            width,
            height,
            true
        );

    return reference_morphology(
        dilated,
        width,
        height,
        false
    );
}

// --------------------------------------------------
// 한 프레임 검증
// --------------------------------------------------
static int run_test(
    const char* test_name,
    int width,
    int height,
    const std::vector<unsigned char>& pixels
) {
    const int pixel_count =
        width * height;

    if (
        width < 1
        || width > CLOSING_MAX_WIDTH
        || height < 1
        || height > CLOSING_MAX_HEIGHT
        || pixels.size()
            != static_cast<std::size_t>(pixel_count)
    ) {
        std::printf(
            "%s: invalid test input\n",
            test_name
        );

        return 1;
    }

    hls::stream<closing_axis_word_t> input_stream;
    hls::stream<closing_axis_word_t> output_stream;

    for (int index = 0; index < pixel_count; ++index) {
        closing_axis_word_t input_word;

        // data[8] 이외의 데이터가 결과에 영향을 주지 않는지 검사
        input_word.data = 0xA5A500FFU;
        input_word.data[8] =
            pixels[index] != 0;

        input_word.keep = 0xF;
        input_word.strb = 0xF;

        input_word.last =
            index == pixel_count - 1
            ? ap_uint<1>(1)
            : ap_uint<1>(0);

        input_stream.write(input_word);
    }

    const std::vector<unsigned char> expected =
        reference_closing(
            pixels,
            width,
            height
        );

    axis_binary_closing(
        input_stream,
        output_stream,
        width,
        height
    );

    int errors = 0;

    if (!input_stream.empty()) {
        std::printf(
            "%s: input words remain\n",
            test_name
        );

        ++errors;
    }

    for (int index = 0; index < pixel_count; ++index) {
        if (output_stream.empty()) {
            std::printf(
                "%s: output ended early at pixel %d\n",
                test_name,
                index
            );

            ++errors;
            break;
        }

        const closing_axis_word_t output_word =
            output_stream.read();

        const unsigned int expected_data =
            static_cast<unsigned int>(expected[index])
            << 8;

        const unsigned int expected_last =
            index == pixel_count - 1
            ? 1U
            : 0U;

        const bool mismatch =
            output_word.data.to_uint()
                != expected_data
            || output_word.keep.to_uint()
                != 0xFU
            || output_word.strb.to_uint()
                != 0xFU
            || output_word.last.to_uint()
                != expected_last;

        if (mismatch) {
            if (errors < 5) {
                std::printf(
                    "%s: mismatch at (%d,%d), "
                    "data=0x%08X expected=0x%08X, "
                    "last=%u expected_last=%u, "
                    "keep=%u strb=%u\n",
                    test_name,
                    index % width,
                    index / width,
                    output_word.data.to_uint(),
                    expected_data,
                    output_word.last.to_uint(),
                    expected_last,
                    output_word.keep.to_uint(),
                    output_word.strb.to_uint()
                );
            }

            ++errors;
        }
    }

    if (!output_stream.empty()) {
        std::printf(
            "%s: extra output words\n",
            test_name
        );

        ++errors;
    }

    std::printf(
        "%s [%dx%d]: %s, errors=%d\n",
        test_name,
        width,
        height,
        errors == 0 ? "PASS" : "FAIL",
        errors
    );

    return errors;
}

int main() {
    int total_errors = 0;
    uint32_t random_state = 1234567U;

    const int dimensions[][2] = {
    {1, 1},
    {1, 7},
    {7, 1},
    {2, 2},
    {3, 4},
    {5, 5},
    {17, 13},
    {640, 360}
    };

    for (const auto& dimension : dimensions) {
        const int width = dimension[0];
        const int height = dimension[1];

        std::vector<unsigned char> pixels(
            width * height,
            0
        );

        // 1. 전체 배경
        total_errors += run_test(
            "ALL ZERO",
            width,
            height,
            pixels
        );

        // 2. 전체 전경
        for (auto& pixel : pixels) {
            pixel = 1;
        }

        total_errors += run_test(
            "ALL ONE",
            width,
            height,
            pixels
        );

        // 3. 희소한 무작위 전경
        for (auto& pixel : pixels) {
            random_state =
                random_state * 1664525U
                + 1013904223U;

            pixel =
                (random_state >> 24) < 40U
                ? 1U
                : 0U;
        }

        total_errors += run_test(
            "SPARSE RANDOM",
            width,
            height,
            pixels
        );

        // 4. 밀집된 무작위 전경
        for (auto& pixel : pixels) {
            random_state =
                random_state * 1664525U
                + 1013904223U;

            pixel =
                (random_state >> 24) < 210U
                ? 1U
                : 0U;
        }

        total_errors += run_test(
            "DENSE RANDOM",
            width,
            height,
            pixels
        );

        // 5. 네 모서리
        for (auto& pixel : pixels) {
            pixel = 0;
        }

        pixels[0] = 1;
        pixels[width - 1] = 1;
        pixels[(height - 1) * width] = 1;
        pixels[height * width - 1] = 1;

        total_errors += run_test(
            "FOUR CORNERS",
            width,
            height,
            pixels
        );
    }

    const int width = 31;
    const int height = 23;

    std::vector<unsigned char> pixels(
        width * height,
        0
    );

    // 6. 단일 전경 픽셀
    pixels[11 * width + 15] = 1;

    total_errors += run_test(
        "SINGLE PIXEL",
        width,
        height,
        pixels
    );

    // 7. 전경 사각형 안의 3×3 구멍
    for (auto& pixel : pixels) {
        pixel = 0;
    }

    for (int y = 5; y < 18; ++y) {
        for (int x = 5; x < 26; ++x) {
            pixels[y * width + x] = 1;
        }
    }

    for (int y = 10; y < 13; ++y) {
        for (int x = 14; x < 17; ++x) {
            pixels[y * width + x] = 0;
        }
    }

    const std::vector<unsigned char> hole_reference =
        reference_closing(
            pixels,
            width,
            height
        );

    for (int y = 10; y < 13; ++y) {
        for (int x = 14; x < 17; ++x) {
            if (hole_reference[y * width + x] != 1U) {
                std::printf(
                    "Reference error: "
                    "3x3 hole not filled at (%d,%d)\n",
                    x,
                    y
                );

                ++total_errors;
            }
        }
    }

    total_errors += run_test(
        "FILL 3x3 HOLE",
        width,
        height,
        pixels
    );

    // 8. 다음 프레임에서 이전 상태가 남는지 검사
    for (auto& pixel : pixels) {
        pixel = 0;
    }

    total_errors += run_test(
        "NEXT FRAME ZERO",
        width,
        height,
        pixels
    );

    std::printf(
        "\nAXIS_BINARY_CLOSING_5X5_ELLIPSE_TEST: %s\n"
        "Total errors: %d\n",
        total_errors == 0 ? "PASS" : "FAIL",
        total_errors
    );

    return total_errors == 0 ? 0 : 1;
}