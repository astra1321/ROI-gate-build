#ifndef CCL_ROI_REF_H
#define CCL_ROI_REF_H

#include <stdint.h>

#define CCL_MAX_WIDTH   384U
#define CCL_MAX_HEIGHT  216U
#define CCL_MAX_PIXELS  (CCL_MAX_WIDTH * CCL_MAX_HEIGHT)

#define CCL_MAX_LABELS  8192U
#define CCL_MAX_ROIS    16U

#define CCL_STATUS_OK              0
#define CCL_STATUS_INVALID_INPUT  -1
#define CCL_STATUS_LABEL_OVERFLOW -2

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint32_t area;
    uint16_t label;
} roi_descriptor_t;

typedef struct {
    uint16_t roi_count;
    uint16_t qualified_component_count;
    uint16_t provisional_label_count;
    uint8_t  overflow;
} ccl_result_t;

#ifdef __cplusplus
extern "C" {
#endif
int ccl_roi_ddr_core(
    const uint8_t *motion_mask,
    uint16_t *label_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count,
    roi_descriptor_t *rois,
    ccl_result_t *result
);

int ccl_roi_ref(
    const uint8_t *motion_mask,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count,
    roi_descriptor_t *rois,
    ccl_result_t *result
);

#ifdef __cplusplus
}
#endif

#endif