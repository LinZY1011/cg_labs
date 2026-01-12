#pragma once

#include <glm/glm.hpp>
#include "Quaternion.hpp"
#include <vector>
#include <cmath>

/**
 * \brief Keyframe structure for animation
 */
struct Keyframe {
    float time;           // Time in seconds
    glm::vec3 position;   // World position
    Quaternion rotation;  // Rotation as quaternion
};

/**
 * \brief Animation controller for smooth motion along a path
 * Supports multiple keyframes with smooth interpolation between them
 */
class Animation {
public:
    Animation() 
        : currentTime(0.0f), duration(0.0f), isPlaying(false), looping(false) {}

    // Add a keyframe to the animation
    void addKeyframe(float time, const glm::vec3& position, const Quaternion& rotation) {
        Keyframe kf;
        kf.time = time;
        kf.position = position;
        kf.rotation = rotation;
        keyframes.push_back(kf);
        
        // Update duration
        if (time > duration) {
            duration = time;
        }
    }

    // Set start pose (shorthand for time 0)
    void setStartPose(const glm::vec3& pos, const Quaternion& rot) {
        addKeyframe(0.0f, pos, rot);
    }

    // Set end pose (shorthand for final keyframe)
    void setEndPose(float endTime, const glm::vec3& pos, const Quaternion& rot) {
        addKeyframe(endTime, pos, rot);
        duration = endTime;
    }

    // Start animation playback
    void play() {
        isPlaying = true;
    }

    // Pause animation
    void pause() {
        isPlaying = false;
    }

    // Reset to start
    void reset() {
        currentTime = 0.0f;
        isPlaying = false;
    }

    // Set playback time directly
    void setTime(float t) {
        currentTime = glm::clamp(t, 0.0f, duration);
    }

    // Update animation (call each frame with deltaTime)
    void update(float deltaTime) {
        if (!isPlaying || keyframes.size() < 2) return;

        currentTime += deltaTime;
        if (currentTime >= duration) {
            if (looping) {
                currentTime = 0.0f;
            } else {
                currentTime = duration;
                isPlaying = false;
            }
        }
    }

    // Get interpolated position at current time
    glm::vec3 getCurrentPosition() const {
        if (keyframes.size() == 0) return glm::vec3(0.0f);
        if (keyframes.size() == 1) return keyframes[0].position;

        // Find surrounding keyframes
        int i0 = 0, i1 = keyframes.size() - 1;
        for (size_t i = 0; i < keyframes.size() - 1; i++) {
            if (currentTime >= keyframes[i].time && currentTime <= keyframes[i + 1].time) {
                i0 = i;
                i1 = i + 1;
                break;
            }
        }

        // Linear interpolation between positions
        float t0 = keyframes[i0].time;
        float t1 = keyframes[i1].time;
        float t = (currentTime - t0) / (t1 - t0);
        t = glm::clamp(t, 0.0f, 1.0f);

        return glm::mix(keyframes[i0].position, keyframes[i1].position, t);
    }

    // Get interpolated rotation at current time
    Quaternion getCurrentRotation() const {
        if (keyframes.size() == 0) return Quaternion::identity();
        if (keyframes.size() == 1) return keyframes[0].rotation;

        // Find surrounding keyframes
        int i0 = 0, i1 = keyframes.size() - 1;
        for (size_t i = 0; i < keyframes.size() - 1; i++) {
            if (currentTime >= keyframes[i].time && currentTime <= keyframes[i + 1].time) {
                i0 = i;
                i1 = i + 1;
                break;
            }
        }

        // Spherical linear interpolation (Slerp) between rotations
        float t0 = keyframes[i0].time;
        float t1 = keyframes[i1].time;
        float t = (currentTime - t0) / (t1 - t0);
        t = glm::clamp(t, 0.0f, 1.0f);

        return keyframes[i0].rotation.slerp(keyframes[i1].rotation, t);
    }

    // Get model matrix (combines position and rotation)
    glm::mat4 getModelMatrix() const {
        glm::mat4 trans = glm::translate(glm::mat4(1.0f), getCurrentPosition());
        glm::mat4 rot = getCurrentRotation().toMat4();
        return trans * rot;
    }

    // Get current time
    float getCurrentTime() const { return currentTime; }

    // Get total duration
    float getDuration() const { return duration; }

    // Check if playing
    bool getIsPlaying() const { return isPlaying; }

    // Set looping
    void setLooping(bool loop) { looping = loop; }

    // Get number of keyframes
    size_t getKeyframeCount() const { return keyframes.size(); }

    // Get keyframe by index
    const Keyframe* getKeyframe(size_t index) const {
        if (index >= keyframes.size()) return nullptr;
        return &keyframes[index];
    }

    // Clear all keyframes
    void clear() {
        keyframes.clear();
        currentTime = 0.0f;
        duration = 0.0f;
        isPlaying = false;
    }

private:
    std::vector<Keyframe> keyframes;
    float currentTime;
    float duration;
    bool isPlaying;
    bool looping;
};
