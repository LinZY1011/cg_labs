#include "Trackball.hpp"

#include <glm/gtc/matrix_transform.hpp>

void Trackball::resize(int width, int height) {
    width_ = width;
    height_ = height;
}

void Trackball::beginDrag(float x, float y) {
    dragging_ = true;
    lastX_ = x;
    lastY_ = y;
}

void Trackball::drag(float x, float y) {
    if (!dragging_) return;
    float dx = (x - lastX_) / static_cast<float>(width_);
    float dy = (y - lastY_) / static_cast<float>(height_);
    rotationEuler_.x += dy * 180.0f;
    rotationEuler_.y += dx * 180.0f;
    lastX_ = x;
    lastY_ = y;
}

void Trackball::endDrag() {
    dragging_ = false;
}

void Trackball::addPan(float dx, float dy) {
    translation_.x += dx;
    translation_.y += dy;
}

void Trackball::addZoom(float delta) {
    scale_ *= (1.0f + delta);
    if (scale_ < 0.1f) scale_ = 0.1f;
}

glm::mat4 Trackball::modelMatrix() const {
    glm::mat4 m(1.0f);
    m = glm::translate(m, translation_);
    m = glm::rotate(m, glm::radians(rotationEuler_.x), glm::vec3(1, 0, 0));
    m = glm::rotate(m, glm::radians(rotationEuler_.y), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(rotationEuler_.z), glm::vec3(0, 0, 1));
    m = glm::scale(m, glm::vec3(scale_));
    return m;
}

void Trackball::reset() {
    rotationEuler_ = glm::vec3(0.0f);
    translation_ = glm::vec3(0.0f);
    scale_ = 1.0f;
}
