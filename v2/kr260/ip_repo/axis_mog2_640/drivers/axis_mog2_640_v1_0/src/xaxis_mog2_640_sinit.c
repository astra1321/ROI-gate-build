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
#include "xaxis_mog2_640.h"

extern XAxis_mog2_640_Config XAxis_mog2_640_ConfigTable[];

#ifdef SDT
XAxis_mog2_640_Config *XAxis_mog2_640_LookupConfig(UINTPTR BaseAddress) {
	XAxis_mog2_640_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_mog2_640_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_mog2_640_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_mog2_640_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_mog2_640_Initialize(XAxis_mog2_640 *InstancePtr, UINTPTR BaseAddress) {
	XAxis_mog2_640_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_mog2_640_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_mog2_640_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_mog2_640_Config *XAxis_mog2_640_LookupConfig(u16 DeviceId) {
	XAxis_mog2_640_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_MOG2_640_NUM_INSTANCES; Index++) {
		if (XAxis_mog2_640_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_mog2_640_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_mog2_640_Initialize(XAxis_mog2_640 *InstancePtr, u16 DeviceId) {
	XAxis_mog2_640_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_mog2_640_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_mog2_640_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

