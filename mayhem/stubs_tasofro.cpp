// Stand-ins for what thcrap_tasofro's csv/tfcs/pl sources reference outside themselves.
#include "thcrap.h"
#include "thcrap_tasofro.h"
#include "mediawiki.h"

tasofro_game_t game_id = TH145;

// The same constant th135.cpp defines (that file registers every tasofro patch hook and pulls in
// the whole plugin, which is not needed to parse a file).
const MwDefinition mwdef_th135 =
{
	{ "\\R[", "|", "]", MwDefinition::Ruby::Order::BottomThenTop }, // ruby
};

// Bidirectional-text reordering (fribidi) only reorders already-parsed output; identity here.
std::string arabic_convert_bidi(const std::string& in) { return in; }
std::string arabic_convert_bidi(const char* in) { return in; }

// Breakpoint-register helpers that live in bp_file.cpp/breakpoint.cpp (Win32 process hooks).
extern "C" {
size_t* json_object_get_pointer(json_t*, x86_reg_t*, const char*) { return nullptr; }
size_t json_object_get_immediate(json_t*, x86_reg_t*, const char*) { return 0; }
const json_t* runconfig_json_get() { return nullptr; }
}
