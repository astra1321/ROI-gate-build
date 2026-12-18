
wire kernel_monitor_reset;
wire kernel_monitor_clock;
wire kernel_monitor_report;
assign kernel_monitor_reset = ~ap_rst_n;
assign kernel_monitor_clock = ap_clk;
assign kernel_monitor_report = 1'b0;
wire [1:0] axis_block_sigs;
wire [7:0] inst_idle_sigs;
wire [3:0] inst_block_sigs;
wire kernel_block;

assign axis_block_sigs[0] = ~grp_process_frame_dataflow_fu_256.compute_model_U0.grp_compute_model_Pipeline_COMPUTE_MODEL_fu_121.mask_axis_TDATA_blk_n;
assign axis_block_sigs[1] = ~grp_process_frame_dataflow_fu_256.compute_model_U0.grp_compute_model_Pipeline_COMPUTE_MODEL_fu_121.s_axis_TDATA_blk_n;

assign inst_idle_sigs[0] = grp_process_frame_dataflow_fu_256.entry_proc_U0.ap_idle;
assign inst_block_sigs[0] = (grp_process_frame_dataflow_fu_256.entry_proc_U0.ap_done & ~grp_process_frame_dataflow_fu_256.entry_proc_U0.ap_continue) | ~grp_process_frame_dataflow_fu_256.entry_proc_U0.suppress_output_val_c_blk_n | ~grp_process_frame_dataflow_fu_256.entry_proc_U0.learning_rate_val_c_blk_n | ~grp_process_frame_dataflow_fu_256.entry_proc_U0.threshold_val_c_blk_n | ~grp_process_frame_dataflow_fu_256.entry_proc_U0.background_ratio_val_c_blk_n;
assign inst_idle_sigs[1] = grp_process_frame_dataflow_fu_256.load_model_U0.ap_idle;
assign inst_block_sigs[1] = (grp_process_frame_dataflow_fu_256.load_model_U0.ap_done & ~grp_process_frame_dataflow_fu_256.load_model_U0.ap_continue) | ~grp_process_frame_dataflow_fu_256.load_model_U0.grp_load_model_Pipeline_LOAD_MODEL_fu_96.previous_states_blk_n | ~grp_process_frame_dataflow_fu_256.load_model_U0.model_state_c_blk_n | ~grp_process_frame_dataflow_fu_256.load_model_U0.initialize_model_val_c_blk_n;
assign inst_idle_sigs[2] = grp_process_frame_dataflow_fu_256.compute_model_U0.ap_idle;
assign inst_block_sigs[2] = (grp_process_frame_dataflow_fu_256.compute_model_U0.ap_done & ~grp_process_frame_dataflow_fu_256.compute_model_U0.ap_continue) | ~grp_process_frame_dataflow_fu_256.compute_model_U0.grp_compute_model_Pipeline_COMPUTE_MODEL_fu_121.previous_states_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.grp_compute_model_Pipeline_COMPUTE_MODEL_fu_121.updated_states_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.initialize_model_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.suppress_output_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.learning_rate_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.threshold_blk_n | ~grp_process_frame_dataflow_fu_256.compute_model_U0.background_ratio_blk_n;
assign inst_idle_sigs[3] = grp_process_frame_dataflow_fu_256.store_model_U0.ap_idle;
assign inst_block_sigs[3] = (grp_process_frame_dataflow_fu_256.store_model_U0.ap_done & ~grp_process_frame_dataflow_fu_256.store_model_U0.ap_continue) | ~grp_process_frame_dataflow_fu_256.store_model_U0.model_state_blk_n | ~grp_process_frame_dataflow_fu_256.store_model_U0.grp_store_model_Pipeline_STORE_MODEL_fu_66.updated_states_blk_n;

assign inst_idle_sigs[4] = 1'b0;
assign inst_idle_sigs[5] = grp_process_frame_dataflow_fu_256.ap_idle;
assign inst_idle_sigs[6] = grp_process_frame_dataflow_fu_256.compute_model_U0.ap_idle;
assign inst_idle_sigs[7] = grp_process_frame_dataflow_fu_256.compute_model_U0.grp_compute_model_Pipeline_COMPUTE_MODEL_fu_121.ap_idle;

axis_mog2_640_hls_deadlock_idx0_monitor axis_mog2_640_hls_deadlock_idx0_monitor_U (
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
