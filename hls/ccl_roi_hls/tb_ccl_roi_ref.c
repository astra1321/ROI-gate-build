#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "ccl_roi_ref.h"

#define TEST_WIDTH   8U
#define TEST_HEIGHT  6U
#define TEST_PIXELS  (TEST_WIDTH * TEST_HEIGHT)

static uint8_t motion_mask[TEST_PIXELS];
static roi_descriptor_t rois[CCL_MAX_ROIS];

static uint32_t error_count = 0U;


static void clear_test_data(void)
{
    memset(motion_mask, 0, sizeof(motion_mask));
    memset(rois, 0, sizeof(rois));
}


static void set_pixel(
    uint16_t x,
    uint16_t y
)
{
    motion_mask[
        (uint32_t)y * TEST_WIDTH + x
    ] = 1U;
}


static void set_rectangle(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height
)
{
    uint16_t px;
    uint16_t py;

    for (py = y; py < y + height; ++py) {
        for (px = x; px < x + width; ++px) {
            set_pixel(px, py);
        }
    }
}


static void check_u32(
    const char *name,
    uint32_t actual,
    uint32_t expected
)
{
    if (actual != expected) {
        printf(
            "FAIL: %s actual=%u expected=%u\n",
            name,
            actual,
            expected
        );

        ++error_count;
    } else {
        printf(
            "PASS: %s = %u\n",
            name,
            actual
        );
    }
}


static void check_roi(
    uint16_t index,
    uint16_t expected_x,
    uint16_t expected_y,
    uint16_t expected_width,
    uint16_t expected_height,
    uint32_t expected_area
)
{
    roi_descriptor_t *roi;

    roi = &rois[index];

    printf(
        "ROI[%u]: x=%u y=%u w=%u h=%u area=%u label=%u\n",
        index,
        roi->x,
        roi->y,
        roi->width,
        roi->height,
        roi->area,
        roi->label
    );

    check_u32("ROI x", roi->x, expected_x);
    check_u32("ROI y", roi->y, expected_y);
    check_u32(
        "ROI width",
        roi->width,
        expected_width
    );
    check_u32(
        "ROI height",
        roi->height,
        expected_height
    );
    check_u32(
        "ROI area",
        roi->area,
        expected_area
    );
}


static void test_empty_mask(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 1: EMPTY MASK\n");

    clear_test_data();

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        1U,
        CCL_MAX_ROIS,
        rois,
        &result
    );

    check_u32(
        "status",
        (uint32_t)status,
        CCL_STATUS_OK
    );

    check_u32(
        "roi_count",
        result.roi_count,
        0U
    );

    check_u32(
        "qualified_component_count",
        result.qualified_component_count,
        0U
    );

    check_u32(
        "overflow",
        result.overflow,
        0U
    );
}


static void build_component_mask(void)
{
    /*
     * Component A: 2x2 Rectangle, Area 4
     *
     * (1,1) (2,1)
     * (1,2) (2,2)
     */
    set_rectangle(1U, 1U, 2U, 2U);

    /*
     * Component B: 대각선 3픽셀
     *
     * 8-connected이므로 하나의 Component다.
     *
     * (5,1)
     *       (6,2)
     *             (7,3)
     *
     * Area 3, Bounding Box 3x3
     */
    set_pixel(5U, 1U);
    set_pixel(6U, 2U);
    set_pixel(7U, 3U);

    /*
     * Area 1 Noise
     */
    set_pixel(0U, 5U);
}


static void test_ccl_and_bounding_box(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 2: CCL + BOUNDING BOX\n");

    clear_test_data();
    build_component_mask();

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        2U,
        CCL_MAX_ROIS,
        rois,
        &result
    );

    check_u32(
        "status",
        (uint32_t)status,
        CCL_STATUS_OK
    );

    /*
     * Area 1 Noise는 min_area=2로 제거된다.
     */
    check_u32(
        "qualified_component_count",
        result.qualified_component_count,
        2U
    );

    check_u32(
        "roi_count",
        result.roi_count,
        2U
    );

    /*
     * Area가 큰 순서로 출력
     */
    check_roi(
        0U,
        1U, 1U,
        2U, 2U,
        4U
    );

    check_roi(
        1U,
        5U, 1U,
        3U, 3U,
        3U
    );
}


static void test_min_area_filter(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 3: MIN AREA FILTER\n");

    clear_test_data();
    build_component_mask();

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        4U,
        CCL_MAX_ROIS,
        rois,
        &result
    );

    check_u32(
        "status",
        (uint32_t)status,
        CCL_STATUS_OK
    );

    /*
     * Area 4 Component만 통과한다.
     */
    check_u32(
        "qualified_component_count",
        result.qualified_component_count,
        1U
    );

    check_u32(
        "roi_count",
        result.roi_count,
        1U
    );

    check_roi(
        0U,
        1U, 1U,
        2U, 2U,
        4U
    );
}


static void test_top_k(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 4: TOP-K\n");

    clear_test_data();
    build_component_mask();

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        2U,
        1U,
        rois,
        &result
    );

    check_u32(
        "status",
        (uint32_t)status,
        CCL_STATUS_OK
    );

    /*
     * 조건을 만족하는 Component는 2개지만,
     * max_roi_count=1이므로 가장 큰 하나만 출력한다.
     */
    check_u32(
        "qualified_component_count",
        result.qualified_component_count,
        2U
    );

    check_u32(
        "roi_count",
        result.roi_count,
        1U
    );

    check_roi(
        0U,
        1U, 1U,
        2U, 2U,
        4U
    );
}


static void test_equal_area_order(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 5: EQUAL AREA ORDER\n");

    clear_test_data();

    /*
     * 두 Component 모두 Area 2.
     * 위쪽 ROI가 먼저 출력되어야 한다.
     */
    set_rectangle(4U, 1U, 2U, 1U);
    set_rectangle(1U, 4U, 2U, 1U);

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        1U,
        CCL_MAX_ROIS,
        rois,
        &result
    );

    check_u32(
        "status",
        (uint32_t)status,
        CCL_STATUS_OK
    );

    check_u32(
        "roi_count",
        result.roi_count,
        2U
    );

    check_roi(
        0U,
        4U, 1U,
        2U, 1U,
        2U
    );

    check_roi(
        1U,
        1U, 4U,
        2U, 1U,
        2U
    );
}


static void test_invalid_input(void)
{
    ccl_result_t result;
    int status;

    printf("\nTEST 6: INVALID INPUT\n");

    clear_test_data();

    status = ccl_roi_ref(
        motion_mask,
        TEST_WIDTH,
        TEST_HEIGHT,
        1U,
        0U,
        rois,
        &result
    );

    if (status != CCL_STATUS_INVALID_INPUT) {
        printf(
            "FAIL: invalid input status=%d expected=%d\n",
            status,
            CCL_STATUS_INVALID_INPUT
        );

        ++error_count;
    } else {
        printf(
            "PASS: invalid input rejected\n"
        );
    }
}


int main(void)
{
    test_empty_mask();
    test_ccl_and_bounding_box();
    test_min_area_filter();
    test_top_k();
    test_equal_area_order();
    test_invalid_input();

    printf("\n");

    if (error_count == 0U) {
        printf("CCL_ROI_C_TEST: PASS\n");
        return 0;
    }

    printf(
        "CCL_ROI_C_TEST: FAIL errors=%u\n",
        error_count
    );

    return 1;
}