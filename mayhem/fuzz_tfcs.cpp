// Fuzzes thcrap's tasofro (th105-th175) CSV / TFCS patcher: patch_tfcs() -> patch_csv() /
// the zlib-compressed TFCS table rewriter, driven by a JSON patch.
//
// Input layout: [u8 game][u16le json_len][json patch text][game file bytes]; the game byte picks
// which tasofro engine generation (game_id) the file layout is read as.
// The framework (patchhooks_load_diff / patchhooks_run in patchfile.cpp) hands a patch function a
// buffer of size_in + get_tfcs_size(fn, patch, patch_size) bytes, where patch_size is the size of the
// patch file; the harness allocates exactly that, so any write past it is a real overflow.
#include "thcrap.h"
#include "thcrap_tasofro.h"
#include "tfcs.h"
#include <cstring>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 3) return -1;
	game_id = (data[0] & 1) ? TH145 : TH155;
	data++; size--;
	size_t json_len = data[0] | (size_t)data[1] << 8;
	if (json_len > size - 2) return -1;
	json_t* patch = json_loadb((const char*)data + 2, json_len, 0, nullptr);
	if (!patch || !json_is_object(patch)) { json_decref(patch); return -1; }

	const uint8_t* file = data + 2 + json_len;
	size_t size_in = size - 2 - json_len;
	size_t size_out = size_in + get_tfcs_size("x.csv", patch, json_len);
	if (!size_in) { json_decref(patch); return -1; }

	uint8_t* buf = (uint8_t*)calloc(size_out, 1);
	memcpy(buf, file, size_in);
	patch_tfcs(buf, size_out, size_in, "x.csv", patch);
	free(buf);
	json_decref(patch);
	return 0;
}
