
cmake_minimum_required(VERSION 3.16)

project(VoxelWorld LANGUAGES C CXX)

# ---------------------------------------------------------
# C++ Standard
# ---------------------------------------------------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default build type for single-config generators
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------
# Output directories
# ---------------------------------------------------------

if(NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE}"
    )
endif()

# ---------------------------------------------------------
# Dependencies
# ---------------------------------------------------------

find_package(OpenGL REQUIRED)

# SDL2
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)

set(SDL2_DIR "${CMAKE_SOURCE_DIR}/dependencies/SDL2/lib/cmake/SDL2")
find_package(SDL2 CONFIG REQUIRED)
# GLEW
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/dependencies/glew-cmake"
    EXCLUDE_FROM_ALL
)

# ---------------------------------------------------------
# Source files
# ---------------------------------------------------------

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/sources/*.cpp"
)

# ---------------------------------------------------------
# ImGui
# ---------------------------------------------------------

set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/dependencies/imgui")

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_demo.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

# ---------------------------------------------------------
# Executable
# ---------------------------------------------------------

add_executable(VoxelWorld
    ${SOURCES}
    ${IMGUI_SOURCES}
)

# ---------------------------------------------------------
# Include directories
# ---------------------------------------------------------

target_include_directories(VoxelWorld PRIVATE
    "${CMAKE_SOURCE_DIR}/headers"
    "${CMAKE_SOURCE_DIR}/dependencies/glm"
    "${CMAKE_SOURCE_DIR}/dependencies/stb"
    "${CMAKE_SOURCE_DIR}/dependencies/json/single_include"


    "${CMAKE_SOURCE_DIR}/dependencies/SDL2/include"

    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

# ---------------------------------------------------------
# GLEW
# ---------------------------------------------------------

if(TARGET libglew_static)
    target_compile_definitions(VoxelWorld PRIVATE GLEW_STATIC)
    set(GLEW_LIB libglew_static)
elseif(TARGET libglew_shared)
    set(GLEW_LIB libglew_shared)
else()
    set(GLEW_LIB GLEW::GLEW)
endif()

# ---------------------------------------------------------
# Platform-specific options
# ---------------------------------------------------------

if(MINGW)
    target_link_options(VoxelWorld PRIVATE -mconsole)
endif()

# ---------------------------------------------------------
# Libraries
# ---------------------------------------------------------

target_link_libraries(VoxelWorld PRIVATE
    SDL2::SDL2
    ${GLEW_LIB}
    OpenGL::GL
)

if(WIN32)
    target_link_libraries(VoxelWorld PRIVATE
        setupapi
        winmm
        imm32
        version
        cfgmgr32
        ole32
        oleaut32
        uuid
    )
endif()

# ---------------------------------------------------------
# Compiler options
# ---------------------------------------------------------

if(MSVC)

    target_compile_options(VoxelWorld PRIVATE
        /W4
        $<$<CONFIG:Debug>:/Od>
        $<$<CONFIG:Debug>:/Zi>
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:RelWithDebInfo>:/O2>
    )

else()

    target_compile_options(VoxelWorld PRIVATE
        -Wall
        -Wextra
        $<$<CONFIG:Debug>:-g -O0>
        $<$<CONFIG:Release>:-O3 -march=native -flto>
        $<$<CONFIG:RelWithDebInfo>:-O2 -g>
    )

endif()
add_custom_command(TARGET VoxelWorld POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/dependencies/SDL2/bin/SDL2.dll"
        "$<TARGET_FILE_DIR:VoxelWorld>"
)
# ---------------------------------------------------------
# Preprocessor definitions
# ---------------------------------------------------------

target_compile_definitions(VoxelWorld PRIVATE
    $<$<CONFIG:Release>:NDEBUG>
    $<$<CONFIG:RelWithDebInfo>:NDEBUG>
)

