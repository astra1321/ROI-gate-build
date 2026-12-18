#include <stdint.h>
#include <stdio.h>

#include "axis_tile_history_diff.h"


static uint8_t frame_data[THD_PIXELS];
static uint8_t expected_motion[THD_PIXELS];
static uint8_t expected_difference[THD_PIXELS];


static void fill_frame(
    uint8_t value
)
{
    for (
        unsigned int index = 0U;
        index < THD_PIXELS;
        ++index
    ) {
        frame_data[index] = value;
    }
}


static void clear_expected_output()
{
    for (
        unsigned int index = 0U;
        index < THD_PIXELS;
        ++index
    ) {
        expected_motion[index] = 0U;
        expected_difference[index] = 0U;
    }
}


static void write_frame(
    hls::stream<tile_history_axis_word_t>& stream
)
{
    // 4픽셀씩 32비트 워드로 압축해서 넣는다 (byte0=첫 픽셀).
    for (
        unsigned int word_index = 0U;
        word_index < THD_PIXELS / 4U;
        ++word_index
    ) {
        const unsigned int base = word_index * 4U;

        tile_history_axis_word_t word;

        word.data = 0U;
        word.data.range(7, 0)   = frame_data[base + 0U];
        word.data.range(15, 8)  = frame_data[base + 1U];
        word.data.range(23, 16) = frame_data[base + 2U];
        word.data.range(31, 24) = frame_data[base + 3U];

        word.keep = 0xFU;
        word.strb = 0xFU;

        word.last =
            (
                word_index == (THD_PIXELS / 4U) - 1U
            )
            ? 1U
            : 0U;

        stream.write(word);
    }
}



static void write_map(
    hls::stream<tile_history_axis_word_t>& stream,
    const ap_uint<THD_TILE_COUNT>& active_map
)
{
    for (
        unsigned int word_index = 0U;
        word_index < THD_MAP_WORDS;
        ++word_index
    ) {
        tile_history_axis_word_t word;

        word.data = 0U;


        for (
            unsigned int bit_index = 0U;
            bit_index < 32U;
            ++bit_index
        ) {
            const unsigned int tile_index =
                word_index * 32U
                + bit_index;


            if (tile_index < THD_TILE_COUNT) {
                word.data[bit_index] =
                    active_map[tile_index];
            }
        }


        word.keep = 0xFU;
        word.strb = 0xFU;

        word.last =
            (
                word_index
                == THD_MAP_WORDS - 1U
            )
            ? 1U
            : 0U;

        stream.write(word);
    }
}


static int check_output(
    hls::stream<tile_history_axis_word_t>& stream,
    const char *test_name
)
{
    int errors = 0;
    unsigned int actual_motion_count = 0U;


    for (
        unsigned int index = 0U;
        index < THD_PIXELS;
        ++index
    ) {
        if (stream.empty()) {
            printf(
                "%s: output ended at pixel %u\n",
                test_name,
                index
            );

            return errors + 1;
        }


        const tile_history_axis_word_t word =
            stream.read();

        const unsigned int actual_motion =
                word.data[8]
                    ? 1U
                    : 0U;

        const unsigned int actual_difference =
            word.data.range(7, 0).to_uint();


        actual_motion_count +=
            actual_motion;


        if (
            actual_motion
            != expected_motion[index]
        ) {
            if (errors < 20) {
                printf(
                    "%s: pixel %u motion mismatch, "
                    "expected=%u, actual=%u\n",
                    test_name,
                    index,
                    expected_motion[index],
                    actual_motion
                );
            }

            ++errors;
        }


        if (
            actual_difference
            != expected_difference[index]
        ) {
            if (errors < 20) {
                printf(
                    "%s: pixel %u difference mismatch, "
                    "expected=%u, actual=%u\n",
                    test_name,
                    index,
                    expected_difference[index],
                    actual_difference
                );
            }

            ++errors;
        }


        const bool expected_last =
            index == THD_PIXELS - 1U;


        if (
            word.last.to_uint()
            != (expected_last ? 1U : 0U)
        ) {
            printf(
                "%s: pixel %u TLAST mismatch\n",
                test_name,
                index
            );

            ++errors;
        }


        if (
            word.keep.to_uint() != 0xFU
            || word.strb.to_uint() != 0xFU
        ) {
            printf(
                "%s: pixel %u KEEP/STRB mismatch\n",
                test_name,
                index
            );

            ++errors;
        }
    }


    if (!stream.empty()) {
        printf(
            "%s: unexpected extra output\n",
            test_name
        );

        ++errors;
    }


    printf(
        "%s: motion=%u, errors=%d\n",
        test_name,
        actual_motion_count,
        errors
    );

    return errors;
}


static int run_test(
    const char *test_name,
    const ap_uint<THD_TILE_COUNT>& next_map,
    uint8_t threshold,
    uint8_t reset_history,
    uint16_t expected_active_tiles,
    uint16_t expected_cold_tiles,
    uint8_t expected_overflow
)
{
    hls::stream<tile_history_axis_word_t>
        y_stream;

    hls::stream<tile_history_axis_word_t>
        map_stream;

    hls::stream<tile_history_axis_word_t>
        output_stream;


    uint16_t actual_active_tiles = 0U;
    uint16_t actual_cold_tiles = 0U;
    uint8_t actual_overflow = 0U;


    write_frame(y_stream);
    write_map(map_stream, next_map);


        axis_tile_history_diff(
        y_stream,
        map_stream,
        output_stream,
        threshold,
        reset_history,
        0U,   // channel_select: 기존 테스트는 전부 채널 0 기준으로 검증
        &actual_active_tiles,
        &actual_cold_tiles,
        &actual_overflow
    );



    int errors =
        check_output(
            output_stream,
            test_name
        );


    if (
        actual_active_tiles
        != expected_active_tiles
    ) {
        printf(
            "%s: active count mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_active_tiles,
            actual_active_tiles
        );

        ++errors;
    }


    if (
        actual_cold_tiles
        != expected_cold_tiles
    ) {
        printf(
            "%s: cold count mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_cold_tiles,
            actual_cold_tiles
        );

        ++errors;
    }


    if (
        actual_overflow
        != expected_overflow
    ) {
        printf(
            "%s: overflow mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_overflow,
            actual_overflow
        );

        ++errors;
    }


    printf(
        "%s: active=%u, cold=%u, "
        "overflow=%u\n",
        test_name,
        actual_active_tiles,
        actual_cold_tiles,
        actual_overflow
    );


    return errors;
}


int main()
{
    int total_errors = 0;

    // Option B Main History Diff 고정 기준값
    const uint8_t threshold = 10U;

    const unsigned int tile_a =
        4U * THD_TILE_COLS + 8U;

    const unsigned int tile_b =
        2U * THD_TILE_COLS + 3U;

    const unsigned int edge_tile =
        (THD_TILE_ROWS - 1U) * THD_TILE_COLS
        + (THD_TILE_COLS - 1U);


    ap_uint<THD_TILE_COUNT> empty_map = 0U;
    ap_uint<THD_TILE_COUNT> map_a = 0U;
    ap_uint<THD_TILE_COUNT> map_b = 0U;
    ap_uint<THD_TILE_COUNT> edge_map = 0U;
    ap_uint<THD_TILE_COUNT> all_map = 0U;


    map_a[tile_a] = 1U;
    map_b[tile_b] = 1U;
    edge_map[edge_tile] = 1U;


    for (
        unsigned int tile_index = 0U;
        tile_index < THD_TILE_COUNT;
        ++tile_index
    ) {
        all_map[tile_index] = 1U;
    }


    // 모든 픽셀 초기값
    fill_frame(100U);


    // ==================================================
    // TEST 1
    // Reset 프레임에는 Active Map이 없다.
    // map_a는 다음 프레임을 위해 저장한다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 1 - RESET AND MAP DELAY",
        map_a,
        threshold,
        1U,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 2
    // 이전 호출에서 저장한 map_a 적용.
    // Tile A가 처음 활성화되어 Cold 상태가 된다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 2 - COLD TILE A",
        map_a,
        threshold,
        0U,
        1U,
        1U,
        0U
    );


    const unsigned int change_y =
        4U * THD_TILE_HEIGHT + 1U;

    const unsigned int change_x =
        8U * THD_TILE_WIDTH + 2U;

    const unsigned int change_index =
        change_y * THD_WIDTH + change_x;


    // ==================================================
    // TEST 3
    // threshold 바로 아래: difference=9
    // raw difference는 9지만 motion은 0이어야 한다.
    // ==================================================
    clear_expected_output();

    frame_data[change_index] = 109U;
    expected_difference[change_index] = 9U;

    total_errors += run_test(
        "TEST 3 - BELOW THRESHOLD DIFF 9",
        map_a,
        threshold,
        0U,
        1U,
        0U,
        0U
    );


    // ==================================================
    // TEST 4
    // threshold와 동일: 109→119, difference=10
    // motion은 1이어야 한다.
    // ==================================================
    clear_expected_output();

    frame_data[change_index] = 119U;
    expected_difference[change_index] = 10U;
    expected_motion[change_index] = 1U;

    total_errors += run_test(
        "TEST 4 - EXACT THRESHOLD DIFF 10",
        map_a,
        threshold,
        0U,
        1U,
        0U,
        0U
    );


    // ==================================================
    // TEST 5
    // threshold보다 큼: 119→108, difference=11
    // motion은 1이어야 한다.
    // ==================================================
    clear_expected_output();

    frame_data[change_index] = 108U;
    expected_difference[change_index] = 11U;
    expected_motion[change_index] = 1U;

    total_errors += run_test(
        "TEST 5 - ABOVE THRESHOLD DIFF 11",
        map_a,
        threshold,
        0U,
        1U,
        0U,
        0U
    );


    // ==================================================
    // TEST 6
    // TEST 5와 동일한 프레임.
    // 차이가 없으므로 motion=0.
    // map_b는 다음 프레임을 위해 저장한다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 6 - IDENTICAL WARM TILE A",
        map_b,
        threshold,
        0U,
        1U,
        0U,
        0U
    );


    // ==================================================
    // TEST 7
    // 이전 호출의 map_b 적용.
    // Tile A slot은 반환되고 Tile B가 Cold 상태가 된다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 7 - SWITCH TO COLD TILE B",
        empty_map,
        threshold,
        0U,
        1U,
        1U,
        0U
    );


    // ==================================================
    // TEST 8
    // 마지막 경계 Tile 검증 준비.
    // Reset 후 edge_map을 다음 프레임용으로 저장한다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 8 - RESET BEFORE EDGE TILE",
        edge_map,
        threshold,
        1U,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 9
    // 마지막 Tile row=14, col=26이 Cold 상태가 된다.
    // 실제 유효 크기는 16×24이다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 9 - COLD EDGE TILE",
        edge_map,
        threshold,
        0U,
        1U,
        1U,
        0U
    );


    // ==================================================
    // TEST 10
    // 마지막 경계 Tile의 첫 행 16픽셀을 100→110 변경.
    // 16픽셀 모두 difference=10, motion=1이어야 한다.
    // ==================================================
    clear_expected_output();

    const unsigned int edge_y =
        (THD_TILE_ROWS - 1U) * THD_TILE_HEIGHT;

    const unsigned int edge_x =
        (THD_TILE_COLS - 1U) * THD_TILE_WIDTH;

    const unsigned int edge_width =
        THD_WIDTH - edge_x;


    for (
        unsigned int offset = 0U;
        offset < edge_width;
        ++offset
    ) {
        const unsigned int index =
            edge_y * THD_WIDTH
            + edge_x
            + offset;

        frame_data[index] = 110U;

        expected_difference[index] = 10U;
        expected_motion[index] = 1U;
    }


    total_errors += run_test(
        "TEST 10 - WARM EDGE TILE DIFF 10",
        edge_map,
        threshold,
        0U,
        1U,
        0U,
        0U
    );


    // ==================================================
    // TEST 11
    // Cache capacity 검증 준비.
    // Reset 후 all_map을 다음 프레임용으로 저장한다.
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 11 - RESET BEFORE CAPACITY",
        all_map,
        threshold,
        1U,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 12
    // 405개 Tile이 Active지만 Cache는 192개.
    //
    // Active=405
    // Cold=192
    // Overflow=1
    // ==================================================
    clear_expected_output();

    total_errors += run_test(
        "TEST 12 - CACHE CAPACITY 192",
        empty_map,
        threshold,
        0U,
        (uint16_t)THD_TILE_COUNT,
        (uint16_t)THD_CACHE_SLOTS,
        1U
    );


    printf("\n");

    printf(
        "Resolution: %u x %u\n",
        THD_WIDTH,
        THD_HEIGHT
    );

    printf(
        "Tile: %u x %u\n",
        THD_TILE_WIDTH,
        THD_TILE_HEIGHT
    );

    printf(
        "Tile grid: %u x %u = %u\n",
        THD_TILE_COLS,
        THD_TILE_ROWS,
        THD_TILE_COUNT
    );

    printf(
        "Cache slots: %u\n",
        THD_CACHE_SLOTS
    );

    printf(
        "History pixels: %u\n",
        THD_HISTORY_PIXELS
    );

    printf(
        "History bytes: %u\n",
        THD_HISTORY_PIXELS
    );

    printf(
        "Threshold: %u\n",
        threshold
    );

    printf(
        "Total comparison errors: %d\n",
        total_errors
    );


    if (total_errors == 0) {
        printf(
            "AXIS_TILE_HISTORY_DIFF_NO_LIF_TEST: PASS\n"
        );

        return 0;
    }


    printf(
        "AXIS_TILE_HISTORY_DIFF_NO_LIF_TEST: FAIL\n"
    );

    return 1;
}