#include <chrono>

#include "Time.h"

using namespace std::chrono;

namespace Refraction::Time {
	uint64_t SessionStartMSec = static_cast<uint64_t>(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());

	double GetSystemSec() {
		const auto duration = system_clock::now().time_since_epoch();
		return static_cast<double>(duration_cast<milliseconds>(duration).count()) / 1000;
	}
	uint64_t GetSystemMSec() {
		const auto duration = system_clock::now().time_since_epoch();
		return static_cast<uint64_t>(duration_cast<milliseconds>(duration).count());
	}

	double GetSessionSec() {
		return GetSystemSec() - (SessionStartMSec / static_cast<double>(1000));
	}

	uint64_t GetSessionMSec() {
		return GetSystemMSec() - SessionStartMSec;
	}
}
