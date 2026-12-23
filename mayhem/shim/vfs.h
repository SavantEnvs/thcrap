#pragma once
// Forwarder so <vfs.h> resolves without putting thcrap/src on the system include path
// (its strings.h would shadow libc's <strings.h>).
#include "../../thcrap/src/vfs.h"
