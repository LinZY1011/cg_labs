find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(lab3_raytracer_glut main.cpp)
target_compile_features(lab3_raytracer_glut PRIVATE cxx_std_11)

target_link_libraries(lab3_raytracer_glut
    PRIVATE
        common
        GLUT::GLUT
        OpenGL::GL
)
