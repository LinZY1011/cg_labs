// Simple shader wrapper: compile/link and set uniforms.
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
	Shader();
	~Shader();

	bool fromFiles(const std::string& vertexPath, const std::string& fragmentPath, std::string& log);
	bool fromSource(const std::string& vertexSrc, const std::string& fragmentSrc, std::string& log);

	void use() const;

	void setMat4(const std::string& name, const glm::mat4& value) const;
	void setVec3(const std::string& name, const glm::vec3& value) const;
	void setVec4(const std::string& name, const glm::vec4& value) const;
	void setFloat(const std::string& name, float value) const;
	void setInt(const std::string& name, int value) const;

	GLuint program() const { return program_; }

private:
	GLuint compileShader(GLenum type, const std::string& src, std::string& log);
	static bool readFile(const std::string& path, std::string& out);

	GLuint program_ = 0;
};
