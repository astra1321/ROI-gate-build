#ifndef AXIS_ROI_MERGE_TOP32_H
#define AXIS_ROI_MERGE_TOP32_H

#include <stdint.h>
#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

typedef ap_axiu<32, 0, 0, 0> roi_axis_word_t;

#define ROI_MERGE_FRAME_WIDTH    640U
#define ROI_MERGE_FRAME_HEIGHT   360U

#define ROI_MERGE_MAIN_CAPACITY   32U
#define ROI_MERGE_MOG_CAPACITY    48U
#define ROI_MERGE_INPUT_CAPACITY  80U
#define ROI_MERGE_OUTPUT_CAPACITY 32U

#define ROI_MERGE_MARGIN_X_MIN 4U
#define ROI_MERGE_MARGIN_Y_MIN 20U   // 기존 6U에서 변경

// 각 입력에서 동일 프레임의 CCL 패킷을 하나씩 받는다.
// 패킷 형식: 헤더 1 word + ROI당 4 words.
// ROI가 0개여도 헤더는 반드시 필요하다.
//
// 출력도 동일한 패킷 구조를 사용한다.
// 최대 129 words이며, 실제 길이는 1 + ROI 개수 × 4이다.
// TLAST는 패킷의 마지막 word에서만 1이다.
void axis_roi_merge_top32(
    hls::stream<roi_axis_word_t>& main_roi_axis,
    hls::stream<roi_axis_word_t>& mog_roi_axis,
    hls::stream<roi_axis_word_t>& final_roi_axis,
    unsigned int margin_x_min,
    unsigned int margin_y_min
);

#endif