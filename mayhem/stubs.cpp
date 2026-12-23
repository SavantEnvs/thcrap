// Stand-ins for the Win32 / thcrap-runtime symbols the pure parsers reference. The fuzzed code
// (expression.cpp, jansson_ex.cpp, util.cpp ...) is compiled unmodified from the checkout.
#include "thcrap.h"
#include <cstdarg>

HMODULE GetModuleHandleW(LPCWSTR) { return nullptr; }
FARPROC GetProcAddress(HMODULE, const char*) { return nullptr; }

extern "C" {
const uint32_t PROJECT_VERSION = 0x20240101;
const char PROJECT_VERSION_STRING[] = "2024-01-01";
void log_print(const char*) {}
void log_printf(const char*, ...) {}
}

// No patch options and no breakpoint functions exist outside a running game.
patch_val_t* patch_opt_get_len(const char*, size_t) { return nullptr; }
uintptr_t func_get_len(const char*, size_t) { return 0; }

// ---- file access: json_load_file_report() reads "the file" through file_stream()/file_stream_read().
// The harness sets g_fuzz_input and these hand it back, so no file is ever touched.
const uint8_t* g_fuzz_input = nullptr;
size_t g_fuzz_size = 0;

HANDLE file_stream(const char*) { return (HANDLE)&g_fuzz_input; }

void* file_stream_read(HANDLE, size_t* file_size) {
	if (file_size) *file_size = 0;
	if (!g_fuzz_size) return nullptr;
	void* ret = malloc(g_fuzz_size);
	memcpy(ret, g_fuzz_input, g_fuzz_size);
	if (file_size) *file_size = g_fuzz_size;
	return ret;
}

int log_mboxf(const char*, const UINT, const char*, ...) { return 0; } // never "Retry"

// UTF-16LE -> UTF-8 as WideCharToMultiByte(CP_UTF8, 0, ...) does it (surrogate pairs combined,
// lone surrogates become U+FFFD); returns 0 when [dst] is too small, like the Win32 call.
extern "C" int WideCharToMultiByte(UINT, DWORD, const wchar_t* src, int srclen, char* dst, int dstlen, const char*, BOOL*) {
	const uint16_t* s = (const uint16_t*)src;
	int w = 0;
	auto put = [&](uint8_t b) { if (w >= dstlen) return false; dst[w++] = (char)b; return true; };
	for (int i = 0; i < srclen; i++) {
		uint32_t c = s[i];
		if (c >= 0xD800 && c < 0xDC00 && i + 1 < srclen && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
			c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00);
		} else if (c >= 0xD800 && c < 0xE000) {
			c = 0xFFFD;
		}
		bool ok;
		if (c < 0x80) ok = put(c);
		else if (c < 0x800) ok = put(0xC0 | c >> 6) && put(0x80 | (c & 0x3F));
		else if (c < 0x10000) ok = put(0xE0 | c >> 12) && put(0x80 | (c >> 6 & 0x3F)) && put(0x80 | (c & 0x3F));
		else ok = put(0xF0 | c >> 18) && put(0x80 | (c >> 12 & 0x3F)) && put(0x80 | (c >> 6 & 0x3F)) && put(0x80 | (c & 0x3F));
		if (!ok) return 0;
	}
	return w;
}

