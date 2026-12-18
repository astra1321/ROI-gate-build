#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

typedef ap_axiu<32, 0, 0, 0> axis_word_t;

void axis_ccl_roi_stream(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count
);

static const int WIDTH = 640;
static const int HEIGHT = 360;

struct Roi {
    unsigned x;
    unsigned y;
    unsigned width;
    unsigned height;
    unsigned area;
};

static std::vector<unsigned char> mask(WIDTH * HEIGHT, 0);

static void clear_mask() {
    std::fill(mask.begin(), mask.end(), 0);
}

// 서로 떨어진 직사각형을 만들어 정확한 정답을 구성한다.
static Roi add_rectangle(
    unsigned x,
    unsigned y,
    unsigned width,
    unsigned height
) {
    for (unsigned yy = y; yy < y + height; ++yy) {
        for (unsigned xx = x; xx < x + width; ++xx) {
            mask[yy * WIDTH + xx] = 1;
        }
    }

    Roi roi = {x, y, width, height, width * height};
    return roi;
}

static bool same_roi(const Roi& a, const Roi& b) {
    return
        a.x == b.x &&
        a.y == b.y &&
        a.width == b.width &&
        a.height == b.height &&
        a.area == b.area;
}

static int run_test(
    const char* name,
    unsigned min_area,
    unsigned capacity,
    std::vector<Roi> expected,
    unsigned expected_qualified,
    unsigned expected_status = 0,
    bool send_frame = true
) {
    hls::stream<axis_word_t> input;
    hls::stream<axis_word_t> output;

    if (send_frame) {
        for (int i = 0; i < WIDTH * HEIGHT; ++i) {
            axis_word_t word;

            // mask以外のビットがCCL結果に影響しないことも確認する。
            word.data = 0xA5A500FFU;
            word.data[8] = mask[i] != 0;
            word.keep = 0xF;
            word.strb = 0xF;
            word.last = (i == WIDTH * HEIGHT - 1);

            input.write(word);
        }
    }

    axis_ccl_roi_stream(
        input,
        output,
        WIDTH,
        HEIGHT,
        min_area,
        capacity
    );

    int errors = 0;
    std::vector<axis_word_t> words;

    while (!output.empty()) {
        words.push_back(output.read());
    }

    if (!input.empty()) {
        std::printf("%s: input not fully consumed\n", name);
        ++errors;
    }

    const unsigned expected_words =
        1U + 4U * static_cast<unsigned>(expected.size());

    if (words.size() != expected_words) {
        std::printf(
            "%s: word count=%u, expected=%u\n",
            name,
            static_cast<unsigned>(words.size()),
            expected_words
        );
        ++errors;
    }

    if (words.empty()) {
        std::printf("%s: FAIL, no header\n", name);
        return errors + 1;
    }

    const uint32_t header = words[0].data.to_uint();

    const unsigned roi_count = header & 0xFFU;
    const unsigned status = (header >> 8) & 0xFFU;
    const unsigned qualified = (header >> 16) & 0xFFFFU;

    if (
        roi_count != expected.size() ||
        status != expected_status ||
        qualified != expected_qualified
    ) {
        std::printf(
            "%s: header count/status/qualified=%u/%u/%u, "
            "expected=%u/%u/%u\n",
            name,
            roi_count,
            status,
            qualified,
            static_cast<unsigned>(expected.size()),
            expected_status,
            expected_qualified
        );
        ++errors;
    }

    // TLASTはパケットの最後のwordだけで1。
    for (unsigned i = 0; i < words.size(); ++i) {
        const unsigned expected_last =
            (i + 1U == words.size()) ? 1U : 0U;

        if (
            words[i].last.to_uint() != expected_last ||
            words[i].keep.to_uint() != 0xF ||
            words[i].strb.to_uint() != 0xF
        ) {
            std::printf("%s: AXIS sideband error at %u\n", name, i);
            ++errors;
        }
    }

    std::vector<bool> matched(expected.size(), false);
    std::vector<unsigned> labels;

    unsigned previous_area = 0xFFFFFFFFU;
    const unsigned available_rois =
        static_cast<unsigned>((words.size() - 1U) / 4U);

    for (unsigned i = 0; i < available_rois; ++i) {
        const unsigned base = 1U + 4U * i;

        const uint32_t w0 = words[base].data.to_uint();
        const uint32_t w1 = words[base + 1].data.to_uint();
        const uint32_t w2 = words[base + 2].data.to_uint();
        const uint32_t label = words[base + 3].data.to_uint();

        Roi actual = {
            w0 & 0xFFFFU,
            (w0 >> 16) & 0xFFFFU,
            w1 & 0xFFFFU,
            (w1 >> 16) & 0xFFFFU,
            w2
        };

        if (actual.area > previous_area) {
            std::printf("%s: area order error at ROI %u\n", name, i);
            ++errors;
        }
        previous_area = actual.area;

        if (
            label == 0 ||
            label > 8191U ||
            std::find(labels.begin(), labels.end(), label) != labels.end()
        ) {
            std::printf("%s: invalid/duplicate label %u\n", name, label);
            ++errors;
        }
        labels.push_back(label);

        bool found = false;

        for (unsigned j = 0; j < expected.size(); ++j) {
            if (!matched[j] && same_roi(actual, expected[j])) {
                matched[j] = true;
                found = true;
                break;
            }
        }

        if (!found) {
            std::printf(
                "%s: unexpected ROI (%u,%u,%u,%u), area=%u\n",
                name,
                actual.x,
                actual.y,
                actual.width,
                actual.height,
                actual.area
            );
            ++errors;
        }
    }

    for (unsigned i = 0; i < matched.size(); ++i) {
        if (!matched[i]) {
            std::printf("%s: missing expected ROI %u\n", name, i);
            ++errors;
        }
    }

    std::printf(
        "%s: %s, count=%u, qualified=%u, words=%u, errors=%d\n",
        name,
        errors == 0 ? "PASS" : "FAIL",
        roi_count,
        qualified,
        static_cast<unsigned>(words.size()),
        errors
    );

    return errors;
}

// 最大50個。互いに接触せず、面積は6,8,10,...と全て異なる。
static std::vector<Roi> make_components(unsigned count) {
    clear_mask();

    std::vector<Roi> components;

    for (unsigned i = 0; i < count; ++i) {
        const unsigned x = 5U + (i % 5U) * 120U;
        const unsigned y = 5U + (i / 5U) * 30U;

        components.push_back(
            add_rectangle(x, y, i + 3U, 2U)
        );
    }

    return components;
}

static std::vector<Roi> top_rois(
    std::vector<Roi> components,
    unsigned capacity
) {
    std::sort(
        components.begin(),
        components.end(),
        [](const Roi& a, const Roi& b) {
            return a.area > b.area;
        }
    );

    if (components.size() > capacity) {
        components.resize(capacity);
    }

    return components;
}

int main() {
    int errors = 0;
    std::vector<Roi> expected;

    // 1. 背景のみ: header 1 word、TLAST=1
    clear_mask();
    errors += run_test("EMPTY", 6, 48, expected, 0);

    // 2. 面積5は除外、6と7は採用
    clear_mask();
    add_rectangle(10, 10, 5, 1);
    expected.push_back(add_rectangle(30, 10, 3, 2));
    expected.push_back(add_rectangle(50, 10, 7, 1));

    errors += run_test("AREA 5/6/7", 6, 48, expected, 2);

    // 3. 정확히48개: 193 words
    std::vector<Roi> components = make_components(48);
    errors += run_test(
        "EXACTLY 48",
        6, 48, top_rois(components, 48), 48
    );

    // 4. 50개 중 면적Top48. ROI 절삭만으로 status는 켜지지 않는다.
    components = make_components(50);
    errors += run_test(
        "TOP48 FROM 50",
        6, 48, top_rois(components, 48), 50
    );

    // 5. AXI-Lite capacity가 실제 출력 상한을 제어하는지 확인
    errors += run_test(
        "RUNTIME CAPACITY 32",
        6, 32, top_rois(components, 32), 50
    );

    // 6. 영상 네 모서리의 면적6 component
    clear_mask();
    expected.clear();

    expected.push_back(add_rectangle(0, 0, 3, 2));
    expected.push_back(add_rectangle(WIDTH - 3, 0, 3, 2));
    expected.push_back(add_rectangle(0, HEIGHT - 2, 3, 2));
    expected.push_back(
        add_rectangle(WIDTH - 3, HEIGHT - 2, 3, 2)
    );

    errors += run_test("FOUR EDGES", 6, 48, expected, 4);

    // 7. 전체전경: area 및 bbox의 비트폭 확인
    clear_mask();
    expected.clear();
    expected.push_back(add_rectangle(0, 0, WIDTH, HEIGHT));

    errors += run_test("FULL FRAME", 6, 48, expected, 1);

    // 8. 연속프레임에서 이전component가 남으면 안 된다.
    clear_mask();
    expected.clear();

    errors += run_test("NEXT FRAME EMPTY", 6, 48, expected, 0);

    // 9. 잘못된capacity는 영상 입력 없이 error header만 출력
    errors += run_test(
        "INVALID CAPACITY 49",
        6, 49, expected, 0, 0x02, false
    );

    errors += run_test(
        "INVALID CAPACITY ZERO",
        6, 0, expected, 0, 0x02, false
    );

    std::printf(
        "\nAXIS_CCL_STREAM_48_TEST: %s\nTotal errors: %d\n",
        errors == 0 ? "PASS" : "FAIL",
        errors
    );

    return errors == 0 ? 0 : 1;
}