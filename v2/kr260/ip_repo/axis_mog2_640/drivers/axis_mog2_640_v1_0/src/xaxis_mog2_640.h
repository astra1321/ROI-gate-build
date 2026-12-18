// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XAXIS_MOG2_640_H
#define XAXIS_MOG2_640_H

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
#include "xaxis_mog2_640_hw.h"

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
} XAxis_mog2_640_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XAxis_mog2_640;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XAxis_mog2_640_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XAxis_mog2_640_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XAxis_mog2_640_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XAxis_mog2_640_ReadReg(BaseAddress, RegOffset) \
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
int XAxis_mog2_640_Initialize(XAxis_mog2_640 *InstancePtr, UINTPTR BaseAddress);
XAxis_mog2_640_Config* XAxis_mog2_640_LookupConfig(UINTPTR BaseAddress);
#else
int XAxis_mog2_640_Initialize(XAxis_mog2_640 *InstancePtr, u16 DeviceId);
XAxis_mog2_640_Config* XAxis_mog2_640_LookupConfig(u16 DeviceId);
#endif
int XAxis_mog2_640_CfgInitialize(XAxis_mog2_640 *InstancePtr, XAxis_mog2_640_Config *ConfigPtr);
#else
int XAxis_mog2_640_Initialize(XAxis_mog2_640 *InstancePtr, const char* InstanceName);
int XAxis_mog2_640_Release(XAxis_mog2_640 *InstancePtr);
#endif

void XAxis_mog2_640_Start(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_IsDone(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_IsIdle(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_IsReady(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_EnableAutoRestart(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_DisableAutoRestart(XAxis_mog2_640 *InstancePtr);

void XAxis_mog2_640_Set_model_state(XAxis_mog2_640 *InstancePtr, u64 Data);
u64 XAxis_mog2_640_Get_model_state(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_var_threshold(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_var_threshold(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_learning_rate_q16(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_learning_rate_q16(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_background_ratio_q16(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_background_ratio_q16(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_warmup_frames(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_warmup_frames(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_reset_model(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_reset_model(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_Get_foreground_pixel_count(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_Get_foreground_pixel_count_vld(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_Get_model_age(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_Get_model_age_vld(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_Set_channel_select(XAxis_mog2_640 *InstancePtr, u32 Data);
u32 XAxis_mog2_640_Get_channel_select(XAxis_mog2_640 *InstancePtr);

void XAxis_mog2_640_InterruptGlobalEnable(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_InterruptGlobalDisable(XAxis_mog2_640 *InstancePtr);
void XAxis_mog2_640_InterruptEnable(XAxis_mog2_640 *InstancePtr, u32 Mask);
void XAxis_mog2_640_InterruptDisable(XAxis_mog2_640 *InstancePtr, u32 Mask);
void XAxis_mog2_640_InterruptClear(XAxis_mog2_640 *InstancePtr, u32 Mask);
u32 XAxis_mog2_640_InterruptGetEnabled(XAxis_mog2_640 *InstancePtr);
u32 XAxis_mog2_640_InterruptGetStatus(XAxis_mog2_640 *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
