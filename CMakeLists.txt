cmake_minimum_required(VERSION 3.16)
project(AppDKHP LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# Tải GLFW v3.4
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)

# Tải Dear ImGui v1.91.5
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.5
)
FetchContent_MakeAvailable(imgui)

find_package(OpenGL REQUIRED)

# Tạo thư viện tĩnh cho Dear ImGui + backend GLFW & OpenGL3
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui PUBLIC
    glfw
    OpenGL::GL
)

# Chương trình chính AppDKHP
add_executable(AppDKHP
    src/main.cpp
    src/core/HashTable.cpp
    src/core/LinkedList.cpp
    src/core/Queue.cpp
    src/core/Sorting.cpp
    src/core/FileIO.cpp
    src/core/Simulation.cpp
)

target_include_directories(AppDKHP PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(AppDKHP PRIVATE
    imgui
    glfw
    OpenGL::GL
)

if(MSVC)
    target_compile_options(AppDKHP PRIVATE /W4 /utf-8)
else()
    target_compile_options(AppDKHP PRIVATE -Wall -Wextra)
endif()

if(WIN32 AND MINGW)
    target_link_options(AppDKHP PRIVATE -static -static-libgcc -static-libstdc++)
endif()
