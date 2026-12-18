// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_ccl_roi_stream.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_ccl_roi_stream_CfgInitialize(XAxis_ccl_roi_stream *InstancePtr, XAxis_ccl_roi_stream_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_ccl_roi_stream_Start(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_ccl_roi_stream_IsDone(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_ccl_roi_stream_IsIdle(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_ccl_roi_stream_IsReady(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_ccl_roi_stream_EnableAutoRestart(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_ccl_roi_stream_DisableAutoRestart(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_ccl_roi_stream_Set_width(XAxis_ccl_roi_stream *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_WIDTH_DATA, Data);
}

u32 XAxis_ccl_roi_stream_Get_width(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_WIDTH_DATA);
    return Data;
}

void XAxis_ccl_roi_stream_Set_height(XAxis_ccl_roi_stream *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_HEIGHT_DATA, Data);
}

u32 XAxis_ccl_roi_stream_Get_height(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_HEIGHT_DATA);
    return Data;
}

void XAxis_ccl_roi_stream_Set_min_area(XAxis_ccl_roi_stream *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_MIN_AREA_DATA, Data);
}

u32 XAxis_ccl_roi_stream_Get_min_area(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_MIN_AREA_DATA);
    return Data;
}

void XAxis_ccl_roi_stream_Set_max_roi_count(XAxis_ccl_roi_stream *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_MAX_ROI_COUNT_DATA, Data);
}

u32 XAxis_ccl_roi_stream_Get_max_roi_count(XAxis_ccl_roi_stream *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_MAX_ROI_COUNT_DATA);
    return Data;
}

void XAxis_ccl_roi_stream_InterruptGlobalEnable(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_GIE, 1);
}

void XAxis_ccl_roi_stream_InterruptGlobalDisable(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_GIE, 0);
}

void XAxis_ccl_roi_stream_InterruptEnable(XAxis_ccl_roi_stream *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_IER);
    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_ccl_roi_stream_InterruptDisable(XAxis_ccl_roi_stream *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_IER);
    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_ccl_roi_stream_InterruptClear(XAxis_ccl_roi_stream *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_ccl_roi_stream_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_ccl_roi_stream_InterruptGetEnabled(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_IER);
}

u32 XAxis_ccl_roi_stream_InterruptGetStatus(XAxis_ccl_roi_stream *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_ccl_roi_stream_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_CCL_ROI_STREAM_CONTROL_ADDR_ISR);
}

