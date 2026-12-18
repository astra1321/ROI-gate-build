#include "axis_tile_history_diff.h"


typedef ap_uint<THD_HISTORY_WORD_BITS>
    tile_history_word_t;


// --------------------------------------------------
// 64-bit packed History word에서 8-bit 픽셀 읽기
// --------------------------------------------------
static ap_uint<8> get_history_pixel(
    tile_history_word_t word,
    ap_uint<3> lane
)
{
#pragma HLS INLINE

    ap_uint<8> pixel = 0U;

    switch ((unsigned int)lane) {
    case 0U: pixel = word.range(7, 0); break;
    case 1U: pixel = word.range(15, 8); break;
    case 2U: pixel = word.range(23, 16); break;
    case 3U: pixel = word.range(31, 24); break;
    case 4U: pixel = word.range(39, 32); break;
    case 5U: pixel = word.range(47, 40); break;
    case 6U: pixel = word.range(55, 48); break;
    default: pixel = word.range(63, 56); break;
    }

    return pixel;
}


// --------------------------------------------------
// 64-bit packed History word에 8-bit 픽셀 쓰기
// --------------------------------------------------
static tile_history_word_t set_history_pixel(
    tile_history_word_t word,
    ap_uint<3> lane,
    ap_uint<8> pixel
)
{
#pragma HLS INLINE

    switch ((unsigned int)lane) {
    case 0U: word.range(7, 0) = pixel; break;
    case 1U: word.range(15, 8) = pixel; break;
    case 2U: word.range(23, 16) = pixel; break;
    case 3U: word.range(31, 24) = pixel; break;
    case 4U: word.range(39, 32) = pixel; break;
    case 5U: word.range(47, 40) = pixel; break;
    case 6U: word.range(55, 48) = pixel; break;
    default: word.range(63, 56) = pixel; break;
    }

    return word;
}


void axis_tile_history_diff(
    hls::stream<tile_history_axis_word_t>& y_axis,
    hls::stream<tile_history_axis_word_t>& map_axis,
    hls::stream<tile_history_axis_word_t>& diff_axis,

    uint8_t threshold,
    uint8_t reset_history,
    uint8_t channel_select,

    uint16_t *active_tile_count,
    uint16_t *cold_tile_count,
    uint8_t *cache_overflow
)
{
#pragma HLS INTERFACE axis port=y_axis
#pragma HLS INTERFACE axis port=map_axis
#pragma HLS INTERFACE axis port=diff_axis

#pragma HLS INTERFACE s_axilite \
    port=threshold bundle=control

#pragma HLS INTERFACE s_axilite \
    port=reset_history bundle=control

#pragma HLS INTERFACE s_axilite \
    port=channel_select bundle=control

#pragma HLS INTERFACE s_axilite \
    port=active_tile_count bundle=control

#pragma HLS INTERFACE s_axilite \
    port=cold_tile_count bundle=control

#pragma HLS INTERFACE s_axilite \
    port=cache_overflow bundle=control

#pragma HLS INTERFACE s_axilite \
    port=return bundle=control


    // 잘못된 값이 들어와도 하드웨어가 배열 밖을 건드리지 않도록 방어한다.
    ap_uint<8> ch =
        (channel_select < THD_NUM_CHANNELS)
            ? (ap_uint<8>)channel_select
            : (ap_uint<8>)0U;


    // --------------------------------------------------
    // Tile History Cache (채널별로 분리)
    //
    // 192 slots x 576 pixels x 8bit = 110,592 bytes
    // 8 pixels are packed into each 64-bit UltraRAM word.
    // 채널 4개분 = 기존의 4배 (URAM 여유 충분).
    // --------------------------------------------------
    static tile_history_word_t
        tile_history[THD_NUM_CHANNELS][THD_HISTORY_WORDS];

#pragma HLS BIND_STORAGE \
    variable=tile_history \
    type=ram_t2p \
    impl=uram


    // --------------------------------------------------
    // 각 타일이 사용하는 Cache slot (채널별로 분리)
    //
    // 0~191 : 유효 slot
    // 255   : Cache 없음
    // --------------------------------------------------
    static ap_uint<THD_SLOT_INDEX_BITS>
        tile_to_slot[THD_NUM_CHANNELS][THD_TILE_COUNT];

#pragma HLS BIND_STORAGE \
    variable=tile_to_slot \
    type=ram_1p \
    impl=lutram


    // Cache slot 사용 상태 (채널별로 분리)
    static ap_uint<THD_CACHE_SLOTS>
        slot_used[THD_NUM_CHANNELS];


    // 이전 프레임 끝에서 전달받은 Active Map (채널별로 분리)
    static ap_uint<THD_TILE_COUNT>
        delayed_active_map[THD_NUM_CHANNELS];


    // 현재 프레임에서 새로 할당된 Cold tile
    // (호출마다 새로 계산되므로 채널 배열 불필요)
    ap_uint<THD_TILE_COUNT>
        cold_map = 0U;


    uint16_t local_active_count = 0U;
    uint16_t local_cold_count = 0U;
    uint8_t local_cache_overflow = 0U;


    // --------------------------------------------------
    // Reset (이번 채널의 상태만 초기화한다)
    //
    // 큰 History UltraRAM 자체는 초기화하지 않는다.
    // Mapping과 slot 사용 상태를 제거하면
    // 이전 History 데이터에는 다시 접근하지 않는다.
    // --------------------------------------------------
    if (reset_history != 0U) {
        RESET_TILE_MAPPING:
        for (
            unsigned int tile_index = 0U;
            tile_index < THD_TILE_COUNT;
            ++tile_index
        ) {
            tile_to_slot[ch][tile_index] =
                THD_INVALID_SLOT;
        }

        slot_used[ch] = 0U;
        delayed_active_map[ch] = 0U;
    }


    // 이번 프레임에는 이전 프레임 끝에서 저장한 Map을 적용한다.
    const ap_uint<THD_TILE_COUNT>
        current_active_map =
            delayed_active_map[ch];


    // --------------------------------------------------
    // 비활성화된 Tile의 Cache slot 반환
    // --------------------------------------------------
    FREE_INACTIVE_TILES:
    for (
        unsigned int tile_index = 0U;
        tile_index < THD_TILE_COUNT;
        ++tile_index
    ) {
        if (current_active_map[tile_index] == 0U) {
            const ap_uint<THD_SLOT_INDEX_BITS> slot =
                tile_to_slot[ch][tile_index];


            if (slot < THD_CACHE_SLOTS) {
                slot_used[ch][slot] = 0U;

                tile_to_slot[ch][tile_index] =
                    THD_INVALID_SLOT;
            }
        }
    }


    // --------------------------------------------------
    // 새 Active Tile에 Cache slot 할당
    // --------------------------------------------------
    ALLOCATE_ACTIVE_TILES:
    for (
        unsigned int tile_index = 0U;
        tile_index < THD_TILE_COUNT;
        ++tile_index
    ) {
        if (current_active_map[tile_index] != 0U) {
            ++local_active_count;


            const ap_uint<THD_SLOT_INDEX_BITS>
                current_slot =
                    tile_to_slot[ch][tile_index];


            if (current_slot >= THD_CACHE_SLOTS) {
                bool slot_found = false;

                ap_uint<THD_SLOT_INDEX_BITS>
                    selected_slot =
                        THD_INVALID_SLOT;


                FIND_FREE_SLOT:
                for (
                    unsigned int slot = 0U;
                    slot < THD_CACHE_SLOTS;
                    ++slot
                ) {
                    if (
                        !slot_found
                        && slot_used[ch][slot] == 0U
                    ) {
                        selected_slot =
                            (ap_uint<THD_SLOT_INDEX_BITS>)slot;

                        slot_found = true;
                    }
                }


                if (slot_found) {
                    tile_to_slot[ch][tile_index] =
                        selected_slot;

                    slot_used[ch][selected_slot] = 1U;

                    cold_map[tile_index] = 1U;

                    ++local_cold_count;
                }
                else {
                    local_cache_overflow = 1U;

                    tile_to_slot[ch][tile_index] =
                        THD_INVALID_SLOT;
                }
            }
        }
    }


    // --------------------------------------------------
    // 640×360 전체 Raster Stream 처리
    //
    // Active + Warm:
    //   현재 픽셀과 History 픽셀의 절대 차이를 계산한다.
    //   difference >= threshold이면 Motion=1이다.
    //
    // Active + Cold:
    //   현재 픽셀을 History에 저장하고 Motion=0으로 출력한다.
    //
    // Inactive:
    //   Difference=0, Motion=0으로 출력한다.
    //
    // Main Pixel LIF는 사용하지 않는다.
    // --------------------------------------------------
    PROCESS_TILE_ROW:
    for (
        unsigned int tile_row = 0U;
        tile_row < THD_TILE_ROWS;
        ++tile_row
    ) {
        PROCESS_LOCAL_Y:
        for (
            unsigned int local_y = 0U;
            local_y < THD_TILE_HEIGHT;
            ++local_y
        ) {
            PROCESS_TILE_COLUMN:
            for (
                unsigned int tile_col = 0U;
                tile_col < THD_TILE_COLS;
                ++tile_col
            ) {
                const unsigned int tile_index =
                    tile_row * THD_TILE_COLS
                    + tile_col;


                // 640 / 24는 나머지가 16이므로
                // 마지막 타일 열은 16픽셀만 소비한다.
                const unsigned int tile_start_x =
                    tile_col * THD_TILE_WIDTH;

                const unsigned int remaining_width =
                    THD_WIDTH - tile_start_x;

                const unsigned int valid_tile_width =
                    (remaining_width < THD_TILE_WIDTH)
                        ? remaining_width
                        : THD_TILE_WIDTH;


                const ap_uint<THD_SLOT_INDEX_BITS> slot =
                    tile_to_slot[ch][tile_index];

                const bool tile_is_active =
                    (
                        current_active_map[tile_index]
                        != 0U
                    )
                    && (
                        slot < THD_CACHE_SLOTS
                    );

                const bool tile_is_cold =
                    cold_map[tile_index] != 0U;


                unsigned int slot_base = 0U;

                if (tile_is_active) {
                    slot_base =
                        (unsigned int)slot
                        * THD_TILE_PIXELS;
                }


                const unsigned int tile_row_offset =
                    local_y * THD_TILE_WIDTH;


                                // --------------------------------------------------
                // 한 History word는 연속된 8픽셀을 저장한다.
                //
                // 기존 코드는 픽셀마다 URAM read-modify-write를 수행해서
                // loop-carried dependence가 발생했고 II=2로 합성됐다.
                //
                // 수정 구조:
                //   lane 0: 64bit History word 1회 읽기
                //   lane 0~7: 로컬 레지스터에서 픽셀 처리
                //   lane 7: 갱신된 64bit word 1회 쓰기
                //
                // Tile 폭 24와 마지막 Tile 폭 16은 모두 8의 배수이므로
                // 각 History word는 항상 완전히 갱신된다.
                // --------------------------------------------------
                ap_uint<32> packed_y = 0U;
                ap_uint<1> packed_last = 0U;

                tile_history_word_t
                    cached_history_word = 0U;

                const unsigned int history_word_row_base =
                    tile_is_active
                        ? (
                            slot_base
                            + tile_row_offset
                          )
                          / THD_HISTORY_PACKED_PIXELS
                        : 0U;


                PROCESS_LOCAL_X:
                for (
                    unsigned int local_x = 0U;
                    local_x < valid_tile_width;
                    ++local_x
                ) {
#pragma HLS PIPELINE II=1

                    // 같은 루프의 이전 반복이 쓰는 주소와
                    // 다음 반복이 읽는 주소는 서로 다른 History word다.
                    //
                    // 한 word 내부의 8픽셀은 cached_history_word에서
                    // 처리하므로 URAM에 대한 실제 RAW dependency는 없다.
#pragma HLS DEPENDENCE \
    variable=tile_history \
    inter false


                    // 입력은 32bit당 Y 픽셀 4개가 들어 있다.
                    const ap_uint<2> input_lane =
                        (ap_uint<2>)(local_x & 0x3U);

                    if (input_lane == 0U) {
                        const tile_history_axis_word_t input_word =
                            y_axis.read();

                        packed_y = input_word.data;
                        packed_last = input_word.last;
                    }


                    ap_uint<8> current_pixel = 0U;

                    switch ((unsigned int)input_lane) {
                    case 0U:
                        current_pixel = packed_y.range(7, 0);
                        break;

                    case 1U:
                        current_pixel = packed_y.range(15, 8);
                        break;

                    case 2U:
                        current_pixel = packed_y.range(23, 16);
                        break;

                    default:
                        current_pixel = packed_y.range(31, 24);
                        break;
                    }


                    ap_uint<8> difference = 0U;
                    ap_uint<1> motion = 0U;


                    if (tile_is_active) {
                        const ap_uint<3> history_lane =
                            (ap_uint<3>)(
                                local_x
                                & (
                                    THD_HISTORY_PACKED_PIXELS
                                    - 1U
                                )
                            );

                        const unsigned int history_word_address =
                            history_word_row_base
                            + (
                                local_x
                                / THD_HISTORY_PACKED_PIXELS
                              );


                        // 8픽셀 묶음의 첫 픽셀에서만 URAM을 읽는다.
                        if (history_lane == 0U) {
                            cached_history_word =
                                tile_history[ch][
                                    history_word_address
                                ];
                        }


                        if (tile_is_cold) {
                            // 새로 할당된 slot에는 이전 프레임이 없다.
                            difference = 0U;
                            motion = 0U;
                        }
                        else {
                            const ap_uint<8> previous_pixel =
                                get_history_pixel(
                                    cached_history_word,
                                    history_lane
                                );


                            if (current_pixel >= previous_pixel) {
                                difference =
                                    current_pixel - previous_pixel;
                            }
                            else {
                                difference =
                                    previous_pixel - current_pixel;
                            }


                            motion =
                                (difference >= threshold)
                                    ? (ap_uint<1>)1U
                                    : (ap_uint<1>)0U;
                        }


                        // 현재 픽셀은 로컬 64bit 캐시에 먼저 반영한다.
                        cached_history_word =
                            set_history_pixel(
                                cached_history_word,
                                history_lane,
                                current_pixel
                            );


                        // 8번째 픽셀까지 갱신된 후에만 URAM에 쓴다.
                        if (
                            history_lane
                            == THD_HISTORY_PACKED_PIXELS - 1U
                        ) {
                            tile_history[ch][
                                history_word_address
                            ] = cached_history_word;
                        }
                    }


                    tile_history_axis_word_t output_word;

                    output_word.data = 0U;
                    output_word.data.range(7, 0) =
                        difference;
                    output_word.data[8] =
                        motion;

                    output_word.keep = 0xFU;
                    output_word.strb = 0xFU;

                    // 입력 TLAST는 패킹된 마지막 word에서 전달되며,
                    // 실제 마지막 픽셀인 lane 3에서만 출력한다.
                    output_word.last =
                        packed_last
                        && (input_lane == 3U);

                    diff_axis.write(output_word);
                }
            }
        }
    }


    // --------------------------------------------------
    // 현재 Scout Map을 프레임 끝에서 읽는다.
    //
    // 읽은 Map은 다음 고해상도 프레임에 적용된다.
    // 기존 구조의 한 프레임 Map 지연을 그대로 유지한다.
    // --------------------------------------------------
    ap_uint<THD_TILE_COUNT>
        next_active_map = 0U;


    READ_NEXT_MAP_WORD:
    for (
        unsigned int word_index = 0U;
        word_index < THD_MAP_WORDS;
        ++word_index
    ) {
        const tile_history_axis_word_t map_word =
            map_axis.read();


        READ_NEXT_MAP_BIT:
        for (
            unsigned int bit_index = 0U;
            bit_index < 32U;
            ++bit_index
        ) {
            const unsigned int tile_index =
                word_index * 32U
                + bit_index;


            if (tile_index < THD_TILE_COUNT) {
                next_active_map[tile_index] =
                    map_word.data[bit_index];
            }
        }
    }


    delayed_active_map[ch] =
        next_active_map;


    // AXI-Lite 상태 출력
    *active_tile_count =
        local_active_count;

    *cold_tile_count =
        local_cold_count;

    *cache_overflow =
        local_cache_overflow;
}
