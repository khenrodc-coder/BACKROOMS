cmake_minimum_required(VERSION 3.20)

project(BACKROOMS LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# GLFW
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
)

FetchContent_MakeAvailable(glfw)

# GLAD
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.8
    SOURCE_SUBDIR cmake
)

FetchContent_MakeAvailable(glad)

glad_add_library(
    glad_gl_core_33
    REPRODUCIBLE
    API gl:core=3.3
)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)

FetchContent_MakeAvailable(glm)

# MINIAUDIO
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG 0.11.22
    GIT_SHALLOW TRUE
)

FetchContent_GetProperties(miniaudio)

if(NOT miniaudio_POPULATED)
    FetchContent_Populate(miniaudio)
endif()

# OpenGL
find_package(OpenGL REQUIRED)

# Executable
add_executable(BACKROOMS
    src/main.cpp
    src/Maze.cpp
    src/AudioManager.cpp
    src/BackroomsEntity.cpp
)

target_link_libraries(BACKROOMS
    PRIVATE
    glfw
    glad_gl_core_33
    glm::glm
    OpenGL::GL
)

target_include_directories(BACKROOMS
    PRIVATE
    include
    ${miniaudio_SOURCE_DIR}
)

target_compile_definitions(BACKROOMS
    PRIVATE
    BACKROOMS_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
)