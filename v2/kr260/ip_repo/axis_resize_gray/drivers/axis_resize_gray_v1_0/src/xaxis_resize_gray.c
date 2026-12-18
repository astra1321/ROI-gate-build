// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_resize_gray.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_resize_gray_CfgInitialize(XAxis_resize_gray *InstancePtr, XAxis_resize_gray_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_resize_gray_Start(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_resize_gray_IsDone(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_resize_gray_IsIdle(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_resize_gray_IsReady(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_resize_gray_EnableAutoRestart(XAxis_resize_gray *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_resize_gray_DisableAutoRestart(XAxis_resize_gray *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_resize_gray_Set_src_width(XAxis_resize_gray *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_WIDTH_DATA, Data);
}

u32 XAxis_resize_gray_Get_src_width(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_WIDTH_DATA);
    return Data;
}

void XAxis_resize_gray_Set_src_height(XAxis_resize_gray *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_HEIGHT_DATA, Data);
}

u32 XAxis_resize_gray_Get_src_height(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_SRC_HEIGHT_DATA);
    return Data;
}

void XAxis_resize_gray_Set_dst_width(XAxis_resize_gray *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_WIDTH_DATA, Data);
}

u32 XAxis_resize_gray_Get_dst_width(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_WIDTH_DATA);
    return Data;
}

void XAxis_resize_gray_Set_dst_height(XAxis_resize_gray *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_HEIGHT_DATA, Data);
}

u32 XAxis_resize_gray_Get_dst_height(XAxis_resize_gray *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_DST_HEIGHT_DATA);
    return Data;
}

void XAxis_resize_gray_InterruptGlobalEnable(XAxis_resize_gray *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_GIE, 1);
}

void XAxis_resize_gray_InterruptGlobalDisable(XAxis_resize_gray *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_GIE, 0);
}

void XAxis_resize_gray_InterruptEnable(XAxis_resize_gray *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER);
    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_resize_gray_InterruptDisable(XAxis_resize_gray *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER);
    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_resize_gray_InterruptClear(XAxis_resize_gray *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_resize_gray_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_resize_gray_InterruptGetEnabled(XAxis_resize_gray *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_IER);
}

u32 XAxis_resize_gray_InterruptGetStatus(XAxis_resize_gray *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_resize_gray_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_RESIZE_GRAY_CONTROL_ADDR_ISR);
}

