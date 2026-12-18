// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef __linux__

#include "xstatus.h"
#ifdef SDT
#include "xparameters.h"
#endif
#include "xaxis_binary_closing.h"

extern XAxis_binary_closing_Config XAxis_binary_closing_ConfigTable[];

#ifdef SDT
XAxis_binary_closing_Config *XAxis_binary_closing_LookupConfig(UINTPTR BaseAddress) {
	XAxis_binary_closing_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_binary_closing_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_binary_closing_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_binary_closing_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_binary_closing_Initialize(XAxis_binary_closing *InstancePtr, UINTPTR BaseAddress) {
	XAxis_binary_closing_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_binary_closing_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_binary_closing_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_binary_closing_Config *XAxis_binary_closing_LookupConfig(u16 DeviceId) {
	XAxis_binary_closing_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_BINARY_CLOSING_NUM_INSTANCES; Index++) {
		if (XAxis_binary_closing_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_binary_closing_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_binary_closing_Initialize(XAxis_binary_closing *InstancePtr, u16 DeviceId) {
	XAxis_binary_closing_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_binary_closing_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_binary_closing_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

