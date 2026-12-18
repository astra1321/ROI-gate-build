#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>


using axis_word_t = ap_axiu<32, 0, 0, 0>;


void axis_ccl_roi_stream(
    hls::stream<axis_word_t>& input_stream,
    hls::stream<axis_word_t>& output_stream,
    std::uint16_t width,
    std::uint16_t height,
    std::uint32_t min_area,
    std::uint16_t max_roi_count
);


namespace {

constexpr std::uint16_t TEST_WIDTH = 640;
constexpr std::uint16_t TEST_HEIGHT = 360;

constexpr std::uint32_t TEST_PIXELS =
    static_cast<std::uint32_t>(TEST_WIDTH)
    * static_cast<std::uint32_t>(TEST_HEIGHT);

constexpr std::uint32_t TEST_MIN_AREA = 10;
constexpr std::uint16_t TEST_MAX_ROI = 32;


static std::uint8_t
    motion_mask[TEST_PIXELS];


struct OutputSummary {
    std::uint8_t roi_count;
    std::uint8_t status;
    std::uint16_t qualified_count;
};


int error_count = 0;


/*
 * Mask 전체를 Background로 초기화
 */
void clear_mask() {
    std::memset(
        motion_mask,
        0,
        sizeof(motion_mask)
    );
}


/*
 * Foreground 픽셀 하나 설정
 */
void set_pixel(
    int x,
    int y
) {
    if (
        x < 0 ||
        y < 0 ||
        x >= TEST_WIDTH ||
        y >= TEST_HEIGHT
    ) {
        return;
    }

    const std::uint32_t index =
        static_cast<std::uint32_t>(y)
        * static_cast<std::uint32_t>(TEST_WIDTH)
        + static_cast<std::uint32_t>(x);

    motion_mask[index] = 1U;
}


/*
 * Foreground 사각형 생성
 */
void set_rectangle(
    int x,
    int y,
    int width,
    int height
) {
    for (
        int row = y;
        row < y + height;
        ++row
    ) {
        for (
            int column = x;
            column < x + width;
            ++column
        ) {
            set_pixel(
                column,
                row
            );
        }
    }
}


/*
 * 재현 가능한 난수 생성기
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
 * 작은 Motion Noise 생성
 *
 * random_byte < 3인 픽셀만 Foreground가 된다.
 * 약 1.17% 정도의 Sparse Noise다.
 */
void add_sparse_noise(
    std::uint32_t seed
) {
    std::uint32_t state = seed;

    for (
        std::uint32_t index = 0;
        index < TEST_PIXELS;
        ++index
    ) {
        const std::uint8_t random_byte =
            static_cast<std::uint8_t>(
                next_random(state) >> 24
            );

        if (random_byte < 3U) {
            motion_mask[index] = 1U;
        }
    }
}


/*
 * 실제 Motion Mask와 비슷하게:
 *
 * - 여러 크기의 사람 형태 사각형
 * - 길쭉한 물체
 * - 서로 연결되는 Component
 * - 작은 랜덤 Noise
 *
 * 를 함께 만든다.
 */
void prepare_representative_mask() {
    clear_mask();

    /*
     * 작은 원거리 사람 형태
     */
    set_rectangle(370, 55, 4, 11);
    set_rectangle(330, 72, 5, 15);
    set_rectangle(290, 84, 6, 18);

    /*
     * 중간 크기 사람 형태
     */
    set_rectangle(250, 105, 9, 28);
    set_rectangle(210, 118, 10, 32);
    set_rectangle(175, 130, 12, 38);

    /*
     * 가까운 사람 형태
     */
    set_rectangle(380, 145, 18, 55);
    set_rectangle(420, 160, 22, 70);
    set_rectangle(80, 155, 20, 65);

    /*
     * 서로 떨어져 시작했다가
     * 아래쪽에서 연결되는 형태
     */
    set_rectangle(120, 70, 5, 25);
    set_rectangle(145, 70, 5, 25);
    set_rectangle(120, 94, 30, 5);

    /*
     * 넓은 물체
     */
    set_rectangle(275, 190, 55, 20);

    /*
     * 경계에 걸친 물체
     */
    set_rectangle(0, 100, 7, 45);
    set_rectangle(465, 20, 15, 25);

    /*
     * CCL이 작은 provisional label도 처리하도록
     * Sparse Noise 추가
     */
    add_sparse_noise(0x12345678U);
}

/*
 * CCL32 출력 용량 검증용 Mask
 *
 * 3x4 = 12픽셀짜리 컴포넌트 40개를 만든다.
 * 각 컴포넌트는 서로 충분히 떨어져 있으므로
 * CCL에서 정확히 40개의 독립 객체로 검출돼야 한다.
 *
 * min_area=10이므로 40개 모두 Qualified 대상이다.
 * 출력 배열의 최대 크기는 32이므로:
 *
 * qualified_count = 40
 * roi_count       = 32
 *
 * 가 되어야 한다.
 */
void prepare_capacity_mask() {
    clear_mask();

    constexpr int COMPONENT_COLUMNS = 8;
    constexpr int COMPONENT_ROWS = 5;

    constexpr int START_X = 10;
    constexpr int START_Y = 10;

    constexpr int X_SPACING = 20;
    constexpr int Y_SPACING = 20;

    constexpr int COMPONENT_WIDTH = 3;
    constexpr int COMPONENT_HEIGHT = 4;

    for (
        int row = 0;
        row < COMPONENT_ROWS;
        ++row
    ) {
        for (
            int column = 0;
            column < COMPONENT_COLUMNS;
            ++column
        ) {
            const int x =
                START_X
                + column * X_SPACING;

            const int y =
                START_Y
                + row * Y_SPACING;

            set_rectangle(
                x,
                y,
                COMPONENT_WIDTH,
                COMPONENT_HEIGHT
            );
        }
    }
}

/*
 * 현재 Motion Mask를 AXI Stream에 입력
 */
void write_input_stream(
    hls::stream<axis_word_t>& input_stream
) {
    for (
        std::uint32_t index = 0;
        index < TEST_PIXELS;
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
            index == TEST_PIXELS - 1U
                ? 1
                : 0;

        input_stream.write(word);
    }
}


/*
 * CCL 출력 Stream을 모두 소비하고
 * Header 정보를 반환한다.
 */
OutputSummary read_output_stream(
    hls::stream<axis_word_t>& output_stream,
    const std::string& frame_name
) {
    OutputSummary summary{};

    if (output_stream.empty()) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": output stream is empty"
            << std::endl;

        ++error_count;
        return summary;
    }

    axis_word_t header_axis =
        output_stream.read();

    const std::uint32_t header =
        static_cast<std::uint32_t>(
            header_axis.data
        );

    summary.roi_count =
        static_cast<std::uint8_t>(
            header & 0xFFU
        );

    summary.status =
        static_cast<std::uint8_t>(
            (header >> 8) & 0xFFU
        );

    summary.qualified_count =
        static_cast<std::uint16_t>(
            (header >> 16) & 0xFFFFU
        );

    if (summary.roi_count == 0U) {
        if (header_axis.last != 1) {
            std::cerr
                << "[FAIL] "
                << frame_name
                << ": zero-ROI header has no TLAST"
                << std::endl;

            ++error_count;
        }

        return summary;
    }

    if (header_axis.last != 0) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": header TLAST asserted too early"
            << std::endl;

        ++error_count;
    }

    /*
     * ROI 하나는 32비트 Word 4개다.
     */
    for (
        std::uint16_t roi_index = 0;
        roi_index < summary.roi_count;
        ++roi_index
    ) {
        for (
            int word_index = 0;
            word_index < 4;
            ++word_index
        ) {
            if (output_stream.empty()) {
                std::cerr
                    << "[FAIL] "
                    << frame_name
                    << ": ROI output ended early"
                    << std::endl;

                ++error_count;
                return summary;
            }

            axis_word_t roi_word =
                output_stream.read();

            const bool expected_last =
                roi_index
                    == static_cast<std::uint16_t>(
                        summary.roi_count - 1U
                    )
                && word_index == 3;

            if (
                static_cast<bool>(roi_word.last)
                != expected_last
            ) {
                std::cerr
                    << "[FAIL] "
                    << frame_name
                    << ": ROI TLAST mismatch"
                    << std::endl;

                ++error_count;
            }
        }
    }

    if (!output_stream.empty()) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": unexpected extra output words"
            << std::endl;

        ++error_count;
    }

    return summary;
}


/*
 * 한 프레임 Transaction 실행 후
 * 실제 출력값과 기대값을 비교한다.
 */
OutputSummary run_transaction(
    const std::string& frame_name,
    std::uint16_t expected_qualified_count,
    std::uint16_t expected_roi_count
) {
    hls::stream<axis_word_t> input_stream;
    hls::stream<axis_word_t> output_stream;

    write_input_stream(input_stream);

    axis_ccl_roi_stream(
        input_stream,
        output_stream,
        TEST_WIDTH,
        TEST_HEIGHT,
        TEST_MIN_AREA,
        TEST_MAX_ROI
    );

    if (!input_stream.empty()) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": input stream was not fully consumed"
            << std::endl;

        ++error_count;
    }

    const OutputSummary summary =
        read_output_stream(
            output_stream,
            frame_name
        );

    std::cout
        << frame_name
        << ": status="
        << static_cast<unsigned>(summary.status)
        << ", qualified="
        << summary.qualified_count
        << ", roi_count="
        << static_cast<unsigned>(summary.roi_count)
        << std::endl;

    if (summary.status != 0U) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": CCL status is not zero"
            << std::endl;

        ++error_count;
    }

    if (
        summary.qualified_count
        != expected_qualified_count
    ) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": expected qualified="
            << expected_qualified_count
            << ", actual="
            << summary.qualified_count
            << std::endl;

        ++error_count;
    }

    if (
        static_cast<std::uint16_t>(
            summary.roi_count
        )
        != expected_roi_count
    ) {
        std::cerr
            << "[FAIL] "
            << frame_name
            << ": expected roi_count="
            << expected_roi_count
            << ", actual="
            << static_cast<unsigned>(
                summary.roi_count
            )
            << std::endl;

        ++error_count;
    }

    return summary;
}

}  // namespace


int main() {
    std::cout
        << "STREAMING CCL 640x360 RAW32 TEST"
        << std::endl;

    std::cout
        << "Resolution: "
        << TEST_WIDTH
        << " x "
        << TEST_HEIGHT
        << std::endl;

    std::cout
        << "Pixels per transaction: "
        << TEST_PIXELS
        << std::endl;

    std::cout
        << "Minimum area: "
        << TEST_MIN_AREA
        << std::endl;

    std::cout
        << "Maximum ROI: "
        << TEST_MAX_ROI
        << std::endl;

    std::cout << std::endl;

    /*
     * Transaction 1:
     * 모든 픽셀이 Background
     *
     * Qualified = 0
     * ROI output = 0
     */
    clear_mask();

    run_transaction(
        "BACKGROUND_FRAME",
        0,
        0
    );

    /*
     * Transaction 2:
     * 실제 Motion Mask와 비슷한 입력
     *
     * 기존 검증 결과:
     * Qualified = 13
     * ROI output = 13
     */
    prepare_representative_mask();

    run_transaction(
        "REPRESENTATIVE_MOTION_FRAME",
        13,
        13
    );

    /*
     * Transaction 3:
     * 서로 떨어진 컴포넌트 40개
     *
     * 40개 모두 MIN_AREA를 통과하지만
     * Raw 출력 한도는 32개다.
     *
     * Qualified = 40
     * ROI output = 32
     */
    prepare_capacity_mask();

    run_transaction(
        "CAPACITY_40_COMPONENTS",
        40,
        32
    );

    std::cout << std::endl;

    std::cout
        << "Transactions: 3"
        << std::endl;

    std::cout
        << "Errors: "
        << error_count
        << std::endl;

    if (error_count == 0) {
        std::cout
            << "STREAMING_CCL_RAW32_TEST: PASS"
            << std::endl;

        return 0;
    }

    std::cerr
        << "STREAMING_CCL_RAW32_TEST: FAIL"
        << std::endl;

    return 1;
}
