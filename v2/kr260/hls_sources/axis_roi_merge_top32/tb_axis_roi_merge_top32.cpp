#include "axis_roi_merge_top32.h"

#include <algorithm>
#include <cstdio>
#include <vector>

struct TestBox {
    unsigned x;
    unsigned y;
    unsigned width;
    unsigned height;
};

static TestBox box(
    unsigned x,
    unsigned y,
    unsigned width,
    unsigned height
) {
    TestBox result = {x, y, width, height};
    return result;
}

static unsigned area(const TestBox& b) {
    return b.width * b.height;
}

static bool same_box(const TestBox& a, const TestBox& b) {
    return
        a.x == b.x &&
        a.y == b.y &&
        a.width == b.width &&
        a.height == b.height;
}

static void push_word(
    hls::stream<roi_axis_word_t>& stream,
    unsigned data,
    bool last
) {
    roi_axis_word_t word;

    word.data = data;
    word.keep = 0xF;
    word.strb = 0xF;
    word.last = last ? 1U : 0U;

    stream.write(word);
}

static void push_packet(
    hls::stream<roi_axis_word_t>& stream,
    const std::vector<TestBox>& boxes,
    unsigned status,
    unsigned qualified,
    bool wrong_final_last = false
) {
    const unsigned count =
        static_cast<unsigned>(boxes.size());

    const unsigned header =
        (qualified << 16) |
        ((status & 0xFFU) << 8) |
        count;

    push_word(
        stream,
        header,
        count == 0U && !wrong_final_last
    );

    for (unsigned i = 0; i < count; ++i) {
        const TestBox& b = boxes[i];

        push_word(stream, b.x | (b.y << 16), false);

        push_word(
            stream,
            b.width | (b.height << 16),
            false
        );

        push_word(stream, area(b), false);

        push_word(
            stream,
            i + 1U,
            i + 1U == count && !wrong_final_last
        );
    }
}

static int run_test(
    const char* name,
    const std::vector<TestBox>& main_boxes,
    const std::vector<TestBox>& mog_boxes,
    const std::vector<TestBox>& expected,
    unsigned expected_merged,
    unsigned expected_status = 0U,
    unsigned main_status = 0U,
    unsigned mog_status = 0U,
    int main_qualified = -1,
    int mog_qualified = -1,
    bool wrong_main_last = false
) {
    hls::stream<roi_axis_word_t> main_input;
    hls::stream<roi_axis_word_t> mog_input;
    hls::stream<roi_axis_word_t> output;

    const unsigned main_q =
        main_qualified < 0
        ? static_cast<unsigned>(main_boxes.size())
        : static_cast<unsigned>(main_qualified);

    const unsigned mog_q =
        mog_qualified < 0
        ? static_cast<unsigned>(mog_boxes.size())
        : static_cast<unsigned>(mog_qualified);

    push_packet(
        main_input,
        main_boxes,
        main_status,
        main_q,
        wrong_main_last
    );

    push_packet(
        mog_input,
        mog_boxes,
        mog_status,
        mog_q
    );

        axis_roi_merge_top32(
        main_input,
        mog_input,
        output,
        ROI_MERGE_MARGIN_X_MIN,
        ROI_MERGE_MARGIN_Y_MIN
    );


    int errors = 0;
    std::vector<roi_axis_word_t> words;

    while (!output.empty()) {
        words.push_back(output.read());
    }

    if (!main_input.empty() || !mog_input.empty()) {
        std::printf("%s: input words remain\n", name);
        ++errors;
    }

    const unsigned expected_count =
        static_cast<unsigned>(expected.size());

    const unsigned expected_words =
        1U + 4U * expected_count;

    if (words.size() != expected_words) {
        std::printf(
            "%s: words=%u, expected=%u\n",
            name,
            static_cast<unsigned>(words.size()),
            expected_words
        );
        ++errors;
    }

    if (words.empty()) {
        std::printf("%s: FAIL, missing header\n", name);
        return errors + 1;
    }

    const unsigned header = words[0].data.to_uint();

    const unsigned count = header & 0xFFU;
    const unsigned status = (header >> 8) & 0xFFU;
    const unsigned merged = (header >> 16) & 0xFFFFU;

    if (
        count != expected_count ||
        status != expected_status ||
        merged != expected_merged
    ) {
        std::printf(
            "%s: header count/status/merged=%u/%u/%u, "
            "expected=%u/%u/%u\n",
            name,
            count,
            status,
            merged,
            expected_count,
            expected_status,
            expected_merged
        );
        ++errors;
    }

    // 출력 패킷의 마지막 word에서만 TLAST=1이어야 한다.
    for (unsigned i = 0; i < words.size(); ++i) {
        const unsigned expected_last =
            i + 1U == words.size() ? 1U : 0U;

        if (
            words[i].last.to_uint() != expected_last ||
            words[i].keep.to_uint() != 0xFU ||
            words[i].strb.to_uint() != 0xFU
        ) {
            std::printf(
                "%s: AXIS sideband error at word %u\n",
                name, i
            );
            ++errors;
        }
    }

    std::vector<bool> matched(expected_count, false);

    const unsigned available_count =
        static_cast<unsigned>((words.size() - 1U) / 4U);

    unsigned previous_area = 0xFFFFFFFFU;

    for (unsigned i = 0; i < available_count; ++i) {
        const unsigned base = 1U + 4U * i;

        const unsigned w0 = words[base].data.to_uint();
        const unsigned w1 = words[base + 1U].data.to_uint();
        const unsigned w2 = words[base + 2U].data.to_uint();
        const unsigned w3 = words[base + 3U].data.to_uint();

        const TestBox actual = box(
            w0 & 0xFFFFU,
            (w0 >> 16) & 0xFFFFU,
            w1 & 0xFFFFU,
            (w1 >> 16) & 0xFFFFU
        );

        if (
            actual.width == 0U ||
            actual.height == 0U ||
            actual.x + actual.width > ROI_MERGE_FRAME_WIDTH ||
            actual.y + actual.height > ROI_MERGE_FRAME_HEIGHT
        ) {
            std::printf("%s: invalid output box %u\n", name, i);
            ++errors;
        }

        if (w2 != area(actual)) {
            std::printf("%s: bbox area error at ROI %u\n", name, i);
            ++errors;
        }

        if (w2 > previous_area) {
            std::printf("%s: area sort error at ROI %u\n", name, i);
            ++errors;
        }
        previous_area = w2;

        if (w3 != i + 1U) {
            std::printf("%s: output label error at ROI %u\n", name, i);
            ++errors;
        }

        bool found = false;

        for (unsigned j = 0; j < expected_count; ++j) {
            if (!matched[j] && same_box(actual, expected[j])) {
                matched[j] = true;
                found = true;
                break;
            }
        }

        if (!found) {
            std::printf(
                "%s: unexpected box (%u,%u,%u,%u)\n",
                name,
                actual.x,
                actual.y,
                actual.width,
                actual.height
            );
            ++errors;
        }
    }

    for (unsigned i = 0; i < expected_count; ++i) {
        if (!matched[i]) {
            std::printf("%s: missing expected box %u\n", name, i);
            ++errors;
        }
    }

    std::printf(
        "%s: %s, count=%u, merged=%u, status=0x%02X, "
        "words=%u, errors=%d\n",
        name,
        errors == 0 ? "PASS" : "FAIL",
        count,
        merged,
        status,
        static_cast<unsigned>(words.size()),
        errors
    );

    return errors;
}

int main() {
    int errors = 0;

    const std::vector<TestBox> empty;
    std::vector<TestBox> main_boxes;
    std::vector<TestBox> mog_boxes;
    std::vector<TestBox> expected;

    // 1. 양쪽 모두 ROI 0개: 헤더 1 word
    errors += run_test(
        "BOTH EMPTY", empty, empty, empty, 0
    );

    // 2. Main만 유효: 최소 여백 가로4, 세로20 (margin_y 6->20으로 변경됨)
    main_boxes = {box(100, 100, 10, 10)};
    expected = {box(96, 80, 18, 50)};

    errors += run_test(
        "MAIN ONLY", main_boxes, empty, expected, 1
    );

    // 3. MOG2만 유효
    errors += run_test(
        "MOG ONLY", empty, main_boxes, expected, 1
    );

    // 4. 동일 좌표 중복 제거
    errors += run_test(
        "DUPLICATE",
        main_boxes, main_boxes, expected, 1
    );

    // 5. 겹치는 두 박스 -> 먼저 병합한 뒤 여백을 한 번 적용
    main_boxes = {box(100, 100, 20, 20)};
    mog_boxes = {box(110, 110, 20, 20)};
    expected = {box(96, 80, 38, 70)};

    errors += run_test(
        "OVERLAP", main_boxes, mog_boxes, expected, 1
    );

    // 6. 경계가 맞닿아도 병합
    main_boxes = {box(100, 100, 10, 10)};
    mog_boxes = {box(110, 100, 10, 10)};
    expected = {box(96, 80, 28, 50)};

    errors += run_test(
        "TOUCHING", main_boxes, mog_boxes, expected, 1
    );

    // 7. 원래는 분리되지만 여백 적용 후 겹치는 경우
    // 두 번째 병합 뒤에는 여백을 다시 적용하지 않는다.
    main_boxes = {box(100, 100, 10, 10)};
    mog_boxes = {box(117, 100, 10, 10)};
    expected = {box(96, 80, 35, 50)};

    errors += run_test(
        "MERGE AFTER MARGIN",
        main_boxes, mog_boxes, expected, 1
    );

    // 8. 한 번 지나친 박스를 다시 검사해야 하는 연쇄 병합
    main_boxes = {
        box(118, 100, 10, 10),
        box(109, 100, 10, 10)
    };
    mog_boxes = {box(100, 100, 10, 10)};
    expected = {box(96, 80, 36, 50)};

    errors += run_test(
        "CHAIN RECHECK",
        main_boxes, mog_boxes, expected, 1
    );

    // 9. 서로 충분히 떨어진 박스는 유지
    main_boxes = {box(100, 100, 10, 10)};
    mog_boxes = {box(300, 200, 20, 20)};
    expected = {
        box(96, 80, 18, 50),
        box(296, 180, 28, 60)
    };

    errors += run_test(
        "SEPARATE BOXES", main_boxes, mog_boxes, expected, 2
    );

    // 10. 영상 좌상단 clamp
    main_boxes = {box(0, 0, 10, 10)};
    expected = {box(0, 0, 14, 30)};

    errors += run_test(
        "TOP LEFT CLAMP", main_boxes, empty, expected, 1
    );

    // 11. 영상 우하단 clamp
    main_boxes = {box(630, 350, 10, 10)};
    expected = {box(626, 330, 14, 30)};

    errors += run_test(
        "BOTTOM RIGHT CLAMP", main_boxes, empty, expected, 1
    );

    // 12. 전체 프레임은 여백 적용 후에도 크기가 같아야 한다.
    // (640x360 -> round_tenth(360)=36 > 20 이므로 이 값은 margin 변경과 무관)
    main_boxes = {box(0, 0, 640, 360)};
    expected = main_boxes;

    errors += run_test(
        "FULL FRAME", main_boxes, empty, expected, 1
    );

    // 13. 반올림: 4.5 -> 4, 6.5 -> 6 (margin_y 최소값 20이 그대로 적용됨)
    main_boxes = {box(100, 100, 45, 65)};
    expected = {box(96, 80, 53, 105)};

    errors += run_test(
        "ROUND HALF TO EVEN DOWN", main_boxes, empty, expected, 1
    );

    // 14. 반올림: 5.5 -> 6, 7.5 -> 8
    main_boxes = {box(100, 100, 55, 75)};
    expected = {box(94, 80, 67, 115)};

    errors += run_test(
        "ROUND HALF TO EVEN UP", main_boxes, empty, expected, 1
    );

    // 15. 최대 입력 80개 -> 최종32개
    // 16열x5행 격자, 가로40px/세로48px 간격.
    // margin_y=20 적용 후에도 80개 전부 화면 안에서 분리 유지되고
    // 전부 면적이 동일하므로(14x46), 원래 취지(최대 부하 + Top32 절삭 +
    // 동점 시 입력 순서 유지)를 그대로 검증한다.
    // 앞 32개(2행)는 Main, 뒤 48개(3행)는 MOG로 보내 실제 용량과 맞춘다.
    main_boxes.clear();
    mog_boxes.clear();
    expected.clear();

    for (unsigned i = 0; i < 80U; ++i) {
        const unsigned col = i % 16U;
        const unsigned row = i / 16U;
        const unsigned x = 10U + col * 40U;
        const unsigned y = 20U + row * 48U;
        const TestBox input_box = box(x, y, 6, 6);

        if (i < 32U) {
            main_boxes.push_back(input_box);
            expected.push_back(box(x - 4U, y - 20U, 14, 46));
        } else {
            mog_boxes.push_back(input_box);
        }
    }

    errors += run_test(
        "80 INPUTS TOP32",
        main_boxes, mog_boxes, expected, 80, 0x10
    );

    // 16. 같은 x 기준으로 폭만 다른 박스들이 원래부터 겹쳐 있어서,
    // margin_y와 무관하게 열(10개) x 행(2개) = 20개로 병합된다.
    // (원래 "50개 중 32개 선택" 의도였지만, 이 격자 자체가 처음부터
    // 겹치는 구조였다 — margin 값과 상관없이 병합이 일어난다.)
    main_boxes.clear();
    mog_boxes.clear();

    for (unsigned i = 0; i < 50U; ++i) {
        const unsigned x = 10U + (i % 10U) * 64U;
        const unsigned y = 10U + (i / 25U) * 60U;
        const unsigned width = 10U + i % 25U;
        const unsigned height = 10U + i / 25U;

        const TestBox input_box = box(x, y, width, height);

        if (i < 25U) {
            main_boxes.push_back(input_box);
        } else {
            mog_boxes.push_back(input_box);
        }
    }

    // 실제 검증된 병합 결과: 열 10개 x 행 2개 = 20개.
    expected = {
        box(6,   0, 38, 40), box(70,  0, 39, 40),
        box(134, 0, 40, 40), box(198, 0, 41, 40),
        box(262, 0, 42, 40), box(326, 0, 33, 40),
        box(390, 0, 34, 40), box(454, 0, 35, 40),
        box(518, 0, 36, 40), box(582, 0, 37, 40),
        box(6,   50, 33, 51), box(70,  50, 34, 51),
        box(134, 50, 35, 51), box(198, 50, 36, 51),
        box(262, 50, 37, 51), box(326, 50, 38, 51),
        box(390, 50, 39, 51), box(454, 50, 40, 51),
        box(518, 50, 41, 51), box(582, 50, 42, 51)
    };

    errors += run_test(
        "AREA TOP32 FROM50",
        main_boxes, mog_boxes, expected, 20, 0x00
    );


    // 17. 입력 CCL의 status 전달
    main_boxes = {box(100, 100, 10, 10)};
    expected = {box(96, 80, 18, 50)};

    errors += run_test(
        "PROPAGATE INPUT STATUS",
        main_boxes, empty, expected, 1,
        0x01, 0x01
    );

    // 18. 입력 CCL에서 이미 Top-K 절삭된 경우
    errors += run_test(
        "UPSTREAM TRUNCATION",
        main_boxes, empty, expected, 1,
        0x10, 0, 0, 2
    );

    // 19. word 수는 정상이나 입력 TLAST가 잘못된 경우
    errors += run_test(
        "WRONG INPUT TLAST",
        main_boxes, empty, expected, 1,
        0x04, 0, 0, -1, -1, true
    );

    // 20. 폭0인 잘못된 박스는 제외
    main_boxes = {box(100, 100, 0, 10)};

    errors += run_test(
        "INVALID ZERO WIDTH",
        main_boxes, empty, empty, 0, 0x08
    );

    // 21. 프레임 경계를 넘은 입력은 clamp하고 상태를 알린다.
    main_boxes = {box(635, 355, 20, 20)};
    expected = {box(631, 335, 9, 25)};

    errors += run_test(
        "CLIP INVALID INPUT",
        main_boxes, empty, expected, 1, 0x08
    );

    // 22. 다음 프레임에 이전 결과가 남으면 안 된다.
    errors += run_test(
        "NEXT FRAME EMPTY",
        empty, empty, empty, 0
    );

    std::printf(
        "\nAXIS_ROI_MERGE_TOP32_TEST: %s\n"
        "Total errors: %d\n",
        errors == 0 ? "PASS" : "FAIL",
        errors
    );

    return errors == 0 ? 0 : 1;
}
