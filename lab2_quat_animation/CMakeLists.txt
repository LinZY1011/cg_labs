find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(assimp REQUIRED)
find_package(glm REQUIRED)

set(GLM_TARGET glm::glm)
if(NOT TARGET glm::glm AND TARGET glm)
    set(GLM_TARGET glm)
endif()

add_executable(lab2_quat_animation main.cpp)
target_compile_features(lab2_quat_animation PRIVATE cxx_std_11)

target_link_libraries(lab2_quat_animation
    PRIVATE
        common
    glad
        glfw
        OpenGL::GL
        assimp::assimp
        ${GLM_TARGET}
)
