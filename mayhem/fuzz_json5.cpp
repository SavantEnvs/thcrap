// Fuzzes thcrap's patch-file JSON loader (jansson_ex.cpp json_load_file_report -> BOM / UTF-16
// handling -> json5pp -> jansson) and the typed "evaluate this JSON value" helpers that patch
// options and binhacks are read through.
#include "thcrap.h"
#include <cstring>

extern const uint8_t* g_fuzz_input;
extern size_t g_fuzz_size;

static void walk(const json_t* j, int depth) {
	if (!j || depth > 64) return;
	switch (json_typeof(j)) {
	case JSON_STRING: {
		// "[addr]" dereferences the host process' memory (expression.h); there is no game memory.
		if (strchr(json_string_value(j), '[')) break;
		(void)json_string_expression_value(j);
		(void)json_eval_int_default(j, 0, JEVAL_DEFAULT);
		(void)json_eval_number_default(j, 0, JEVAL_DEFAULT);
		break;
	}
	case JSON_INTEGER: case JSON_REAL: case JSON_TRUE: case JSON_FALSE:
		(void)json_eval_int_default(j, 0, JEVAL_STRICT);
		(void)json_eval_bool_default(j, false, JEVAL_DEFAULT);
		(void)json_eval_real_default(j, 0, JEVAL_DEFAULT);
		break;
	case JSON_ARRAY: {
		size_t i; json_t* v;
		if (json_array_size(j) == 4) (void)json_xywh_value(j);
		json_array_foreach(j, i, v) walk(v, depth + 1);
		(void)json_flex_array_size(j);
		break;
	}
	case JSON_OBJECT: {
		const char* k; json_t* v;
		json_t* sorted = json_object_get_keys_sorted(j);
		json_decref(sorted);
		json_object_foreach((json_t*)j, k, v) walk(v, depth + 1);
		break;
	}
	default: break;
	}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	g_fuzz_input = data;
	g_fuzz_size = size;
	json_t* root = json_load_file_report("input.js");
	if (!root) return 0;
	walk(root, 0);
	json_t* copy = json_deep_copy(root);
	json_decref(json_object_merge(json_object(), copy ? copy : json_object()));
	json_decref(root);
	return 0;
}
