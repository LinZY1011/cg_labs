#pragma once

#include <GLFW/glfw3.h>

class Input {
public:
    explicit Input(GLFWwindow* window);

    void updateFrame();

    bool keyDown(int key) const;
    bool mouseButtonDown(int button) const;

    double cursorX() const { return x_; }
    double cursorY() const { return y_; }
    double deltaX() const { return dx_; }
    double deltaY() const { return dy_; }
    double scrollY() const { return scrollY_; }

private:
    static void cursorCallback(GLFWwindow* window, double xpos, double ypos);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);

    GLFWwindow* window_ = nullptr;
    double x_ = 0.0, y_ = 0.0;
    double lastX_ = 0.0, lastY_ = 0.0;
    double dx_ = 0.0, dy_ = 0.0;
    double scrollY_ = 0.0;
    bool first_ = true;
};
