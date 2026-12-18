// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2023.2 (64-bit)
// Tool Version Limit: 2023.10
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XAXIS_RESIZE_GRAY_H
#define XAXIS_RESIZE_GRAY_H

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
#include "xaxis_resize_gray_hw.h"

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
} XAxis_resize_gray_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XAxis_resize_gray;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XAxis_resize_gray_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XAxis_resize_gray_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XAxis_resize_gray_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XAxis_resize_gray_ReadReg(BaseAddress, RegOffset) \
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
int XAxis_resize_gray_Initialize(XAxis_resize_gray *InstancePtr, UINTPTR BaseAddress);
XAxis_resize_gray_Config* XAxis_resize_gray_LookupConfig(UINTPTR BaseAddress);
#else
int XAxis_resize_gray_Initialize(XAxis_resize_gray *InstancePtr, u16 DeviceId);
XAxis_resize_gray_Config* XAxis_resize_gray_LookupConfig(u16 DeviceId);
#endif
int XAxis_resize_gray_CfgInitialize(XAxis_resize_gray *InstancePtr, XAxis_resize_gray_Config *ConfigPtr);
#else
int XAxis_resize_gray_Initialize(XAxis_resize_gray *InstancePtr, const char* InstanceName);
int XAxis_resize_gray_Release(XAxis_resize_gray *InstancePtr);
#endif

void XAxis_resize_gray_Start(XAxis_resize_gray *InstancePtr);
u32 XAxis_resize_gray_IsDone(XAxis_resize_gray *InstancePtr);
u32 XAxis_resize_gray_IsIdle(XAxis_resize_gray *InstancePtr);
u32 XAxis_resize_gray_IsReady(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_EnableAutoRestart(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_DisableAutoRestart(XAxis_resize_gray *InstancePtr);

void XAxis_resize_gray_Set_src_width(XAxis_resize_gray *InstancePtr, u32 Data);
u32 XAxis_resize_gray_Get_src_width(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_Set_src_height(XAxis_resize_gray *InstancePtr, u32 Data);
u32 XAxis_resize_gray_Get_src_height(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_Set_dst_width(XAxis_resize_gray *InstancePtr, u32 Data);
u32 XAxis_resize_gray_Get_dst_width(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_Set_dst_height(XAxis_resize_gray *InstancePtr, u32 Data);
u32 XAxis_resize_gray_Get_dst_height(XAxis_resize_gray *InstancePtr);

void XAxis_resize_gray_InterruptGlobalEnable(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_InterruptGlobalDisable(XAxis_resize_gray *InstancePtr);
void XAxis_resize_gray_InterruptEnable(XAxis_resize_gray *InstancePtr, u32 Mask);
void XAxis_resize_gray_InterruptDisable(XAxis_resize_gray *InstancePtr, u32 Mask);
void XAxis_resize_gray_InterruptClear(XAxis_resize_gray *InstancePtr, u32 Mask);
u32 XAxis_resize_gray_InterruptGetEnabled(XAxis_resize_gray *InstancePtr);
u32 XAxis_resize_gray_InterruptGetStatus(XAxis_resize_gray *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
