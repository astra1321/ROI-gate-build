#ifndef AXIS_TILE_HISTORY_DIFF_H
#define AXIS_TILE_HISTORY_DIFF_H


#include <stdint.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"


typedef ap_axiu<32, 0, 0, 0>
    tile_history_axis_word_t;


// --------------------------------------------------
// 4채널 시분할 지원
// --------------------------------------------------
#define THD_NUM_CHANNELS         4U


// --------------------------------------------------
// Main 분석 영상 크기
// --------------------------------------------------
#define THD_WIDTH               640U
#define THD_HEIGHT              360U
#define THD_PIXELS              \
    (THD_WIDTH * THD_HEIGHT)


// --------------------------------------------------
// Main 경로의 타일 크기
//
// Scout 12x12 타일 하나가
// Main 640x360에서는 24x24 영역에 대응한다.
// --------------------------------------------------
#define THD_TILE_WIDTH          24U
#define THD_TILE_HEIGHT         24U

#define THD_TILE_PIXELS         \
    (THD_TILE_WIDTH * THD_TILE_HEIGHT)


// --------------------------------------------------
// 타일 Grid
//
// 640 / 24 = 26 remainder 16
// 따라서 마지막 불완전 타일까지 포함하여 27열
//
// 360 / 24 = 15행
//
// 총 27 x 15 = 405타일
// --------------------------------------------------
#define THD_TILE_COLS           \
    (                            \
        (THD_WIDTH               \
         + THD_TILE_WIDTH - 1U)  \
        / THD_TILE_WIDTH         \
    )

#define THD_TILE_ROWS           \
    (                            \
        (THD_HEIGHT              \
         + THD_TILE_HEIGHT - 1U) \
        / THD_TILE_HEIGHT        \
    )

#define THD_TILE_COUNT          \
    (THD_TILE_COLS * THD_TILE_ROWS)


// --------------------------------------------------
// History Cache (채널 하나당)
//
// 기존:
// 40 x 40 x 80 = 128,000 bytes
//
// 변경:
// 24 x 24 x 192 = 110,592 bytes
//
// 기존보다 작은 History 용량을 사용하면서
// 활성 타일 Cache를 80개에서 192개로 확장한다.
// 4채널이면 이 용량 x 4를 URAM에 쓴다 (여유 충분).
// --------------------------------------------------
#define THD_CACHE_SLOTS         192U

#define THD_HISTORY_PIXELS      \
    (THD_CACHE_SLOTS * THD_TILE_PIXELS)


// --------------------------------------------------
// UltraRAM word
//
// 8 grayscale pixels x 8bit = 64bit
// --------------------------------------------------
#define THD_HISTORY_PACKED_PIXELS  8U
#define THD_HISTORY_WORD_BITS      64U

#define THD_HISTORY_WORDS          \
    (                              \
        (THD_HISTORY_PIXELS        \
         + THD_HISTORY_PACKED_PIXELS - 1U) \
        / THD_HISTORY_PACKED_PIXELS \
    )


// --------------------------------------------------
// 405bit Active Map
//
// AXI Stream word 하나는 32bit
// ceil(405 / 32) = 13 words
// --------------------------------------------------
#define THD_MAP_WORD_BITS       32U

#define THD_MAP_WORDS           \
    (                            \
        (THD_TILE_COUNT          \
         + THD_MAP_WORD_BITS - 1U) \
        / THD_MAP_WORD_BITS      \
    )


// --------------------------------------------------
// Cache Slot 번호
//
// 유효 Slot: 0 ~ 191
// Invalid:    255
//
// 따라서 CPP에서도 Slot 관련 타입은
// 반드시 ap_uint<8>을 사용해야 한다.
// --------------------------------------------------
#define THD_SLOT_INDEX_BITS     8U
#define THD_INVALID_SLOT        255U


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
);


#endif
