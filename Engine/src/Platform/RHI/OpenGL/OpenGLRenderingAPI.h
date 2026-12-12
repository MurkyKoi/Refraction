#pragma once

#include <Core/Common.h>
#include <Math/Vector.h>
#include <Math/Rect.h>
#include <Platform/RHI/ARenderingAPI.h>

namespace Refraction::Engine::Platform {
	class OpenGLRenderingAPI : public ARenderingAPI {
	public:
		void Init() override;
		void Clear(Math::Vector4 colour) override;
		void SetViewportRect(Math::Rect rect) override;

	};
}
