#include "axis_roi_merge_top32.h"

struct merge_box_t {
    unsigned int x1;
    unsigned int y1;
    unsigned int x2;
    unsigned int y2;
};

static const unsigned int STATUS_PROTOCOL_ERROR = 0x04U;
static const unsigned int STATUS_INVALID_BOX = 0x08U;
static const unsigned int STATUS_TRUNCATED = 0x10U;

static unsigned int min_value(
    unsigned int a,
    unsigned int b
) {
#pragma HLS INLINE
    return a < b ? a : b;
}

static unsigned int max_value(
    unsigned int a,
    unsigned int b
) {
#pragma HLS INLINE
    return a > b ? a : b;
}

static unsigned int box_area(
    const merge_box_t& box
) {
#pragma HLS INLINE

    return
        (box.x2 - box.x1) *
        (box.y2 - box.y1);
}

static bool boxes_touch(
    const merge_box_t& a,
    const merge_box_t& b
) {
#pragma HLS INLINE

    return !(
        a.x2 < b.x1 ||
        b.x2 < a.x1 ||
        a.y2 < b.y1 ||
        b.y2 < a.y1
    );
}

static merge_box_t union_box(
    const merge_box_t& a,
    const merge_box_t& b
) {
#pragma HLS INLINE

    merge_box_t result;

    result.x1 = min_value(a.x1, b.x1);
    result.y1 = min_value(a.y1, b.y1);
    result.x2 = max_value(a.x2, b.x2);
    result.y2 = max_value(a.y2, b.y2);

    return result;
}

static unsigned int round_tenth(
    unsigned int value
) {
#pragma HLS INLINE

    unsigned int quotient = value / 10U;
    unsigned int remainder = value % 10U;

    if (remainder > 5U ||
        (remainder == 5U &&
         (quotient & 1U) != 0U)) {
        ++quotient;
    }

    return quotient;
}

static merge_box_t expand_box(
    const merge_box_t& box,
    unsigned int margin_x_min,
    unsigned int margin_y_min
) {
#pragma HLS INLINE

    unsigned int margin_x =
        max_value(
            margin_x_min,
            round_tenth(box.x2 - box.x1)
        );

    unsigned int margin_y =
        max_value(
            margin_y_min,
            round_tenth(box.y2 - box.y1)
        );

    merge_box_t result;

    result.x1 =
        box.x1 > margin_x ?
        box.x1 - margin_x :
        0U;

    result.y1 =
        box.y1 > margin_y ?
        box.y1 - margin_y :
        0U;

    result.x2 =
        min_value(
            ROI_MERGE_FRAME_WIDTH,
            box.x2 + margin_x
        );

    result.y2 =
        min_value(
            ROI_MERGE_FRAME_HEIGHT,
            box.y2 + margin_y
        );

    return result;
}

static void check_byte_enable(
    const roi_axis_word_t& word,
    unsigned int& status
) {
#pragma HLS INLINE

    if (word.keep != 0xFU ||
        word.strb != 0xFU) {
        status |= STATUS_PROTOCOL_ERROR;
    }
}

static void append_box(
    unsigned int position_word,
    unsigned int size_word,
    merge_box_t boxes[ROI_MERGE_INPUT_CAPACITY],
    unsigned int& box_count,
    unsigned int& status
) {
#pragma HLS INLINE

    unsigned int x =
        position_word & 0xFFFFU;

    unsigned int y =
        position_word >> 16;

    unsigned int width =
        size_word & 0xFFFFU;

    unsigned int height =
        size_word >> 16;

    if (width == 0U ||
        height == 0U ||
        x >= ROI_MERGE_FRAME_WIDTH ||
        y >= ROI_MERGE_FRAME_HEIGHT) {
        status |= STATUS_INVALID_BOX;
        return;
    }

    if (x + width > ROI_MERGE_FRAME_WIDTH ||
        y + height > ROI_MERGE_FRAME_HEIGHT) {
        status |= STATUS_INVALID_BOX;
    }

    if (box_count >= ROI_MERGE_INPUT_CAPACITY) {
        status |= STATUS_TRUNCATED;
        return;
    }

    merge_box_t box;

    box.x1 = x;
    box.y1 = y;

    box.x2 =
        min_value(
            ROI_MERGE_FRAME_WIDTH,
            x + width
        );

    box.y2 =
        min_value(
            ROI_MERGE_FRAME_HEIGHT,
            y + height
        );

    boxes[box_count] = box;
    ++box_count;
}

static void read_packet(
    hls::stream<roi_axis_word_t>& input,
    unsigned int capacity,
    merge_box_t boxes[ROI_MERGE_INPUT_CAPACITY],
    unsigned int& box_count,
    unsigned int& status
) {
#pragma HLS INLINE

    roi_axis_word_t header_word =
        input.read();

    unsigned int header =
        header_word.data.to_uint();

    unsigned int declared_count =
        header & 0xFFU;

    unsigned int input_status =
        (header >> 8) & 0xFFU;

    unsigned int qualified =
        header >> 16;

    status |= input_status;

    check_byte_enable(
        header_word,
        status
    );

    if (declared_count > capacity ||
        qualified < declared_count) {
        status |= STATUS_PROTOCOL_ERROR;
    }

    if (qualified > declared_count)
        status |= STATUS_TRUNCATED;

    if (header_word.last != 0U) {
        if (declared_count != 0U)
            status |= STATUS_PROTOCOL_ERROR;

        return;
    }

    if (declared_count == 0U) {
        status |= STATUS_PROTOCOL_ERROR;
        return;
    }

    unsigned int read_count =
        min_value(
            declared_count,
            capacity
        );

    unsigned int expected_words =
        read_count * 4U;

    unsigned int position_word = 0U;
    unsigned int size_word = 0U;

    bool ended = false;

READ_BODY:
    for (unsigned int i = 0U;
         i < ROI_MERGE_MOG_CAPACITY * 4U;
         ++i) {
#pragma HLS PIPELINE

        if (i >= expected_words)
            break;

        roi_axis_word_t word =
            input.read();

        check_byte_enable(
            word,
            status
        );

        unsigned int field =
            i & 3U;

        if (field == 0U)
            position_word =
                word.data.to_uint();
        else if (field == 1U)
            size_word =
                word.data.to_uint();

        if (field == 3U) {
            append_box(
                position_word,
                size_word,
                boxes,
                box_count,
                status
            );
        }

        if (word.last != 0U) {
            ended = true;

            if (field != 3U ||
                i + 1U !=
                declared_count * 4U) {
                status |=
                    STATUS_PROTOCOL_ERROR;
            }

            break;
        }
    }

    if (!ended)
        status |= STATUS_PROTOCOL_ERROR;
}

enum merge_state_t {
    MERGE_START_GROUP,
    MERGE_START_PASS,
    MERGE_SCAN,
    MERGE_FINISH_PASS,
    MERGE_WRITE_GROUP,
    MERGE_FINISHED
};

static unsigned int merge_pass(
    const merge_box_t input_boxes[
        ROI_MERGE_INPUT_CAPACITY
    ],
    unsigned int input_count,
    merge_box_t output_boxes[
        ROI_MERGE_INPUT_CAPACITY
    ]
) {
#pragma HLS INLINE off

    merge_box_t pending[
        ROI_MERGE_INPUT_CAPACITY
    ];

#pragma HLS BIND_STORAGE \
    variable=pending \
    type=ram_t2p \
    impl=bram

COPY_PENDING:
    for (unsigned int i = 0U;
         i < input_count;
         ++i) {
#pragma HLS PIPELINE II=1

        pending[i] = input_boxes[i];
    }

    unsigned int pending_count =
        input_count;

    unsigned int output_count = 0U;
    unsigned int group_count = 0U;
    unsigned int pass_count = 0U;

    unsigned int scan_index = 0U;
    unsigned int scan_count = 0U;
    unsigned int kept_count = 0U;

    bool changed = false;

    merge_box_t current;

    merge_state_t state =
        MERGE_START_GROUP;

MERGE_ENGINE:
    while (state != MERGE_FINISHED) {
#pragma HLS PIPELINE

        switch (state) {
        case MERGE_START_GROUP:
            if (pending_count == 0U ||
                group_count >=
                ROI_MERGE_INPUT_CAPACITY) {
                state = MERGE_FINISHED;
                break;
            }

            --pending_count;

            current =
                pending[pending_count];

            pass_count = 0U;
            state = MERGE_START_PASS;
            break;

        case MERGE_START_PASS:
            if (pending_count == 0U ||
                pass_count >=
                ROI_MERGE_INPUT_CAPACITY) {
                state = MERGE_WRITE_GROUP;
                break;
            }

            changed = false;
            kept_count = 0U;
            scan_index = 0U;
            scan_count = pending_count;

            state = MERGE_SCAN;
            break;

        case MERGE_SCAN:
            if (scan_index >= scan_count) {
                state = MERGE_FINISH_PASS;
                break;
            }

            {
                merge_box_t other =
                    pending[scan_index];

                if (boxes_touch(
                    current,
                    other
                )) {
                    current =
                        union_box(
                            current,
                            other
                        );

                    changed = true;
                } else {
                    pending[kept_count] =
                        other;

                    ++kept_count;
                }

                ++scan_index;
            }
            break;

        case MERGE_FINISH_PASS:
            pending_count = kept_count;
            ++pass_count;

            if (!changed ||
                pending_count == 0U) {
                state = MERGE_WRITE_GROUP;
            } else {
                state = MERGE_START_PASS;
            }
            break;

        case MERGE_WRITE_GROUP:
            output_boxes[output_count] =
                current;

            ++output_count;
            ++group_count;

            state = MERGE_START_GROUP;
            break;

        default:
            state = MERGE_FINISHED;
            break;
        }
    }

    return output_count;
}

enum sort_state_t {
    SORT_LOAD,
    SORT_SHIFT,
    SORT_STORE,
    SORT_FINISHED
};

static void sort_by_area(
    merge_box_t boxes[
        ROI_MERGE_INPUT_CAPACITY
    ],
    unsigned int count
) {
#pragma HLS INLINE off

    unsigned int index = 1U;
    unsigned int position = 0U;
    unsigned int key_area = 0U;

    merge_box_t key;

    sort_state_t state =
        count > 1U ?
        SORT_LOAD :
        SORT_FINISHED;

SORT_ENGINE:
    while (state != SORT_FINISHED) {
#pragma HLS PIPELINE

        switch (state) {
        case SORT_LOAD:
            if (index >= count) {
                state = SORT_FINISHED;
                break;
            }

            key = boxes[index];
            key_area = box_area(key);
            position = index;

            state = SORT_SHIFT;
            break;

        case SORT_SHIFT:
            if (position == 0U) {
                state = SORT_STORE;
                break;
            }

            if (box_area(
                    boxes[position - 1U]
                ) >= key_area) {
                state = SORT_STORE;
                break;
            }

            boxes[position] =
                boxes[position - 1U];

            --position;
            break;

        case SORT_STORE:
            boxes[position] = key;
            ++index;
            state = SORT_LOAD;
            break;

        default:
            state = SORT_FINISHED;
            break;
        }
    }
}

static void write_word(
    hls::stream<roi_axis_word_t>& output,
    unsigned int data,
    bool last
) {
#pragma HLS INLINE

    roi_axis_word_t word;

    word.data = data;
    word.keep = 0xFU;
    word.strb = 0xFU;
    word.last = last;

    output.write(word);
}

void axis_roi_merge_top32(
    hls::stream<roi_axis_word_t>&
        main_roi_axis,
    hls::stream<roi_axis_word_t>&
        mog_roi_axis,
    hls::stream<roi_axis_word_t>&
        final_roi_axis,
    unsigned int margin_x_min,
    unsigned int margin_y_min
) {
#pragma HLS INTERFACE \
    axis port=main_roi_axis

#pragma HLS INTERFACE \
    axis port=mog_roi_axis

#pragma HLS INTERFACE \
    axis port=final_roi_axis

#pragma HLS INTERFACE \
    s_axilite \
    port=margin_x_min \
    bundle=control

#pragma HLS INTERFACE \
    s_axilite \
    port=margin_y_min \
    bundle=control

#pragma HLS INTERFACE \
    s_axilite \
    port=return \
    bundle=control

    merge_box_t raw_boxes[
        ROI_MERGE_INPUT_CAPACITY
    ];

    merge_box_t first_merge[
        ROI_MERGE_INPUT_CAPACITY
    ];

    merge_box_t expanded[
        ROI_MERGE_INPUT_CAPACITY
    ];

    merge_box_t final_boxes[
        ROI_MERGE_INPUT_CAPACITY
    ];

    unsigned int raw_count = 0U;
    unsigned int status = 0U;

    read_packet(
        main_roi_axis,
        ROI_MERGE_MAIN_CAPACITY,
        raw_boxes,
        raw_count,
        status
    );

    read_packet(
        mog_roi_axis,
        ROI_MERGE_MOG_CAPACITY,
        raw_boxes,
        raw_count,
        status
    );

    unsigned int first_count =
        merge_pass(
            raw_boxes,
            raw_count,
            first_merge
        );

EXPAND_ROIS:
    for (unsigned int i = 0U;
         i < first_count;
         ++i) {
#pragma HLS PIPELINE II=1

        expanded[i] =
            expand_box(
                first_merge[i],
                margin_x_min,
                margin_y_min
            );
    }

    unsigned int merged_count =
        merge_pass(
            expanded,
            first_count,
            final_boxes
        );

    sort_by_area(
        final_boxes,
        merged_count
    );

    unsigned int output_count =
        min_value(
            merged_count,
            ROI_MERGE_OUTPUT_CAPACITY
        );

    if (merged_count > output_count)
        status |= STATUS_TRUNCATED;

    unsigned int header =
        (merged_count << 16) |
        ((status & 0xFFU) << 8) |
        output_count;

    write_word(
        final_roi_axis,
        header,
        output_count == 0U
    );

WRITE_ROIS:
    for (unsigned int i = 0U;
         i < output_count;
         ++i) {
#pragma HLS PIPELINE

        merge_box_t box =
            final_boxes[i];

        unsigned int width =
            box.x2 - box.x1;

        unsigned int height =
            box.y2 - box.y1;

        write_word(
            final_roi_axis,
            box.x1 |
            (box.y1 << 16),
            false
        );

        write_word(
            final_roi_axis,
            width |
            (height << 16),
            false
        );

        write_word(
            final_roi_axis,
            width * height,
            false
        );

        write_word(
            final_roi_axis,
            i + 1U,
            i + 1U == output_count
        );
    }
}