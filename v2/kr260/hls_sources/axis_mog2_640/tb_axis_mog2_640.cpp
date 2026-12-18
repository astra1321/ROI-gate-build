#include <stdint.h>
#include <stdio.h>

#include "axis_mog2_640.h"


// 채널마다 별도의 DDR 모델 버퍼를 쓴다 (실제 런타임과 동일).
static mog2_state_word_t
    model_state[MOG2_NUM_CHANNELS][MOG2_PIXELS];


struct rectangle_t {
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
    uint8_t value;
    bool enabled;
};


static bool inside_rectangle(
    unsigned int x,
    unsigned int y,
    const rectangle_t& rectangle
)
{
    return (
        rectangle.enabled
        && x >= rectangle.x
        && x < rectangle.x + rectangle.width
        && y >= rectangle.y
        && y < rectangle.y + rectangle.height
    );
}


static unsigned int run_frame(
    const char *test_name,
    uint8_t background_value,
    const rectangle_t& rectangle,
    uint16_t warmup_frames,
    uint8_t reset_model,
    unsigned int expected_foreground_count,
    unsigned int *errors,
    unsigned int channel
)
{
    hls::stream<mog2_axis_word_t> input_stream;
    hls::stream<mog2_axis_word_t> output_stream;


    // 4픽셀을 패킹해서 words_per_row(=MOG2_WIDTH/4)개의 32비트 워드로 쓴다
    // (y_unpack 삭제 이후 실제 브로드캐스터가 보내는 포맷과 동일).
    for (
        unsigned int y = 0U;
        y < MOG2_HEIGHT;
        ++y
    ) {
        for (
            unsigned int word_x = 0U;
            word_x < MOG2_WIDTH / 4U;
            ++word_x
        ) {
            mog2_axis_word_t word;

            word.data = 0U;

            for (
                unsigned int lane = 0U;
                lane < 4U;
                ++lane
            ) {
                const unsigned int x =
                    word_x * 4U + lane;

                const uint8_t value =
                    inside_rectangle(
                        x,
                        y,
                        rectangle
                    )
                        ? rectangle.value
                        : background_value;

                word.data.range(
                    lane * 8U + 7U,
                    lane * 8U
                ) = value;
            }

            word.keep = 0xFU;
            word.strb = 0xFU;
            word.last =
                (
                    word_x == MOG2_WIDTH / 4U - 1U
                    && y == MOG2_HEIGHT - 1U
                )
                    ? (ap_uint<1>)1U
                    : (ap_uint<1>)0U;

            input_stream.write(word);
        }
    }


    uint32_t reported_foreground_count = 0U;
    uint16_t reported_model_age = 0U;

    axis_mog2_640(
        input_stream,
        output_stream,
        model_state[channel],
        40U,
        66U,
        45875U,
        warmup_frames,
        reset_model,
        &reported_foreground_count,
        &reported_model_age,
        (uint8_t)channel
    );


    unsigned int observed_foreground_count = 0U;

    for (
        unsigned int pixel_index = 0U;
        pixel_index < MOG2_PIXELS;
        ++pixel_index
    ) {
        if (output_stream.empty()) {
            printf(
                "%s: output underflow at pixel %u\n",
                test_name,
                pixel_index
            );

            ++(*errors);
            break;
        }

        const mog2_axis_word_t word =
            output_stream.read();

        if (word.data[8] != 0U) {
            ++observed_foreground_count;
        }

        const bool expected_last =
            (
                pixel_index
                == MOG2_PIXELS - 1U
            );

        if ((word.last != 0U) != expected_last) {
            printf(
                "%s: TLAST mismatch at pixel %u\n",
                test_name,
                pixel_index
            );

            ++(*errors);
        }
    }


    if (!output_stream.empty()) {
        printf(
            "%s: output contains extra words\n",
            test_name
        );

        ++(*errors);
    }


    if (
        observed_foreground_count
        != expected_foreground_count
    ) {
        printf(
            "%s: foreground mismatch, expected=%u, actual=%u\n",
            test_name,
            expected_foreground_count,
            observed_foreground_count
        );

        ++(*errors);
    }


    if (
        reported_foreground_count
        != observed_foreground_count
    ) {
        printf(
            "%s: reported count mismatch, output=%u, reported=%u\n",
            test_name,
            observed_foreground_count,
            (unsigned int)reported_foreground_count
        );

        ++(*errors);
    }


    printf(
        "%s: ch=%u foreground=%u, age=%u, errors=%u\n",
        test_name,
        channel,
        observed_foreground_count,
        (unsigned int)reported_model_age,
        *errors
    );

    return observed_foreground_count;
}


int main()
{
    unsigned int errors = 0U;

    const rectangle_t no_rectangle = {
        0U,
        0U,
        0U,
        0U,
        0U,
        false
    };

    const rectangle_t moving_rectangle = {
        100U,
        80U,
        20U,
        10U,
        180U,
        true
    };

    const rectangle_t edge_rectangle = {
        MOG2_WIDTH - 4U,
        MOG2_HEIGHT - 4U,
        4U,
        4U,
        200U,
        true
    };


    run_frame(
        "TEST 1 - RESET AND BACKGROUND INITIALIZATION",
        100U,
        no_rectangle,
        0U,
        1U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 2 - IDENTICAL BACKGROUND",
        100U,
        no_rectangle,
        0U,
        0U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 3 - NEW 20x10 FOREGROUND",
        100U,
        moving_rectangle,
        0U,
        0U,
        200U,
        &errors,
        0U
    );

    run_frame(
        "TEST 4 - PERSISTING FOREGROUND",
        100U,
        moving_rectangle,
        0U,
        0U,
        200U,
        &errors,
        0U
    );

    run_frame(
        "TEST 5 - RETURN TO BACKGROUND",
        100U,
        no_rectangle,
        0U,
        0U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 6 - RESET BEFORE WARMUP",
        100U,
        no_rectangle,
        2U,
        1U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 7 - WARMUP SUPPRESSES EVENT",
        100U,
        moving_rectangle,
        2U,
        0U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 8 - EVENT AFTER WARMUP",
        100U,
        moving_rectangle,
        2U,
        0U,
        200U,
        &errors,
        0U
    );

    run_frame(
        "TEST 9 - RESET BEFORE EDGE TEST",
        100U,
        no_rectangle,
        0U,
        1U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 10 - BOTTOM-RIGHT EDGE FOREGROUND",
        100U,
        edge_rectangle,
        0U,
        0U,
        16U,
        &errors,
        0U
    );


    // ------------------------------------------------------------
    // TEST 11 - 채널 독립 워밍업
    //
    // 채널 0이 워밍업을 끝낸 뒤 채널 1을 리셋해도 채널 0의 출력이
    // 억제되면 안 된다. warmup_frames=2 기준.
    // ------------------------------------------------------------
    run_frame(
        "TEST 11a - CH0 RESET",
        100U,
        no_rectangle,
        2U,
        1U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 11b - CH0 WARMUP DONE",
        100U,
        no_rectangle,
        2U,
        0U,
        0U,
        &errors,
        0U
    );

    run_frame(
        "TEST 11c - CH1 RESET (CH0 MUST NOT BE AFFECTED)",
        100U,
        no_rectangle,
        2U,
        1U,
        0U,
        &errors,
        1U
    );

    run_frame(
        "TEST 11d - CH0 EVENT NOT SUPPRESSED",
        100U,
        moving_rectangle,
        2U,
        0U,
        200U,
        &errors,
        0U
    );

    run_frame(
        "TEST 11e - CH1 STILL IN WARMUP",
        100U,
        moving_rectangle,
        2U,
        0U,
        0U,
        &errors,
        1U
    );

    run_frame(
        "TEST 11f - CH1 EVENT AFTER ITS OWN WARMUP",
        100U,
        moving_rectangle,
        2U,
        0U,
        200U,
        &errors,
        1U
    );


    printf("\n");
    printf(
        "Resolution: %u x %u\n",
        MOG2_WIDTH,
        MOG2_HEIGHT
    );
    printf(
        "State word: %u bits\n",
        MOG2_STATE_WORD_BITS
    );
    printf(
        "DDR model bytes per channel: %u\n",
        MOG2_PIXELS
        * (MOG2_STATE_WORD_BITS / 8U)
    );
    printf(
        "Total comparison errors: %u\n",
        errors
    );


    if (errors == 0U) {
        printf("AXIS_MOG2_640_TEST: PASS\n");
        return 0;
    }

    printf("AXIS_MOG2_640_TEST: FAIL\n");
    return 1;
}
