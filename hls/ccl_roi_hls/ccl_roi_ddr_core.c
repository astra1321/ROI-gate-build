#include "ccl_roi_ref.h"

static uint16_t parent[CCL_MAX_LABELS + 1U];

static uint32_t component_area[CCL_MAX_LABELS + 1U];

static uint16_t component_min_x[CCL_MAX_LABELS + 1U];
static uint16_t component_min_y[CCL_MAX_LABELS + 1U];
static uint16_t component_max_x[CCL_MAX_LABELS + 1U];
static uint16_t component_max_y[CCL_MAX_LABELS + 1U];


static uint16_t find_root(uint16_t label)
{
    uint16_t root;
    uint16_t next;

    root = label;

    while (parent[root] != root) {
        root = parent[root];
    }

    while (parent[label] != label) {
        next = parent[label];
        parent[label] = root;
        label = next;
    }

    return root;
}


static void union_labels(
    uint16_t label_a,
    uint16_t label_b
)
{
    uint16_t root_a;
    uint16_t root_b;

    if ((label_a == 0U) || (label_b == 0U)) {
        return;
    }

    root_a = find_root(label_a);
    root_b = find_root(label_b);

    if (root_a == root_b) {
        return;
    }

    /*
     * 항상 작은 번호를 대표 Label로 사용한다.
     * 테스트 결과를 항상 동일하게 만들기 위한 규칙이다.
     */
    if (root_a < root_b) {
        parent[root_b] = root_a;
    } else {
        parent[root_a] = root_b;
    }
}


static uint8_t roi_is_better(
    const roi_descriptor_t *candidate,
    const roi_descriptor_t *current
)
{
    if (candidate->area > current->area) {
        return 1U;
    }

    if (candidate->area < current->area) {
        return 0U;
    }

    if (candidate->y < current->y) {
        return 1U;
    }

    if (candidate->y > current->y) {
        return 0U;
    }

    return (candidate->x < current->x) ? 1U : 0U;
}


static void insert_top_roi(
    roi_descriptor_t *rois,
    uint16_t *roi_count,
    uint16_t max_roi_count,
    const roi_descriptor_t *candidate
)
{
    uint16_t position;
    uint16_t move_index;
    uint16_t current_count;

    current_count = *roi_count;
    position = 0U;

    while (position < current_count) {
        if (roi_is_better(
                candidate,
                &rois[position]) != 0U) {
            break;
        }

        ++position;
    }

    if (position >= max_roi_count) {
        return;
    }

    if (current_count < max_roi_count) {
        ++current_count;
    }

    move_index = current_count - 1U;

    while (move_index > position) {
        rois[move_index] = rois[move_index - 1U];
        --move_index;
    }

    rois[position] = *candidate;
    *roi_count = current_count;
}


int ccl_roi_ddr_core(
    const uint8_t *motion_mask,
    uint16_t *label_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count,
    roi_descriptor_t *rois,
    ccl_result_t *result
)
{
    uint32_t pixel_count;
    uint32_t index;

    uint16_t x;
    uint16_t y;

    uint16_t next_label;
    uint16_t selected_label;

    uint16_t west;
    uint16_t north_west;
    uint16_t north;
    uint16_t north_east;

    uint16_t root;
    uint16_t label;

    roi_descriptor_t candidate;

    if ((motion_mask == 0) ||
        (label_image == 0) ||
        (rois == 0) ||
        (result == 0) ||
        (width == 0U) ||
        (height == 0U) ||
        (width > CCL_MAX_WIDTH) ||
        (height > CCL_MAX_HEIGHT) ||
        (max_roi_count == 0U) ||
        (max_roi_count > CCL_MAX_ROIS)) {
        return CCL_STATUS_INVALID_INPUT;
    }

    if (min_area == 0U) {
        min_area = 1U;
    }

    result->roi_count = 0U;
    result->qualified_component_count = 0U;
    result->provisional_label_count = 0U;
    result->overflow = 0U;

    pixel_count =
        (uint32_t)width * (uint32_t)height;

    /*
     * Label 0은 Background다.
     */
    parent[0] = 0U;
    next_label = 1U;

    /*
     * First Pass
     *
     * 8-connected CCL이므로 이미 처리된 네 이웃을 확인한다.
     *
     * NW  N  NE
     *   W X
     */
    for (y = 0U; y < height; ++y) {
        for (x = 0U; x < width; ++x) {
            index =
                (uint32_t)y * (uint32_t)width
                + (uint32_t)x;

            if (motion_mask[index] == 0U) {
                label_image[index] = 0U;
                continue;
            }

            west = 0U;
            north_west = 0U;
            north = 0U;
            north_east = 0U;

            if (x > 0U) {
                west = label_image[index - 1U];
            }

            if (y > 0U) {
                north =
                    label_image[index - width];

                if (x > 0U) {
                    north_west =
                        label_image[
                            index - width - 1U
                        ];
                }

                if ((uint32_t)x + 1U < width) {
                    north_east =
                        label_image[
                            index - width + 1U
                        ];
                }
            }

            selected_label = 0U;

            if (west != 0U) {
                selected_label = west;
            }

            if ((north_west != 0U) &&
                ((selected_label == 0U) ||
                 (north_west < selected_label))) {
                selected_label = north_west;
            }

            if ((north != 0U) &&
                ((selected_label == 0U) ||
                 (north < selected_label))) {
                selected_label = north;
            }

            if ((north_east != 0U) &&
                ((selected_label == 0U) ||
                 (north_east < selected_label))) {
                selected_label = north_east;
            }

            if (selected_label == 0U) {
                if (next_label > CCL_MAX_LABELS) {
                    result->overflow = 1U;

                    return
                        CCL_STATUS_LABEL_OVERFLOW;
                }

                selected_label = next_label;
                parent[next_label] = next_label;
                ++next_label;
            }

            label_image[index] = selected_label;

            union_labels(
                selected_label,
                west
            );

            union_labels(
                selected_label,
                north_west
            );

            union_labels(
                selected_label,
                north
            );

            union_labels(
                selected_label,
                north_east
            );
        }
    }

    result->provisional_label_count =
        (uint16_t)(next_label - 1U);

    /*
     * Component 통계 초기화
     */
    for (label = 1U;
         label < next_label;
         ++label) {

        parent[label] = find_root(label);

        component_area[label] = 0U;

        component_min_x[label] = width;
        component_min_y[label] = height;

        component_max_x[label] = 0U;
        component_max_y[label] = 0U;
    }

    /*
     * Second Pass
     *
     * Label을 대표 Root로 치환하고
     * Area와 Bounding Box를 계산한다.
     */
    for (y = 0U; y < height; ++y) {
        for (x = 0U; x < width; ++x) {
            index =
                (uint32_t)y * (uint32_t)width
                + (uint32_t)x;

            label = label_image[index];

            if (label == 0U) {
                continue;
            }

            root = find_root(label);
            label_image[index] = root;

            ++component_area[root];

            if (x < component_min_x[root]) {
                component_min_x[root] = x;
            }

            if (y < component_min_y[root]) {
                component_min_y[root] = y;
            }

            if (x > component_max_x[root]) {
                component_max_x[root] = x;
            }

            if (y > component_max_y[root]) {
                component_max_y[root] = y;
            }
        }
    }

    /*
     * Min Area Filter + Top-K
     */
    for (label = 1U;
         label < next_label;
         ++label) {

        if (parent[label] != label) {
            continue;
        }

        if (component_area[label] < min_area) {
            continue;
        }

        ++result->qualified_component_count;

        candidate.x = component_min_x[label];
        candidate.y = component_min_y[label];

        candidate.width =
            (uint16_t)(
                component_max_x[label]
                - component_min_x[label]
                + 1U
            );

        candidate.height =
            (uint16_t)(
                component_max_y[label]
                - component_min_y[label]
                + 1U
            );

        candidate.area = component_area[label];
        candidate.label = label;

        insert_top_roi(
            rois,
            &result->roi_count,
            max_roi_count,
            &candidate
        );
    }

    return CCL_STATUS_OK;
}