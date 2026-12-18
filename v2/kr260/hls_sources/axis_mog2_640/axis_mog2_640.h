#ifndef AXIS_MOG2_640_H
#define AXIS_MOG2_640_H

#include <stdint.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"


// --------------------------------------------------
// AXI4-Stream word
// --------------------------------------------------
// Input:
//   4 pixels packed per 32-bit word (y_unpack 삭제 이후 브로드캐스터가
//   그대로 전달하는 패킹 포맷을 이 블록이 직접 언팩한다):
//     TDATA[7:0]   : pixel at lane 0
//     TDATA[15:8]  : pixel at lane 1
//     TDATA[23:16] : pixel at lane 2
//     TDATA[31:24] : pixel at lane 3
//   640x360 grayscale Y
//
// Output (변경 없음, 픽셀당 1워드):
//   TDATA[7:0] : absolute difference from dominant mean
//   TDATA[8]   : foreground mask
//
typedef ap_axiu<32, 0, 0, 0>
    mog2_axis_word_t;


// 4채널 시분할 지원 (model_valid / age를 채널별로 분리)
#define MOG2_NUM_CHANNELS           4U


// --------------------------------------------------
// Frame geometry
// --------------------------------------------------
#define MOG2_WIDTH                  640U
#define MOG2_HEIGHT                 360U
#define MOG2_PIXELS                 \
    (MOG2_WIDTH * MOG2_HEIGHT)

#define MOG2_STATE_BLOCK_PIXELS     256U
#define MOG2_STATE_BLOCK_COUNT      \
    (MOG2_PIXELS / MOG2_STATE_BLOCK_PIXELS)


// --------------------------------------------------
// Fixed-point model
// --------------------------------------------------
// mean     : unsigned Q8.8
// variance : unsigned Q8.8, intensity-squared units
// weight   : unsigned Q0.16, 0..65535 represents 0..1
//
#define MOG2_MEAN_BITS              16U
#define MOG2_VARIANCE_BITS          16U
#define MOG2_WEIGHT_BITS            16U
#define MOG2_STATE_WORD_BITS        128U

typedef ap_uint<MOG2_STATE_WORD_BITS>
    mog2_state_word_t;


// --------------------------------------------------
// Default parameters
// --------------------------------------------------
// 66 / 65536 = 0.001007...
// 45875 / 65535 = 0.7000...
//
#define MOG2_DEFAULT_LEARNING_RATE_Q16       66U
#define MOG2_DEFAULT_VAR_THRESHOLD           40U
#define MOG2_DEFAULT_BACKGROUND_RATIO_Q16    45875U

#define MOG2_INITIAL_VARIANCE_Q8             (15U * 256U)
#define MOG2_MIN_VARIANCE_Q8                 (4U * 256U)
#define MOG2_MAX_VARIANCE_Q8                 (75U * 256U)


// --------------------------------------------------
// Top function
// --------------------------------------------------
// model_state must point to MOG2_PIXELS x 128-bit DDR storage.
// Required storage: 230400 x 16 bytes = 3,686,400 bytes.
// 채널마다 서로 다른 model_state 버퍼를 넘겨야 한다.
//
// One invocation processes exactly one 640x360 frame.
// reset_model must be asserted for one invocation when the model
// is initialized or when the input sequence changes.
//
// channel_select는 ap_start보다 먼저 써야 한다.
// 새 포트는 기존 레지스터 오프셋이 밀리지 않도록 맨 끝에 둔다.
//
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
);


#endif
