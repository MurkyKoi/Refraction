#include "Instance.h"

#include <Core/Profiler.h>
#include <Core/JobHandler.h>

Settings* Settings::CurrentSettings = new Settings();

bool Refraction::Common::RuntimeExternalReady = false;

namespace Refraction::Engine {
	Instance::Instance() {
		try {
			UUID::EnableHistory();
			Common::RuntimeExternalReady = true;
			Log::InitConsoleLog();
			Log::SInfo("Working directory: " + std::filesystem::current_path().string());
			JobHandler::MakeInstance();
			mWindow = Platform::AWindow::Get();
			mWindow->Init();
			mWindow->InitInput(); // Enable input immediately since ImGui will otherwise not accept scroll input
			Profiler::MakeInstance();
			mLayerStack = Common::NewShared<LayerStack>();
			mProjectInstance = Project::MakeInstance().lock();
			if (!mProjectInstance) throw Common::RuntimeError("Failed to create Project singleton");
			mRenderingAPI = Platform::ARenderingAPI::Get();
			mRenderingAPI->Init();
			mRenderLayer = Common::NewShared<RenderLayer>(mLayerStack, mProjectInstance);
			mLayerStack->PushLayer(mRenderLayer);
			mPhysicsLayer = Common::NewShared<PhysicsLayer>(mLayerStack, mProjectInstance);
			mLayerStack->PushLayer(mPhysicsLayer);
		} catch (const std::runtime_error& err) {
			Log::SError("Critical error encountered during startup: " + std::string(err.what()));
		} catch(...) {
			Log::SError("Unknown critical error encountered during startup");
			throw;
		}
	}

	void Instance::Start() const {
		try {
			while (!mWindow->ShouldClose()) {
				mWindow->OnUpdate(Objects::Camera::ActiveCamera);
				if (mWindow->mShouldFramebufferRegen) {
					mLayerStack->Dispatch(Common::NewShared<Events::ViewportResizedEvent>(mWindow->GetRect()));
					mWindow->mShouldFramebufferRegen = false;
				}
				// Upload queue (must be on main thread, hence why it's here)
				if (const auto jobHandler = JobHandler::Get()) jobHandler->ProcessForegroundQueue(2.0f);

				mRenderingAPI->Clear(Math::Vector4(0, 0, 0, 1));
				mLayerStack->OnPass();
			}
		} catch (const std::runtime_error& err) {
			Log::SError("Critical error encountered during runtime: " + std::string(err.what()));
		} catch (...) {
			Log::SError("Unknown critical error encountered during runtime");
		}
	}

	void Instance::End() const {
		try {
			Log::SInfo("Shutting down instance");
			// Save and close project just in case, user would normally close from GUI
			if (mProjectInstance->IsLoaded()) {
				auto _ = mProjectInstance->Save();
				mProjectInstance->Close();
			}
			mLayerStack->OnDetach();
			JobHandler::DestroyInstance();
		} catch (const std::runtime_error& err) {
			Log::SError("Critical error encountered during shutdown: " + std::string(err.what()));
		} catch (...) {
			Log::SError("Unknown critical error encountered during shutdown");
		}
	}
}
