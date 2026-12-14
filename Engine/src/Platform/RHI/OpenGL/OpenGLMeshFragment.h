#pragma once

#include <Platform/RHI/AMeshFragment.h>

namespace Refraction::Engine::Platform {
	class OpenGLMeshFragment : public AMeshFragment {
	public:
		using AMeshFragment::AMeshFragment;
		~OpenGLMeshFragment() override;

		void Upload() override;
		void Draw() override;
	protected:
		unsigned int mVAO = 0, mVBO = 0, mEBO = 0;
		unsigned int mIndexCount = 0;
	};
}



