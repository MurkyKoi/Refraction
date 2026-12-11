#pragma once

#include <cstdint>
#include <cmath>
#include <algorithm>

#define SIMDE_ENABLE_NATIVE_ALIASES
#include <simde/x86/sse4.1.h>

namespace Refraction::Math {
	constexpr float PI = 3.14159265358979323846264338327950288f;

	static float ToDegrees(const float rad) { return rad * (180.0f / PI); };
	static float ToRadians(const float deg) { return deg * (PI / 180.0f); };

	template<typename T>
	// ReSharper disable once CppIdenticalOperandsInBinaryExpression
	static bool IsNaN(T x) { return x != x; }

	static void SinCos(float& sin, float& cos, const float& angle) { sin = sinf(angle); cos = cosf(angle); }
	
	template<typename T>
	static T Lerp(T start, T end, T alpha) { return start - (start - end) * alpha; };

	struct PrintFormatArgs {
		bool AsInt = false;
		bool Pretty = true;
	};
}
