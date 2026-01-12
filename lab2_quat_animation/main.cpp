#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>
#include <sstream>
#include <iomanip>

// Include common utilities
#include "../common/Shader.hpp"
#include "../common/Model.hpp"
#include "../common/Camera.hpp"
#include "../common/Timer.hpp"
#include "../common/Input.hpp"
#include "../common/Quaternion.hpp"
#include "../common/Animation.hpp"

// Global variables for callback
GLFWwindow* g_window = nullptr;
Input* g_input = nullptr;
Animation g_animation;
bool g_showStart = false;
bool g_showEnd = false;
bool g_showPath = false;
int g_displayMode = 0;  // 0: animation, 1: start, 2: end, 3: all

// Create a 1x1 white texture to serve as default diffuse
static GLuint createWhiteTexture() {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    unsigned char pixel[4] = {255, 255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return tex;
}

static void glfw_error_callback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << '\n';
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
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

    GLFWwindow* window = glfwCreateWindow(1000, 800, "Lab2: Quaternion Animation - Smooth Rotation", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return 1;
    }

    g_window = window;
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load GLAD." << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Create shader
    std::string vertexShader = R"(
        #version 330 core
        layout (location = 0) in vec3 aPosition;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;

        out vec3 vNormal;
        out vec3 vFragPos;
        out vec2 vTexCoord;

        uniform mat4 uModel;
        uniform mat4 uView;
        uniform mat4 uProj;

        void main() {
            gl_Position = uProj * uView * uModel * vec4(aPosition, 1.0);
            vFragPos = vec3(uModel * vec4(aPosition, 1.0));
            vNormal = mat3(transpose(inverse(uModel))) * aNormal;
            vTexCoord = aTexCoord;
        }
    )";

    std::string fragmentShader = R"(
        #version 330 core
        in vec3 vNormal;
        in vec3 vFragPos;
        in vec2 vTexCoord;

        out vec4 FragColor;

        uniform sampler2D uDiffuse;
        uniform vec3 uCamPos;
        uniform vec3 uLightPos;
        uniform vec3 uLightColor;

        void main() {
            vec3 norm = normalize(vNormal);
            vec3 lightDir = normalize(uLightPos - vFragPos);
            vec3 viewDir = normalize(uCamPos - vFragPos);
            
            // Ambient
            vec3 ambient = 0.2 * uLightColor;
            
            // Diffuse
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * uLightColor;
            
            // Specular (Blinn-Phong)
            vec3 halfDir = normalize(lightDir + viewDir);
            float spec = pow(max(dot(norm, halfDir), 0.0), 32.0);
            vec3 specular = 0.5 * spec * uLightColor;
            
            // Rim light
            float rim = pow(clamp(1.0 - dot(norm, viewDir), 0.0, 1.0), 2.0);
            vec3 rimLight = 0.2 * rim * uLightColor;
            
            vec3 texColor = texture(uDiffuse, vTexCoord).rgb;
            vec3 result = (ambient + diffuse + specular + rimLight) * texColor;
            FragColor = vec4(result, 1.0);
        }
    )";

    Shader shader;
    std::string errorLog;
    if (!shader.fromSource(vertexShader, fragmentShader, errorLog)) {
        std::cerr << "Failed to create shader: " << errorLog << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Load model (non-symmetric arrow model to better show rotation)
    Model model;
    if (!model.load("assets/models/arrow.obj", true)) {
        std::cerr << "Failed to load model" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Fallback white texture
    GLuint whiteTex = createWhiteTexture();

    // Setup input
    Input input(window);
    g_input = &input;

    // Setup camera (centered to see start/end)
    Camera camera;
    camera.position = glm::vec3(0.2f, 2.1f, 5.5f);
    camera.target = glm::vec3(0.1f, 1.0f, 0.0f);
    camera.up = glm::vec3(0.0f, 1.0f, 0.0f);
    camera.fov = 55.0f;
    camera.aspect = 1000.0f / 800.0f;
    camera.nearPlane = 0.1f;
    camera.farPlane = 100.0f;

    // Create animation with keyframes (both kept near center)
    Quaternion startRot = Quaternion::fromEuler(glm::radians(-10.0f), glm::radians(25.0f), glm::radians(-5.0f));
    glm::vec3 startPos(-1.0f, 0.9f, 2.5f); // left-bottom region

    Quaternion endRot = Quaternion::fromEuler(glm::radians(32.0f), glm::radians(205.0f), glm::radians(18.0f));
    glm::vec3 endPos(2.2f, 1.2f, -2.0f);   // right-top region

    // Add keyframes
    g_animation.setStartPose(startPos, startRot);
    g_animation.setEndPose(3.0f, endPos, endRot);
    g_animation.setLooping(true);

    Timer timer;
    glm::vec3 lightPos(2.5f, 3.0f, 2.5f);
    glm::vec3 lightColor(1.0f, 1.0f, 1.0f);

    std::cout << "\n=== Lab2: Quaternion Animation ===\n";
    std::cout << "Controls:\n";
    std::cout << "  SPACE  - Play/Pause animation\n";
    std::cout << "  R      - Reset animation\n";
    std::cout << "  1      - Show animated model\n";
    std::cout << "  2      - Show start pose\n";
    std::cout << "  3      - Show end pose\n";
    std::cout << "  4      - Show all three poses\n";
    std::cout << "  Q/E    - Adjust animation speed\n";
    std::cout << "  Arrow Keys - Manual time control\n";
    std::cout << "  ESC    - Exit\n";
    std::cout << "\nStart Position: (" << startPos.x << ", " << startPos.y << ", " << startPos.z << ")\n";
    std::cout << "End Position:   (" << endPos.x << ", " << endPos.y << ", " << endPos.z << ")\n";
    std::cout << "Animation Duration: 3.0 seconds\n\n";

    g_animation.play();
    float animationSpeed = 1.0f;

    while (!glfwWindowShouldClose(window)) {
        float dt = timer.tick();

        // Input handling
        input.updateFrame();

        // Update animation
        g_animation.update(dt * animationSpeed);

        // Keyboard controls
        if (input.keyDown(GLFW_KEY_ESCAPE)) {
            break;
        }
        if (input.keyDown(GLFW_KEY_SPACE)) {
            if (g_animation.getIsPlaying()) {
                g_animation.pause();
            } else {
                g_animation.play();
            }
        }
        if (input.keyDown(GLFW_KEY_R)) {
            g_animation.reset();
            g_animation.play();
        }
        if (input.keyDown(GLFW_KEY_1)) {
            g_displayMode = 0;
        }
        if (input.keyDown(GLFW_KEY_2)) {
            g_displayMode = 1;
        }
        if (input.keyDown(GLFW_KEY_3)) {
            g_displayMode = 2;
        }
        if (input.keyDown(GLFW_KEY_4)) {
            g_displayMode = 3;
        }
        if (input.keyDown(GLFW_KEY_Q)) {
            animationSpeed = glm::max(0.1f, animationSpeed - 0.1f);
            std::cout << "Animation speed: " << animationSpeed << "x\n";
        }
        if (input.keyDown(GLFW_KEY_E)) {
            animationSpeed = glm::min(3.0f, animationSpeed + 0.1f);
            std::cout << "Animation speed: " << animationSpeed << "x\n";
        }
        if (input.keyDown(GLFW_KEY_LEFT)) {
            g_animation.setTime(g_animation.getCurrentTime() - 0.05f);
        }
        if (input.keyDown(GLFW_KEY_RIGHT)) {
            g_animation.setTime(g_animation.getCurrentTime() + 0.05f);
        }

        // Clear and prepare for rendering
        glClearColor(0.12f, 0.1f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        glm::mat4 view = camera.viewMatrix();
        glm::mat4 proj = camera.projectionMatrix();
        shader.setMat4("uView", view);
        shader.setMat4("uProj", proj);
        shader.setVec3("uCamPos", camera.position);
        shader.setVec3("uLightPos", lightPos);
        shader.setVec3("uLightColor", lightColor);
        shader.setInt("uDiffuse", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, whiteTex);

        // Draw based on display mode
        switch (g_displayMode) {
            case 0: {
                // Show animated pose
                glm::mat4 modelMatrix = g_animation.getModelMatrix();
                shader.setMat4("uModel", modelMatrix);
                model.draw();
                break;
            }
            case 1: {
                // Show start pose
                glm::mat4 trans = glm::translate(glm::mat4(1.0f), startPos);
                glm::mat4 rot = startRot.toMat4();
                glm::mat4 modelMatrix = trans * rot;
                shader.setMat4("uModel", modelMatrix);
                model.draw();
                break;
            }
            case 2: {
                // Show end pose
                glm::mat4 trans = glm::translate(glm::mat4(1.0f), endPos);
                glm::mat4 rot = endRot.toMat4();
                glm::mat4 modelMatrix = trans * rot;
                shader.setMat4("uModel", modelMatrix);
                model.draw();
                break;
            }
            case 3: {
                // Show all three poses
                // Draw start pose (wireframe or semi-transparent)
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                glm::mat4 trans = glm::translate(glm::mat4(1.0f), startPos);
                glm::mat4 rot = startRot.toMat4();
                shader.setMat4("uModel", trans * rot);
                model.draw();

                // Draw end pose (wireframe or semi-transparent)
                trans = glm::translate(glm::mat4(1.0f), endPos);
                rot = endRot.toMat4();
                shader.setMat4("uModel", trans * rot);
                model.draw();

                // Draw animated pose (solid)
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                shader.setMat4("uModel", g_animation.getModelMatrix());
                model.draw();
                break;
            }
        }

        // Render UI text overlay (simple console-like info)
        // Since we're using OpenGL core, we skip ImGui for now and just use console
        std::cout << "\rTime: " << std::fixed << std::setprecision(2)
                  << g_animation.getCurrentTime() << "s / " << g_animation.getDuration() << "s | "
                  << "Speed: " << animationSpeed << "x | "
                  << "Mode: " << (g_displayMode == 0 ? "Animated" :
                                 g_displayMode == 1 ? "Start" :
                                 g_displayMode == 2 ? "End" : "All") << " | "
                  << (g_animation.getIsPlaying() ? "Playing" : "Paused")
                  << std::flush;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    model.destroy();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
