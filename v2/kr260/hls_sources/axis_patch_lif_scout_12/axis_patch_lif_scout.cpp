#include "axis_patch_lif_scout.h"


typedef ap_uint<PLS_LOG_BITS>
    log_value_t;

typedef ap_uint<PLS_BACKGROUND_WORD_BITS>
    background_word_t;

typedef ap_uint<PLS_MEMBRANE_BITS>
    membrane_t;

typedef ap_uint<2>
    refractory_t;

typedef ap_uint<2>
    persistence_t;

typedef ap_uint<4>
    hold_t;

typedef ap_uint<20>
    patch_sum_t;


// --------------------------------------------------
// log(Y+1), unsigned Q3.13 LUT
// --------------------------------------------------
static const uint16_t log_lut[256] = {
    0U, 5678U, 9000U, 11357U, 13185U, 14678U, 15941U, 17035U,
    18000U, 18863U, 19644U, 20356U, 21012U, 21619U, 22184U, 22713U,
    23210U, 23678U, 24121U, 24541U, 24941U, 25322U, 25686U, 26035U,
    26369U, 26690U, 26999U, 27297U, 27585U, 27863U, 28131U, 28391U,
    28643U, 28888U, 29125U, 29356U, 29581U, 29799U, 30012U, 30219U,
    30422U, 30619U, 30812U, 31000U, 31184U, 31364U, 31540U, 31713U,
    31882U, 32047U, 32210U, 32369U, 32525U, 32678U, 32828U, 32976U,
    33121U, 33263U, 33403U, 33541U, 33676U, 33809U, 33941U, 34070U,
    34197U, 34322U, 34445U, 34566U, 34686U, 34804U, 34920U, 35034U,
    35147U, 35259U, 35369U, 35477U, 35584U, 35690U, 35795U, 35898U,
    35999U, 36100U, 36199U, 36297U, 36394U, 36490U, 36585U, 36678U,
    36771U, 36862U, 36953U, 37042U, 37131U, 37219U, 37305U, 37391U,
    37476U, 37560U, 37643U, 37726U, 37807U, 37888U, 37968U, 38047U,
    38125U, 38203U, 38280U, 38356U, 38432U, 38506U, 38580U, 38654U,
    38727U, 38799U, 38870U, 38941U, 39012U, 39081U, 39151U, 39219U,
    39287U, 39355U, 39421U, 39488U, 39554U, 39619U, 39684U, 39748U,
    39812U, 39875U, 39938U, 40000U, 40062U, 40123U, 40184U, 40244U,
    40304U, 40364U, 40423U, 40482U, 40540U, 40598U, 40656U, 40713U,
    40769U, 40826U, 40882U, 40937U, 40992U, 41047U, 41102U, 41156U,
    41209U, 41263U, 41316U, 41368U, 41421U, 41473U, 41524U, 41576U,
    41627U, 41678U, 41728U, 41778U, 41828U, 41877U, 41927U, 41976U,
    42024U, 42072U, 42121U, 42168U, 42216U, 42263U, 42310U, 42357U,
    42403U, 42449U, 42495U, 42541U, 42586U, 42631U, 42676U, 42721U,
    42765U, 42809U, 42853U, 42897U, 42940U, 42984U, 43027U, 43069U,
    43112U, 43154U, 43196U, 43238U, 43280U, 43321U, 43363U, 43404U,
    43445U, 43485U, 43526U, 43566U, 43606U, 43646U, 43686U, 43725U,
    43764U, 43804U, 43842U, 43881U, 43920U, 43958U, 43996U, 44034U,
    44072U, 44110U, 44147U, 44185U, 44222U, 44259U, 44296U, 44332U,
    44369U, 44405U, 44441U, 44477U, 44513U, 44549U, 44584U, 44620U,
    44655U, 44690U, 44725U, 44760U, 44794U, 44829U, 44863U, 44897U,
    44931U, 44965U, 44999U, 45033U, 45066U, 45100U, 45133U, 45166U,
    45199U, 45232U, 45265U, 45297U, 45330U, 45362U, 45394U, 45426U
};


// --------------------------------------------------
// Background packed word access
// --------------------------------------------------
static log_value_t get_background_value(
    background_word_t word,
    ap_uint<2> lane
)
{
#pragma HLS INLINE

    log_value_t value = 0U;

    switch ((unsigned int)lane) {
    case 0U: value = word.range(15, 0); break;
    case 1U: value = word.range(31, 16); break;
    case 2U: value = word.range(47, 32); break;
    default: value = word.range(63, 48); break;
    }

    return value;
}


static background_word_t set_background_value(
    background_word_t word,
    ap_uint<2> lane,
    log_value_t value
)
{
#pragma HLS INLINE

    switch ((unsigned int)lane) {
    case 0U: word.range(15, 0) = value; break;
    case 1U: word.range(31, 16) = value; break;
    case 2U: word.range(47, 32) = value; break;
    default: word.range(63, 48) = value; break;
    }

    return word;
}


// --------------------------------------------------
// Log luminance lookup
// --------------------------------------------------
static log_value_t get_log_luminance(
    ap_uint<8> pixel
)
{
#pragma HLS INLINE

    return (log_value_t)log_lut[pixel.to_uint()];
}


// --------------------------------------------------
// Background EMA
// --------------------------------------------------
static log_value_t update_background(
    log_value_t background,
    log_value_t current
)
{
#pragma HLS INLINE

    ap_int<18> delta =
        (ap_int<18>)current
        - (ap_int<18>)background;

    ap_int<26> scaled =
        (ap_int<26>)delta
        * (ap_int<8>)PLS_BACKGROUND_ALPHA_NUM;

    ap_int<18> step;

    if (scaled >= 0) {
        step =
            (
                scaled
                + (1 << (PLS_BACKGROUND_ALPHA_SHIFT - 1U))
            )
            >> PLS_BACKGROUND_ALPHA_SHIFT;
    }
    else {
        step =
            -(
                (
                    -scaled
                    + (1 << (PLS_BACKGROUND_ALPHA_SHIFT - 1U))
                )
                >> PLS_BACKGROUND_ALPHA_SHIFT
            );
    }

    ap_int<18> updated =
        (ap_int<18>)background + step;

    if (updated < 0) {
        updated = 0;
    }
    else if (updated > 65535) {
        updated = 65535;
    }

    return (log_value_t)updated;
}


// --------------------------------------------------
// Independent LIF channel
// --------------------------------------------------
static ap_uint<1> update_lif_channel(
    log_value_t input_value,
    ap_uint<8> leak_numerator,
    ap_uint<16> threshold,
    membrane_t& membrane,
    refractory_t& refractory
)
{
#pragma HLS INLINE

    membrane_t updated_membrane =
        membrane;

    if (refractory == 0U) {
        ap_uint<32> leak_product =
            (ap_uint<32>)membrane
            * (ap_uint<8>)leak_numerator;

        membrane_t decayed =
            (membrane_t)(
                (
                    leak_product
                    + (1U << (PLS_LEAK_SHIFT - 1U))
                )
                >> PLS_LEAK_SHIFT
            );

        ap_uint<PLS_MEMBRANE_BITS + 1U> accumulated =
            (ap_uint<PLS_MEMBRANE_BITS + 1U>)decayed
            + (ap_uint<PLS_MEMBRANE_BITS + 1U>)input_value;

        const ap_uint<PLS_MEMBRANE_BITS + 1U>
            maximum_membrane =
                (
                    (ap_uint<PLS_MEMBRANE_BITS + 1U>)1U
                    << PLS_MEMBRANE_BITS
                ) - 1U;

        if (accumulated > maximum_membrane) {
            updated_membrane =
                (membrane_t)maximum_membrane;
        }
        else {
            updated_membrane =
                (membrane_t)accumulated;
        }
    }

    const ap_uint<1> spike =
        (
            updated_membrane
            >= (membrane_t)threshold
        )
            ? 1U
            : 0U;

    if (spike != 0U) {
        updated_membrane -=
            (membrane_t)threshold;

        refractory =
            (refractory_t)PLS_REFRACTORY_FRAMES;
    }
    else if (refractory != 0U) {
        refractory -= 1U;
    }

    membrane =
        updated_membrane;

    return spike;
}


void axis_patch_lif_scout(
    hls::stream<patch_lif_axis_word_t>& s_axis,
    hls::stream<patch_lif_axis_word_t>& map_axis,

    uint16_t lif_threshold_q13,
    uint8_t reset_state,
    uint8_t channel_select,

    uint16_t *active_tile_count,
    uint16_t *spike_patch_count,
    uint8_t *flicker_detected
)
{
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=map_axis

#pragma HLS INTERFACE s_axilite \
    port=lif_threshold_q13 bundle=control

#pragma HLS INTERFACE s_axilite \
    port=reset_state bundle=control

#pragma HLS INTERFACE s_axilite \
    port=channel_select bundle=control

#pragma HLS INTERFACE s_axilite \
    port=active_tile_count bundle=control

#pragma HLS INTERFACE s_axilite \
    port=spike_patch_count bundle=control

#pragma HLS INTERFACE s_axilite \
    port=flicker_detected bundle=control

#pragma HLS INTERFACE s_axilite \
    port=return bundle=control


    // 잘못된 값이 들어와도 하드웨어가 배열 밖을 건드리지 않도록 방어한다.
    ap_uint<8> ch =
        (channel_select < PLS_NUM_CHANNELS)
            ? (ap_uint<8>)channel_select
            : (ap_uint<8>)0U;


    // 320×180 Background (채널별로 분리):
    // 14,400 × 64-bit packed URAM words × 4채널
    static background_word_t
        background[PLS_NUM_CHANNELS][PLS_BACKGROUND_WORDS];

#pragma HLS BIND_STORAGE \
    variable=background \
    type=ram_t2p \
    impl=uram


    static ap_uint<1>
        background_valid[PLS_NUM_CHANNELS];


    static membrane_t
        membrane_on_fast[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static membrane_t
        membrane_off_fast[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static membrane_t
        membrane_on_slow[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static membrane_t
        membrane_off_slow[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

#pragma HLS BIND_STORAGE variable=membrane_on_fast \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=membrane_off_fast \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=membrane_on_slow \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=membrane_off_slow \
    type=ram_s2p impl=lutram


    static refractory_t
        refractory_on_fast[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static refractory_t
        refractory_off_fast[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static refractory_t
        refractory_on_slow[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

    static refractory_t
        refractory_off_slow[PLS_NUM_CHANNELS][PLS_PATCH_COUNT];

#pragma HLS BIND_STORAGE variable=refractory_on_fast \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=refractory_off_fast \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=refractory_on_slow \
    type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=refractory_off_slow \
    type=ram_s2p impl=lutram


    static persistence_t
        persistence[PLS_NUM_CHANNELS][PLS_TILE_COUNT];

    static hold_t
        hold[PLS_NUM_CHANNELS][PLS_TILE_COUNT];

#pragma HLS BIND_STORAGE variable=persistence \
    type=ram_1p impl=lutram
#pragma HLS BIND_STORAGE variable=hold \
    type=ram_1p impl=lutram


    // 채널 구분 불필요 (호출마다 새로 계산되는 임시 스크래치)
    patch_sum_t
        partial_on_sum[PLS_PATCH_COLS];

    patch_sum_t
        partial_off_sum[PLS_PATCH_COLS];

#pragma HLS BIND_STORAGE variable=partial_on_sum \
    type=ram_1p impl=lutram
#pragma HLS BIND_STORAGE variable=partial_off_sum \
    type=ram_1p impl=lutram


    bool initialize_background =
        background_valid[ch] == 0U;


    if (reset_state != 0U) {
        background_valid[ch] = 0U;
        initialize_background = true;

        RESET_PATCH_STATE:
        for (
            unsigned int patch_index = 0U;
            patch_index < PLS_PATCH_COUNT;
            ++patch_index
        ) {
            membrane_on_fast[ch][patch_index] = 0U;
            membrane_off_fast[ch][patch_index] = 0U;
            membrane_on_slow[ch][patch_index] = 0U;
            membrane_off_slow[ch][patch_index] = 0U;

            refractory_on_fast[ch][patch_index] = 0U;
            refractory_off_fast[ch][patch_index] = 0U;
            refractory_on_slow[ch][patch_index] = 0U;
            refractory_off_slow[ch][patch_index] = 0U;
        }

        RESET_TILE_STATE:
        for (
            unsigned int tile_index = 0U;
            tile_index < PLS_TILE_COUNT;
            ++tile_index
        ) {
            persistence[ch][tile_index] = 0U;
            hold[ch][tile_index] = 0U;
        }
    }


    const ap_uint<16> effective_threshold =
        (
            lif_threshold_q13 == 0U
        )
            ? (ap_uint<16>)PLS_DEFAULT_THRESHOLD_Q13
            : (ap_uint<16>)lif_threshold_q13;


    ap_uint<PLS_TILE_COUNT>
        raw_tile_map = 0U;

    ap_uint<16> local_on_spike_count = 0U;
    ap_uint<16> local_off_spike_count = 0U;
    ap_uint<16> local_patch_spike_count = 0U;


    // Single raster loop: one input pixel is accepted every cycle.
    background_word_t cached_background_word = 0U;
    background_word_t next_background_word = 0U;
    patch_sum_t on_accumulator = 0U;
    patch_sum_t off_accumulator = 0U;

    PROCESS_FRAME:
    for (
        unsigned int pixel_index = 0U;
        pixel_index < PLS_PIXELS;
        ++pixel_index
    ) {
#pragma HLS PIPELINE II=1
#pragma HLS DEPENDENCE variable=background inter false
#pragma HLS DEPENDENCE variable=membrane_on_fast inter false
#pragma HLS DEPENDENCE variable=membrane_off_fast inter false
#pragma HLS DEPENDENCE variable=membrane_on_slow inter false
#pragma HLS DEPENDENCE variable=membrane_off_slow inter false
#pragma HLS DEPENDENCE variable=refractory_on_fast inter false
#pragma HLS DEPENDENCE variable=refractory_off_fast inter false
#pragma HLS DEPENDENCE variable=refractory_on_slow inter false
#pragma HLS DEPENDENCE variable=refractory_off_slow inter false

        const unsigned int image_y =
            pixel_index / PLS_WIDTH;

        const unsigned int image_x =
            pixel_index - image_y * PLS_WIDTH;

        const unsigned int patch_row =
            image_y / PLS_PATCH_HEIGHT;

        const unsigned int local_y =
            image_y & (PLS_PATCH_HEIGHT - 1U);

        const unsigned int patch_col =
            image_x / PLS_PATCH_WIDTH;

        const ap_uint<2> local_x =
            (ap_uint<2>)(
                image_x & (PLS_PATCH_WIDTH - 1U)
            );

        const unsigned int background_word_address =
            pixel_index / PLS_BACKGROUND_PACKED_VALUES;


        if (local_x == 0U) {
            cached_background_word =
                background[ch][background_word_address];

            next_background_word = 0U;

            on_accumulator =
                (local_y == 0U)
                    ? (patch_sum_t)0U
                    : partial_on_sum[patch_col];

            off_accumulator =
                (local_y == 0U)
                    ? (patch_sum_t)0U
                    : partial_off_sum[patch_col];
        }


        const patch_lif_axis_word_t input_word =
            s_axis.read();

        const ap_uint<8> pixel =
            input_word.data.range(7, 0);

        const log_value_t current_log =
            get_log_luminance(pixel);

        log_value_t updated_background =
            current_log;


        if (!initialize_background) {
            const log_value_t previous_background =
                get_background_value(
                    cached_background_word,
                    local_x
                );

            if (current_log >= previous_background) {
                on_accumulator +=
                    (patch_sum_t)(
                        current_log - previous_background
                    );
            }
            else {
                off_accumulator +=
                    (patch_sum_t)(
                        previous_background - current_log
                    );
            }

            updated_background =
                update_background(
                    previous_background,
                    current_log
                );
        }


        next_background_word =
            set_background_value(
                next_background_word,
                local_x,
                updated_background
            );


        if (local_x == PLS_PATCH_WIDTH - 1U) {
            background[ch][background_word_address] =
                next_background_word;

            partial_on_sum[patch_col] =
                on_accumulator;

            partial_off_sum[patch_col] =
                off_accumulator;


            if (local_y == PLS_PATCH_HEIGHT - 1U) {
                    const log_value_t on_input =
                        (log_value_t)(
                            (
                                on_accumulator
                                + PLS_PATCH_PIXELS / 2U
                            )
                            / PLS_PATCH_PIXELS
                        );

                    const log_value_t off_input =
                        (log_value_t)(
                            (
                                off_accumulator
                                + PLS_PATCH_PIXELS / 2U
                            )
                            / PLS_PATCH_PIXELS
                        );


                    const unsigned int patch_index =
                        patch_row * PLS_PATCH_COLS
                        + patch_col;


                    membrane_t on_fast_membrane =
                        membrane_on_fast[ch][patch_index];

                    membrane_t off_fast_membrane =
                        membrane_off_fast[ch][patch_index];

                    membrane_t on_slow_membrane =
                        membrane_on_slow[ch][patch_index];

                    membrane_t off_slow_membrane =
                        membrane_off_slow[ch][patch_index];


                    refractory_t on_fast_refractory =
                        refractory_on_fast[ch][patch_index];

                    refractory_t off_fast_refractory =
                        refractory_off_fast[ch][patch_index];

                    refractory_t on_slow_refractory =
                        refractory_on_slow[ch][patch_index];

                    refractory_t off_slow_refractory =
                        refractory_off_slow[ch][patch_index];


                    ap_uint<1> on_fast_spike = 0U;
                    ap_uint<1> off_fast_spike = 0U;
                    ap_uint<1> on_slow_spike = 0U;
                    ap_uint<1> off_slow_spike = 0U;


                    if (!initialize_background) {
                        on_fast_spike =
                            update_lif_channel(
                                on_input,
                                PLS_FAST_LEAK_NUM,
                                effective_threshold,
                                on_fast_membrane,
                                on_fast_refractory
                            );

                        off_fast_spike =
                            update_lif_channel(
                                off_input,
                                PLS_FAST_LEAK_NUM,
                                effective_threshold,
                                off_fast_membrane,
                                off_fast_refractory
                            );

                        on_slow_spike =
                            update_lif_channel(
                                on_input,
                                PLS_SLOW_LEAK_NUM,
                                effective_threshold,
                                on_slow_membrane,
                                on_slow_refractory
                            );

                        off_slow_spike =
                            update_lif_channel(
                                off_input,
                                PLS_SLOW_LEAK_NUM,
                                effective_threshold,
                                off_slow_membrane,
                                off_slow_refractory
                            );
                    }


                    membrane_on_fast[ch][patch_index] =
                        on_fast_membrane;

                    membrane_off_fast[ch][patch_index] =
                        off_fast_membrane;

                    membrane_on_slow[ch][patch_index] =
                        on_slow_membrane;

                    membrane_off_slow[ch][patch_index] =
                        off_slow_membrane;


                    refractory_on_fast[ch][patch_index] =
                        on_fast_refractory;

                    refractory_off_fast[ch][patch_index] =
                        off_fast_refractory;

                    refractory_on_slow[ch][patch_index] =
                        on_slow_refractory;

                    refractory_off_slow[ch][patch_index] =
                        off_slow_refractory;


                    const ap_uint<1> on_spike =
                        on_fast_spike
                        | on_slow_spike;

                    const ap_uint<1> off_spike =
                        off_fast_spike
                        | off_slow_spike;

                    const ap_uint<1> patch_spike =
                        on_spike | off_spike;


                    if (on_spike != 0U) {
                        ++local_on_spike_count;
                    }

                    if (off_spike != 0U) {
                        ++local_off_spike_count;
                    }

                    if (patch_spike != 0U) {
                        ++local_patch_spike_count;

                        const unsigned int tile_row =
                            patch_row
                            / (
                                PLS_TILE_HEIGHT
                                / PLS_PATCH_HEIGHT
                            );

                        const unsigned int tile_col =
                            patch_col
                            / (
                                PLS_TILE_WIDTH
                                / PLS_PATCH_WIDTH
                            );

                        const unsigned int tile_index =
                            tile_row * PLS_TILE_COLS
                            + tile_col;

                        raw_tile_map[tile_index] = 1U;
                    }
                }
            }
        }

    background_valid[ch] = 1U;


    const ap_uint<1> flicker =
        (
            (
                (ap_uint<32>)local_on_spike_count
                * 100U
            )
            >= (
                (ap_uint<32>)PLS_PATCH_COUNT
                * PLS_FLICKER_PERCENT
            )
        )
        || (
            (
                (ap_uint<32>)local_off_spike_count
                * 100U
            )
            >= (
                (ap_uint<32>)PLS_PATCH_COUNT
                * PLS_FLICKER_PERCENT
            )
        )
            ? 1U
            : 0U;


    ap_uint<PLS_TILE_COUNT>
        persistent_map = 0U;


    UPDATE_PERSISTENCE:
    for (
        unsigned int tile_index = 0U;
        tile_index < PLS_TILE_COUNT;
        ++tile_index
    ) {
        persistence_t value =
            persistence[ch][tile_index];

        if (raw_tile_map[tile_index] != 0U) {
            if (value < PLS_PERSISTENCE_FRAMES) {
                value += 1U;
            }
        }
        else {
            value = 0U;
        }

        persistence[ch][tile_index] =
            value;

        if (value >= PLS_PERSISTENCE_FRAMES) {
            persistent_map[tile_index] = 1U;
        }
    }


    ap_uint<PLS_TILE_COUNT>
        spatial_map = 0U;


    SPATIAL_FILTER:
    for (
        unsigned int tile_row = 0U;
        tile_row < PLS_TILE_ROWS;
        ++tile_row
    ) {
        for (
            unsigned int tile_col = 0U;
            tile_col < PLS_TILE_COLS;
            ++tile_col
        ) {
            const unsigned int tile_index =
                tile_row * PLS_TILE_COLS
                + tile_col;

            ap_uint<3> neighbor_count = 0U;

            if (tile_row > 0U) {
                neighbor_count +=
                    persistent_map[
                        tile_index - PLS_TILE_COLS
                    ];
            }

            if (tile_row + 1U < PLS_TILE_ROWS) {
                neighbor_count +=
                    persistent_map[
                        tile_index + PLS_TILE_COLS
                    ];
            }

            if (tile_col > 0U) {
                neighbor_count +=
                    persistent_map[
                        tile_index - 1U
                    ];
            }

            if (tile_col + 1U < PLS_TILE_COLS) {
                neighbor_count +=
                    persistent_map[
                        tile_index + 1U
                    ];
            }

            if (
                persistent_map[tile_index] != 0U
                && neighbor_count
                    >= PLS_SPATIAL_NEIGHBORS
            ) {
                spatial_map[tile_index] = 1U;
            }
        }
    }


    ap_uint<PLS_TILE_COUNT>
        selected_map = 0U;

    uint16_t local_active_tile_count = 0U;


    UPDATE_HOLD:
    for (
        unsigned int tile_index = 0U;
        tile_index < PLS_TILE_COUNT;
        ++tile_index
    ) {
        const ap_uint<1> confirmed =
            (
                flicker == 0U
                && spatial_map[tile_index] != 0U
            )
                ? 1U
                : 0U;

        hold_t hold_value =
            hold[ch][tile_index];

        if (confirmed != 0U) {
            hold_value =
                (hold_t)PLS_TILE_HOLD_FRAMES;
        }
        else if (hold_value != 0U) {
            hold_value -= 1U;
        }

        hold[ch][tile_index] =
            hold_value;

        if (hold_value != 0U) {
            selected_map[tile_index] = 1U;
            ++local_active_tile_count;
        }
    }


    WRITE_MAP:
    for (
        unsigned int word_index = 0U;
        word_index < PLS_MAP_WORDS;
        ++word_index
    ) {
        patch_lif_axis_word_t output_word;

        output_word.data = 0U;

        WRITE_MAP_BITS:
        for (
            unsigned int bit_index = 0U;
            bit_index < PLS_MAP_WORD_BITS;
            ++bit_index
        ) {
            const unsigned int tile_index =
                word_index * PLS_MAP_WORD_BITS
                + bit_index;

            if (tile_index < PLS_TILE_COUNT) {
                output_word.data[bit_index] =
                    selected_map[tile_index];
            }
        }

        output_word.keep = 0xFU;
        output_word.strb = 0xFU;

        output_word.last =
            (
                word_index == PLS_MAP_WORDS - 1U
            )
                ? 1U
                : 0U;

        map_axis.write(output_word);
    }


    *active_tile_count =
        local_active_tile_count;

    *spike_patch_count =
        local_patch_spike_count;

    *flicker_detected =
        (uint8_t)flicker;
}
