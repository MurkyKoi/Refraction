#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include "JobHandler.h"

namespace Refraction::Engine {
	struct JobHandler::JobHandlerImpl {
		std::vector<std::jthread> workers;

		std::mutex bgMutex;
		std::condition_variable bgCondVar;
		std::deque<std::function<void()>> bgQueue;
		bool stopping = false;

		std::mutex mainMutex;
		std::deque<std::function<void()>> mainQueue;

		// Tracks active and pending jobs (stops loading spinner from flickering)
		std::atomic<size_t> activeAndQueuedCount{ 0 };

		explicit JobHandlerImpl(const uint32_t requestedWorkers) {
			const uint32_t hwThreads = std::thread::hardware_concurrency();
			const uint32_t count = requestedWorkers > 0 ? requestedWorkers : std::max(1u, hwThreads > 1 ? hwThreads - 1 : 1u);

			Log::SInfo("Starting up {} worker threads", count);
			workers.reserve(count);
			for (uint32_t i = 0; i < count; ++i) {
				workers.emplace_back([this] { WorkerLoop(); });
			}
		}

		~JobHandlerImpl() {
			Log::SInfo("Shutting down worker threads");
			{
				std::scoped_lock lock(bgMutex);
				stopping = true;
			}
			bgCondVar.notify_all();
		}

		void WorkerLoop() {
			while (true) {
				std::function<void()> job;
				{
					std::unique_lock lock(bgMutex);
					bgCondVar.wait(lock, [this] {
						return stopping || !bgQueue.empty();
					});

					// Break if shutting down and queue is empty
					if (stopping && bgQueue.empty()) return;

					// Get next job
					job = std::move(bgQueue.front());
					bgQueue.pop_front();
				}

				if (job) job();

				// Decrement job counter
				activeAndQueuedCount.fetch_sub(1, std::memory_order_release);
			}
		}
	};

	void JobHandler::SubmitBackgroundWork(std::function<void()> job) {
		if (const auto inst = Get()) inst->QueueBackgroundWork(std::move(job));
	}

	void JobHandler::SubmitForegroundWork(std::function<void()> task) {
		if (const auto inst = Get()) inst->QueueForegroundWork(std::move(task));
	}

	JobHandler::JobHandler(const uint32_t workerCount) : mImpl(std::make_unique<JobHandlerImpl>(workerCount)) {
		Log::SInfo("JobHandler initialized with {} background workers", mImpl->workers.size());
	}

	JobHandler::~JobHandler() = default;

	void JobHandler::QueueBackgroundWork(std::function<void()> job) const {
		if (!job) return;
		mImpl->activeAndQueuedCount.fetch_add(1, std::memory_order_relaxed);
		{
			std::scoped_lock lock(mImpl->bgMutex);
			mImpl->bgQueue.push_back(std::move(job));
		}
		mImpl->bgCondVar.notify_one();
	}

	void JobHandler::QueueForegroundWork(std::function<void()> task) const {
		if (!task) return;
		mImpl->activeAndQueuedCount.fetch_add(1, std::memory_order_relaxed);
		{
			std::scoped_lock lock(mImpl->mainMutex);
			mImpl->mainQueue.push_back(std::move(task));
		}
	}

	void JobHandler::ProcessForegroundQueue(const float frameBudget) const {
		using Clock = std::chrono::steady_clock;
		const auto start = Clock::now();

		while (true) {
			std::function<void()> task;
			{
				std::scoped_lock lock(mImpl->mainMutex);
				if (mImpl->mainQueue.empty()) break;
				task = std::move(mImpl->mainQueue.front());
				mImpl->mainQueue.pop_front();
			}

			if (task) task();
			mImpl->activeAndQueuedCount.fetch_sub(1, std::memory_order_release);

			if (const float elapsedMs = std::chrono::duration<float, std::milli>(Clock::now() - start).count(); elapsedMs >= frameBudget) break;
		}
	}

	size_t JobHandler::GetPendingJobCount() const { return mImpl->activeAndQueuedCount.load(std::memory_order_acquire); }
	uint32_t JobHandler::GetWorkerCount() const { return static_cast<uint32_t>(mImpl->workers.size()); }
}
