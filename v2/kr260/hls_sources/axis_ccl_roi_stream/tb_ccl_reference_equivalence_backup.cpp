#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../ccl_roi_hls/ccl_roi_ref.h"

using axis_word_t = ap_axiu<32, 0, 0, 0>;


/*
 * 새 Streaming CCL Top 함수
 */
void axis_ccl_roi_stream(
    hls::stream<axis_word_t>& input_stream,
    hls::stream<axis_word_t>& output_stream,
    std::uint16_t width,
    std::uint16_t height,
    std::uint32_t min_area,
    std::uint16_t max_roi_count
);


namespace {

constexpr int TEST_MAX_WIDTH = 480;
constexpr int TEST_MAX_HEIGHT = 270;
constexpr int TEST_MAX_PIXELS =
    TEST_MAX_WIDTH * TEST_MAX_HEIGHT;

constexpr int TEST_MAX_ROIS = 16;


/*
 * 기존 CCL 입력/출력 버퍼
 */
static std::uint8_t
    motion_mask[TEST_MAX_PIXELS];

static std::uint16_t
    reference_label_image[TEST_MAX_PIXELS];

static roi_descriptor_t
    reference_rois[TEST_MAX_ROIS];


struct StreamRoi {
    std::uint16_t x;
    std::uint16_t y;
    std::uint16_t width;
    std::uint16_t height;
    std::uint32_t area;
    std::uint16_t label;
};


struct StreamResult {
    std::uint8_t roi_count;
    std::uint8_t status;
    std::uint16_t qualified_count;
    std::vector<StreamRoi> rois;
};


int error_count = 0;
int test_case_count = 0;

constexpr int MAX_PRINTED_ERRORS = 30;


/*
 * 에러가 너무 많이 출력되지 않도록
 * 처음 30개까지만 상세 출력한다.
 */
void report_error(
    const std::string& test_name,
    const std::string& message
) {
    if (error_count < MAX_PRINTED_ERRORS) {
        std::cerr
            << "[FAIL] "
            << test_name
            << ": "
            << message
            << '\n';
    }

    ++error_count;
}


/*
 * Motion Mask 초기화
 */
void clear_mask(
    std::uint16_t width,
    std::uint16_t height
) {
    const std::uint32_t pixel_count =
        static_cast<std::uint32_t>(width)
        * static_cast<std::uint32_t>(height);

    std::memset(
        motion_mask,
        0,
        pixel_count * sizeof(motion_mask[0])
    );
}


/*
 * Motion 픽셀 하나 설정
 */
void set_pixel(
    std::uint16_t width,
    std::uint16_t height,
    int x,
    int y
) {
    if (
        x < 0 ||
        y < 0 ||
        x >= static_cast<int>(width) ||
        y >= static_cast<int>(height)
    ) {
        return;
    }

    const std::uint32_t index =
        static_cast<std::uint32_t>(y)
        * static_cast<std::uint32_t>(width)
        + static_cast<std::uint32_t>(x);

    motion_mask[index] = 1U;
}


/*
 * 사각형 Motion 영역 생성
 */
void set_rectangle(
    std::uint16_t width,
    std::uint16_t height,
    int x,
    int y,
    int rectangle_width,
    int rectangle_height
) {
    for (
        int row = y;
        row < y + rectangle_height;
        ++row
    ) {
        for (
            int column = x;
            column < x + rectangle_width;
            ++column
        ) {
            set_pixel(
                width,
                height,
                column,
                row
            );
        }
    }
}


/*
 * 재현 가능한 난수 생성기
 *
 * rand() 대신 고정 알고리즘을 사용하므로
 * 실행할 때마다 동일한 Mask가 생성된다.
 */
std::uint32_t next_random(
    std::uint32_t& state
) {
    state =
        state * 1664525U
        + 1013904223U;

    return state;
}


/*
 * Random Motion Mask 생성
 *
 * foreground_threshold가 클수록
 * Motion 픽셀의 비율이 높아진다.
 *
 * 예:
 *   threshold=8  → 약 3.1%
 *   threshold=16 → 약 6.25%
 *   threshold=64 → 약 25%
 */
void fill_random_mask(
    std::uint16_t width,
    std::uint16_t height,
    std::uint32_t seed,
    std::uint8_t foreground_threshold
) {
    const std::uint32_t pixel_count =
        static_cast<std::uint32_t>(width)
        * static_cast<std::uint32_t>(height);

    std::uint32_t state = seed;

    for (
        std::uint32_t index = 0;
        index < pixel_count;
        ++index
    ) {
        const std::uint8_t random_byte =
            static_cast<std::uint8_t>(
                next_random(state) >> 24
            );

        motion_mask[index] =
            random_byte < foreground_threshold
                ? 1U
                : 0U;
    }
}


/*
 * 새 Streaming CCL에 Motion Mask를
 * AXI Stream 형식으로 입력한다.
 */
void write_motion_stream(
    hls::stream<axis_word_t>& input_stream,
    std::uint16_t width,
    std::uint16_t height
) {
    const std::uint32_t pixel_count =
        static_cast<std::uint32_t>(width)
        * static_cast<std::uint32_t>(height);

    for (
        std::uint32_t index = 0;
        index < pixel_count;
        ++index
    ) {
        axis_word_t word;

        /*
         * Frame Difference 출력 형식:
         *
         * TDATA[7:0] = Difference
         * TDATA[8]   = Motion
         */
        word.data =
            motion_mask[index] != 0U
                ? static_cast<std::uint32_t>(
                    0x00000100U
                )
                : static_cast<std::uint32_t>(
                    0x00000000U
                );

        word.keep = 0xFU;
        word.strb = 0xFU;

        word.last =
            index == pixel_count - 1U
                ? 1
                : 0;

        input_stream.write(word);
    }
}


/*
 * 새 Streaming CCL 출력 파싱
 */
StreamResult read_stream_result(
    hls::stream<axis_word_t>& output_stream,
    const std::string& test_name
) {
    StreamResult result{};

    if (output_stream.empty()) {
        report_error(
            test_name,
            "Streaming CCL output is empty"
        );

        return result;
    }

    axis_word_t header_axis =
        output_stream.read();

    const std::uint32_t header =
        static_cast<std::uint32_t>(
            header_axis.data
        );

    /*
     * Header:
     *
     * [7:0]   ROI count
     * [15:8]  Status
     * [31:16] Qualified component count
     */
    result.roi_count =
        static_cast<std::uint8_t>(
            header & 0xFFU
        );

    result.status =
        static_cast<std::uint8_t>(
            (header >> 8) & 0xFFU
        );

    result.qualified_count =
        static_cast<std::uint16_t>(
            (header >> 16) & 0xFFFFU
        );

    if (result.roi_count == 0U) {
        if (header_axis.last != 1) {
            report_error(
                test_name,
                "Header TLAST must be 1 when ROI count is zero"
            );
        }

        if (!output_stream.empty()) {
            report_error(
                test_name,
                "Unexpected words after zero-ROI header"
            );
        }

        return result;
    }

    if (header_axis.last != 0) {
        report_error(
            test_name,
            "Header TLAST asserted before ROI data"
        );
    }

    for (
        std::uint16_t roi_index = 0;
        roi_index < result.roi_count;
        ++roi_index
    ) {
        if (output_stream.empty()) {
            report_error(
                test_name,
                "ROI word 0 is missing"
            );
            break;
        }

        axis_word_t word0_axis =
            output_stream.read();

        if (output_stream.empty()) {
            report_error(
                test_name,
                "ROI word 1 is missing"
            );
            break;
        }

        axis_word_t word1_axis =
            output_stream.read();

        if (output_stream.empty()) {
            report_error(
                test_name,
                "ROI word 2 is missing"
            );
            break;
        }

        axis_word_t word2_axis =
            output_stream.read();

        if (output_stream.empty()) {
            report_error(
                test_name,
                "ROI word 3 is missing"
            );
            break;
        }

        axis_word_t word3_axis =
            output_stream.read();

        const std::uint32_t word0 =
            static_cast<std::uint32_t>(
                word0_axis.data
            );

        const std::uint32_t word1 =
            static_cast<std::uint32_t>(
                word1_axis.data
            );

        const std::uint32_t word2 =
            static_cast<std::uint32_t>(
                word2_axis.data
            );

        const std::uint32_t word3 =
            static_cast<std::uint32_t>(
                word3_axis.data
            );

        StreamRoi roi{};

        roi.x =
            static_cast<std::uint16_t>(
                word0 & 0xFFFFU
            );

        roi.y =
            static_cast<std::uint16_t>(
                (word0 >> 16) & 0xFFFFU
            );

        roi.width =
            static_cast<std::uint16_t>(
                word1 & 0xFFFFU
            );

        roi.height =
            static_cast<std::uint16_t>(
                (word1 >> 16) & 0xFFFFU
            );

        roi.area = word2;

        roi.label =
            static_cast<std::uint16_t>(
                word3 & 0xFFFFU
            );

        result.rois.push_back(roi);

        const bool final_roi =
            roi_index
            == static_cast<std::uint16_t>(
                result.roi_count - 1U
            );

        if (final_roi) {
            if (word3_axis.last != 1) {
                report_error(
                    test_name,
                    "Final ROI word has no TLAST"
                );
            }
        } else {
            if (word3_axis.last != 0) {
                report_error(
                    test_name,
                    "TLAST asserted before final ROI"
                );
            }
        }
    }

    if (!output_stream.empty()) {
        report_error(
            test_name,
            "Unexpected extra Streaming CCL output"
        );
    }

    return result;
}


/*
 * 새 Streaming CCL 실행
 */
StreamResult run_streaming_ccl(
    std::uint16_t width,
    std::uint16_t height,
    std::uint32_t min_area,
    std::uint16_t max_roi_count,
    const std::string& test_name
) {
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    write_motion_stream(
        input_stream,
        width,
        height
    );

    axis_ccl_roi_stream(
        input_stream,
        output_stream,
        width,
        height,
        min_area,
        max_roi_count
    );

    if (!input_stream.empty()) {
        report_error(
            test_name,
            "Streaming CCL did not consume all input pixels"
        );
    }

    return read_stream_result(
        output_stream,
        test_name
    );
}


/*
 * 비교 메시지 생성
 */
template <typename ActualType, typename ExpectedType>
void compare_value(
    const std::string& test_name,
    const std::string& field_name,
    ActualType actual,
    ExpectedType expected
) {
    if (actual == expected) {
        return;
    }

    std::ostringstream message;

    message
        << field_name
        << " mismatch: streaming="
        << static_cast<std::uint64_t>(actual)
        << ", reference="
        << static_cast<std::uint64_t>(expected);

    report_error(
        test_name,
        message.str()
    );
}


/*
 * 동일한 Motion Mask를:
 *
 * 1. 기존 DDR CCL Core
 * 2. 새 Streaming CCL
 *
 * 양쪽에 넣고 결과를 비교한다.
 */
void compare_current_mask(
    const std::string& test_name,
    std::uint16_t width,
    std::uint16_t height,
    std::uint32_t min_area,
    std::uint16_t max_roi_count
) {
    ++test_case_count;

    const std::uint32_t pixel_count =
        static_cast<std::uint32_t>(width)
        * static_cast<std::uint32_t>(height);

    std::memset(
        reference_label_image,
        0,
        pixel_count
            * sizeof(reference_label_image[0])
    );

    std::memset(
        reference_rois,
        0,
        sizeof(reference_rois)
    );

    ccl_result_t reference_result{};

    /*
     * 기존 DDR CCL 실행
     */
    const int reference_status =
        ccl_roi_ddr_core(
            motion_mask,
            reference_label_image,
            width,
            height,
            min_area,
            max_roi_count,
            reference_rois,
            &reference_result
        );

    if (reference_status != CCL_STATUS_OK) {
        std::ostringstream message;

        message
            << "Reference CCL returned status "
            << reference_status
            << ", overflow="
            << static_cast<unsigned>(
                reference_result.overflow
            );

        report_error(
            test_name,
            message.str()
        );

        return;
    }

    /*
     * 새 Streaming CCL 실행
     */
    const StreamResult stream_result =
        run_streaming_ccl(
            width,
            height,
            min_area,
            max_roi_count,
            test_name
        );

    compare_value(
        test_name,
        "status",
        stream_result.status,
        0U
    );

    compare_value(
        test_name,
        "qualified component count",
        stream_result.qualified_count,
        reference_result
            .qualified_component_count
    );

    compare_value(
        test_name,
        "ROI count",
        stream_result.roi_count,
        reference_result.roi_count
    );

    compare_value(
        test_name,
        "parsed ROI vector size",
        stream_result.rois.size(),
        reference_result.roi_count
    );

    const std::size_t comparable_count =
        stream_result.rois.size()
        < reference_result.roi_count
            ? stream_result.rois.size()
            : reference_result.roi_count;

    for (
        std::size_t roi_index = 0;
        roi_index < comparable_count;
        ++roi_index
    ) {
        const StreamRoi& stream_roi =
            stream_result.rois[roi_index];

        const roi_descriptor_t& reference_roi =
            reference_rois[roi_index];

        std::ostringstream prefix;
        prefix << "ROI[" << roi_index << "] ";

        compare_value(
            test_name,
            prefix.str() + "x",
            stream_roi.x,
            reference_roi.x
        );

        compare_value(
            test_name,
            prefix.str() + "y",
            stream_roi.y,
            reference_roi.y
        );

        compare_value(
            test_name,
            prefix.str() + "width",
            stream_roi.width,
            reference_roi.width
        );

        compare_value(
            test_name,
            prefix.str() + "height",
            stream_roi.height,
            reference_roi.height
        );

        compare_value(
            test_name,
            prefix.str() + "area",
            stream_roi.area,
            reference_roi.area
        );

        /*
         * 두 구현 모두 가장 작은 Root Label을
         * 대표 Label로 사용하므로 Label 번호도 비교한다.
         */
        compare_value(
            test_name,
            prefix.str() + "label",
            stream_roi.label,
            reference_roi.label
        );
    }
}


/*
 * 고정 형태 테스트
 */
void run_deterministic_tests() {
    /*
     * Case 1: 완전히 빈 프레임
     */
    {
        constexpr std::uint16_t width = 8;
        constexpr std::uint16_t height = 6;

        clear_mask(width, height);

        compare_current_mask(
            "EMPTY_FRAME",
            width,
            height,
            1,
            16
        );
    }

    /*
     * Case 2:
     * 사각형 + 대각선 Component + 단일 Noise
     */
    {
        constexpr std::uint16_t width = 8;
        constexpr std::uint16_t height = 6;

        clear_mask(width, height);

        set_rectangle(
            width,
            height,
            1,
            1,
            2,
            2
        );

        set_pixel(width, height, 5, 1);
        set_pixel(width, height, 6, 2);
        set_pixel(width, height, 7, 3);

        set_pixel(width, height, 0, 5);

        compare_current_mask(
            "MULTIPLE_COMPONENTS",
            width,
            height,
            2,
            16
        );
    }

    /*
     * Case 3:
     * 서로 분리된 두 Component가
     * 아래 행에서 뒤늦게 연결되는 경우
     */
    {
        constexpr std::uint16_t width = 8;
        constexpr std::uint16_t height = 6;

        clear_mask(width, height);

        set_pixel(width, height, 1, 0);
        set_pixel(width, height, 1, 1);

        set_pixel(width, height, 5, 0);
        set_pixel(width, height, 5, 1);

        for (int x = 1; x <= 5; ++x) {
            set_pixel(
                width,
                height,
                x,
                2
            );
        }

        compare_current_mask(
            "LATE_UNION",
            width,
            height,
            1,
            16
        );
    }

    /*
     * Case 4: 전체가 하나의 Component
     */
    {
        constexpr std::uint16_t width = 32;
        constexpr std::uint16_t height = 24;

        clear_mask(width, height);

        set_rectangle(
            width,
            height,
            0,
            0,
            width,
            height
        );

        compare_current_mask(
            "FULL_FOREGROUND",
            width,
            height,
            10,
            16
        );
    }

    /*
     * Case 5:
     * 영상 테두리만 Foreground
     */
    {
        constexpr std::uint16_t width = 40;
        constexpr std::uint16_t height = 30;

        clear_mask(width, height);

        for (int x = 0; x < width; ++x) {
            set_pixel(width, height, x, 0);
            set_pixel(
                width,
                height,
                x,
                height - 1
            );
        }

        for (int y = 0; y < height; ++y) {
            set_pixel(width, height, 0, y);
            set_pixel(
                width,
                height,
                width - 1,
                y
            );
        }

        compare_current_mask(
            "FRAME_BORDER",
            width,
            height,
            1,
            16
        );
    }

    /*
     * Case 6:
     * 서로 분리된 작은 Component를 다수 생성해
     * Qualified count와 Top-16 동작 확인
     */
    {
        constexpr std::uint16_t width = 64;
        constexpr std::uint16_t height = 48;

        clear_mask(width, height);

        for (int y = 1; y < height; y += 4) {
            for (int x = 1; x < width; x += 4) {
                set_pixel(
                    width,
                    height,
                    x,
                    y
                );
            }
        }

        compare_current_mask(
            "MANY_COMPONENTS_TOP16",
            width,
            height,
            1,
            16
        );
    }
}


/*
 * 작은 영상 Random 테스트 40회
 */
void run_small_random_tests() {
    constexpr std::uint16_t width = 64;
    constexpr std::uint16_t height = 48;

    const std::uint8_t densities[] = {
        8U,
        24U,
        48U,
        96U,
        160U
    };

    for (
        int density_index = 0;
        density_index < 5;
        ++density_index
    ) {
        for (
            int iteration = 0;
            iteration < 8;
            ++iteration
        ) {
            const std::uint32_t seed =
                0x12340000U
                + static_cast<std::uint32_t>(
                    density_index * 101
                    + iteration * 17
                );

            fill_random_mask(
                width,
                height,
                seed,
                densities[density_index]
            );

            const std::uint32_t min_area =
                static_cast<std::uint32_t>(
                    1 + iteration % 6
                );

            const std::uint16_t max_roi_count =
                static_cast<std::uint16_t>(
                    1 + (
                        density_index * 3
                        + iteration
                    ) % 16
                );

            std::ostringstream test_name;

            test_name
                << "SMALL_RANDOM_D"
                << static_cast<unsigned>(
                    densities[density_index]
                )
                << "_I"
                << iteration;

            compare_current_mask(
                test_name.str(),
                width,
                height,
                min_area,
                max_roi_count
            );
        }
    }
}


/*
 * 중간 크기 Random 테스트 12회
 */
void run_medium_random_tests() {
    constexpr std::uint16_t width = 160;
    constexpr std::uint16_t height = 90;

    const std::uint8_t densities[] = {
        8U,
        24U,
        64U
    };

    for (
        int density_index = 0;
        density_index < 3;
        ++density_index
    ) {
        for (
            int iteration = 0;
            iteration < 4;
            ++iteration
        ) {
            const std::uint32_t seed =
                0x56780000U
                + static_cast<std::uint32_t>(
                    density_index * 211
                    + iteration * 29
                );

            fill_random_mask(
                width,
                height,
                seed,
                densities[density_index]
            );

            const std::uint32_t min_area =
                static_cast<std::uint32_t>(
                    1 + iteration * 2
                );

            const std::uint16_t max_roi_count =
                static_cast<std::uint16_t>(
                    4 + iteration * 4
                );

            std::ostringstream test_name;

            test_name
                << "MEDIUM_RANDOM_D"
                << static_cast<unsigned>(
                    densities[density_index]
                )
                << "_I"
                << iteration;

            compare_current_mask(
                test_name.str(),
                width,
                height,
                min_area,
                max_roi_count
            );
        }
    }
}


/*
 * 기존 CCL 최대 크기인 480×270 테스트
 *
 * 너무 높은 Random 밀도는 8191 Label 제한을
 * 의도치 않게 넘길 수 있으므로 Sparse Mask를 사용한다.
 */
void run_full_resolution_tests() {
    constexpr std::uint16_t width = 480;
    constexpr std::uint16_t height = 270;

    const std::uint8_t densities[] = {
        2U,
        8U,
        16U
    };

    for (
        int index = 0;
        index < 3;
        ++index
    ) {
        const std::uint32_t seed =
            0x9ABC0000U
            + static_cast<std::uint32_t>(
                index * 313
            );

        fill_random_mask(
            width,
            height,
            seed,
            densities[index]
        );

        /*
         * Random Noise 외에 큰 사각형도 추가해
         * 큰 ROI와 작은 Component가 함께 존재하도록 한다.
         */
        set_rectangle(
            width,
            height,
            50 + index * 40,
            40 + index * 25,
            60,
            80
        );

        set_rectangle(
            width,
            height,
            250,
            120,
            35 + index * 5,
            50
        );

        const std::uint32_t min_area =
            static_cast<std::uint32_t>(
                1 + index
            );

        std::ostringstream test_name;

        test_name
            << "FULL_480X270_D"
            << static_cast<unsigned>(
                densities[index]
            );

        compare_current_mask(
            test_name.str(),
            width,
            height,
            min_area,
            16
        );
    }
}

}  // namespace


int main() {
    std::cout
        << "Existing DDR CCL vs Streaming CCL"
        << std::endl;

    std::cout
        << "Comparison started"
        << std::endl;

    run_deterministic_tests();
    run_small_random_tests();
    run_medium_random_tests();
    run_full_resolution_tests();

    std::cout << std::endl;
    std::cout
        << "Reference comparison cases: "
        << test_case_count
        << std::endl;

    std::cout
        << "Comparison errors: "
        << error_count
        << std::endl;

    if (error_count == 0) {
        std::cout
            << "CCL_REFERENCE_EQUIVALENCE_TEST: PASS"
            << std::endl;

        return 0;
    }

    std::cerr
        << "CCL_REFERENCE_EQUIVALENCE_TEST: FAIL"
        << std::endl;

    if (error_count > MAX_PRINTED_ERRORS) {
        std::cerr
            << "Only the first "
            << MAX_PRINTED_ERRORS
            << " errors were printed."
            << std::endl;
    }

    return 1;
}