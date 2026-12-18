#include <stdint.h>
#include "ap_int.h"
#include "ap_axi_sdata.h"
#include "hls_stream.h"

#define CCL_MAX_ROIS 32

typedef ap_axiu<32, 0, 0, 0> axis_word_t;
typedef ap_uint<12> label_t;
typedef ap_uint<4> rank_t;
typedef ap_uint<19> area_t;
typedef ap_uint<10> x_t;
typedef ap_uint<9> y_t;

static const unsigned MAX_WIDTH = 640;
static const unsigned MAX_HEIGHT = 360;
static const unsigned MAX_LABELS = 4095;
static const unsigned TABLE_SIZE = 4096;

struct Roi {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint32_t area;
    uint16_t label;
};

struct MergeEvent {
    label_t base;
    label_t other[3];
    ap_uint<2> count;
    ap_uint<1> last;
};

struct StatEvent {
    label_t label;
    x_t x0;
    x_t x1;
    y_t y;
    ap_uint<1> last;
};

static label_t rows[2][MAX_WIDTH];

static label_t parent[TABLE_SIZE];
static rank_t tree_rank[TABLE_SIZE];
static label_t first_label[TABLE_SIZE];

static area_t raw_area[TABLE_SIZE];
static x_t raw_xmin[TABLE_SIZE];
static x_t raw_xmax[TABLE_SIZE];
static y_t raw_ymin[TABLE_SIZE];
static y_t raw_ymax[TABLE_SIZE];

static area_t final_area[TABLE_SIZE];
static x_t final_xmin[TABLE_SIZE];
static x_t final_xmax[TABLE_SIZE];
static y_t final_ymin[TABLE_SIZE];
static y_t final_ymax[TABLE_SIZE];

static void emit(
    hls::stream<axis_word_t>& output,
    uint32_t data,
    bool last
) {
#pragma HLS INLINE

    axis_word_t word;
    word.data = data;
    word.keep = 0xF;
    word.strb = 0xF;
    word.last = last;
    output.write(word);
}

static bool better(
    const Roi& a,
    const Roi& b
) {
#pragma HLS INLINE

    if (a.area != b.area)
        return a.area > b.area;
    if (a.y != b.y)
        return a.y < b.y;
    if (a.x != b.x)
        return a.x < b.x;

    return a.label < b.label;
}

static label_t root_of(
    label_t label,
    bool& fault
) {
#pragma HLS INLINE off

    if (fault || label == 0)
        return 0;

ROOT_SEARCH:
    for (unsigned step = 0; step < 12; ++step) {
#pragma HLS PIPELINE

        if ((unsigned)label > MAX_LABELS) {
            fault = true;
            return 0;
        }

        label_t next = parent[label];

        if (next == label)
            return label;

        if (next == 0) {
            fault = true;
            return 0;
        }

        label = next;
    }

    fault = true;
    return 0;
}

static label_t unite_labels(
    label_t a,
    label_t b
) {
#pragma HLS INLINE off

    if (a == 0)
        return b;

    if (b == 0 || a == b)
        return a;

    rank_t rank_a = tree_rank[a];
    rank_t rank_b = tree_rank[b];

    bool swap_needed =
        (rank_a < rank_b) ||
        ((rank_a == rank_b) &&
         (first_label[a] > first_label[b]));

    if (swap_needed) {
        label_t temporary_label = a;
        a = b;
        b = temporary_label;

        rank_t temporary_rank = rank_a;
        rank_a = rank_b;
        rank_b = temporary_rank;
    }

    parent[b] = a;

    if (rank_a == rank_b)
        tree_rank[a] = rank_a + 1;

    if (first_label[b] < first_label[a])
        first_label[a] = first_label[b];

    return a;
}

static void initialize_tables() {
#pragma HLS INLINE off

INITIALIZE_TABLES:
    for (unsigned i = 0; i < TABLE_SIZE; ++i) {
#pragma HLS PIPELINE II=1

        parent[i] = (label_t)i;
        tree_rank[i] = 0;
        first_label[i] = (label_t)i;

        raw_area[i] = 0;
        raw_xmin[i] = (x_t)MAX_WIDTH;
        raw_xmax[i] = 0;
        raw_ymin[i] = (y_t)MAX_HEIGHT;
        raw_ymax[i] = 0;

        final_area[i] = 0;
        final_xmin[i] = (x_t)MAX_WIDTH;
        final_xmax[i] = 0;
        final_ymin[i] = (y_t)MAX_HEIGHT;
        final_ymax[i] = 0;
    }

CLEAR_ROWS:
    for (unsigned x = 0; x < MAX_WIDTH; ++x) {
#pragma HLS PIPELINE II=1

        rows[0][x] = 0;
        rows[1][x] = 0;
    }
}

static void scan_pixels(
    hls::stream<axis_word_t>& input,
    hls::stream<MergeEvent>& merge_events,
    hls::stream<StatEvent>& stat_events,
    uint16_t width,
    uint16_t height,
    uint16_t& next_label,
    uint8_t& status
) {
#pragma HLS INLINE off

    next_label = 1;
    status = 0;

PIXEL_ROWS:
    for (unsigned y = 0; y < height; ++y) {
        unsigned current = y & 1U;
        unsigned previous = current ^ 1U;

        label_t west = 0;
        label_t north_west = 0;

        label_t north =
            (y > 0) ?
            rows[previous][0] :
            (label_t)0;

        label_t north_east =
            (y > 0 && width > 1) ?
            rows[previous][1] :
            (label_t)0;

        bool run_active = false;
        label_t run_label = 0;
        x_t run_x0 = 0;
        x_t run_x1 = 0;

PIXEL_COLUMNS:
        for (unsigned x = 0; x < width; ++x) {
#pragma HLS PIPELINE II=2

            axis_word_t word = input.read();

            label_t neighbours[4];
#pragma HLS ARRAY_PARTITION variable=neighbours complete

            neighbours[0] = west;
            neighbours[1] = north_west;
            neighbours[2] = north;
            neighbours[3] = north_east;

            label_t unique_labels[4];
#pragma HLS ARRAY_PARTITION variable=unique_labels complete

            unique_labels[0] = 0;
            unique_labels[1] = 0;
            unique_labels[2] = 0;
            unique_labels[3] = 0;

            ap_uint<3> unique_count = 0;
            label_t selected = 0;

            if (word.data[8] != 0) {
UNIQUE_NEIGHBOURS:
                for (unsigned index = 0;
                     index < 4;
                     ++index) {
#pragma HLS UNROLL

                    label_t value = neighbours[index];
                    bool duplicate = false;

CHECK_DUPLICATE:
                    for (unsigned check = 0;
                         check < 4;
                         ++check) {
#pragma HLS UNROLL

                        if (check < unique_count &&
                            unique_labels[check] == value) {
                            duplicate = true;
                        }
                    }

                    if (value != 0 && !duplicate) {
                        unique_labels[unique_count] = value;
                        ++unique_count;
                    }
                }

SELECT_MINIMUM:
                for (unsigned index = 0;
                     index < 4;
                     ++index) {
#pragma HLS UNROLL

                    label_t value =
                        unique_labels[index];

                    if (value != 0 &&
                        (selected == 0 ||
                         value < selected)) {
                        selected = value;
                    }
                }

                if (selected == 0) {
                    if (next_label > MAX_LABELS) {
                        status |= 0x01U;
                    } else {
                        selected = (label_t)next_label;
                        ++next_label;
                    }
                }
            }

            rows[current][x] = selected;
            west = selected;

            if (selected == 0) {
                if (run_active) {
                    StatEvent event;
                    event.label = run_label;
                    event.x0 = run_x0;
                    event.x1 = run_x1;
                    event.y = (y_t)y;
                    event.last = 0;

                    stat_events.write(event);
                    run_active = false;
                }
            } else if (!run_active) {
                run_active = true;
                run_label = selected;
                run_x0 = (x_t)x;
                run_x1 = (x_t)x;
            } else if (selected == run_label) {
                run_x1 = (x_t)x;
            } else {
                StatEvent event;
                event.label = run_label;
                event.x0 = run_x0;
                event.x1 = run_x1;
                event.y = (y_t)y;
                event.last = 0;

                stat_events.write(event);

                run_label = selected;
                run_x0 = (x_t)x;
                run_x1 = (x_t)x;
            }

            if (selected != 0) {
                MergeEvent event;
                event.base = selected;
                event.other[0] = 0;
                event.other[1] = 0;
                event.other[2] = 0;
                event.count = 0;
                event.last = 0;

BUILD_MERGE_EVENT:
                for (unsigned index = 0;
                     index < 4;
                     ++index) {
#pragma HLS UNROLL

                    label_t value =
                        unique_labels[index];

                    if (value != 0 &&
                        value != selected) {
                        ap_uint<2> position =
                            event.count;

                        if (position < 3) {
                            event.other[position] = value;
                            event.count = position + 1;
                        }
                    }
                }

                if (event.count != 0)
                    merge_events.write(event);
            }

            north_west = north;
            north = north_east;

            north_east =
                (y > 0 && x + 2U < width) ?
                rows[previous][x + 2U] :
                (label_t)0;
        }

        if (run_active) {
            StatEvent event;
            event.label = run_label;
            event.x0 = run_x0;
            event.x1 = run_x1;
            event.y = (y_t)y;
            event.last = 0;

            stat_events.write(event);
        }
    }

    MergeEvent merge_end;
    merge_end.base = 0;
    merge_end.other[0] = 0;
    merge_end.other[1] = 0;
    merge_end.other[2] = 0;
    merge_end.count = 0;
    merge_end.last = 1;

    merge_events.write(merge_end);

    StatEvent stat_end;
    stat_end.label = 0;
    stat_end.x0 = 0;
    stat_end.x1 = 0;
    stat_end.y = 0;
    stat_end.last = 1;

    stat_events.write(stat_end);
}

static void process_unions(
    hls::stream<MergeEvent>& merge_events,
    bool& fault
) {
#pragma HLS INLINE off

    fault = false;

    bool finished = false;
    bool event_active = false;

    MergeEvent current_event;
    ap_uint<2> current_index = 0;

PROCESS_UNIONS:
    while (!finished) {
#pragma HLS PIPELINE

        if (!event_active) {
            MergeEvent incoming =
                merge_events.read();

            if (incoming.last) {
                finished = true;
            } else {
                current_event = incoming;
                current_index = 0;
                event_active = true;
            }
        } else {
            label_t other =
                current_event.other[current_index];

            label_t root_a =
                root_of(
                    current_event.base,
                    fault
                );

            label_t root_b =
                root_of(
                    other,
                    fault
                );

            if (!fault)
                unite_labels(root_a, root_b);

            if (current_index + 1U >=
                current_event.count) {
                event_active = false;
            } else {
                ++current_index;
            }
        }
    }
}

static void process_stats(
    hls::stream<StatEvent>& stat_events
) {
#pragma HLS INLINE off

    bool finished = false;

PROCESS_STATS:
    while (!finished) {
#pragma HLS PIPELINE

        StatEvent event =
            stat_events.read();

        if (event.last) {
            finished = true;
            continue;
        }

        label_t label = event.label;

        area_t addition =
            (area_t)(
                (unsigned)event.x1 -
                (unsigned)event.x0 +
                1U
            );

        area_t previous_area =
            raw_area[label];

        raw_area[label] =
            previous_area + addition;

        if (previous_area == 0) {
            raw_xmin[label] = event.x0;
            raw_xmax[label] = event.x1;
            raw_ymin[label] = event.y;
            raw_ymax[label] = event.y;
        } else {
            if (event.x0 < raw_xmin[label])
                raw_xmin[label] = event.x0;

            if (event.x1 > raw_xmax[label])
                raw_xmax[label] = event.x1;

            if (event.y < raw_ymin[label])
                raw_ymin[label] = event.y;

            if (event.y > raw_ymax[label])
                raw_ymax[label] = event.y;
        }
    }
}

static void process_frame(
    hls::stream<axis_word_t>& input,
    uint16_t width,
    uint16_t height,
    uint16_t& next_label,
    uint8_t& status,
    bool& fault
) {
#pragma HLS INLINE off
#pragma HLS DATAFLOW

    hls::stream<MergeEvent> merge_events;
    hls::stream<StatEvent> stat_events;

#pragma HLS STREAM variable=merge_events depth=256
#pragma HLS STREAM variable=stat_events depth=256

    scan_pixels(
        input,
        merge_events,
        stat_events,
        width,
        height,
        next_label,
        status
    );

    process_unions(
        merge_events,
        fault
    );

    process_stats(stat_events);
}

static void aggregate_statistics(
    uint16_t next_label,
    bool& fault
) {
#pragma HLS INLINE off

CLEAR_FINAL_STATISTICS:
    for (unsigned i = 0;
         i < next_label;
         ++i) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=1 max=4096

        final_area[i] = 0;
        final_xmin[i] = (x_t)MAX_WIDTH;
        final_xmax[i] = 0;
        final_ymin[i] = (y_t)MAX_HEIGHT;
        final_ymax[i] = 0;
    }

AGGREGATE_LABELS:
    for (unsigned i = 1;
         i < next_label;
         ++i) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=0 max=4095

        label_t root =
            root_of((label_t)i, fault);

        if (fault)
            continue;

        parent[i] = root;

        area_t area = raw_area[i];

        if (area == 0)
            continue;

        area_t accumulated =
            final_area[root];

        if (accumulated == 0) {
            final_area[root] = area;
            final_xmin[root] = raw_xmin[i];
            final_xmax[root] = raw_xmax[i];
            final_ymin[root] = raw_ymin[i];
            final_ymax[root] = raw_ymax[i];
        } else {
            final_area[root] =
                accumulated + area;

            if (raw_xmin[i] < final_xmin[root])
                final_xmin[root] = raw_xmin[i];

            if (raw_xmax[i] > final_xmax[root])
                final_xmax[root] = raw_xmax[i];

            if (raw_ymin[i] < final_ymin[root])
                final_ymin[root] = raw_ymin[i];

            if (raw_ymax[i] > final_ymax[root])
                final_ymax[root] = raw_ymax[i];
        }
    }
}

enum RoiState {
    ROI_CHECK_LABEL,
    ROI_FIND_POSITION,
    ROI_SHIFT,
    ROI_INSERT,
    ROI_FINISHED
};

static void select_rois(
    Roi rois[CCL_MAX_ROIS],
    uint16_t next_label,
    uint32_t min_area,
    uint16_t capacity,
    uint16_t& roi_count,
    uint16_t& qualified
) {
#pragma HLS INLINE off

    roi_count = 0;
    qualified = 0;

    RoiState state = ROI_CHECK_LABEL;

    unsigned label_index = 1;
    unsigned scan_index = 0;
    unsigned position = 0;
    unsigned shift_index = 0;
    unsigned new_count = 0;

    Roi candidate;

ROI_SELECTION_ENGINE:
    while (state != ROI_FINISHED) {
#pragma HLS PIPELINE II=1

        switch (state) {
        case ROI_CHECK_LABEL:
            if (label_index >= next_label) {
                state = ROI_FINISHED;
                break;
            }

            if (parent[label_index] !=
                (label_t)label_index ||
                (uint32_t)final_area[label_index] <
                min_area) {
                ++label_index;
                break;
            }

            ++qualified;

            candidate.x =
                (uint16_t)final_xmin[label_index];

            candidate.y =
                (uint16_t)final_ymin[label_index];

            candidate.width =
                (uint16_t)(
                    (unsigned)final_xmax[label_index] -
                    (unsigned)final_xmin[label_index] +
                    1U
                );

            candidate.height =
                (uint16_t)(
                    (unsigned)final_ymax[label_index] -
                    (unsigned)final_ymin[label_index] +
                    1U
                );

            candidate.area =
                (uint32_t)final_area[label_index];

            candidate.label =
                (uint16_t)first_label[label_index];

            position = roi_count;
            scan_index = 0;
            state = ROI_FIND_POSITION;
            break;

        case ROI_FIND_POSITION:
            if (scan_index < roi_count) {
                if (better(
                    candidate,
                    rois[scan_index]
                )) {
                    position = scan_index;

                    if (position >= capacity) {
                        ++label_index;
                        state = ROI_CHECK_LABEL;
                    } else {
                        new_count =
                            (roi_count < capacity) ?
                            roi_count + 1U :
                            roi_count;

                        shift_index =
                            new_count - 1U;

                        state = ROI_SHIFT;
                    }
                } else {
                    ++scan_index;
                }
            } else {
                position = roi_count;

                if (position >= capacity) {
                    ++label_index;
                    state = ROI_CHECK_LABEL;
                } else {
                    new_count =
                        (roi_count < capacity) ?
                        roi_count + 1U :
                        roi_count;

                    shift_index =
                        new_count - 1U;

                    state = ROI_SHIFT;
                }
            }
            break;

        case ROI_SHIFT:
            if (shift_index > position) {
                rois[shift_index] =
                    rois[shift_index - 1U];

                --shift_index;
            } else {
                state = ROI_INSERT;
            }
            break;

        case ROI_INSERT:
            rois[position] = candidate;
            roi_count = (uint16_t)new_count;
            ++label_index;
            state = ROI_CHECK_LABEL;
            break;

        default:
            state = ROI_FINISHED;
            break;
        }
    }
}

static void output_rois(
    hls::stream<axis_word_t>& output,
    Roi rois[CCL_MAX_ROIS],
    uint16_t roi_count,
    uint16_t qualified,
    uint8_t status
) {
#pragma HLS INLINE off

    uint32_t header =
        ((uint32_t)qualified << 16) |
        ((uint32_t)status << 8) |
        (uint32_t)roi_count;

    emit(
        output,
        header,
        roi_count == 0
    );

OUTPUT_ROIS:
    for (unsigned i = 0;
         i < roi_count;
         ++i) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=0 max=CCL_MAX_ROIS

        emit(
            output,
            (uint32_t)rois[i].x |
            ((uint32_t)rois[i].y << 16),
            false
        );

        emit(
            output,
            (uint32_t)rois[i].width |
            ((uint32_t)rois[i].height << 16),
            false
        );

        emit(
            output,
            rois[i].area,
            false
        );

        emit(
            output,
            (uint32_t)rois[i].label,
            i + 1U == roi_count
        );
    }
}

void axis_ccl_roi_stream(
    hls::stream<axis_word_t>& s_axis,
    hls::stream<axis_word_t>& m_axis,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t max_roi_count
) {
#pragma HLS INTERFACE axis port=s_axis
#pragma HLS INTERFACE axis port=m_axis
#pragma HLS INTERFACE s_axilite port=width bundle=control
#pragma HLS INTERFACE s_axilite port=height bundle=control
#pragma HLS INTERFACE s_axilite port=min_area bundle=control
#pragma HLS INTERFACE s_axilite port=max_roi_count bundle=control
#pragma HLS INTERFACE s_axilite port=return bundle=control

#pragma HLS ARRAY_PARTITION variable=rows complete dim=1

#pragma HLS BIND_STORAGE variable=rows type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=parent type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=tree_rank type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=first_label type=ram_t2p impl=bram

#pragma HLS BIND_STORAGE variable=raw_area type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=raw_xmin type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=raw_xmax type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=raw_ymin type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=raw_ymax type=ram_t2p impl=bram

#pragma HLS BIND_STORAGE variable=final_area type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=final_xmin type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=final_xmax type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=final_ymin type=ram_t2p impl=bram
#pragma HLS BIND_STORAGE variable=final_ymax type=ram_t2p impl=bram

    Roi rois[CCL_MAX_ROIS];

    uint16_t roi_count = 0;
    uint16_t qualified = 0;
    uint16_t next_label = 1;

    uint8_t status = 0;

    bool union_fault = false;
    bool aggregate_fault = false;

    if (width == 0 ||
        width > MAX_WIDTH ||
        height == 0 ||
        height > MAX_HEIGHT ||
        max_roi_count == 0 ||
        max_roi_count > CCL_MAX_ROIS) {
        emit(m_axis, 0x00000200U, true);
        return;
    }

    if (min_area == 0)
        min_area = 1;

    initialize_tables();

    process_frame(
        s_axis,
        width,
        height,
        next_label,
        status,
        union_fault
    );

    if (union_fault) {
        status |= 0x04U;
    } else {
        aggregate_statistics(
            next_label,
            aggregate_fault
        );

        if (aggregate_fault)
            status |= 0x04U;
    }

    if ((status & 0x04U) == 0) {
        select_rois(
            rois,
            next_label,
            min_area,
            max_roi_count,
            roi_count,
            qualified
        );
    }

    output_rois(
        m_axis,
        rois,
        roi_count,
        qualified,
        status
    );
}