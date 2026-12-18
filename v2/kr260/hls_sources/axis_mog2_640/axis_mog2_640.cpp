#include "axis_mog2_640.h"


typedef ap_uint<MOG2_MEAN_BITS>
    mog2_mean_t;

typedef ap_uint<MOG2_VARIANCE_BITS>
    mog2_variance_t;

typedef ap_uint<MOG2_WEIGHT_BITS>
    mog2_weight_t;


struct gaussian_component_t {
    mog2_mean_t mean;
    mog2_variance_t variance;
    mog2_weight_t weight;
};


// --------------------------------------------------
// State packing
// --------------------------------------------------
// [15:0]   mean 0
// [31:16]  variance 0
// [47:32]  weight 0
// [63:48]  mean 1
// [79:64]  variance 1
// [95:80]  weight 1
// [127:96] reserved
// --------------------------------------------------
static void unpack_state(
    mog2_state_word_t word,
    gaussian_component_t& component_0,
    gaussian_component_t& component_1
)
{
#pragma HLS INLINE

    component_0.mean = word.range(15, 0);
    component_0.variance = word.range(31, 16);
    component_0.weight = word.range(47, 32);

    component_1.mean = word.range(63, 48);
    component_1.variance = word.range(79, 64);
    component_1.weight = word.range(95, 80);
}


static mog2_state_word_t pack_state(
    const gaussian_component_t& component_0,
    const gaussian_component_t& component_1
)
{
#pragma HLS INLINE

    mog2_state_word_t word = 0U;

    word.range(15, 0) = component_0.mean;
    word.range(31, 16) = component_0.variance;
    word.range(47, 32) = component_0.weight;

    word.range(63, 48) = component_1.mean;
    word.range(79, 64) = component_1.variance;
    word.range(95, 80) = component_1.weight;

    return word;
}


// --------------------------------------------------
// Packed input word access (4 pixels per 32-bit AXI word)
// --------------------------------------------------
static ap_uint<8> get_packed_pixel(
    ap_uint<32> word,
    ap_uint<2> lane
)
{
#pragma HLS INLINE

    switch ((unsigned int)lane) {
    case 0U: return word.range(7, 0);
    case 1U: return word.range(15, 8);
    case 2U: return word.range(23, 16);
    default: return word.range(31, 24);
    }
}


// --------------------------------------------------
// Parameter helpers
// --------------------------------------------------
static mog2_weight_t effective_learning_rate(
    uint16_t learning_rate_q16
)
{
#pragma HLS INLINE

    return (
        learning_rate_q16 == 0U
    )
        ? (mog2_weight_t)MOG2_DEFAULT_LEARNING_RATE_Q16
        : (mog2_weight_t)learning_rate_q16;
}


static ap_uint<8> effective_var_threshold(
    uint8_t var_threshold
)
{
#pragma HLS INLINE

    return (
        var_threshold == 0U
    )
        ? (ap_uint<8>)MOG2_DEFAULT_VAR_THRESHOLD
        : (ap_uint<8>)var_threshold;
}


static mog2_weight_t effective_background_ratio(
    uint16_t background_ratio_q16
)
{
#pragma HLS INLINE

    return (
        background_ratio_q16 == 0U
    )
        ? (mog2_weight_t)MOG2_DEFAULT_BACKGROUND_RATIO_Q16
        : (mog2_weight_t)background_ratio_q16;
}


// --------------------------------------------------
// Gaussian helpers
// --------------------------------------------------
static ap_uint<8> mean_to_pixel(
    mog2_mean_t mean
)
{
#pragma HLS INLINE

    ap_uint<17> rounded =
        (ap_uint<17>)mean + 128U;

    ap_uint<9> value =
        (ap_uint<9>)(rounded >> 8U);

    return (
        value > 255U
    )
        ? (ap_uint<8>)255U
        : (ap_uint<8>)value;
}


static ap_uint<8> absolute_pixel_difference(
    ap_uint<8> pixel,
    mog2_mean_t mean
)
{
#pragma HLS INLINE

    const ap_uint<8> mean_pixel =
        mean_to_pixel(mean);

    return (
        pixel >= mean_pixel
    )
        ? (ap_uint<8>)(pixel - mean_pixel)
        : (ap_uint<8>)(mean_pixel - pixel);
}


static ap_uint<1> gaussian_matches(
    ap_uint<8> pixel,
    const gaussian_component_t& component,
    ap_uint<8> var_threshold
)
{
#pragma HLS INLINE

    if (component.weight == 0U) {
        return 0U;
    }

    const ap_uint<8> difference =
        absolute_pixel_difference(
            pixel,
            component.mean
        );

    const ap_uint<16> difference_squared =
        (ap_uint<16>)difference
        * (ap_uint<16>)difference;

    // difference^2 <= threshold * variance
    // variance is Q8.8, therefore the left side is shifted by 8.
    const ap_uint<32> left_side =
        (ap_uint<32>)difference_squared << 8U;

    const ap_uint<32> right_side =
        (ap_uint<32>)var_threshold
        * (ap_uint<32>)component.variance;

    return (
        left_side <= right_side
    )
        ? (ap_uint<1>)1U
        : (ap_uint<1>)0U;
}


static mog2_mean_t update_mean(
    mog2_mean_t mean,
    ap_uint<8> pixel,
    mog2_weight_t learning_rate
)
{
#pragma HLS INLINE

    const ap_int<18> current_q8 =
        (ap_int<18>)pixel << 8U;

    const ap_int<18> delta =
        current_q8 - (ap_int<18>)mean;

    const ap_int<35> scaled =
        (ap_int<35>)delta
        * (ap_int<17>)learning_rate;

    ap_int<19> step;

    if (scaled >= 0) {
        step =
            (ap_int<19>)(
                (
                    scaled
                    + (1 << 15)
                )
                >> 16U
            );
    }
    else {
        step =
            (ap_int<19>)(
                -(
                    (
                        -scaled
                        + (1 << 15)
                    )
                    >> 16U
                )
            );
    }

    ap_int<19> updated =
        (ap_int<19>)mean + step;

    if (updated < 0) {
        updated = 0;
    }
    else if (updated > 65535) {
        updated = 65535;
    }

    return (mog2_mean_t)updated;
}


static mog2_variance_t update_variance(
    mog2_variance_t variance,
    ap_uint<8> pixel,
    mog2_mean_t previous_mean,
    mog2_weight_t learning_rate
)
{
#pragma HLS INLINE

    const ap_uint<8> difference =
        absolute_pixel_difference(
            pixel,
            previous_mean
        );

    const ap_uint<16> difference_squared =
        (ap_uint<16>)difference
        * (ap_uint<16>)difference;

    const ap_uint<25> sample_variance_q8 =
        (ap_uint<25>)difference_squared << 8U;

    const ap_int<27> delta =
        (ap_int<27>)sample_variance_q8
        - (ap_int<27>)variance;

    const ap_int<44> scaled =
        (ap_int<44>)delta
        * (ap_int<17>)learning_rate;

    ap_int<28> step;

    if (scaled >= 0) {
        step =
            (ap_int<28>)(
                (
                    scaled
                    + (1 << 15)
                )
                >> 16U
            );
    }
    else {
        step =
            (ap_int<28>)(
                -(
                    (
                        -scaled
                        + (1 << 15)
                    )
                    >> 16U
                )
            );
    }

    ap_int<28> updated =
        (ap_int<28>)variance + step;

    if (updated < (ap_int<28>)MOG2_MIN_VARIANCE_Q8) {
        updated = MOG2_MIN_VARIANCE_Q8;
    }
    else if (updated > (ap_int<28>)MOG2_MAX_VARIANCE_Q8) {
        updated = MOG2_MAX_VARIANCE_Q8;
    }

    return (mog2_variance_t)updated;
}


static mog2_weight_t increase_weight(
    mog2_weight_t weight,
    mog2_weight_t learning_rate
)
{
#pragma HLS INLINE

    const ap_uint<17> distance_to_one =
        65535U - (ap_uint<17>)weight;

    const ap_uint<34> product =
        (ap_uint<34>)learning_rate
        * distance_to_one;

    const ap_uint<17> step =
        (ap_uint<17>)(
            (
                product
                + (1U << 15)
            )
            >> 16U
        );

    ap_uint<17> updated =
        (ap_uint<17>)weight + step;

    if (updated > 65535U) {
        updated = 65535U;
    }

    return (mog2_weight_t)updated;
}


static mog2_weight_t decrease_weight(
    mog2_weight_t weight,
    mog2_weight_t learning_rate
)
{
#pragma HLS INLINE

    const ap_uint<32> product =
        (ap_uint<32>)learning_rate
        * (ap_uint<32>)weight;

    const ap_uint<17> step =
        (ap_uint<17>)(
            (
                product
                + (1U << 15)
            )
            >> 16U
        );

    return (
        step >= weight
    )
        ? (mog2_weight_t)0U
        : (mog2_weight_t)(weight - step);
}


static gaussian_component_t make_component(
    ap_uint<8> pixel,
    mog2_weight_t weight
)
{
#pragma HLS INLINE

    gaussian_component_t component;

    component.mean =
        (mog2_mean_t)pixel << 8U;

    component.variance =
        (mog2_variance_t)MOG2_INITIAL_VARIANCE_Q8;

    component.weight = weight;

    return component;
}


// Each frame transfers exactly MOG2_PIXELS tokens on both state FIFOs.
// On reset, emit dummy old-state tokens without reading uninitialized DDR.
static void load_model(
    const mog2_state_word_t *model_state,
    ap_uint<1> initialize_model,
    hls::stream<mog2_state_word_t>& previous_states)
{
#pragma HLS INLINE off
    LOAD_MODEL:
    for (unsigned int i = 0; i < MOG2_PIXELS; ++i) {
#pragma HLS PIPELINE II=1
        mog2_state_word_t state = 0;
        if (initialize_model == 0U) state = model_state[i];
        previous_states.write(state);
    }
}

static void compute_model(
    hls::stream<mog2_axis_word_t>& s_axis,
    hls::stream<mog2_axis_word_t>& mask_axis,
    hls::stream<mog2_state_word_t>& previous_states,
    hls::stream<mog2_state_word_t>& updated_states,
    ap_uint<1> initialize_model,
    ap_uint<1> suppress_output,
    mog2_weight_t learning_rate,
    ap_uint<8> threshold,
    mog2_weight_t background_ratio,
    ap_uint<32>& local_foreground_count)
{
#pragma HLS INLINE off
    local_foreground_count = 0;
    ap_uint<32> packed_word = 0;
    COMPUTE_MODEL:
    for (unsigned int pixel_index = 0; pixel_index < MOG2_PIXELS; ++pixel_index) {
#pragma HLS PIPELINE II=1
        const mog2_state_word_t previous_state_word = previous_states.read();
        const ap_uint<2> lane =
            (ap_uint<2>)(pixel_index & 0x3U);

        if (lane == 0U) {
            const mog2_axis_word_t input_word =
                s_axis.read();

            packed_word = input_word.data;
        }

        const ap_uint<8> pixel =
            get_packed_pixel(packed_word, lane);

        gaussian_component_t component_0;
        gaussian_component_t component_1;

        ap_uint<1> foreground = 0U;
        ap_uint<8> dominant_difference = 0U;


        if (initialize_model != 0U) {
            component_0 =
                make_component(
                    pixel,
                    (mog2_weight_t)65535U
                );

            component_1 =
                make_component(
                    pixel,
                    (mog2_weight_t)0U
                );
        }
        else {
            const mog2_state_word_t previous_state =
                previous_state_word;

            unpack_state(
                previous_state,
                component_0,
                component_1
            );

            const ap_uint<1> match_0 =
                gaussian_matches(
                    pixel,
                    component_0,
                    threshold
                );

            const ap_uint<1> match_1 =
                gaussian_matches(
                    pixel,
                    component_1,
                    threshold
                );

            const ap_uint<1> dominant_is_0 =
                (
                    component_0.weight
                    >= component_1.weight
                )
                    ? (ap_uint<1>)1U
                    : (ap_uint<1>)0U;

            const mog2_weight_t dominant_weight =
                (
                    dominant_is_0 != 0U
                )
                    ? component_0.weight
                    : component_1.weight;

            const ap_uint<1> secondary_is_background =
                (
                    dominant_weight
                    < background_ratio
                )
                    ? (ap_uint<1>)1U
                    : (ap_uint<1>)0U;

            ap_uint<1> background_match;

            if (dominant_is_0 != 0U) {
                background_match =
                    match_0
                    | (secondary_is_background & match_1);

                dominant_difference =
                    absolute_pixel_difference(
                        pixel,
                        component_0.mean
                    );
            }
            else {
                background_match =
                    match_1
                    | (secondary_is_background & match_0);

                dominant_difference =
                    absolute_pixel_difference(
                        pixel,
                        component_1.mean
                    );
            }

            foreground =
                (background_match == 0U)
                    ? (ap_uint<1>)1U
                    : (ap_uint<1>)0U;


            ap_uint<2> matched_component = 2U;

            if (
                match_0 != 0U
                && match_1 != 0U
            ) {
                matched_component =
                    (dominant_is_0 != 0U)
                        ? (ap_uint<2>)0U
                        : (ap_uint<2>)1U;
            }
            else if (match_0 != 0U) {
                matched_component = 0U;
            }
            else if (match_1 != 0U) {
                matched_component = 1U;
            }


            if (matched_component == 0U) {
                const mog2_mean_t previous_mean =
                    component_0.mean;

                component_0.mean =
                    update_mean(
                        component_0.mean,
                        pixel,
                        learning_rate
                    );

                component_0.variance =
                    update_variance(
                        component_0.variance,
                        pixel,
                        previous_mean,
                        learning_rate
                    );

                component_0.weight =
                    increase_weight(
                        component_0.weight,
                        learning_rate
                    );

                component_1.weight =
                    (mog2_weight_t)(
                        65535U
                        - component_0.weight
                    );
            }
            else if (matched_component == 1U) {
                const mog2_mean_t previous_mean =
                    component_1.mean;

                component_1.mean =
                    update_mean(
                        component_1.mean,
                        pixel,
                        learning_rate
                    );

                component_1.variance =
                    update_variance(
                        component_1.variance,
                        pixel,
                        previous_mean,
                        learning_rate
                    );

                component_0.weight =
                    decrease_weight(
                        component_0.weight,
                        learning_rate
                    );

                component_1.weight =
                    (mog2_weight_t)(
                        65535U
                        - component_0.weight
                    );
            }
            else {
                const mog2_weight_t new_weight =
                    learning_rate;

                if (dominant_is_0 != 0U) {
                    component_1 =
                        make_component(
                            pixel,
                            new_weight
                        );

                    component_0.weight =
                        (mog2_weight_t)(
                            65535U - new_weight
                        );
                }
                else {
                    component_0 =
                        make_component(
                            pixel,
                            new_weight
                        );

                    component_1.weight =
                        (mog2_weight_t)(
                            65535U - new_weight
                        );
                }
            }
        }


        updated_states.write(pack_state(component_0, component_1));


        if (suppress_output != 0U) {
            foreground = 0U;
        }

        if (foreground != 0U) {
            ++local_foreground_count;
        }


        mog2_axis_word_t output_word;

        output_word.data = 0U;
        output_word.data.range(7, 0) =
            dominant_difference;
        output_word.data[8] =
            foreground;

        output_word.keep = 0xFU;
        output_word.strb = 0xFU;
        output_word.last =
            (
                pixel_index
                == MOG2_PIXELS - 1U
            )
                ? (ap_uint<1>)1U
                : (ap_uint<1>)0U;

        mask_axis.write(output_word);
    }
}

static void store_model(
    mog2_state_word_t *model_state,
    hls::stream<mog2_state_word_t>& updated_states)
{
#pragma HLS INLINE off
    STORE_MODEL:
    for (unsigned int i = 0; i < MOG2_PIXELS; ++i) {
#pragma HLS PIPELINE II=1
        model_state[i] = updated_states.read();
    }
}

static void process_frame_dataflow(
    hls::stream<mog2_axis_word_t>& s_axis,
    hls::stream<mog2_axis_word_t>& mask_axis,
    mog2_state_word_t *model_state,
    ap_uint<1> initialize_model,
    ap_uint<1> suppress_output,
    mog2_weight_t learning_rate,
    ap_uint<8> threshold,
    mog2_weight_t background_ratio,
    ap_uint<32>& local_foreground_count)
{
#pragma HLS INLINE off
#pragma HLS DATAFLOW
    hls::stream<mog2_state_word_t> previous_states("previous_states");
    hls::stream<mog2_state_word_t> updated_states("updated_states");
#pragma HLS STREAM variable=previous_states depth=256
#pragma HLS STREAM variable=updated_states depth=256

    // Same-address writes depend on the corresponding read token through compute.
    // Do not add a false DEPENDENCE pragma to suppress memory diagnostics.
    load_model(model_state, initialize_model, previous_states);
    compute_model(s_axis, mask_axis, previous_states, updated_states,
                  initialize_model, suppress_output, learning_rate, threshold,
                  background_ratio, local_foreground_count);
    store_model(model_state, updated_states);
}

void axis_mog2_640(
    hls::stream<mog2_axis_word_t>& s_axis,
    hls::stream<mog2_axis_word_t>& mask_axis,

    mog2_state_word_t *model_state,

    uint8_t var_threshold,
    uint16_t learning_rate_q16,
    uint16_t background_ratio_q16,
    uint16_t warmup_frames,
    uint8_t reset_model,

    uint32_t *foreground_pixel_count,
    uint16_t *model_age,

    uint8_t channel_select
)
{
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=mask_axis

#pragma HLS INTERFACE m_axi \
    port=model_state \
    offset=slave \
    bundle=model_gmem \
    depth=MOG2_PIXELS \
    max_read_burst_length=64 \
    max_write_burst_length=64 \
    num_read_outstanding=16 \
    num_write_outstanding=16

#pragma HLS INTERFACE s_axilite \
    port=model_state bundle=control

#pragma HLS INTERFACE s_axilite \
    port=var_threshold bundle=control

#pragma HLS INTERFACE s_axilite \
    port=learning_rate_q16 bundle=control

#pragma HLS INTERFACE s_axilite \
    port=background_ratio_q16 bundle=control

#pragma HLS INTERFACE s_axilite \
    port=warmup_frames bundle=control

#pragma HLS INTERFACE s_axilite \
    port=reset_model bundle=control

#pragma HLS INTERFACE s_axilite \
    port=foreground_pixel_count bundle=control

#pragma HLS INTERFACE s_axilite \
    port=model_age bundle=control

#pragma HLS INTERFACE s_axilite \
    port=channel_select bundle=control

#pragma HLS INTERFACE s_axilite \
    port=return bundle=control


    // 잘못된 값이 들어와도 배열 밖을 건드리지 않도록 방어한다.
    const ap_uint<8> ch =
        (channel_select < MOG2_NUM_CHANNELS)
            ? (ap_uint<8>)channel_select
            : (ap_uint<8>)0U;


    // 채널별 초기화 상태와 워밍업 프레임 카운터.
    // 픽셀 모델은 호출자가 채널마다 다른 model_state 버퍼를 넘겨서 분리한다.
    static ap_uint<1> model_valid[MOG2_NUM_CHANNELS];
    static ap_uint<16> age[MOG2_NUM_CHANNELS];

    if (reset_model != 0U) {
        model_valid[ch] = 0U;
        age[ch] = 0U;
    }

    const ap_uint<1> initialize_model =
        (model_valid[ch] == 0U);

    const mog2_weight_t learning_rate =
        effective_learning_rate(
            learning_rate_q16
        );

    const ap_uint<8> threshold =
        effective_var_threshold(
            var_threshold
        );

    const mog2_weight_t background_ratio =
        effective_background_ratio(
            background_ratio_q16
        );

    const ap_uint<1> suppress_output =
        (
            initialize_model != 0U
            || age[ch] < warmup_frames
        )
            ? (ap_uint<1>)1U
            : (ap_uint<1>)0U;

    ap_uint<32> local_foreground_count = 0U;
    process_frame_dataflow(s_axis, mask_axis, model_state,
                           initialize_model, suppress_output, learning_rate,
                           threshold, background_ratio, local_foreground_count);

    model_valid[ch] = 1U;

    if (age[ch] != 65535U) {
        ++age[ch];
    }

    *foreground_pixel_count =
        (uint32_t)local_foreground_count;

    *model_age =
        (uint16_t)age[ch];
}
