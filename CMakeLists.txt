cmake_minimum_required(VERSION 3.50)
project(Soufle VERSION 1.0.0)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Force output directories to be consistent across platforms
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL ${CMAKE_BINARY_DIR})

# Platform detection
if(WIN32)
  set(PLATFORM_WINDOWS TRUE)
elseif(APPLE)
  set(PLATFORM_OSX TRUE)
else()
  set(PLATFORM_UNIX TRUE)
endif()

message(STATUS "CMAKE_SOURCE_DIR = ${CMAKE_SOURCE_DIR}")

# Find packages
find_package(PkgConfig REQUIRED)

# SDL3
find_package(SDL3 QUIET)
if(NOT SDL3_FOUND)
  include(FetchContent)
  FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG main
        GIT_SHALLOW TRUE
    )
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(SDL3)
endif()

# Sokol
include(FetchContent)
FetchContent_Declare(
    sokol
    GIT_REPOSITORY https://github.com/floooh/sokol.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(sokol)

# Sokol GP
FetchContent_Declare(
    sokol_gp
    GIT_REPOSITORY https://github.com/Hymenium/sokol_gp.git
    GIT_TAG view-fix
)
FetchContent_MakeAvailable(sokol_gp)

# Sokol Tools (for shader compilation)
FetchContent_Declare(
    sokol-tools-bin
    GIT_REPOSITORY https://github.com/floooh/sokol-tools-bin.git
    GIT_TAG 3388e3b2c04b532a55b072d79e77c9fc44c3ca50
)
FetchContent_MakeAvailable(sokol-tools-bin)

# cimgui
FetchContent_Declare(
    cimgui
    GIT_REPOSITORY https://github.com/cimgui/cimgui.git
    GIT_TAG master
    GIT_SHALLOW FALSE
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(cimgui)

set(IMGUI_SOURCES
    ${cimgui_SOURCE_DIR}/cimgui.cpp
    ${cimgui_SOURCE_DIR}/imgui/imgui.cpp
    ${cimgui_SOURCE_DIR}/imgui/imgui_draw.cpp
    ${cimgui_SOURCE_DIR}/imgui/imgui_widgets.cpp
    ${cimgui_SOURCE_DIR}/imgui/imgui_tables.cpp
    ${cimgui_SOURCE_DIR}/imgui/imgui_demo.cpp
    ${cimgui_SOURCE_DIR}/imgui/backends/imgui_impl_sdl3.cpp
    ${cimgui_SOURCE_DIR}/imgui/backends/imgui_impl_opengl3.cpp
)

include_directories(${cimgui_SOURCE_DIR}/imgui ${cimgui_SOURCE_DIR}/imgui/backends)
include_directories(${cimgui_SOURCE_DIR}/)
include_directories(${cimgui_SOURCE_DIR}/imgui/examples/libs/gl3w)

set(IMGUI_SOURCES_sdl)
set(IMGUI_LIBRARIES )

add_compile_definitions("IMGUI_IMPL_OPENGL_LOADER_GL3W")
add_library(cimgui_sdl STATIC ${IMGUI_SOURCES})

target_compile_definitions(cimgui_sdl PUBLIC "-DIMGUI_USER_CONFIG=\"../cimconfig.h\"")
target_compile_definitions(cimgui_sdl PUBLIC "-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS=1")
target_compile_definitions(cimgui_sdl PUBLIC  -DCIMGUI_USE_SDL3)
if (WIN32)
  target_compile_definitions(cimgui_sdl PUBLIC "-DIMGUI_IMPL_API=extern \"C\" __declspec\(dllexport\)")
else(WIN32)
  target_compile_definitions(cimgui_sdl PUBLIC "-DIMGUI_IMPL_API=extern \"C\" ")
endif(WIN32)

if(WIN32)
  list(APPEND IMGUI_LIBRARIES opengl32)
else(WIN32)
  list(APPEND IMGUI_LIBRARIES GL)
endif(WIN32)

# Copy sokol_gp.h to sokol directory for easy inclusion
add_custom_command(
    OUTPUT ${sokol_SOURCE_DIR}/sokol_gp.h
    COMMAND ${CMAKE_COMMAND} -E copy
        ${sokol_gp_SOURCE_DIR}/sokol_gp.h
        ${sokol_SOURCE_DIR}/sokol_gp.h
    DEPENDS ${sokol_gp_SOURCE_DIR}/sokol_gp.h
    COMMENT "Copying sokol_gp.h to sokol directory"
)

add_custom_target(copy_sokol_gp ALL
    DEPENDS ${sokol_SOURCE_DIR}/sokol_gp.h
)

# Determine the correct sokol-shdc executable based on platform
if(WIN32)
  set(SOKOL_SHDC "${sokol-tools-bin_SOURCE_DIR}/bin/win32/sokol-shdc.exe")
elseif(APPLE)
  set(SOKOL_SHDC "${sokol-tools-bin_SOURCE_DIR}/bin/osx/sokol-shdc")
elseif(UNIX)
  set(SOKOL_SHDC "${sokol-tools-bin_SOURCE_DIR}/bin/linux/sokol-shdc")
endif()

# Function to compile shaders
function(compile_shader INPUT_FILE OUTPUT_FILE)
  add_custom_command(
        OUTPUT ${OUTPUT_FILE}
        COMMAND ${SOKOL_SHDC}
            --input ${INPUT_FILE}
            --output ${OUTPUT_FILE}
            --slang glsl410:glsl300es:hlsl4:metal_macos:wgsl
        DEPENDS ${INPUT_FILE}
        COMMENT "Compiling shader ${INPUT_FILE}"
        VERBATIM
    )
endfunction()

# Compile shaders
compile_shader(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shader.glsl
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shader.glsl.h
)

# Source files
set(SOURCES
    src/main.c
    src/window.c
    src/sokol.c
)

# Platform-specific sources
if(PLATFORM_WINDOWS)
  list(APPEND SOURCES src/backends/d3d11_backend.c)
else()
  list(APPEND SOURCES src/backends/opengl_backend.c)
endif()

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Make sure shaders are compiled before building
add_custom_target(compile_shaders ALL
    DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shader.glsl.h
)

add_dependencies(${PROJECT_NAME} compile_shaders)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    src
    src/backends
    ${sokol_SOURCE_DIR}
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    SDL3::SDL3
)

# Platform-specific configurations
if(PLATFORM_WINDOWS)
  target_compile_definitions(${PROJECT_NAME} PRIVATE
        SOKOL_D3D11
        WIN32_LEAN_AND_MEAN
        SDL_MAIN_USE_CALLBACKS
    )
  target_link_libraries(${PROJECT_NAME} PRIVATE
        d3d11
        dxgi
        d3dcompiler
    )
  set_target_properties(${PROJECT_NAME} PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
elseif(PLATFORM_OSX)
  target_compile_definitions(${PROJECT_NAME} PRIVATE
        SOKOL_GLCORE
        SDL_MAIN_USE_CALLBACKS
    )
  find_package(OpenGL REQUIRED)
  target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
  find_library(COCOA_LIBRARY Cocoa)
  target_link_libraries(${PROJECT_NAME} PRIVATE ${COCOA_LIBRARY})
  set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE FALSE
    )
else()
  target_compile_definitions(${PROJECT_NAME} PRIVATE
        SOKOL_GLCORE
        SDL_MAIN_USE_CALLBACKS
        -DCIMGUI_USE_SDL3
        -DCIMGUI_USE_OPENGL3
    )
  target_link_libraries(${PROJECT_NAME} PRIVATE
        ${CMAKE_DL_LIBS}
        cimgui_sdl
    )
  find_package(OpenGL REQUIRED)
  target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
  find_package(X11 REQUIRED)
  target_link_libraries(${PROJECT_NAME} PRIVATE ${X11_LIBRARIES})
endif()

# Compiler-specific options
if(MSVC)
  target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
  target_compile_options(${PROJECT_NAME} PRIVATE)
endif()

# Debug configuration
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG=1)
endif()
