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
#include "xaxis_roi_merge_top32.h"

extern XAxis_roi_merge_top32_Config XAxis_roi_merge_top32_ConfigTable[];

#ifdef SDT
XAxis_roi_merge_top32_Config *XAxis_roi_merge_top32_LookupConfig(UINTPTR BaseAddress) {
	XAxis_roi_merge_top32_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_roi_merge_top32_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_roi_merge_top32_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_roi_merge_top32_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_roi_merge_top32_Initialize(XAxis_roi_merge_top32 *InstancePtr, UINTPTR BaseAddress) {
	XAxis_roi_merge_top32_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_roi_merge_top32_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_roi_merge_top32_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_roi_merge_top32_Config *XAxis_roi_merge_top32_LookupConfig(u16 DeviceId) {
	XAxis_roi_merge_top32_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_ROI_MERGE_TOP32_NUM_INSTANCES; Index++) {
		if (XAxis_roi_merge_top32_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_roi_merge_top32_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_roi_merge_top32_Initialize(XAxis_roi_merge_top32 *InstancePtr, u16 DeviceId) {
	XAxis_roi_merge_top32_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_roi_merge_top32_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_roi_merge_top32_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

