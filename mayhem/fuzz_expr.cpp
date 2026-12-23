// Fuzzes thcrap's binhack/breakpoint expression parser (thcrap/src/expression.cpp) through its
// public entry points: eval_expr, get_patch_value and str_address_value-style address parsing.
#include "thcrap.h"
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	// The expression language has a dereference operator "[addr]" that reads the host process'
	// memory (documented in expression.h: it exists to read game state). There is no game here, so
	// inputs using it are rejected rather than letting every "[0x1]" fault on a wild pointer.
	for (size_t i = 0; i < size; i++) {
		if (data[i] == '[' || data[i] == 0) return -1;
	}
	std::string expr((const char*)data, size);
	size_t out = 0;
	eval_expr(expr.c_str(), '\0', &out, nullptr, 0x400000, nullptr);
	out = 0;
	x86_reg_t regs = {};
	eval_expr(expr.c_str(), '\0', &out, &regs, 0x400000, nullptr);
	return 0;
}
