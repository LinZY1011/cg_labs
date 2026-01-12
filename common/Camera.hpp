#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Camera {
	glm::vec3 position{0.0f, 0.0f, 3.0f};
	glm::vec3 target{0.0f, 0.0f, 0.0f};
	glm::vec3 up{0.0f, 1.0f, 0.0f};
	float fov = 45.0f;
	float aspect = 4.0f / 3.0f;
	float nearPlane = 0.1f;
	float farPlane = 100.0f;

	glm::mat4 viewMatrix() const {
		return glm::lookAt(position, target, up);
	}

	glm::mat4 projectionMatrix() const {
		return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
	}
};
