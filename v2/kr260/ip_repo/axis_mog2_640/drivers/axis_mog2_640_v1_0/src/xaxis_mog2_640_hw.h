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
// 0x10 : Data signal of model_state
//        bit 31~0 - model_state[31:0] (Read/Write)
// 0x14 : Data signal of model_state
//        bit 31~0 - model_state[63:32] (Read/Write)
// 0x18 : reserved
// 0x1c : Data signal of var_threshold
//        bit 7~0 - var_threshold[7:0] (Read/Write)
//        others  - reserved
// 0x20 : reserved
// 0x24 : Data signal of learning_rate_q16
//        bit 15~0 - learning_rate_q16[15:0] (Read/Write)
//        others   - reserved
// 0x28 : reserved
// 0x2c : Data signal of background_ratio_q16
//        bit 15~0 - background_ratio_q16[15:0] (Read/Write)
//        others   - reserved
// 0x30 : reserved
// 0x34 : Data signal of warmup_frames
//        bit 15~0 - warmup_frames[15:0] (Read/Write)
//        others   - reserved
// 0x38 : reserved
// 0x3c : Data signal of reset_model
//        bit 7~0 - reset_model[7:0] (Read/Write)
//        others  - reserved
// 0x40 : reserved
// 0x44 : Data signal of foreground_pixel_count
//        bit 31~0 - foreground_pixel_count[31:0] (Read)
// 0x48 : Control signal of foreground_pixel_count
//        bit 0  - foreground_pixel_count_ap_vld (Read/COR)
//        others - reserved
// 0x54 : Data signal of model_age
//        bit 15~0 - model_age[15:0] (Read)
//        others   - reserved
// 0x58 : Control signal of model_age
//        bit 0  - model_age_ap_vld (Read/COR)
//        others - reserved
// 0x64 : Data signal of channel_select
//        bit 7~0 - channel_select[7:0] (Read/Write)
//        others  - reserved
// 0x68 : reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL                     0x00
#define XAXIS_MOG2_640_CONTROL_ADDR_GIE                         0x04
#define XAXIS_MOG2_640_CONTROL_ADDR_IER                         0x08
#define XAXIS_MOG2_640_CONTROL_ADDR_ISR                         0x0c
#define XAXIS_MOG2_640_CONTROL_ADDR_MODEL_STATE_DATA            0x10
#define XAXIS_MOG2_640_CONTROL_BITS_MODEL_STATE_DATA            64
#define XAXIS_MOG2_640_CONTROL_ADDR_VAR_THRESHOLD_DATA          0x1c
#define XAXIS_MOG2_640_CONTROL_BITS_VAR_THRESHOLD_DATA          8
#define XAXIS_MOG2_640_CONTROL_ADDR_LEARNING_RATE_Q16_DATA      0x24
#define XAXIS_MOG2_640_CONTROL_BITS_LEARNING_RATE_Q16_DATA      16
#define XAXIS_MOG2_640_CONTROL_ADDR_BACKGROUND_RATIO_Q16_DATA   0x2c
#define XAXIS_MOG2_640_CONTROL_BITS_BACKGROUND_RATIO_Q16_DATA   16
#define XAXIS_MOG2_640_CONTROL_ADDR_WARMUP_FRAMES_DATA          0x34
#define XAXIS_MOG2_640_CONTROL_BITS_WARMUP_FRAMES_DATA          16
#define XAXIS_MOG2_640_CONTROL_ADDR_RESET_MODEL_DATA            0x3c
#define XAXIS_MOG2_640_CONTROL_BITS_RESET_MODEL_DATA            8
#define XAXIS_MOG2_640_CONTROL_ADDR_FOREGROUND_PIXEL_COUNT_DATA 0x44
#define XAXIS_MOG2_640_CONTROL_BITS_FOREGROUND_PIXEL_COUNT_DATA 32
#define XAXIS_MOG2_640_CONTROL_ADDR_FOREGROUND_PIXEL_COUNT_CTRL 0x48
#define XAXIS_MOG2_640_CONTROL_ADDR_MODEL_AGE_DATA              0x54
#define XAXIS_MOG2_640_CONTROL_BITS_MODEL_AGE_DATA              16
#define XAXIS_MOG2_640_CONTROL_ADDR_MODEL_AGE_CTRL              0x58
#define XAXIS_MOG2_640_CONTROL_ADDR_CHANNEL_SELECT_DATA         0x64
#define XAXIS_MOG2_640_CONTROL_BITS_CHANNEL_SELECT_DATA         8

