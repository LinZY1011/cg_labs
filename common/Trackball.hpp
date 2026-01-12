#pragma once

#include <glm/glm.hpp>

class Trackball {
public:
    void resize(int width, int height);
    void beginDrag(float x, float y);
    void drag(float x, float y);
    void endDrag();

    void addPan(float dx, float dy);
    void addZoom(float delta);

    glm::mat4 modelMatrix() const;
    float scale() const { return scale_; }
    void setScale(float s) { scale_ = s; }
    void reset();

private:
    int width_ = 1;
    int height_ = 1;
    bool dragging_ = false;
    float lastX_ = 0.0f;
    float lastY_ = 0.0f;
    glm::vec3 rotationEuler_{0.0f};
    glm::vec3 translation_{0.0f};
    float scale_ = 1.0f;
};
