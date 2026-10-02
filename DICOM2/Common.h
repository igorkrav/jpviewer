
// Common.h : include file for standard system include files,
// or project specific include files that are used frequently,
// but are changed infrequently

#pragma once

#ifdef _MSC_VER
    #include <string.h>
    #define strcasecmp _stricmp
    #include <Windows.h>         // MFC core and standard components

#elif defined(__GNUC__)

#include <strings.h>

typedef unsigned long       DWORD;
typedef int                 BOOL;
typedef unsigned char       BYTE;
typedef unsigned char*       PBYTE;
typedef unsigned short      WORD;
typedef unsigned long       ULONG;
#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *)0)
#endif
#endif
#endif


