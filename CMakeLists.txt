cmake_minimum_required(VERSION 3.10)
project(VoxelWorld)

# --- C++ Standard ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Default build type ---
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# --- Output directories ---
# For single-config generators (e.g., Ninja), place binaries in build/<config>.
if(NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE}")
endif()

# --- Find OpenGL and dependencies ---
find_package(OpenGL REQUIRED)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_SOURCE_DIR}/dependencies/SDL2" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/dependencies/glew-cmake" EXCLUDE_FROM_ALL)

# --- Source files ---
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/sources/*.cpp"
)

# --- Header directories ---
# Keep these explicit to avoid include-path drift across toolchains.

# --- Executable ---
add_executable(VoxelWorld ${SOURCES})
target_include_directories(VoxelWorld PRIVATE
    "${CMAKE_SOURCE_DIR}/headers"
    "${CMAKE_SOURCE_DIR}/dependencies/glm"
    "${CMAKE_SOURCE_DIR}/dependencies/stb"
    "${CMAKE_SOURCE_DIR}/dependencies/json/single_include"
)

# --- ImGui (docking) ---
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/dependencies/imgui")
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_sources(VoxelWorld PRIVATE ${IMGUI_SOURCES})
target_include_directories(VoxelWorld PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
if(MINGW)
    target_link_options(VoxelWorld PRIVATE -mconsole)
endif()

# --- GLEW STATIC ---
if(TARGET libglew_static)
    target_compile_definitions(VoxelWorld PRIVATE GLEW_STATIC)
endif()

# --- Link libraries ---
# SDL_MAIN_HANDLED is defined in main.cpp, so do not link SDL2main.
set(SDL2_LIBS SDL2::SDL2)
set(GLEW_LIB GLEW::GLEW)
if(TARGET libglew_static)
    set(GLEW_LIB libglew_static)
elseif(TARGET libglew_shared)
    set(GLEW_LIB libglew_shared)
endif()

target_link_libraries(VoxelWorld
    ${SDL2_LIBS}
    ${GLEW_LIB}
    OpenGL::GL
)

if(WIN32)
    target_link_libraries(VoxelWorld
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

# --- Compiler options ---
target_compile_options(VoxelWorld PRIVATE
    # Debug: debug symbols, no optimization, warnings
    $<$<CONFIG:Debug>:-g -O0 -Wall -Wextra>
    # Release: full optimization + native CPU instructions + LTO
    $<$<CONFIG:Release>:-O3 -march=native -flto -Wall -Wextra>
    # RelWithDebInfo: optimization + debug symbols
    $<$<CONFIG:RelWithDebInfo>:-O2 -g -Wall -Wextra>
)

# --- Preprocessor definitions ---
target_compile_definitions(VoxelWorld PRIVATE
    $<$<CONFIG:Release>:NDEBUG>
    $<$<CONFIG:RelWithDebInfo>:NDEBUG>
)
