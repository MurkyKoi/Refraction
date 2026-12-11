#pragma once

#include <Core/Singleton.h>

namespace Refraction::Engine {
	class Profiler : public Singleton<Profiler> {
	public:
		double GetRenderDeltaTime() const { return mRenderDeltaTime; }
		double GetPhysicsDeltaTime() const { return mPhysicsDeltaTime; }
		double GetElapsedTime() const { return mElapsedTime; }

		double GetPhysicsRate() const { return 1 / mPhysicsDeltaTime; }
		double GetRenderRate() const { return 1 / mRenderDeltaTime; }

		void SetRenderDeltaTime(const double newDelta) { mRenderDeltaTime = newDelta; }
		void SetElapsedTime(const double newElapsed) { mElapsedTime = newElapsed; }
	private:
		// Last recorded render delta time (seconds)
		double mRenderDeltaTime = 1;
		// Last recorded physics delta time (seconds)
		double mPhysicsDeltaTime = 1;

		// Time since the profiler's session started (seconds)
		double mElapsedTime = 1;
	};
}
