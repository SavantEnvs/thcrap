// Known-answer test for the parts of thcrap the fuzz targets exercise: the expression evaluator
// and the patch JSON loader. Prints one "name value" line per case; mayhem/test.sh diffs the
// output against mayhem/oracle.expected, so a program that does nothing (or computes something
// else) fails.
#include "thcrap.h"
#include <cstring>
#include <string>
#include <zlib.h>
#include "thcrap_tasofro.h"
#include "tfcs.h"

extern const uint8_t* g_fuzz_input;
extern size_t g_fuzz_size;

static void expr(const char* e) {
	size_t out = 0;
	const char* end = eval_expr(e, '\0', &out, nullptr, 0x400000, nullptr);
	printf("expr %s = %zu%s\n", e, out, end ? "" : " (error)");
}

static json_t* load(const std::string& text) {
	g_fuzz_input = (const uint8_t*)text.data();
	g_fuzz_size = text.size();
	return json_load_file_report("input.js");
}

static void csv_case(const char* name, const char* file, const char* patch_text) {
	json_t* patch = json_loads(patch_text, 0, nullptr);
	size_t size_in = strlen(file) + 1;
	size_t size_out = size_in + get_csv_size("x.csv", patch, strlen(patch_text));
	std::string buf(size_out, '\0');
	memcpy(buf.data(), file, size_in);
	patch_csv(buf.data(), size_out, size_in, "x.csv", patch);
	std::string shown;
	for (const char* p = buf.c_str(); *p; p++) shown += *p == '\r' ? "\\r" : *p == '\n' ? "\\n" : std::string(1, *p);
	printf("csv %s = %s\n", name, shown.c_str());
	json_decref(patch);
}

static std::string tfcs_table(const std::vector<std::vector<std::string>>& rows, std::string& packed) {
	std::string raw((const char*)"\0\0\0\0", 4);
	*(uint32_t*)raw.data() = (uint32_t)rows.size();
	for (auto& r : rows) {
		uint32_t n = (uint32_t)r.size(); raw.append((const char*)&n, 4);
		for (auto& c : r) { uint32_t l = (uint32_t)c.size(); raw.append((const char*)&l, 4); raw += c; }
	}
	uLongf clen = compressBound(raw.size());
	std::string comp(clen, '\0');
	compress2((Bytef*)comp.data(), &clen, (const Bytef*)raw.data(), raw.size(), 9);
	comp.resize(clen);
	packed = std::string("TFCS\0", 5);
	uint32_t cs = (uint32_t)clen, us = (uint32_t)raw.size();
	packed.append((const char*)&cs, 4); packed.append((const char*)&us, 4); packed += comp;
	return raw;
}

static void tfcs_case(const char* patch_text) {
	std::string packed;
	tfcs_table({{"id", "name"}, {"1", "foo"}, {"2", "bar"}}, packed);
	json_t* patch = json_loads(patch_text, 0, nullptr);
	size_t size_in = packed.size();
	size_t size_out = size_in + get_tfcs_size("x.csv", patch, strlen(patch_text));
	std::string buf(size_out, '\0');
	memcpy(buf.data(), packed.data(), size_in);
	patch_tfcs(buf.data(), size_out, size_in, "x.csv", patch);
	uint32_t cs, us;
	memcpy(&cs, buf.data() + 5, 4); memcpy(&us, buf.data() + 9, 4);
	std::string raw(us, '\0');
	uLongf outlen = us;
	int rc = uncompress((Bytef*)raw.data(), &outlen, (const Bytef*)buf.data() + 13, cs);
	std::string shown;
	if (rc == Z_OK) {
		const char* p = raw.data() + 4;
		uint32_t rows = *(uint32_t*)raw.data();
		for (uint32_t r = 0; r < rows; r++) {
			uint32_t cols = *(uint32_t*)p; p += 4;
			for (uint32_t c = 0; c < cols; c++) {
				uint32_t l = *(uint32_t*)p; p += 4;
				shown += std::string(p, l) + (c + 1 < cols ? "|" : ""); p += l;
			}
			shown += r + 1 < rows ? ";" : "";
		}
	} else shown = "inflate failed";
	printf("tfcs %s = %s\n", patch_text, shown.c_str());
	json_decref(patch);
}

int main() {
	expr("1 ? 2 : 3");
	expr("10 + 0x20 * (3 << 2)");
	expr("0x10 | 0x01");
	expr("100 / 7");
	expr("0b101 + 3");
	expr("4 * 1 + 2 * 3");
	expr("255 / 10 + !!(255 % 10)");
	expr("0 ? 5 : 0 ? 6 : 7");

	json_t* j = load("{a: 0x10, // comment\n b: [1, 'x'], c: \"1+2\", d: true}");
	if (j) {
		printf("json a = %zu\n", json_object_get_eval_int_default(j, "a", 0, JEVAL_DEFAULT));
		printf("json b.size = %zu\n", json_array_size(json_object_get(j, "b")));
		printf("json b[1] = %s\n", json_array_get_string(json_object_get(j, "b"), 1));
		printf("json c = %zu\n", json_object_get_eval_int_default(j, "c", 0, JEVAL_DEFAULT));
		printf("json d = %d\n", (int)json_object_get_eval_bool_default(j, "d", false, JEVAL_DEFAULT));
		json_decref(j);
	} else {
		printf("json load failed\n");
	}
	// UTF-16LE without a BOM takes the WideCharToMultiByte path.
	std::string utf16;
	for (char c : std::string("{\"k\": 42}")) { utf16 += c; utf16 += '\0'; }
	j = load(utf16);
	printf("utf16 k = %zu\n", j ? json_object_get_eval_int_default(j, "k", 0, JEVAL_DEFAULT) : (size_t)-1);
	if (j) json_decref(j);
	csv_case("cell", "id,name\r\n1,foo\r\n", "{\"0\": {\"1\": \"Hello\"}}");
	csv_case("quote", "a,b\n1,2\n", "{\"1\": {\"0\": \"x\\\"y\"}}");
	tfcs_case("{\"1\": {\"1\": \"patched\"}}");
	tfcs_case("{\"0\": {\"0\": \"ID\"}}");
	return 0;
}
