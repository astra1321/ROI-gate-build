// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_tile_history_diff.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_tile_history_diff_CfgInitialize(XAxis_tile_history_diff *InstancePtr, XAxis_tile_history_diff_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_tile_history_diff_Start(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_tile_history_diff_IsDone(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_tile_history_diff_IsIdle(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_tile_history_diff_IsReady(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_tile_history_diff_EnableAutoRestart(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_tile_history_diff_DisableAutoRestart(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_tile_history_diff_Set_threshold(XAxis_tile_history_diff *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_THRESHOLD_DATA, Data);
}

u32 XAxis_tile_history_diff_Get_threshold(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_THRESHOLD_DATA);
    return Data;
}

void XAxis_tile_history_diff_Set_reset_history(XAxis_tile_history_diff *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_RESET_HISTORY_DATA, Data);
}

u32 XAxis_tile_history_diff_Get_reset_history(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_RESET_HISTORY_DATA);
    return Data;
}

void XAxis_tile_history_diff_Set_channel_select(XAxis_tile_history_diff *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CHANNEL_SELECT_DATA, Data);
}

u32 XAxis_tile_history_diff_Get_channel_select(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CHANNEL_SELECT_DATA);
    return Data;
}

u32 XAxis_tile_history_diff_Get_active_tile_count(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ACTIVE_TILE_COUNT_DATA);
    return Data;
}

u32 XAxis_tile_history_diff_Get_active_tile_count_vld(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ACTIVE_TILE_COUNT_CTRL);
    return Data & 0x1;
}

u32 XAxis_tile_history_diff_Get_cold_tile_count(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_COLD_TILE_COUNT_DATA);
    return Data;
}

u32 XAxis_tile_history_diff_Get_cold_tile_count_vld(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_COLD_TILE_COUNT_CTRL);
    return Data & 0x1;
}

u32 XAxis_tile_history_diff_Get_cache_overflow(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CACHE_OVERFLOW_DATA);
    return Data;
}

u32 XAxis_tile_history_diff_Get_cache_overflow_vld(XAxis_tile_history_diff *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_CACHE_OVERFLOW_CTRL);
    return Data & 0x1;
}

void XAxis_tile_history_diff_InterruptGlobalEnable(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_GIE, 1);
}

void XAxis_tile_history_diff_InterruptGlobalDisable(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_GIE, 0);
}

void XAxis_tile_history_diff_InterruptEnable(XAxis_tile_history_diff *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER);
    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_tile_history_diff_InterruptDisable(XAxis_tile_history_diff *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER);
    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_tile_history_diff_InterruptClear(XAxis_tile_history_diff *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_tile_history_diff_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_tile_history_diff_InterruptGetEnabled(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_IER);
}

u32 XAxis_tile_history_diff_InterruptGetStatus(XAxis_tile_history_diff *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_tile_history_diff_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_TILE_HISTORY_DIFF_CONTROL_ADDR_ISR);
}

