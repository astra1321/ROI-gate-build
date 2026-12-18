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
#include "xaxis_resize_gray.h"

extern XAxis_resize_gray_Config XAxis_resize_gray_ConfigTable[];

#ifdef SDT
XAxis_resize_gray_Config *XAxis_resize_gray_LookupConfig(UINTPTR BaseAddress) {
	XAxis_resize_gray_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_resize_gray_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_resize_gray_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_resize_gray_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_resize_gray_Initialize(XAxis_resize_gray *InstancePtr, UINTPTR BaseAddress) {
	XAxis_resize_gray_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_resize_gray_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_resize_gray_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_resize_gray_Config *XAxis_resize_gray_LookupConfig(u16 DeviceId) {
	XAxis_resize_gray_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_RESIZE_GRAY_NUM_INSTANCES; Index++) {
		if (XAxis_resize_gray_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_resize_gray_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_resize_gray_Initialize(XAxis_resize_gray *InstancePtr, u16 DeviceId) {
	XAxis_resize_gray_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_resize_gray_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_resize_gray_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

