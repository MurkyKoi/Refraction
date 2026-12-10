#pragma once

#define WIN32_LEAN_AND_MEAN // Exclude rarely-used stuff from Windows headers
#include <windows.h>

#ifdef __MINGW64__
	#define Exported __attribute__((dllexport))
#endif
#ifdef _MSC_VER
	#define Exported __declspec(dllexport)
#endif
