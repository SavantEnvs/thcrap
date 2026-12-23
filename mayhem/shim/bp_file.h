#pragma once
// Forwarder so <bp_file.h> resolves without putting thcrap/src on the system include path
// (its strings.h would shadow libc's <strings.h>).
#include "../../thcrap/src/bp_file.h"
