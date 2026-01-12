// Basic shader compilation/linking utilities.

#include "Shader.hpp"

#include <fstream>
#include <sstream>

Shader::Shader() = default;

Shader::~Shader() {
    if (program_) {
        glDeleteProgram(program_);
    }
}

bool Shader::readFile(const std::string& path, std::string& out) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

GLuint Shader::compileShader(GLenum type, const std::string& src, std::string& log) {
    GLuint shader = glCreateShader(type);
    const char* csrc = src.c_str();
    glShaderSource(shader, 1, &csrc, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::string buf(static_cast<size_t>(len), '\0');
        glGetShaderInfoLog(shader, len, nullptr, const_cast<char*>(buf.data()));
        log = buf;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::fromFiles(const std::string& vertexPath, const std::string& fragmentPath, std::string& log) {
    std::string vsrc, fsrc;
    if (!readFile(vertexPath, vsrc)) {
        log = "Failed to read vertex shader: " + vertexPath;
        return false;
    }
    if (!readFile(fragmentPath, fsrc)) {
        log = "Failed to read fragment shader: " + fragmentPath;
        return false;
    }
    return fromSource(vsrc, fsrc, log);
}

bool Shader::fromSource(const std::string& vertexSrc, const std::string& fragmentSrc, std::string& log) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSrc, log);
    if (!vs) return false;
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSrc, log);
    if (!fs) {
        glDeleteShader(vs);
        return false;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    GLint linked = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint len = 0;
        glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
        std::string buf(static_cast<size_t>(len), '\0');
        glGetProgramInfoLog(prog, len, nullptr, const_cast<char*>(buf.data()));
        log = buf;
        glDeleteShader(vs);
        glDeleteShader(fs);
        glDeleteProgram(prog);
        return false;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    if (program_) {
        glDeleteProgram(program_);
    }
    program_ = prog;
    return true;
}

void Shader::use() const {
    glUseProgram(program_);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    glUniformMatrix4fv(loc, 1, GL_FALSE, &value[0][0]);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    glUniform3fv(loc, 1, &value[0]);
}

void Shader::setVec4(const std::string& name, const glm::vec4& value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    glUniform4fv(loc, 1, &value[0]);
}

void Shader::setFloat(const std::string& name, float value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    glUniform1f(loc, value);
}

void Shader::setInt(const std::string& name, int value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    glUniform1i(loc, value);
}
