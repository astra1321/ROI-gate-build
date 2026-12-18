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
// 0x10 : Data signal of src_width
//        bit 31~0 - src_width[31:0] (Read/Write)
// 0x14 : reserved
// 0x18 : Data signal of src_height
//        bit 31~0 - src_height[31:0] (Read/Write)
// 0x1c : reserved
// 0x20 : Data signal of dst_width
//        bit 31~0 - dst_width[31:0] (Read/Write)
// 0x24 : reserved
// 0x28 : Data signal of dst_height
//        bit 31~0 - dst_height[31:0] (Read/Write)
// 0x2c : reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL         0x00
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_GIE             0x04
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER             0x08
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_ISR             0x0c
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_WIDTH_DATA  0x10
#define XAXIS_RESIZE_GRAY_CONTROL_BITS_SRC_WIDTH_DATA  32
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_HEIGHT_DATA 0x18
#define XAXIS_RESIZE_GRAY_CONTROL_BITS_SRC_HEIGHT_DATA 32
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_WIDTH_DATA  0x20
#define XAXIS_RESIZE_GRAY_CONTROL_BITS_DST_WIDTH_DATA  32
#define XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_HEIGHT_DATA 0x28
#define XAXIS_RESIZE_GRAY_CONTROL_BITS_DST_HEIGHT_DATA 32

