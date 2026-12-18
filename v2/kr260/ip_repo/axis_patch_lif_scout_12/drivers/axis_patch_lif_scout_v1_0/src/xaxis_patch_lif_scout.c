// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_patch_lif_scout.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_patch_lif_scout_CfgInitialize(XAxis_patch_lif_scout *InstancePtr, XAxis_patch_lif_scout_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_patch_lif_scout_Start(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_patch_lif_scout_IsDone(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_patch_lif_scout_IsIdle(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_patch_lif_scout_IsReady(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_patch_lif_scout_EnableAutoRestart(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_patch_lif_scout_DisableAutoRestart(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_patch_lif_scout_Set_lif_threshold_q13(XAxis_patch_lif_scout *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_LIF_THRESHOLD_Q13_DATA, Data);
}

u32 XAxis_patch_lif_scout_Get_lif_threshold_q13(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_LIF_THRESHOLD_Q13_DATA);
    return Data;
}

void XAxis_patch_lif_scout_Set_reset_state(XAxis_patch_lif_scout *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_RESET_STATE_DATA, Data);
}

u32 XAxis_patch_lif_scout_Get_reset_state(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_RESET_STATE_DATA);
    return Data;
}

void XAxis_patch_lif_scout_Set_channel_select(XAxis_patch_lif_scout *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_CHANNEL_SELECT_DATA, Data);
}

u32 XAxis_patch_lif_scout_Get_channel_select(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_CHANNEL_SELECT_DATA);
    return Data;
}

u32 XAxis_patch_lif_scout_Get_active_tile_count(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ACTIVE_TILE_COUNT_DATA);
    return Data;
}

u32 XAxis_patch_lif_scout_Get_active_tile_count_vld(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ACTIVE_TILE_COUNT_CTRL);
    return Data & 0x1;
}

u32 XAxis_patch_lif_scout_Get_spike_patch_count(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_SPIKE_PATCH_COUNT_DATA);
    return Data;
}

u32 XAxis_patch_lif_scout_Get_spike_patch_count_vld(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_SPIKE_PATCH_COUNT_CTRL);
    return Data & 0x1;
}

u32 XAxis_patch_lif_scout_Get_flicker_detected(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_FLICKER_DETECTED_DATA);
    return Data;
}

u32 XAxis_patch_lif_scout_Get_flicker_detected_vld(XAxis_patch_lif_scout *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_FLICKER_DETECTED_CTRL);
    return Data & 0x1;
}

void XAxis_patch_lif_scout_InterruptGlobalEnable(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_GIE, 1);
}

void XAxis_patch_lif_scout_InterruptGlobalDisable(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_GIE, 0);
}

void XAxis_patch_lif_scout_InterruptEnable(XAxis_patch_lif_scout *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER);
    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_patch_lif_scout_InterruptDisable(XAxis_patch_lif_scout *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER);
    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_patch_lif_scout_InterruptClear(XAxis_patch_lif_scout *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_patch_lif_scout_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_patch_lif_scout_InterruptGetEnabled(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_IER);
}

u32 XAxis_patch_lif_scout_InterruptGetStatus(XAxis_patch_lif_scout *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_patch_lif_scout_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_PATCH_LIF_SCOUT_CONTROL_ADDR_ISR);
}

