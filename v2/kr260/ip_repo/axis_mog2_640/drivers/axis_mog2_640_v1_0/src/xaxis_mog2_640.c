// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_mog2_640.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_mog2_640_CfgInitialize(XAxis_mog2_640 *InstancePtr, XAxis_mog2_640_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_mog2_640_Start(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_mog2_640_IsDone(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_mog2_640_IsIdle(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_mog2_640_IsReady(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_mog2_640_EnableAutoRestart(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_mog2_640_DisableAutoRestart(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_mog2_640_Set_model_state(XAxis_mog2_640 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_STATE_DATA, (u32)(Data));
    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_STATE_DATA + 4, (u32)(Data >> 32));
}

u64 XAxis_mog2_640_Get_model_state(XAxis_mog2_640 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_STATE_DATA);
    Data += (u64)XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_STATE_DATA + 4) << 32;
    return Data;
}

void XAxis_mog2_640_Set_var_threshold(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_VAR_THRESHOLD_DATA, Data);
}

u32 XAxis_mog2_640_Get_var_threshold(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_VAR_THRESHOLD_DATA);
    return Data;
}

void XAxis_mog2_640_Set_learning_rate_q16(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_LEARNING_RATE_Q16_DATA, Data);
}

u32 XAxis_mog2_640_Get_learning_rate_q16(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_LEARNING_RATE_Q16_DATA);
    return Data;
}

void XAxis_mog2_640_Set_background_ratio_q16(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_BACKGROUND_RATIO_Q16_DATA, Data);
}

u32 XAxis_mog2_640_Get_background_ratio_q16(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_BACKGROUND_RATIO_Q16_DATA);
    return Data;
}

void XAxis_mog2_640_Set_warmup_frames(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_WARMUP_FRAMES_DATA, Data);
}

u32 XAxis_mog2_640_Get_warmup_frames(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_WARMUP_FRAMES_DATA);
    return Data;
}

void XAxis_mog2_640_Set_reset_model(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_RESET_MODEL_DATA, Data);
}

u32 XAxis_mog2_640_Get_reset_model(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_RESET_MODEL_DATA);
    return Data;
}

u32 XAxis_mog2_640_Get_foreground_pixel_count(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_FOREGROUND_PIXEL_COUNT_DATA);
    return Data;
}

u32 XAxis_mog2_640_Get_foreground_pixel_count_vld(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_FOREGROUND_PIXEL_COUNT_CTRL);
    return Data & 0x1;
}

u32 XAxis_mog2_640_Get_model_age(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_AGE_DATA);
    return Data;
}

u32 XAxis_mog2_640_Get_model_age_vld(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_MODEL_AGE_CTRL);
    return Data & 0x1;
}

void XAxis_mog2_640_Set_channel_select(XAxis_mog2_640 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_CHANNEL_SELECT_DATA, Data);
}

u32 XAxis_mog2_640_Get_channel_select(XAxis_mog2_640 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_CHANNEL_SELECT_DATA);
    return Data;
}

void XAxis_mog2_640_InterruptGlobalEnable(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_GIE, 1);
}

void XAxis_mog2_640_InterruptGlobalDisable(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_GIE, 0);
}

void XAxis_mog2_640_InterruptEnable(XAxis_mog2_640 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_IER);
    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_mog2_640_InterruptDisable(XAxis_mog2_640 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_IER);
    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_mog2_640_InterruptClear(XAxis_mog2_640 *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_mog2_640_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_mog2_640_InterruptGetEnabled(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_IER);
}

u32 XAxis_mog2_640_InterruptGetStatus(XAxis_mog2_640 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_mog2_640_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_MOG2_640_CONTROL_ADDR_ISR);
}

