#include <glad/glad.h>

#include "OpenGLMeshFragment.h"

namespace Refraction::Engine::Platform {
	OpenGLMeshFragment::~OpenGLMeshFragment() {
		if (mVAO) glDeleteVertexArrays(1, &mVAO);
		if (mVBO) glDeleteBuffers(1, &mVBO);
		if (mEBO) glDeleteBuffers(1, &mEBO);
	}

	void OpenGLMeshFragment::Upload() {
		if (mUploaded || mVertices.empty() || mIndices.empty()) return; // Prevent empty/double upload

		// Create buffers
		glGenVertexArrays(1, &mVAO);
		glGenBuffers(1, &mVBO);
		glGenBuffers(1, &mEBO);

		glBindVertexArray(mVAO);

		glBindBuffer(GL_ARRAY_BUFFER, mVBO);
		glBufferData(GL_ARRAY_BUFFER, mVertices.size() * sizeof(sVertex), mVertices.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, mIndices.size() * sizeof(unsigned int), mIndices.data(), GL_STATIC_DRAW);

		// Load vertex data
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(sVertex), static_cast<void *>(nullptr));
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(sVertex), reinterpret_cast<void *>(offsetof(sVertex, normal)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(sVertex), reinterpret_cast<void *>(offsetof(sVertex, texCoord)));
		glEnableVertexAttribArray(2);

		glBindVertexArray(0);

		// Free CPU memory after upload
		mIndexCount = static_cast<unsigned int>(mIndices.size());
		mVertices.clear(); mVertices.shrink_to_fit();
		mIndices.clear(); mIndices.shrink_to_fit();
		mUploaded = true;
	}

	void OpenGLMeshFragment::Draw() {
		if (!mUploaded) return;
		if (const auto mat = mMaterial.lock()) mat->Activate();

		glBindVertexArray(mVAO);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mIndexCount), GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0);
	}
}
