set(COMMON_SOURCES
	Shader.cpp
	Texture.cpp
	Input.cpp
	Trackball.cpp
	Mesh.cpp
	Model.cpp
)

add_library(common STATIC ${COMMON_SOURCES})

target_include_directories(common
	PUBLIC
		${CMAKE_CURRENT_LIST_DIR}
)

find_package(glm REQUIRED)
set(GLM_TARGET glm::glm)
if(NOT TARGET glm::glm AND TARGET glm)
	set(GLM_TARGET glm)
endif()

target_link_libraries(common
	PUBLIC
		glad
		stb
		${GLM_TARGET}
)

set_target_properties(common PROPERTIES POSITION_INDEPENDENT_CODE ON)
