#ifndef AXIS_PATCH_LIF_SCOUT_H
#define AXIS_PATCH_LIF_SCOUT_H

#include <stdint.h>

#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"


typedef ap_axiu<32, 0, 0, 0>
    patch_lif_axis_word_t;


// 4채널 시분할 지원
#define PLS_NUM_CHANNELS          4U


// Scout: 320×180
#define PLS_WIDTH                 320U
#define PLS_HEIGHT                180U
#define PLS_PIXELS                \
    (PLS_WIDTH * PLS_HEIGHT)


// Patch: 4×4, 80×45=3600
#define PLS_PATCH_WIDTH           4U
#define PLS_PATCH_HEIGHT          4U
#define PLS_PATCH_PIXELS          \
    (PLS_PATCH_WIDTH * PLS_PATCH_HEIGHT)

#define PLS_PATCH_COLS            \
    (PLS_WIDTH / PLS_PATCH_WIDTH)

#define PLS_PATCH_ROWS            \
    (PLS_HEIGHT / PLS_PATCH_HEIGHT)

#define PLS_PATCH_COUNT           \
    (PLS_PATCH_COLS * PLS_PATCH_ROWS)


// Scout Tile: 12×12, 27×15=405
#define PLS_TILE_WIDTH            12U
#define PLS_TILE_HEIGHT           12U

#define PLS_TILE_COLS             \
    (                              \
        (PLS_WIDTH                 \
         + PLS_TILE_WIDTH - 1U)    \
        / PLS_TILE_WIDTH           \
    )

#define PLS_TILE_ROWS             \
    (                              \
        (PLS_HEIGHT                \
         + PLS_TILE_HEIGHT - 1U)   \
        / PLS_TILE_HEIGHT          \
    )

#define PLS_TILE_COUNT            \
    (PLS_TILE_COLS * PLS_TILE_ROWS)


// 405-bit Map → 13개의 32-bit AXIS word
#define PLS_MAP_WORD_BITS         32U

#define PLS_MAP_WORDS             \
    (                              \
        (PLS_TILE_COUNT            \
         + PLS_MAP_WORD_BITS - 1U) \
        / PLS_MAP_WORD_BITS        \
    )


// Log luminance: unsigned Q3.13
#define PLS_LOG_BITS              16U
#define PLS_LOG_FRACTION_BITS     13U
#define PLS_LOG_SCALE             \
    (1U << PLS_LOG_FRACTION_BITS)


// Background URAM packing
// Q3.13 4개 × 16-bit = 64-bit
#define PLS_BACKGROUND_PACKED_VALUES  4U
#define PLS_BACKGROUND_WORD_BITS      64U

#define PLS_BACKGROUND_WORDS          \
    (                                  \
        (PLS_PIXELS                    \
         + PLS_BACKGROUND_PACKED_VALUES - 1U) \
        / PLS_BACKGROUND_PACKED_VALUES \
    )


// Background EMA: 77/512 ≈ 0.15
#define PLS_BACKGROUND_ALPHA_NUM    77U
#define PLS_BACKGROUND_ALPHA_SHIFT  9U


// LIF leak
#define PLS_FAST_LEAK_NUM          115U
#define PLS_SLOW_LEAK_NUM          230U
#define PLS_LEAK_SHIFT             8U

#define PLS_MEMBRANE_BITS          24U


// 0.10 × 8192 ≈ 819
#define PLS_DEFAULT_THRESHOLD_Q13  819U


// Temporal/Spatial
#define PLS_REFRACTORY_FRAMES      3U
#define PLS_PERSISTENCE_FRAMES     2U
#define PLS_TILE_HOLD_FRAMES       12U
#define PLS_SPATIAL_NEIGHBORS      1U


// Global flicker threshold: 85%
#define PLS_FLICKER_PERCENT        85U


void axis_patch_lif_scout(
    hls::stream<patch_lif_axis_word_t>& s_axis,
    hls::stream<patch_lif_axis_word_t>& map_axis,

    uint16_t lif_threshold_q13,
    uint8_t reset_state,
    uint8_t channel_select,

    uint16_t *active_tile_count,
    uint16_t *spike_patch_count,
    uint8_t *flicker_detected
);


#endif
