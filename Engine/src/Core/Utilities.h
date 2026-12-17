#pragma once

#include <string>

#include <Math/Vector.h>

namespace Refraction::Utilities {
	extern std::string EngineWorkingDirectory;

	extern int RandomI(int max, int min = 0);
	extern float RandomF(float max = 1, float min = 0);

	// Converts delta time (in ms) to a rate per second (e.g. FPS)
	extern std::string DeltaToRate(double deltaTime, int precision = -1);

	extern Math::Vector3 BoolToVector3(bool pX, bool nX, bool pY, bool nY, bool pZ, bool nZ);
};
