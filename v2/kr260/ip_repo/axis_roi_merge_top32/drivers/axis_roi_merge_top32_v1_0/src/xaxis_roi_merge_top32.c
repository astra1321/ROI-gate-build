// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_roi_merge_top32.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_roi_merge_top32_CfgInitialize(XAxis_roi_merge_top32 *InstancePtr, XAxis_roi_merge_top32_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_roi_merge_top32_Start(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_roi_merge_top32_IsDone(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_roi_merge_top32_IsIdle(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_roi_merge_top32_IsReady(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_roi_merge_top32_EnableAutoRestart(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_roi_merge_top32_DisableAutoRestart(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_roi_merge_top32_Set_margin_x_min(XAxis_roi_merge_top32 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_MARGIN_X_MIN_DATA, Data);
}

u32 XAxis_roi_merge_top32_Get_margin_x_min(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_MARGIN_X_MIN_DATA);
    return Data;
}

void XAxis_roi_merge_top32_Set_margin_y_min(XAxis_roi_merge_top32 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_MARGIN_Y_MIN_DATA, Data);
}

u32 XAxis_roi_merge_top32_Get_margin_y_min(XAxis_roi_merge_top32 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_MARGIN_Y_MIN_DATA);
    return Data;
}

void XAxis_roi_merge_top32_InterruptGlobalEnable(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_GIE, 1);
}

void XAxis_roi_merge_top32_InterruptGlobalDisable(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_GIE, 0);
}

void XAxis_roi_merge_top32_InterruptEnable(XAxis_roi_merge_top32 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_IER);
    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_roi_merge_top32_InterruptDisable(XAxis_roi_merge_top32 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_IER);
    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_roi_merge_top32_InterruptClear(XAxis_roi_merge_top32 *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_roi_merge_top32_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_roi_merge_top32_InterruptGetEnabled(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_IER);
}

u32 XAxis_roi_merge_top32_InterruptGetStatus(XAxis_roi_merge_top32 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_roi_merge_top32_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_ROI_MERGE_TOP32_CONTROL_ADDR_ISR);
}

