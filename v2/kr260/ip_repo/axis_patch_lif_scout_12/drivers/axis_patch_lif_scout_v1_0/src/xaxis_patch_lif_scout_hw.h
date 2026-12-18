// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// control
// 0x00 : Control signals
//        bit 0  - ap_start (Read/Write/COH)
//        bit 1  - ap_done (Read/COR)
//        bit 2  - ap_idle (Read)
//        bit 3  - ap_ready (Read/COR)
//        bit 7  - auto_restart (Read/Write)
//        bit 9  - interrupt (Read)
//        others - reserved
// 0x04 : Global Interrupt Enable Register
//        bit 0  - Global Interrupt Enable (Read/Write)
//        others - reserved
// 0x08 : IP Interrupt Enable Register (Read/Write)
//        bit 0 - enable ap_done interrupt (Read/Write)
//        bit 1 - enable ap_ready interrupt (Read/Write)
//        others - reserved
// 0x0c : IP Interrupt Status Register (Read/TOW)
//        bit 0 - ap_done (Read/TOW)
//        bit 1 - ap_ready (Read/TOW)
//        others - reserved
// 0x10 : Data signal of lif_threshold_q13
//        bit 15~0 - lif_threshold_q13[15:0] (Read/Write)
//        others   - reserved
// 0x14 : reserved
// 0x18 : Data signal of reset_state
//        bit 7~0 - reset_state[7:0] (Read/Write)
//        others  - reserved
// 0x1c : reserved
// 0x20 : Data signal of channel_select
//        bit 7~0 - channel_select[7:0] (Read/Write)
//        others  - reserved
// 0x24 : reserved
// 0x28 : Data signal of active_tile_count
//        bit 15~0 - active_tile_count[15:0] (Read)
//        others   - reserved
// 0x2c : Control signal of active_tile_count
//        bit 0  - active_tile_count_ap_vld (Read/COR)
//        others - reserved
// 0x38 : Data signal of spike_patch_count
//        bit 15~0 - spike_patch_count[15:0] (Read)
//        others   - reserved
// 0x3c : Control signal of spike_patch_count
//        bit 0  - spike_patch_count_ap_vld (Read/COR)
//        others - reserved
// 0x48 : Data signal of flicker_detected
//        bit 7~0 - flicker_detected[7:0] (Read)
//        others  - reserved
// 0x4c : Control signal of flicker_detected
//        bit 0  - flicker_detected_ap_vld (Read/COR)
//        others - reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL                0x00
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_GIE                    0x04
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER                    0x08
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ISR                    0x0c
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_LIF_THRESHOLD_Q13_DATA 0x10
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_LIF_THRESHOLD_Q13_DATA 16
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_RESET_STATE_DATA       0x18
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_RESET_STATE_DATA       8
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_CHANNEL_SELECT_DATA    0x20
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_CHANNEL_SELECT_DATA    8
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ACTIVE_TILE_COUNT_DATA 0x28
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_ACTIVE_TILE_COUNT_DATA 16
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ACTIVE_TILE_COUNT_CTRL 0x2c
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_SPIKE_PATCH_COUNT_DATA 0x38
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_SPIKE_PATCH_COUNT_DATA 16
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_SPIKE_PATCH_COUNT_CTRL 0x3c
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_FLICKER_DETECTED_DATA  0x48
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_BITS_FLICKER_DETECTED_DATA  8
#define XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_FLICKER_DETECTED_CTRL  0x4c

