#pragma once

#include <Core/Common.h>

namespace Refraction::Engine {
	template <typename Derived>
	class Singleton {
	public:
		// Creates a new instance of the singleton
		// CAUTION: Will replace the previous instance
		template <typename... Args>
		static Common::Ref<Derived> MakeInstance(Args&&... args) {
			SingletonInstance = Common::NewShared<Derived>(std::forward<Args>(args)...);
			return GetWeak();
		}

		// Explicitly shuts down the current instance
		static void DestroyInstance() noexcept {
			SingletonInstance.reset();
		}

		// Returns a shared pointer to the instance (or nullptr if none exists)
		// NOTE: Be cautious when holding a shared pointer to a singleton, it may unintentionally extend the instance's lifetime
		[[nodiscard]] static Common::Shared<Derived> Get() noexcept {
			return SingletonInstance;
		}

		// Returns a weak pointer to the instance (or nullptr if none exists)
		[[nodiscard]] static Common::Ref<Derived> GetWeak() noexcept {
			return SingletonInstance;
		}

		// Returns whether an instance of this singleton exists
		[[nodiscard]] static bool HasInstance() noexcept {
			return SingletonInstance != nullptr;
		}

		// Access wrapper with some optional error handling
		// Note: Do not rely on this call always succeeding
		template <typename Func>
		static bool Try(Func&& f, const bool logIfMissing = false) {
			if (auto inst = SingletonInstance) {
				std::forward<Func>(f)(inst);
				return true;
			}
			if (logIfMissing) {
				Log::SError("No instance exists");
			}
			return false;
		}
	private:
		inline static Common::Shared<Derived> SingletonInstance = nullptr;
	};
}