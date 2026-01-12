# Placeholder ImGui target. Replace with actual ImGui sources/backends when available.
add_library(imgui INTERFACE)

target_include_directories(imgui INTERFACE ${CMAKE_CURRENT_LIST_DIR})
message(STATUS "ImGui placeholder target defined. Replace with real implementation when ready.")
