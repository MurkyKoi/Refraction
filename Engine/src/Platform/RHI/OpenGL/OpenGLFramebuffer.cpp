#include <glad/glad.h>

#include "OpenGLFramebuffer.h"

namespace Refraction::Engine::Platform {
	OpenGLFramebuffer::OpenGLFramebuffer(const FramebufferSpecification& spec) {
		mSpecification = spec;
		OpenGLFramebuffer::Regenerate(spec.Width, spec.Height);
	}

	OpenGLFramebuffer::~OpenGLFramebuffer() {
		Cleanup();
	}

	bool OpenGLFramebuffer::Regenerate(const int width, const int height) {
		if (width <= 0 || height <= 0) return false;
		mSpecification.Width = width;
		mSpecification.Height = height;

		if (mID) {
			Cleanup();
		}

		glGenFramebuffers(1, &mID);
		glBindFramebuffer(GL_FRAMEBUFFER, mID);

		uint32_t colorIndex = 0;
		for (const auto& [Format, Filtering, MipmapMode, ResolutionScale] : mSpecification.Attachments) {
			const auto scaledW = static_cast<int>(width * ResolutionScale);
			const auto scaledH = static_cast<int>(height * ResolutionScale);

			TextureStructure texStruct{
				.Width = scaledW,
				.Height = scaledH,
				.Format = Format,
				.Filtering = Filtering,
				.MipmapMode = MipmapMode
			};

			auto tex = ATexture::MakeTexture(texStruct);
			const auto lockedTex = tex.lock();

			if (Format == TextureFormat::NONE) {
				// Depth attachment
				mDepthAttachment = tex;
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, reinterpret_cast<uintptr_t>(lockedTex->GetBufferID()), 0);
			} else {
				// Color attachment
				mColorAttachments.push_back(tex);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + colorIndex, GL_TEXTURE_2D, reinterpret_cast<uintptr_t>(lockedTex->GetBufferID()), 0);
				++colorIndex;
			}
		}

		mDrawBuffers.clear();
		if (mColorAttachments.empty()) {
			glDrawBuffer(GL_NONE);
			glReadBuffer(GL_NONE);
		} else {
			mDrawBuffers.reserve(mColorAttachments.size());
			for (size_t i = 0; i < mColorAttachments.size(); ++i) {
				mDrawBuffers.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i));
			}
			glDrawBuffers(static_cast<GLsizei>(mDrawBuffers.size()), mDrawBuffers.data());
		}

		const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		if (status != GL_FRAMEBUFFER_COMPLETE) {
			Log::Render.Error("Framebuffer incomplete! Status: " + std::to_string(status));
			return false;
		}
		return true;
	}

	void OpenGLFramebuffer::Bind() {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mID);
		glViewport(0, 0, mSpecification.Width, mSpecification.Height);

		// Bind default draw buffers
		if (mDrawBuffers.empty()) {
			glDrawBuffer(GL_NONE);
		} else {
			glDrawBuffers(static_cast<GLsizei>(mDrawBuffers.size()), mDrawBuffers.data());
		}
	}

	void OpenGLFramebuffer::BindDrawBuffers(const std::vector<uint32_t>& colorAttachmentIndices) {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mID);
		std::vector<GLenum> buffers;
		buffers.reserve(colorAttachmentIndices.size());
		for (const uint32_t idx : colorAttachmentIndices) {
			buffers.push_back(GL_COLOR_ATTACHMENT0 + idx);
		}
		glDrawBuffers(static_cast<GLsizei>(buffers.size()), buffers.data());
	}

	void OpenGLFramebuffer::BindForRead(const uint32_t colorAttachmentIndex) {
		if (colorAttachmentIndex >= mColorAttachments.size()) return;

		glBindFramebuffer(GL_READ_FRAMEBUFFER, mID);
		glReadBuffer(GL_COLOR_ATTACHMENT0 + colorAttachmentIndex);
	}

	void OpenGLFramebuffer::Unbind() {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}

	void OpenGLFramebuffer::ClearColorAttachment(const uint32_t attachmentIndex, const Math::Vector4& clearColor) {
		if (attachmentIndex >= mColorAttachments.size()) return;
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mID);
		const GLenum buf = GL_COLOR_ATTACHMENT0 + attachmentIndex;
		glDrawBuffers(1, &buf);
		glClearBufferfv(GL_COLOR, static_cast<GLint>(attachmentIndex), &clearColor.x);
	}

	void OpenGLFramebuffer::Cleanup() {
		if (mID) {
			glDeleteFramebuffers(1, &mID);
			mID = 0;
		}
		for (auto& tex : mColorAttachments) {
			if (const auto locked = tex.lock()) locked->Unload();
		}
		mColorAttachments.clear();

		if (const auto lockedDepth = mDepthAttachment.lock()) {
			lockedDepth->Unload();
		}
		mDepthAttachment.reset();
	}
}