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
#include "xaxis_ccl_roi_stream.h"

extern XAxis_ccl_roi_stream_Config XAxis_ccl_roi_stream_ConfigTable[];

#ifdef SDT
XAxis_ccl_roi_stream_Config *XAxis_ccl_roi_stream_LookupConfig(UINTPTR BaseAddress) {
	XAxis_ccl_roi_stream_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XAxis_ccl_roi_stream_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XAxis_ccl_roi_stream_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XAxis_ccl_roi_stream_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_ccl_roi_stream_Initialize(XAxis_ccl_roi_stream *InstancePtr, UINTPTR BaseAddress) {
	XAxis_ccl_roi_stream_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_ccl_roi_stream_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_ccl_roi_stream_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XAxis_ccl_roi_stream_Config *XAxis_ccl_roi_stream_LookupConfig(u16 DeviceId) {
	XAxis_ccl_roi_stream_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XAXIS_CCL_ROI_STREAM_NUM_INSTANCES; Index++) {
		if (XAxis_ccl_roi_stream_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XAxis_ccl_roi_stream_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XAxis_ccl_roi_stream_Initialize(XAxis_ccl_roi_stream *InstancePtr, u16 DeviceId) {
	XAxis_ccl_roi_stream_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XAxis_ccl_roi_stream_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XAxis_ccl_roi_stream_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

