#pragma once
// Linux shim standing in for win32_utf8.h + windows.h for the fuzz harnesses.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <assert.h>
#include <uchar.h>
#include "winshim.h"
