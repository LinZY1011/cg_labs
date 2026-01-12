// Input handling helper: captures key/mouse state and per-frame deltas.
#include "Input.hpp"

Input::Input(GLFWwindow* window) : window_(window) {
    glfwSetWindowUserPointer(window_, this);
    glfwSetCursorPosCallback(window_, cursorCallback);
    glfwSetScrollCallback(window_, scrollCallback);
    glfwSetMouseButtonCallback(window_, mouseButtonCallback);
    glfwGetCursorPos(window_, &lastX_, &lastY_);
}

void Input::updateFrame() {
    dx_ = 0.0;
    dy_ = 0.0;
    scrollY_ = 0.0;
}

bool Input::keyDown(int key) const {
    return glfwGetKey(window_, key) == GLFW_PRESS;
}

bool Input::mouseButtonDown(int button) const {
    return glfwGetMouseButton(window_, button) == GLFW_PRESS;
}

void Input::cursorCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* self = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (!self) return;

    self->x_ = xpos;
    self->y_ = ypos;
    if (self->first_) {
        self->lastX_ = xpos;
        self->lastY_ = ypos;
        self->first_ = false;
    }
    self->dx_ += xpos - self->lastX_;
    self->dy_ += ypos - self->lastY_;
    self->lastX_ = xpos;
    self->lastY_ = ypos;
}

void Input::scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    auto* self = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (!self) return;
    self->scrollY_ += yoffset;
}

void Input::mouseButtonCallback(GLFWwindow* window, int /*button*/, int action, int /*mods*/) {
    auto* self = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (!self) return;
    if (action == GLFW_PRESS) {
        // Reset delta origin when a button is freshly pressed.
        self->first_ = true;
    }
}
