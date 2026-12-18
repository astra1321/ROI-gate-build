// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XAXIS_CCL_ROI_STREAM_H
#define XAXIS_CCL_ROI_STREAM_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#ifndef __linux__
#include "xil_types.h"
#include "xil_assert.h"
#include "xstatus.h"
#include "xil_io.h"
#else
#include <stdint.h>
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stddef.h>
#endif
#include "xaxis_ccl_roi_stream_hw.h"

/**************************** Type Definitions ******************************/
#ifdef __linux__
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#else
typedef struct {
#ifdef SDT
    char *Name;
#else
    u16 DeviceId;
#endif
    u64 Control_BaseAddress;
} XAxis_ccl_roi_stream_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XAxis_ccl_roi_stream;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XAxis_ccl_roi_stream_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XAxis_ccl_roi_stream_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XAxis_ccl_roi_stream_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XAxis_ccl_roi_stream_ReadReg(BaseAddress, RegOffset) \
    *(volatile u32*)((BaseAddress) + (RegOffset))

#define Xil_AssertVoid(expr)    assert(expr)
#define Xil_AssertNonvoid(expr) assert(expr)

#define XST_SUCCESS             0
#define XST_DEVICE_NOT_FOUND    2
#define XST_OPEN_DEVICE_FAILED  3
#define XIL_COMPONENT_IS_READY  1
#endif

/************************** Function Prototypes *****************************/
#ifndef __linux__
#ifdef SDT
int XAxis_ccl_roi_stream_Initialize(XAxis_ccl_roi_stream *InstancePtr, UINTPTR BaseAddress);
XAxis_ccl_roi_stream_Config* XAxis_ccl_roi_stream_LookupConfig(UINTPTR BaseAddress);
#else
int XAxis_ccl_roi_stream_Initialize(XAxis_ccl_roi_stream *InstancePtr, u16 DeviceId);
XAxis_ccl_roi_stream_Config* XAxis_ccl_roi_stream_LookupConfig(u16 DeviceId);
#endif
int XAxis_ccl_roi_stream_CfgInitialize(XAxis_ccl_roi_stream *InstancePtr, XAxis_ccl_roi_stream_Config *ConfigPtr);
#else
int XAxis_ccl_roi_stream_Initialize(XAxis_ccl_roi_stream *InstancePtr, const char* InstanceName);
int XAxis_ccl_roi_stream_Release(XAxis_ccl_roi_stream *InstancePtr);
#endif

void XAxis_ccl_roi_stream_Start(XAxis_ccl_roi_stream *InstancePtr);
u32 XAxis_ccl_roi_stream_IsDone(XAxis_ccl_roi_stream *InstancePtr);
u32 XAxis_ccl_roi_stream_IsIdle(XAxis_ccl_roi_stream *InstancePtr);
u32 XAxis_ccl_roi_stream_IsReady(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_EnableAutoRestart(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_DisableAutoRestart(XAxis_ccl_roi_stream *InstancePtr);

void XAxis_ccl_roi_stream_Set_width(XAxis_ccl_roi_stream *InstancePtr, u32 Data);
u32 XAxis_ccl_roi_stream_Get_width(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_Set_height(XAxis_ccl_roi_stream *InstancePtr, u32 Data);
u32 XAxis_ccl_roi_stream_Get_height(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_Set_min_area(XAxis_ccl_roi_stream *InstancePtr, u32 Data);
u32 XAxis_ccl_roi_stream_Get_min_area(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_Set_max_roi_count(XAxis_ccl_roi_stream *InstancePtr, u32 Data);
u32 XAxis_ccl_roi_stream_Get_max_roi_count(XAxis_ccl_roi_stream *InstancePtr);

void XAxis_ccl_roi_stream_InterruptGlobalEnable(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_InterruptGlobalDisable(XAxis_ccl_roi_stream *InstancePtr);
void XAxis_ccl_roi_stream_InterruptEnable(XAxis_ccl_roi_stream *InstancePtr, u32 Mask);
void XAxis_ccl_roi_stream_InterruptDisable(XAxis_ccl_roi_stream *InstancePtr, u32 Mask);
void XAxis_ccl_roi_stream_InterruptClear(XAxis_ccl_roi_stream *InstancePtr, u32 Mask);
u32 XAxis_ccl_roi_stream_InterruptGetEnabled(XAxis_ccl_roi_stream *InstancePtr);
u32 XAxis_ccl_roi_stream_InterruptGetStatus(XAxis_ccl_roi_stream *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
