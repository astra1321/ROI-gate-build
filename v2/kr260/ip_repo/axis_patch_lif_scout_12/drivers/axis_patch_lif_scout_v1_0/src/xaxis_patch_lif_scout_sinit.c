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
#include "xaxis_patch_lif_scout.h"

extern XAxis_patch_lif_scout_Config XAxis_patch_lif_scout_ConfigTable[];

#ifdef SDT
XAxis_patch_lif_scout_Config *XAxis_patch_lif_scout_LookupConfig(UINTPTR BaseAddress) {
	XAxis_patch_lif_scout_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_patch_lif_scout_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_patch_lif_scout_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_patch_lif_scout_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_patch_lif_scout_Initialize(XAxis_patch_lif_scout *InstancePtr, UINTPTR BaseAddress) {
	XAxis_patch_lif_scout_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_patch_lif_scout_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_patch_lif_scout_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_patch_lif_scout_Config *XAxis_patch_lif_scout_LookupConfig(u16 DeviceId) {
	XAxis_patch_lif_scout_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_PATCH_LIF_SCOUT_NUM_INSTANCES; Index++) {
		if (XAxis_patch_lif_scout_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_patch_lif_scout_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_patch_lif_scout_Initialize(XAxis_patch_lif_scout *InstancePtr, u16 DeviceId) {
	XAxis_patch_lif_scout_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_patch_lif_scout_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_patch_lif_scout_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

