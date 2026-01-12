find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(assimp REQUIRED)
find_package(glm REQUIRED)

set(GLM_TARGET glm::glm)
if(NOT TARGET glm::glm AND TARGET glm)
    set(GLM_TARGET glm)
endif()

add_executable(lab1_model_viewer main.cpp)
target_compile_features(lab1_model_viewer PRIVATE cxx_std_11)

target_link_libraries(lab1_model_viewer
    PRIVATE
        common
    glad
        glfw
        OpenGL::GL
        assimp::assimp
        ${GLM_TARGET}
)

target_include_directories(lab1_model_viewer PRIVATE ${CMAKE_SOURCE_DIR}/common)
