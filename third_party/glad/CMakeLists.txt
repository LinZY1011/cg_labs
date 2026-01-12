add_library(glad STATIC src/glad.c)

target_include_directories(glad PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
if(UNIX)
	target_link_libraries(glad PUBLIC dl)
endif()

set_target_properties(glad PROPERTIES POSITION_INDEPENDENT_CODE ON)
