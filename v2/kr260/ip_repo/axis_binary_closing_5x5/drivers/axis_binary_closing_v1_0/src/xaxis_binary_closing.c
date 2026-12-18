// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xaxis_binary_closing.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XAxis_binary_closing_CfgInitialize(XAxis_binary_closing *InstancePtr, XAxis_binary_closing_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XAxis_binary_closing_Start(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL) & 0x80;
    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XAxis_binary_closing_IsDone(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XAxis_binary_closing_IsIdle(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XAxis_binary_closing_IsReady(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XAxis_binary_closing_EnableAutoRestart(XAxis_binary_closing *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XAxis_binary_closing_DisableAutoRestart(XAxis_binary_closing *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_AP_CTRL, 0);
}

void XAxis_binary_closing_Set_width(XAxis_binary_closing *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_WIDTH_DATA, Data);
}

u32 XAxis_binary_closing_Get_width(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_WIDTH_DATA);
    return Data;
}

void XAxis_binary_closing_Set_height(XAxis_binary_closing *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_HEIGHT_DATA, Data);
}

u32 XAxis_binary_closing_Get_height(XAxis_binary_closing *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_HEIGHT_DATA);
    return Data;
}

void XAxis_binary_closing_InterruptGlobalEnable(XAxis_binary_closing *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_GIE, 1);
}

void XAxis_binary_closing_InterruptGlobalDisable(XAxis_binary_closing *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_GIE, 0);
}

void XAxis_binary_closing_InterruptEnable(XAxis_binary_closing *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_IER);
    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_IER, Register | Mask);
}

void XAxis_binary_closing_InterruptDisable(XAxis_binary_closing *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_IER);
    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_IER, Register & (~Mask));
}

void XAxis_binary_closing_InterruptClear(XAxis_binary_closing *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XAxis_binary_closing_WriteReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_ISR, Mask);
}

u32 XAxis_binary_closing_InterruptGetEnabled(XAxis_binary_closing *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_IER);
}

u32 XAxis_binary_closing_InterruptGetStatus(XAxis_binary_closing *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XAxis_binary_closing_ReadReg(InstancePtr->Control_BaseAddress, XAXIS_BINARY_CLOSING_CONTROL_ADDR_ISR);
}

