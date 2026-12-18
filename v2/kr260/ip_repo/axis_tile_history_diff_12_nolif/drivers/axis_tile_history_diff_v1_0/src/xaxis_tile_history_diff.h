// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XAXIS_TILE_HISTORY_DIFF_H
#define XAXIS_TILE_HISTORY_DIFF_H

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
#include "xaxis_tile_history_diff_hw.h"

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
} XAxis_tile_history_diff_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XAxis_tile_history_diff;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XAxis_tile_history_diff_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XAxis_tile_history_diff_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XAxis_tile_history_diff_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XAxis_tile_history_diff_ReadReg(BaseAddress, RegOffset) \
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
int XAxis_tile_history_diff_Initialize(XAxis_tile_history_diff *InstancePtr, UINTPTR BaseAddress);
XAxis_tile_history_diff_Config* XAxis_tile_history_diff_LookupConfig(UINTPTR BaseAddress);
#else
int XAxis_tile_history_diff_Initialize(XAxis_tile_history_diff *InstancePtr, u16 DeviceId);
XAxis_tile_history_diff_Config* XAxis_tile_history_diff_LookupConfig(u16 DeviceId);
#endif
int XAxis_tile_history_diff_CfgInitialize(XAxis_tile_history_diff *InstancePtr, XAxis_tile_history_diff_Config *ConfigPtr);
#else
int XAxis_tile_history_diff_Initialize(XAxis_tile_history_diff *InstancePtr, const char* InstanceName);
int XAxis_tile_history_diff_Release(XAxis_tile_history_diff *InstancePtr);
#endif

void XAxis_tile_history_diff_Start(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_IsDone(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_IsIdle(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_IsReady(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_EnableAutoRestart(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_DisableAutoRestart(XAxis_tile_history_diff *InstancePtr);

void XAxis_tile_history_diff_Set_threshold(XAxis_tile_history_diff *InstancePtr, u32 Data);
u32 XAxis_tile_history_diff_Get_threshold(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_Set_reset_history(XAxis_tile_history_diff *InstancePtr, u32 Data);
u32 XAxis_tile_history_diff_Get_reset_history(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_Set_channel_select(XAxis_tile_history_diff *InstancePtr, u32 Data);
u32 XAxis_tile_history_diff_Get_channel_select(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_active_tile_count(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_active_tile_count_vld(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_cold_tile_count(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_cold_tile_count_vld(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_cache_overflow(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_Get_cache_overflow_vld(XAxis_tile_history_diff *InstancePtr);

void XAxis_tile_history_diff_InterruptGlobalEnable(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_InterruptGlobalDisable(XAxis_tile_history_diff *InstancePtr);
void XAxis_tile_history_diff_InterruptEnable(XAxis_tile_history_diff *InstancePtr, u32 Mask);
void XAxis_tile_history_diff_InterruptDisable(XAxis_tile_history_diff *InstancePtr, u32 Mask);
void XAxis_tile_history_diff_InterruptClear(XAxis_tile_history_diff *InstancePtr, u32 Mask);
u32 XAxis_tile_history_diff_InterruptGetEnabled(XAxis_tile_history_diff *InstancePtr);
u32 XAxis_tile_history_diff_InterruptGetStatus(XAxis_tile_history_diff *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
