#pragma once

#include <cstdint>
#include <functional>
#include <memory>

#include <Core/Common.h>
#include <Core/Singleton.h>

namespace Refraction::Engine {
	class JobHandler : public Singleton<JobHandler> {
	public:
		static void SubmitBackgroundWork(std::function<void()> job);
		static void SubmitForegroundWork(std::function<void()> task);

		// Optional worker count limit. Defaults to hardware_concurrency - 1
		explicit JobHandler(uint32_t workerCount = 0);
		~JobHandler();

		// Queue work to run in a worker thread
		void QueueBackgroundWork(std::function<void()> job) const;

		// Queue work to run on the main thread
		void QueueForegroundWork(std::function<void()> task) const;

		// Process main thread queue with a strict time budget
		void ProcessForegroundQueue(float frameBudget = 2.0f) const;

		// Number of total jobs remaining
		[[nodiscard]] size_t GetPendingJobCount() const;
		// Number of worker threads currently instantiated
		[[nodiscard]] uint32_t GetWorkerCount() const;
	private:
		struct JobHandlerImpl;
		std::unique_ptr<JobHandlerImpl> mImpl;
	};
}


