#include <random>

#include "Utilities.h"

static std::random_device randDevice;
static std::mt19937 randGen(randDevice());

namespace Refraction::Utilities {
	int RandomI(const int max, const int min) {
		std::uniform_int_distribution<> dist(min, max);
		return dist(randGen);
	}

	float RandomF(const float max, const float min) {
		std::uniform_real_distribution<> dist(min, max);
		return static_cast<float>(dist(randGen));
	}


	// Math utilities
	///

	std::string DeltaToRate(const double deltaTime, const int precision) {
		const double fps = 1.0 / deltaTime;
		if (precision < 0) return std::to_string(fps);
		if (precision == 0) return std::to_string(trunc(fps));

		const std::string fpsString = std::to_string(fps);
		return fpsString.substr(0, fpsString.find('.') + precision + 1);
	}

	Math::Vector3 BoolToVector3(const bool pX, const bool nX, const bool pY, const bool nY, const bool pZ, const bool nZ) {
		return {pX - nX, pY - nY, pZ - nZ};
	}
}
