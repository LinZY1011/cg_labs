#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

/**
 * \brief Quaternion class for smooth 3D rotations
 * Encapsulates glm::quat with additional utility functions
 */
class Quaternion {
public:
    // Default constructor: identity quaternion
    Quaternion() : q(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)) {}

    // Constructor from axis-angle
    Quaternion(const glm::vec3& axis, float angleRad) {
        float halfAngle = angleRad * 0.5f;
        float sinHalf = std::sin(halfAngle);
        q = glm::quat(std::cos(halfAngle), axis.x * sinHalf, axis.y * sinHalf, axis.z * sinHalf);
    }

    // Constructor from glm::quat
    explicit Quaternion(const glm::quat& quat) : q(quat) {}

    // Constructor from Euler angles (radians): pitch, yaw, roll
    static Quaternion fromEuler(float pitch, float yaw, float roll) {
        glm::quat q = glm::quat(glm::vec3(pitch, yaw, roll));
        return Quaternion(q);
    }

    // Constructor from rotation matrix
    static Quaternion fromMat4(const glm::mat4& mat) {
        return Quaternion(glm::quat_cast(mat));
    }

    // Get underlying glm::quat
    const glm::quat& getQuat() const { return q; }
    glm::quat& getQuat() { return q; }

    // Convert to rotation matrix (4x4)
    glm::mat4 toMat4() const {
        return glm::mat4_cast(q);
    }

    // Normalize quaternion
    void normalize() {
        q = glm::normalize(q);
    }

    // Spherical linear interpolation (Slerp)
    // t in [0, 1]: 0 = this, 1 = other
    Quaternion slerp(const Quaternion& other, float t) const {
        glm::quat result = glm::slerp(q, other.q, t);
        return Quaternion(result);
    }

    // Linear interpolation (Lerp) - cheaper but less smooth
    Quaternion lerp(const Quaternion& other, float t) const {
        glm::quat result = glm::lerp(q, other.q, t);
        return Quaternion(glm::normalize(result));
    }

    // Conjugate (inverse for unit quaternions)
    Quaternion conjugate() const {
        return Quaternion(glm::conjugate(q));
    }

    // Inverse
    Quaternion inverse() const {
        return Quaternion(glm::inverse(q));
    }

    // Composition: multiply quaternions (rotate by other after this)
    Quaternion operator*(const Quaternion& other) const {
        return Quaternion(q * other.q);
    }

    // Rotate a vector
    glm::vec3 rotateVector(const glm::vec3& v) const {
        return v + 2.0f * glm::cross(glm::vec3(q.x, q.y, q.z), 
               glm::cross(glm::vec3(q.x, q.y, q.z), v) + q.w * v);
    }

    // Get Euler angles (in radians)
    glm::vec3 toEuler() const {
        return glm::eulerAngles(q);
    }

    // Create identity quaternion
    static Quaternion identity() {
        return Quaternion(glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    }

private:
    glm::quat q;
};
