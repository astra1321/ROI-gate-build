
wire kernel_monitor_reset;
wire kernel_monitor_clock;
wire kernel_monitor_report;
assign kernel_monitor_reset = ~ap_rst_n;
assign kernel_monitor_clock = ap_clk;
assign kernel_monitor_report = 1'b0;
wire [1:0] axis_block_sigs;
wire [6:0] inst_idle_sigs;
wire [1:0] inst_block_sigs;
wire kernel_block;

assign axis_block_sigs[0] = ~morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.grp_morphology_5x5_true_stream_stream_ap_uint_1_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_128.input_stream_TDATA_blk_n;
assign axis_block_sigs[1] = ~morphology_5x5_false_stream_stream_axis_0_U0.grp_morphology_5x5_false_stream_stream_axis_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_106.output_stream_TDATA_blk_n;

assign inst_idle_sigs[0] = morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.ap_idle;
assign inst_block_sigs[0] = (morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.ap_done & ~morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.ap_continue) | ~morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.grp_morphology_5x5_true_stream_stream_ap_uint_1_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_128.dilation_stream_blk_n | ~morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.width_c_blk_n | ~morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.height_c_blk_n;
assign inst_idle_sigs[1] = morphology_5x5_false_stream_stream_axis_0_U0.ap_idle;
assign inst_block_sigs[1] = (morphology_5x5_false_stream_stream_axis_0_U0.ap_done & ~morphology_5x5_false_stream_stream_axis_0_U0.ap_continue) | ~morphology_5x5_false_stream_stream_axis_0_U0.grp_morphology_5x5_false_stream_stream_axis_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_106.dilation_stream_blk_n | ~morphology_5x5_false_stream_stream_axis_0_U0.width_blk_n | ~morphology_5x5_false_stream_stream_axis_0_U0.height_blk_n;

assign inst_idle_sigs[2] = 1'b0;
assign inst_idle_sigs[3] = morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.ap_idle;
assign inst_idle_sigs[4] = morphology_5x5_true_stream_axis_0_stream_ap_uint_1_0_U0.grp_morphology_5x5_true_stream_stream_ap_uint_1_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_128.ap_idle;
assign inst_idle_sigs[5] = morphology_5x5_false_stream_stream_axis_0_U0.ap_idle;
assign inst_idle_sigs[6] = morphology_5x5_false_stream_stream_axis_0_U0.grp_morphology_5x5_false_stream_stream_axis_0_Pipeline_ROW_LOOP_COLUMN_LOOP_fu_106.ap_idle;

axis_binary_closing_hls_deadlock_idx0_monitor axis_binary_closing_hls_deadlock_idx0_monitor_U (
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
