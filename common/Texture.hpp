// Basic 2D texture loader using stb_image.
#pragma once

#include <glad/glad.h>
#include <string>

class Texture {
public:
	Texture() = default;
	~Texture();

	bool load2D(const std::string& path, bool flipVertical = true, bool srgb = false);
	void bind(int unit = 0) const;

	int width() const { return width_; }
	int height() const { return height_; }
	GLuint id() const { return id_; }

private:
	GLuint id_ = 0;
	int width_ = 0;
	int height_ = 0;
	int channels_ = 0;
};
