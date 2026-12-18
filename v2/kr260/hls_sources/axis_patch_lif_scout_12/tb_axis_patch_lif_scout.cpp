#include <stdint.h>
#include <stdio.h>

#include "axis_patch_lif_scout.h"


static uint8_t frame_data[PLS_PIXELS];


// --------------------------------------------------
// 전체 프레임 초기화
// --------------------------------------------------
static void fill_frame(
    uint8_t value
)
{
    for (
        unsigned int index = 0U;
        index < PLS_PIXELS;
        ++index
    ) {
        frame_data[index] = value;
    }
}


// --------------------------------------------------
// 4×4 Patch 값 설정
// --------------------------------------------------
static void fill_patch(
    unsigned int patch_row,
    unsigned int patch_col,
    uint8_t value
)
{
    const unsigned int start_y =
        patch_row * PLS_PATCH_HEIGHT;

    const unsigned int start_x =
        patch_col * PLS_PATCH_WIDTH;


    for (
        unsigned int local_y = 0U;
        local_y < PLS_PATCH_HEIGHT;
        ++local_y
    ) {
        for (
            unsigned int local_x = 0U;
            local_x < PLS_PATCH_WIDTH;
            ++local_x
        ) {
            const unsigned int image_y =
                start_y + local_y;

            const unsigned int image_x =
                start_x + local_x;

            const unsigned int index =
                image_y * PLS_WIDTH + image_x;

            frame_data[index] = value;
        }
    }
}


// --------------------------------------------------
// Scout AXIS 입력 생성
// --------------------------------------------------
static void write_frame(
    hls::stream<patch_lif_axis_word_t>& stream
)
{
    for (
        unsigned int index = 0U;
        index < PLS_PIXELS;
        ++index
    ) {
        patch_lif_axis_word_t word;

        word.data = 0U;
        word.data.range(7, 0) =
            frame_data[index];

        word.keep = 0xFU;
        word.strb = 0xFU;

        word.last =
            (
                index == PLS_PIXELS - 1U
            )
                ? 1U
                : 0U;

        stream.write(word);
    }
}


// --------------------------------------------------
// 13-word 출력 Map 검사
// --------------------------------------------------
static int check_map(
    hls::stream<patch_lif_axis_word_t>& stream,
    const ap_uint<PLS_TILE_COUNT>& expected_map,
    const char *test_name
)
{
    int errors = 0;

    ap_uint<PLS_TILE_COUNT>
        actual_map = 0U;


    for (
        unsigned int word_index = 0U;
        word_index < PLS_MAP_WORDS;
        ++word_index
    ) {
        if (stream.empty()) {
            printf(
                "%s: output ended at word %u\n",
                test_name,
                word_index
            );

            return errors + 1;
        }


        const patch_lif_axis_word_t word =
            stream.read();


        const bool expected_last =
            word_index == PLS_MAP_WORDS - 1U;


        if (
            word.last.to_uint()
            != (expected_last ? 1U : 0U)
        ) {
            printf(
                "%s: word %u TLAST mismatch\n",
                test_name,
                word_index
            );

            ++errors;
        }


        if (
            word.keep.to_uint() != 0xFU
            || word.strb.to_uint() != 0xFU
        ) {
            printf(
                "%s: word %u KEEP/STRB mismatch\n",
                test_name,
                word_index
            );

            ++errors;
        }


        for (
            unsigned int bit_index = 0U;
            bit_index < PLS_MAP_WORD_BITS;
            ++bit_index
        ) {
            const unsigned int tile_index =
                word_index * PLS_MAP_WORD_BITS
                + bit_index;


            if (tile_index < PLS_TILE_COUNT) {
                actual_map[tile_index] =
                    word.data[bit_index];
            }
            else if (word.data[bit_index] != 0U) {
                printf(
                    "%s: unused map bit %u is not zero\n",
                    test_name,
                    tile_index
                );

                ++errors;
            }
        }
    }


    if (!stream.empty()) {
        printf(
            "%s: unexpected extra map output\n",
            test_name
        );

        ++errors;
    }


    for (
        unsigned int tile_index = 0U;
        tile_index < PLS_TILE_COUNT;
        ++tile_index
    ) {
        if (
            actual_map[tile_index]
            != expected_map[tile_index]
        ) {
            if (errors < 20) {
                printf(
                    "%s: tile %u mismatch, "
                    "expected=%u, actual=%u\n",
                    test_name,
                    tile_index,
                    expected_map[tile_index]
                        ? 1U : 0U,
                    actual_map[tile_index]
                        ? 1U : 0U
                );
            }

            ++errors;
        }
    }


    return errors;
}


// --------------------------------------------------
// 한 프레임 실행
// --------------------------------------------------
static int run_test(
    const char *test_name,
    uint16_t threshold_q13,
    uint8_t reset_state,

    const ap_uint<PLS_TILE_COUNT>& expected_map,
    uint16_t expected_active_tiles,
    uint16_t expected_spike_patches,
    uint8_t expected_flicker
)
{
    hls::stream<patch_lif_axis_word_t>
        input_stream;

    hls::stream<patch_lif_axis_word_t>
        map_stream;


    uint16_t actual_active_tiles = 0U;
    uint16_t actual_spike_patches = 0U;
    uint8_t actual_flicker = 0U;


    write_frame(input_stream);


        axis_patch_lif_scout(
        input_stream,
        map_stream,

        threshold_q13,
        reset_state,
        0U,   // channel_select: 기존 테스트는 전부 채널 0 기준으로 검증

        &actual_active_tiles,
        &actual_spike_patches,
        &actual_flicker
    );



    int errors =
        check_map(
            map_stream,
            expected_map,
            test_name
        );


    if (!input_stream.empty()) {
        printf(
            "%s: input stream was not fully consumed\n",
            test_name
        );

        ++errors;
    }


    if (
        actual_active_tiles
        != expected_active_tiles
    ) {
        printf(
            "%s: active tile mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_active_tiles,
            actual_active_tiles
        );

        ++errors;
    }


    if (
        actual_spike_patches
        != expected_spike_patches
    ) {
        printf(
            "%s: spike patch mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_spike_patches,
            actual_spike_patches
        );

        ++errors;
    }


    if (
        actual_flicker
        != expected_flicker
    ) {
        printf(
            "%s: flicker mismatch, "
            "expected=%u, actual=%u\n",
            test_name,
            expected_flicker,
            actual_flicker
        );

        ++errors;
    }


    printf(
        "%s: active=%u, spikes=%u, "
        "flicker=%u, errors=%d\n",
        test_name,
        actual_active_tiles,
        actual_spike_patches,
        actual_flicker,
        errors
    );


    return errors;
}


int main()
{
    int total_errors = 0;

    const uint16_t normal_threshold =
        PLS_DEFAULT_THRESHOLD_Q13;

    // Hold 검사 중 새로운 spike를 방지하기 위한 높은 threshold
    const uint16_t blocked_threshold =
        65535U;


    ap_uint<PLS_TILE_COUNT>
        empty_map = 0U;

    ap_uint<PLS_TILE_COUNT>
        adjacent_map = 0U;

    ap_uint<PLS_TILE_COUNT>
        edge_map = 0U;


    // 일반 영역의 인접한 두 tile
    const unsigned int tile_row = 4U;
    const unsigned int tile_col_a = 8U;
    const unsigned int tile_col_b = 9U;

    const unsigned int tile_a =
        tile_row * PLS_TILE_COLS
        + tile_col_a;

    const unsigned int tile_b =
        tile_row * PLS_TILE_COLS
        + tile_col_b;

    adjacent_map[tile_a] = 1U;
    adjacent_map[tile_b] = 1U;


    // Tile 하나는 3×3 patch.
    const unsigned int patch_row =
        tile_row
        * (
            PLS_TILE_HEIGHT
            / PLS_PATCH_HEIGHT
        );

    const unsigned int patch_col_a =
        tile_col_a
        * (
            PLS_TILE_WIDTH
            / PLS_PATCH_WIDTH
        );

    const unsigned int patch_col_b =
        tile_col_b
        * (
            PLS_TILE_WIDTH
            / PLS_PATCH_WIDTH
        );


    // ==================================================
    // TEST 1
    // Reset + Background 초기화
    // ==================================================
    fill_frame(100U);

    total_errors += run_test(
        "TEST 1 - RESET AND BACKGROUND INIT",
        normal_threshold,
        1U,
        empty_map,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 2
    // 동일 프레임에서는 spike가 없어야 한다.
    // ==================================================
    total_errors += run_test(
        "TEST 2 - IDENTICAL BACKGROUND",
        normal_threshold,
        0U,
        empty_map,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 3
    // 인접한 두 Tile에서 각각 Patch 하나를 변화시킨다.
    //
    // Patch spike는 발생하지만 Persistence가 1이므로
    // 아직 Tile Map은 출력되지 않는다.
    // ==================================================
    fill_patch(
        patch_row,
        patch_col_a,
        255U
    );

    fill_patch(
        patch_row,
        patch_col_b,
        255U
    );

    total_errors += run_test(
        "TEST 3 - FIRST ADJACENT PATCH EVENT",
        normal_threshold,
        0U,
        empty_map,
        0U,
        2U,
        0U
    );


    // ==================================================
    // TEST 4
    // 두 번째 연속 Patch event.
    //
    // Persistence=2 충족.
    // 두 Tile이 서로 4-neighbor이므로 Spatial filter 통과.
    // Hold=12로 설정되어 두 Tile이 출력된다.
    // ==================================================
    total_errors += run_test(
        "TEST 4 - PERSISTENCE AND SPATIAL PASS",
        normal_threshold,
        0U,
        adjacent_map,
        2U,
        2U,
        0U
    );


    // ==================================================
    // TEST 5
    // 새 spike를 차단하고 Hold 감소 검사.
    //
    // Hold 12에서 첫 번째 비활성 프레임 후 11이므로
    // 두 Tile은 계속 출력되어야 한다.
    // ==================================================
    total_errors += run_test(
        "TEST 5 - HOLD FRAME 1",
        blocked_threshold,
        0U,
        adjacent_map,
        2U,
        0U,
        0U
    );


    // Hold frame 2~11
    for (
        unsigned int hold_frame = 2U;
        hold_frame <= 11U;
        ++hold_frame
    ) {
        char test_name[64];

        snprintf(
            test_name,
            sizeof(test_name),
            "TEST 5 - HOLD FRAME %u",
            hold_frame
        );


        total_errors += run_test(
            test_name,
            blocked_threshold,
            0U,
            adjacent_map,
            2U,
            0U,
            0U
        );
    }


    // ==================================================
    // TEST 6
    // 12번째 비활성 프레임에서 Hold가 0이 된다.
    // ==================================================
    total_errors += run_test(
        "TEST 6 - HOLD EXPIRED",
        blocked_threshold,
        0U,
        empty_map,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 7
    // Flicker 검사 준비를 위해 상태와 Background reset.
    // ==================================================
    fill_frame(100U);

    total_errors += run_test(
        "TEST 7 - RESET BEFORE FLICKER",
        normal_threshold,
        1U,
        empty_map,
        0U,
        0U,
        0U
    );


    // ==================================================
    // TEST 8
    // 화면 전체 100→255 변화.
    //
    // 3600개 Patch 모두 ON spike.
    // ON ratio=100%이므로 Global Flicker=1.
    // 출력 Tile Map은 비어 있어야 한다.
    // ==================================================
    fill_frame(255U);

    total_errors += run_test(
        "TEST 8 - GLOBAL ON FLICKER",
        normal_threshold,
        0U,
        empty_map,
        0U,
        (uint16_t)PLS_PATCH_COUNT,
        1U
    );


    // ==================================================
    // TEST 9
    // 마지막 경계 Tile 검사 준비.
    // ==================================================
    fill_frame(100U);

    total_errors += run_test(
        "TEST 9 - RESET BEFORE EDGE TILE",
        normal_threshold,
        1U,
        empty_map,
        0U,
        0U,
        0U
    );


    const unsigned int edge_tile_row =
        PLS_TILE_ROWS - 1U;

    const unsigned int edge_tile_col_a =
        PLS_TILE_COLS - 2U;

    const unsigned int edge_tile_col_b =
        PLS_TILE_COLS - 1U;


    const unsigned int edge_tile_a =
        edge_tile_row * PLS_TILE_COLS
        + edge_tile_col_a;

    const unsigned int edge_tile_b =
        edge_tile_row * PLS_TILE_COLS
        + edge_tile_col_b;


    edge_map[edge_tile_a] = 1U;
    edge_map[edge_tile_b] = 1U;


    const unsigned int edge_patch_row =
        edge_tile_row
        * (
            PLS_TILE_HEIGHT
            / PLS_PATCH_HEIGHT
        );

    const unsigned int edge_patch_col_a =
        edge_tile_col_a
        * (
            PLS_TILE_WIDTH
            / PLS_PATCH_WIDTH
        );

    // 마지막 Scout tile은 8픽셀 폭이므로
    // patch column 78과 79만 포함한다.
    const unsigned int edge_patch_col_b =
        78U;


    // ==================================================
    // TEST 10
    // 인접한 마지막 두 Tile에 첫 번째 Patch event.
    // Persistence가 1이므로 아직 출력하지 않는다.
    // ==================================================
    fill_patch(
        edge_patch_row,
        edge_patch_col_a,
        255U
    );

    fill_patch(
        edge_patch_row,
        edge_patch_col_b,
        255U
    );

    total_errors += run_test(
        "TEST 10 - FIRST EDGE PATCH EVENT",
        normal_threshold,
        0U,
        empty_map,
        0U,
        2U,
        0U
    );


    // ==================================================
    // TEST 11
    // 두 번째 Edge event.
    // Persistence와 Spatial filter를 통과해야 한다.
    // ==================================================
    total_errors += run_test(
        "TEST 11 - EDGE TILE SELECTED",
        normal_threshold,
        0U,
        edge_map,
        2U,
        2U,
        0U
    );


    printf("\n");

    printf(
        "Scout resolution: %u x %u\n",
        PLS_WIDTH,
        PLS_HEIGHT
    );

    printf(
        "Patch: %u x %u\n",
        PLS_PATCH_WIDTH,
        PLS_PATCH_HEIGHT
    );

    printf(
        "Patch grid: %u x %u = %u\n",
        PLS_PATCH_COLS,
        PLS_PATCH_ROWS,
        PLS_PATCH_COUNT
    );

    printf(
        "Tile: %u x %u\n",
        PLS_TILE_WIDTH,
        PLS_TILE_HEIGHT
    );

    printf(
        "Tile grid: %u x %u = %u\n",
        PLS_TILE_COLS,
        PLS_TILE_ROWS,
        PLS_TILE_COUNT
    );

    printf(
        "Map output words: %u\n",
        PLS_MAP_WORDS
    );

    printf(
        "Default threshold Q3.13: %u\n",
        PLS_DEFAULT_THRESHOLD_Q13
    );

    printf(
        "Total comparison errors: %d\n",
        total_errors
    );


    if (total_errors == 0) {
        printf(
            "AXIS_PATCH_LIF_SCOUT_TEST: PASS\n"
        );

        return 0;
    }


    printf(
        "AXIS_PATCH_LIF_SCOUT_TEST: FAIL\n"
    );

    return 1;
}