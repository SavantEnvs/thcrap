// A fake TEB/PEB. The x64 code reads the Windows PEB through %gs (OS version, ...) while the
// expression parser's static CPUID_Data initializes. Point %gs at a zeroed TEB whose PEB says
// "Windows 10" before any static initializer runs.
#include "thcrap.h"
#include <asm/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

__attribute__((constructor(101))) static void setup_fake_teb() {
	static TEB teb;
	static PEB peb;
	peb.OSMajorVersion = 10;
	teb.ProcessEnvironmentBlock = &peb;
	teb.Self = &teb;
	syscall(SYS_arch_prctl, ARCH_SET_GS, &teb);
}
