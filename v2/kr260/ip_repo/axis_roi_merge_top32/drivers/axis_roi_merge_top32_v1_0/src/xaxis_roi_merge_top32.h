// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XAXIS_ROI_MERGE_TOP32_H
#define XAXIS_ROI_MERGE_TOP32_H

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
#include "xaxis_roi_merge_top32_hw.h"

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
} XAxis_roi_merge_top32_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XAxis_roi_merge_top32;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XAxis_roi_merge_top32_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XAxis_roi_merge_top32_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XAxis_roi_merge_top32_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XAxis_roi_merge_top32_ReadReg(BaseAddress, RegOffset) \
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
int XAxis_roi_merge_top32_Initialize(XAxis_roi_merge_top32 *InstancePtr, UINTPTR BaseAddress);
XAxis_roi_merge_top32_Config* XAxis_roi_merge_top32_LookupConfig(UINTPTR BaseAddress);
#else
int XAxis_roi_merge_top32_Initialize(XAxis_roi_merge_top32 *InstancePtr, u16 DeviceId);
XAxis_roi_merge_top32_Config* XAxis_roi_merge_top32_LookupConfig(u16 DeviceId);
#endif
int XAxis_roi_merge_top32_CfgInitialize(XAxis_roi_merge_top32 *InstancePtr, XAxis_roi_merge_top32_Config *ConfigPtr);
#else
int XAxis_roi_merge_top32_Initialize(XAxis_roi_merge_top32 *InstancePtr, const char* InstanceName);
int XAxis_roi_merge_top32_Release(XAxis_roi_merge_top32 *InstancePtr);
#endif

void XAxis_roi_merge_top32_Start(XAxis_roi_merge_top32 *InstancePtr);
u32 XAxis_roi_merge_top32_IsDone(XAxis_roi_merge_top32 *InstancePtr);
u32 XAxis_roi_merge_top32_IsIdle(XAxis_roi_merge_top32 *InstancePtr);
u32 XAxis_roi_merge_top32_IsReady(XAxis_roi_merge_top32 *InstancePtr);
void XAxis_roi_merge_top32_EnableAutoRestart(XAxis_roi_merge_top32 *InstancePtr);
void XAxis_roi_merge_top32_DisableAutoRestart(XAxis_roi_merge_top32 *InstancePtr);

void XAxis_roi_merge_top32_Set_margin_x_min(XAxis_roi_merge_top32 *InstancePtr, u32 Data);
u32 XAxis_roi_merge_top32_Get_margin_x_min(XAxis_roi_merge_top32 *InstancePtr);
void XAxis_roi_merge_top32_Set_margin_y_min(XAxis_roi_merge_top32 *InstancePtr, u32 Data);
u32 XAxis_roi_merge_top32_Get_margin_y_min(XAxis_roi_merge_top32 *InstancePtr);

void XAxis_roi_merge_top32_InterruptGlobalEnable(XAxis_roi_merge_top32 *InstancePtr);
void XAxis_roi_merge_top32_InterruptGlobalDisable(XAxis_roi_merge_top32 *InstancePtr);
void XAxis_roi_merge_top32_InterruptEnable(XAxis_roi_merge_top32 *InstancePtr, u32 Mask);
void XAxis_roi_merge_top32_InterruptDisable(XAxis_roi_merge_top32 *InstancePtr, u32 Mask);
void XAxis_roi_merge_top32_InterruptClear(XAxis_roi_merge_top32 *InstancePtr, u32 Mask);
u32 XAxis_roi_merge_top32_InterruptGetEnabled(XAxis_roi_merge_top32 *InstancePtr);
u32 XAxis_roi_merge_top32_InterruptGetStatus(XAxis_roi_merge_top32 *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
