#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>

#include "Shader.hpp"
#include "Texture.hpp"
#include "Camera.hpp"
#include "Trackball.hpp"
#include "Input.hpp"
#include "Model.hpp"
#include "Timer.hpp"

static void glfw_error_callback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << '\n';
}

int main() {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(800, 600, "Lab1 Model Viewer (skeleton)", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load GLAD." << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);

    int fbWidth = 0, fbHeight = 0;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    Input input(window);
    Trackball trackball;
    trackball.resize(fbWidth, fbHeight);

    Camera camera;
    camera.position = glm::vec3(0.0f, 1.0f, 3.0f);
    camera.target = glm::vec3(0.0f, 0.5f, 0.0f);
    camera.aspect = static_cast<float>(fbWidth) / static_cast<float>(fbHeight);

    // Load model
    Model model;
    if (!model.load("assets/models/bunny.obj", true)) {
        std::cerr << "Failed to load model. Please ensure assets/models/bunny.obj exists" << std::endl;
    }

    const char* vs = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTex;
        uniform mat4 uModel;
        uniform mat4 uView;
        uniform mat4 uProj;
        out vec3 vNormal;
        out vec3 vWorldPos;
        out vec2 vTex;
        void main() {
            vec4 worldPos = uModel * vec4(aPos, 1.0);
            vWorldPos = worldPos.xyz;
            vNormal = mat3(transpose(inverse(uModel))) * aNormal;
            vTex = aTex;
            gl_Position = uProj * uView * worldPos;
        }
    )";

    const char* fs = R"(
        #version 330 core
        in vec3 vNormal;
        in vec3 vWorldPos;
        in vec2 vTex;
        out vec4 FragColor;
        uniform vec3 uCamPos;
        uniform vec3 uLightPos;
        uniform vec3 uLightColor;
        uniform sampler2D uDiffuse;
        void main() {
            vec3 N = normalize(vNormal);
            vec3 L = normalize(uLightPos - vWorldPos);
            vec3 V = normalize(uCamPos - vWorldPos);
            vec3 H = normalize(L + V);
            float diff = max(dot(N, L), 0.0);
            float spec = pow(max(dot(N, H), 0.0), 48.0);
            float rim = pow(clamp(1.0 - dot(N, V), 0.0, 1.0), 2.0);

            // Subtle stripes to reveal rotation on symmetric geometry.
            float stripe = step(0.5, fract(vTex.x * 12.0));
            vec3 stripeColor = mix(vec3(0.9, 0.9, 0.95), vec3(0.3, 0.6, 0.9), stripe);

            vec3 texColor = texture(uDiffuse, vTex).rgb;
            vec3 albedo = mix(texColor, stripeColor, 0.5);

            vec3 color = 0.15 * albedo;                  // ambient
            color += diff * albedo * uLightColor;        // diffuse
            color += 0.6 * spec * uLightColor;           // specular
            color += 0.15 * rim * uLightColor;           // rim light to outline curvature
            FragColor = vec4(color, 1.0);
        }
    )";

    Shader shader;
    std::string log;
    if (!shader.fromSource(vs, fs, log)) {
        std::cerr << "Shader compile/link failed: " << log << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    GLuint whiteTex = 0;
    glGenTextures(1, &whiteTex);
    glBindTexture(GL_TEXTURE_2D, whiteTex);
    unsigned char white[3] = {255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    Timer timer;
    float timeAcc = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        float dt = timer.tick();
        timeAcc += dt;

        input.updateFrame();
        glfwPollEvents();

        // Handle resize
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (w != fbWidth || h != fbHeight) {
            fbWidth = w; fbHeight = h;
            glViewport(0, 0, fbWidth, fbHeight);
            camera.aspect = static_cast<float>(fbWidth) / static_cast<float>(fbHeight);
            trackball.resize(fbWidth, fbHeight);
        }

        // Mouse drag for rotation
        if (input.mouseButtonDown(GLFW_MOUSE_BUTTON_LEFT)) {
            if (trackball.scale() == 0.0f) trackball.setScale(1.0f);
            if (!std::isfinite(trackball.scale())) trackball.setScale(1.0f);
            if (!std::isfinite(trackball.scale())) trackball.setScale(1.0f);
            if (!std::isfinite(trackball.scale())) trackball.setScale(1.0f);
            trackball.drag(static_cast<float>(input.cursorX()), static_cast<float>(input.cursorY()));
        } else {
            trackball.endDrag();
            trackball.beginDrag(static_cast<float>(input.cursorX()), static_cast<float>(input.cursorY()));
        }

        // Middle button pan
        if (input.mouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE)) {
            trackball.addPan(static_cast<float>(input.deltaX()) * 0.01f, -static_cast<float>(input.deltaY()) * 0.01f);
        }

        // Scroll zoom
        if (input.scrollY() != 0.0) {
            trackball.addZoom(static_cast<float>(input.scrollY()) * 0.1f);
        }

        if (input.keyDown(GLFW_KEY_R)) {
            trackball.reset();
        }

        glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 modelMat = trackball.modelMatrix();
        glm::mat4 viewMat = camera.viewMatrix();
        glm::mat4 projMat = camera.projectionMatrix();

        shader.use();
        shader.setMat4("uModel", modelMat);
        shader.setMat4("uView", viewMat);
        shader.setMat4("uProj", projMat);
        shader.setVec3("uCamPos", camera.position);
        glm::vec3 lightPos = glm::vec3(2.2f * std::cos(timeAcc * 0.7f), 1.6f, 2.2f * std::sin(timeAcc * 0.7f));
        shader.setVec3("uLightPos", lightPos);
        shader.setVec3("uLightColor", glm::vec3(1.0f));
        shader.setInt("uDiffuse", 0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, whiteTex);

        model.draw();

        glfwSwapBuffers(window);
    }

    model.destroy();
    glDeleteTextures(1, &whiteTex);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
