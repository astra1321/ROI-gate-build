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
#include "xaxis_tile_history_diff.h"

extern XAxis_tile_history_diff_Config XAxis_tile_history_diff_ConfigTable[];

#ifdef SDT
XAxis_tile_history_diff_Config *XAxis_tile_history_diff_LookupConfig(UINTPTR BaseAddress) {
	XAxis_tile_history_diff_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_tile_history_diff_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_tile_history_diff_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_tile_history_diff_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_tile_history_diff_Initialize(XAxis_tile_history_diff *InstancePtr, UINTPTR BaseAddress) {
	XAxis_tile_history_diff_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_tile_history_diff_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_tile_history_diff_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_tile_history_diff_Config *XAxis_tile_history_diff_LookupConfig(u16 DeviceId) {
	XAxis_tile_history_diff_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_TILE_HISTORY_DIFF_NUM_INSTANCES; Index++) {
		if (XAxis_tile_history_diff_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_tile_history_diff_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_tile_history_diff_Initialize(XAxis_tile_history_diff *InstancePtr, u16 DeviceId) {
	XAxis_tile_history_diff_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_tile_history_diff_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_tile_history_diff_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

