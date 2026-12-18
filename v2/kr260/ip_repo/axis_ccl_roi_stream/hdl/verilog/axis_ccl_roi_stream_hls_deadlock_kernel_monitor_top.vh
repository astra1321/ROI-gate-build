
wire kernel_monitor_reset;
wire kernel_monitor_clock;
wire kernel_monitor_report;
assign kernel_monitor_reset = ~ap_rst_n;
assign kernel_monitor_clock = ap_clk;
assign kernel_monitor_report = 1'b0;
wire [3:0] axis_block_sigs;
wire [8:0] inst_idle_sigs;
wire [2:0] inst_block_sigs;
wire kernel_block;

assign axis_block_sigs[0] = ~m_axis_TDATA_blk_n;
assign axis_block_sigs[1] = ~grp_process_frame_fu_294.scan_pixels_U0.grp_scan_pixels_Pipeline_PIXEL_COLUMNS_fu_218.s_axis_TDATA_blk_n;
assign axis_block_sigs[2] = ~grp_output_rois_fu_385.m_axis_TDATA_blk_n;
assign axis_block_sigs[3] = ~grp_output_rois_fu_385.grp_output_rois_Pipeline_OUTPUT_ROIS_fu_100.m_axis_TDATA_blk_n;

assign inst_idle_sigs[0] = grp_process_frame_fu_294.scan_pixels_U0.ap_idle;
assign inst_block_sigs[0] = (grp_process_frame_fu_294.scan_pixels_U0.ap_done & ~grp_process_frame_fu_294.scan_pixels_U0.ap_continue) | ~grp_process_frame_fu_294.scan_pixels_U0.merge_events_blk_n | ~grp_process_frame_fu_294.scan_pixels_U0.grp_scan_pixels_Pipeline_PIXEL_COLUMNS_fu_218.merge_events_blk_n | ~grp_process_frame_fu_294.scan_pixels_U0.stat_events_blk_n | ~grp_process_frame_fu_294.scan_pixels_U0.grp_scan_pixels_Pipeline_PIXEL_COLUMNS_fu_218.stat_events_blk_n;
assign inst_idle_sigs[1] = grp_process_frame_fu_294.process_unions_U0.ap_idle;
assign inst_block_sigs[1] = (grp_process_frame_fu_294.process_unions_U0.ap_done & ~grp_process_frame_fu_294.process_unions_U0.ap_continue) | ~grp_process_frame_fu_294.process_unions_U0.merge_events_blk_n;
assign inst_idle_sigs[2] = grp_process_frame_fu_294.process_stats_U0.ap_idle;
assign inst_block_sigs[2] = (grp_process_frame_fu_294.process_stats_U0.ap_done & ~grp_process_frame_fu_294.process_stats_U0.ap_continue) | ~grp_process_frame_fu_294.process_stats_U0.stat_events_blk_n;

assign inst_idle_sigs[3] = 1'b0;
assign inst_idle_sigs[4] = grp_process_frame_fu_294.ap_idle;
assign inst_idle_sigs[5] = grp_process_frame_fu_294.scan_pixels_U0.ap_idle;
assign inst_idle_sigs[6] = grp_process_frame_fu_294.scan_pixels_U0.grp_scan_pixels_Pipeline_PIXEL_COLUMNS_fu_218.ap_idle;
assign inst_idle_sigs[7] = grp_output_rois_fu_385.ap_idle;
assign inst_idle_sigs[8] = grp_output_rois_fu_385.grp_output_rois_Pipeline_OUTPUT_ROIS_fu_100.ap_idle;

axis_ccl_roi_stream_hls_deadlock_idx0_monitor axis_ccl_roi_stream_hls_deadlock_idx0_monitor_U (
    .clock(kernel_monitor_clock),
    .reset(kernel_monitor_reset),
    .axis_block_sigs(axis_block_sigs),
    .inst_idle_sigs(inst_idle_sigs),
    .inst_block_sigs(inst_block_sigs),
    .block(kernel_block)
);


always @ (kernel_block or kernel_monitor_reset) begin
    if (kernel_block == 1'b1 && kernel_monitor_reset == 1'b0) begin
        find_kernel_block = 1'b1;
    end
    else begin
        find_kernel_block = 1'b0;
    end
end
