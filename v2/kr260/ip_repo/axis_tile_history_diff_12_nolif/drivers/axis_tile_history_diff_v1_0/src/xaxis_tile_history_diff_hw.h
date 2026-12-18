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
// 0x10 : Data signal of threshold
//        bit 7~0 - threshold[7:0] (Read/Write)
//        others  - reserved
// 0x14 : reserved
// 0x18 : Data signal of reset_history
//        bit 7~0 - reset_history[7:0] (Read/Write)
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
// 0x38 : Data signal of cold_tile_count
//        bit 15~0 - cold_tile_count[15:0] (Read)
//        others   - reserved
// 0x3c : Control signal of cold_tile_count
//        bit 0  - cold_tile_count_ap_vld (Read/COR)
//        others - reserved
// 0x48 : Data signal of cache_overflow
//        bit 7~0 - cache_overflow[7:0] (Read)
//        others  - reserved
// 0x4c : Control signal of cache_overflow
//        bit 0  - cache_overflow_ap_vld (Read/COR)
//        others - reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL                0x00
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_GIE                    0x04
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER                    0x08
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ISR                    0x0c
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_THRESHOLD_DATA         0x10
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_THRESHOLD_DATA         8
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_RESET_HISTORY_DATA     0x18
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_RESET_HISTORY_DATA     8
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CHANNEL_SELECT_DATA    0x20
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_CHANNEL_SELECT_DATA    8
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ACTIVE_TILE_COUNT_DATA 0x28
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_ACTIVE_TILE_COUNT_DATA 16
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ACTIVE_TILE_COUNT_CTRL 0x2c
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_COLD_TILE_COUNT_DATA   0x38
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_COLD_TILE_COUNT_DATA   16
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_COLD_TILE_COUNT_CTRL   0x3c
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CACHE_OVERFLOW_DATA    0x48
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_BITS_CACHE_OVERFLOW_DATA    8
#define XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CACHE_OVERFLOW_CTRL    0x4c

