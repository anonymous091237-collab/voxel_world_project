cmake_minimum_required(VERSION 3.10)
project(VoxelWorld)

# --- C++ Standard ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Default build type ---
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# --- Find OpenGL ---
find_package(OpenGL REQUIRED)

# --- Source files ---
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/sources/*.cpp"
)

# --- Header directories ---
include_directories(
    "${CMAKE_SOURCE_DIR}/headers"
    "${CMAKE_SOURCE_DIR}/dependencies/include"
)

# --- Executable ---
add_executable(VoxelWorld ${SOURCES})
target_link_options(VoxelWorld PRIVATE -mconsole)

# --- GLEW STATIC ---
target_compile_definitions(VoxelWorld PRIVATE GLEW_STATIC)

# --- Link libraries (MinGW order) ---
target_link_libraries(VoxelWorld
    "${CMAKE_SOURCE_DIR}/dependencies/lib/libSDL2.a"
    "${CMAKE_SOURCE_DIR}/dependencies/lib/libglew32.a"
    ${OPENGL_LIBRARIES}
    setupapi
    winmm
    imm32
    version
    cfgmgr32
    ole32
    oleaut32
    uuid
)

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
