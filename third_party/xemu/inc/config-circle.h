



#ifdef XEMU_LOW_LEVEL_CONFIG_H_INCLUDED
#	error "config-*.h cannot be included more than once"
#endif
#define XEMU_LOW_LEVEL_CONFIG_H_INCLUDED
#define XEMU_COMMON_ARCH_SYS_H_INCLUDED
#undef	_ISOC11_SOURCE
#define	_ISOC11_SOURCE 1
#ifndef _DEFAULT_SOURCE
#	define	_DEFAULT_SOURCE
#endif
#define	XEMU_BUILD
#define	XEMU_CPU_ARM
#define	XEMU_CPU_ARM64
#define	XEMU_ARCH_UNIX
#define	XEMU_ARCH_BMC64
#define	XEMU_ARCH_NAME	"bmc64ng"
#define	XEMU_SLEEP_IS_SDL_DELAY
#define XEMU_CONFIGURATION_PENDING
#define XEMU_BUILD_OS "BMC64-NG"
#define XEMU_MAKE_ARCH bmc64ng
#define XEMU_MAKE_ARCH_NAME "bmc64ng"
#define _CONFIG_DATE "8 dic 2026"
#define _CONFIG_OS "BMC64-NG (Circle, bare metal)"
#define PRINTF_S64 "%ld"
#define PRINTF_U64 "%lu"
#define PRINTF_X64 "%lX"
#define XEMU_HAS_SDL2
#define SDL_REQVER0 2
#define SDL_REQVER1 0
#define SDL_REQVER2 4
#ifndef XEMU_NO_TARGET
#	include "xemu-target.h"
#endif
#undef XEMU_CONFIGURATION_PENDING
#define XEMU_CONFIGURATION_COMPLETED
