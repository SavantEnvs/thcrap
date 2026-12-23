#pragma once
#include <stdint.h>
#include <stddef.h>
typedef void* HANDLE; typedef void* HMODULE; typedef void* HINSTANCE; typedef void* HWND;
typedef uint32_t DWORD; typedef unsigned short WORD; typedef unsigned char BYTE;
typedef int BOOL; typedef const char* LPCSTR; typedef char* LPSTR; typedef const wchar_t* LPCWSTR;
typedef void* LPVOID; typedef const void* LPCVOID; typedef int32_t LONG; typedef unsigned int UINT;
typedef uintptr_t UINT_PTR; typedef uintptr_t ULONG_PTR; typedef uint64_t ULONGLONG; typedef int64_t LONGLONG;
typedef struct { int dummy; } CRITICAL_SECTION;
#define MAX_PATH 260
#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
typedef void* PVOID; typedef void VOID; typedef unsigned char UCHAR; typedef uint32_t ULONG; typedef unsigned short USHORT;
typedef unsigned char BOOLEAN; typedef size_t SIZE_T; typedef wchar_t WCHAR; typedef WCHAR* PWSTR; typedef WCHAR* LPWSTR;
typedef union { struct { DWORD LowPart; LONG HighPart; }; int64_t QuadPart; } LARGE_INTEGER;
typedef void* LPSECURITY_ATTRIBUTES; typedef void* LPPROCESS_INFORMATION; typedef void* LPSTARTUPINFOW; typedef void* LPSTARTUPINFOA;
typedef int (*FARPROC)(void); typedef ULONG* PULONG; typedef SIZE_T* PSIZE_T; typedef DWORD* LPDWORD;
typedef uint64_t ULONG64; typedef void* LPTHREAD_START_ROUTINE; typedef uintptr_t KAFFINITY;
typedef struct { int d; } RTL_CRITICAL_SECTION; typedef struct { void* p; } SRWLOCK, *PSRWLOCK;
typedef struct LIST_ENTRY { struct LIST_ENTRY *Flink, *Blink; } LIST_ENTRY;
typedef struct { int d; } LOGFONTW; typedef void* HFONT; typedef void* HDC;
typedef struct { uint32_t Data1; uint16_t Data2, Data3; uint8_t Data4[8]; } GUID;
#define STDAPICALLTYPE
typedef struct { int d; } IMAGE_NT_HEADERS, *PIMAGE_NT_HEADERS;
typedef struct { int d; } IMAGE_IMPORT_DESCRIPTOR, *PIMAGE_IMPORT_DESCRIPTOR;
typedef struct { int d; } IMAGE_SECTION_HEADER, *PIMAGE_SECTION_HEADER;
typedef struct { int d; } IMAGE_EXPORT_DIRECTORY, *PIMAGE_EXPORT_DIRECTORY;
typedef int w32u8_dll_t;
HMODULE GetModuleHandleW(LPCWSTR); DWORD TlsAlloc(void); BOOL TlsFree(DWORD);
#define NTAPI
typedef int32_t NTSTATUS; typedef int32_t HRESULT;
FARPROC GetProcAddress(HMODULE, const char*);
#ifdef __cplusplus
#define VLA(type, name, size) type name[(size) ? (size) : 1]
#endif
#ifdef __cplusplus
#define VLA_FREE(name) ((void)0)
#endif
#define UTF8_MUL 4
#define CP_UTF8 65001
#define MB_OK 0
#define MB_RETRYCANCEL 5
#define MB_ICONSTOP 0x10
#define IDRETRY 4
#ifdef __cplusplus
extern "C" int WideCharToMultiByte(UINT cp, DWORD flags, const wchar_t* src, int srclen, char* dst, int dstlen, const char* def, BOOL* used);
#endif
#ifdef __cplusplus
#include <stdlib.h>
#define HEAP_ZERO_MEMORY 8
static inline HANDLE GetProcessHeap(void) { return (HANDLE)1; }
static inline void* HeapAlloc(HANDLE, DWORD flags, size_t n) { return (flags & HEAP_ZERO_MEMORY) ? calloc(1, n ? n : 1) : malloc(n ? n : 1); }
static inline BOOL HeapFree(HANDLE, DWORD, void* p) { free(p); return 1; }
#endif
