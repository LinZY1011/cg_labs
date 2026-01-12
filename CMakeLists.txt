# 设置CMake最低版本和项目名
cmake_minimum_required(VERSION 3.10)
project(cg_labs)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置第三方库路径
add_subdirectory(third_party/glad)
add_subdirectory(third_party/imgui)
add_subdirectory(third_party/stb)

# 创建子目录并设置相应的库和可执行文件
add_subdirectory(common)
add_subdirectory(lab1_model_viewer)
add_subdirectory(lab2_quat_animation)
add_subdirectory(lab3_raytracer_glut)

# 可选：用于生成 debug 或 release 的配置
# set(CMAKE_BUILD_TYPE Debug)

