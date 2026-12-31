cmake_minimum_required(VERSION 3.25)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(KAPPA3D_VER_MAJ 0)
set(KAPPA3D_VER_MIN 0)
set(KAPPA3D_VER_REV 1)

set(KAPPA3D_VER "${KAPPA3D_VER_MAJ}.${KAPPA3D_VER_MIN}.${KAPPA3D_VER_REV}")

option(KAPPA3D_SHARED_BUILD "Shared object build" OFF)
option(KAPPA3D_BUILD_TESTS "Build tests" ON)
option(KAPPA3D_BUILD_EXAMPLES "Build examples" ON)
option(KAPPA3D_ENABLE_VULKAN "Enable Vulkan backend" ON)
option(KAPPA3D_ENABLE_GL "Enable OpenGL backend" ON)

set(KAPPA3D_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(KAPPA3D_SOURCE_DIR "${KAPPA3D_DIR}/src")
set(KAPPA3D_INCLUDE_DIR "${KAPPA3D_DIR}/include")
set(KAPPA3D_LIB_DIR "${KAPPA3D_DIR}/lib")

if (KAPPA3D_SHARED_BUILD)
  set(KAPPA3D_BUILD_TYPE SHARED)
else()
  set(KAPPA3D_BUILD_TYPE STATIC)
endif()

message(STATUS "kappa3d: Setting up version ${KAPPA3D_VER_STR}")
project(kappa3d VERSION ${KAPPA3D_VER} LANGUAGES C CXX)

set(KAPPA3D_SOURCES
  "${KAPPA3D_SOURCE_DIR}/core.cpp"
  "${KAPPA3D_SOURCE_DIR}/logger.cpp"
  "${KAPPA3D_SOURCE_DIR}/rhi/device.cpp"
)
if (KAPPA3D_ENABLE_GL)
  list(APPEND KAPPA3D_SOURCES
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/buffer.cpp"
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/context.cpp"
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/render_target.cpp"
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/shader.cpp"
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/texture.cpp"
    "${KAPPA3D_SOURCE_DIR}/rhi/opengl/bindings.cpp"
  )
endif()
if (KAPPA3D_ENABLE_VULKAN)
  list(APPEND KAPPA3D_SOURCES "${KAPPA3D_SOURCE_DIR}/rhi/vulkan/context.cpp")
endif()
list(APPEND KAPPA3D_INCLUDE ${KAPPA3D_INCLUDE_DIR})

find_package(PkgConfig REQUIRED)

# libfmt
add_subdirectory("${KAPPA3D_LIB_DIR}/fmt")
list(APPEND KAPPA3D_LIB_INCLUDE "${KAPPA3D_LIB_DIR}/fmt/include")
list(APPEND KAPPA3D_LIB_LINK fmt)

# ranmath
add_subdirectory("${KAPPA3D_LIB_DIR}/ranmath")
list(APPEND KAPPA3D_LIB_LINK ranmath::ranmath)

if (KAPPA3D_ENABLE_VULKAN)
  # vulkan
  find_package(VulkanHeaders REQUIRED)
  list(APPEND KAPPA3D_LIB_LINK Vulkan::Headers)

  # vulkan allocator
  add_subdirectory("lib/VulkanMemoryAllocator")
  list(APPEND KAPPA3D_LIB_LINK GPUOpen::VulkanMemoryAllocator)
endif()

if (KAPPA3D_ENABLE_GL)
  # glad
  if (NINTENDO_SWITCH)
    # prefer switch-glad
    find_library(GLAD_LIBRARY NAMES glad REQUIRED)
    list(APPEND KAPPA3D_LIB_LINK ${GLAD_LIBRARY})
  else()
    list(APPEND KAPPA3D_LIB_INCLUDE "${KAPPA3D_LIB_DIR}/glad/include")
    list(APPEND KAPPA3D_LIB_SOURCES "${KAPPA3D_LIB_DIR}/glad/src/glad.c")
    list(APPEND KAPPA3D_LIB_LINK ${CMAKE_DL_LIBS})
  endif()
endif()

# windowing backend
if (NINTENDO_SWITCH)
  set(WINDOW_BACKEND "SDL2" CACHE STRING "Windowing backend" FORCE)
else()
  set(WINDOW_BACKEND "GLFW" CACHE STRING "Windowing backend")
endif()
set_property(CACHE WINDOW_BACKEND PROPERTY STRINGS "GLFW" "SDL2")

# imgui
file(GLOB KAPPA3D_IMGUI_SOURCES "${KAPPA3D_LIB_DIR}/imgui/*.cpp")
list(APPEND KAPPA3D_IMGUI_SOURCES "${KAPPA3D_LIB_DIR}/imgui/backends/imgui_impl_opengl3.cpp")
list(APPEND KAPPA3D_LIB_INCLUDE "${KAPPA3D_LIB_DIR}/imgui" "${KAPPA3D_LIB_DIR}/imgui/backends")

# windowing backend
if (NINTENDO_SWITCH)
  set(KAPPA3D_WINDOW_BACKEND "SDL2" CACHE STRING "Windowing backend" FORCE)
else()
  set(KAPPA3D_WINDOW_BACKEND "GLFW" CACHE STRING "Windowing backend")
endif()
set_property(CACHE WINDOW_BACKEND PROPERTY STRINGS "GLFW" "SDL2")

if (KAPPA3D_WINDOW_BACKEND STREQUAL "SDL2")
  pkg_search_module(SDL2 REQUIRED IMPORTED_TARGET sdl2)
  list(APPEND KAPPA3D_LIB_LINK PkgConfig::SDL2)
  list(APPEND KAPPA3D_IMGUI_SOURCES "${KAPPA3D_LIB_DIR}/imgui/backends/imgui_impl_sdl2.cpp")
  list(APPEND KAPPA3D_LIB_SOURCES "${KAPPA3D_SOURCE_DIR}/platform/sdl2_display.cpp")
else()
  pkg_search_module(GLFW REQUIRED IMPORTED_TARGET glfw3)
  list(APPEND KAPPA3D_LIB_LINK PkgConfig::GLFW)
  list(APPEND KAPPA3D_IMGUI_SOURCES "${KAPPA3D_LIB_DIR}/imgui/backends/imgui_impl_glfw.cpp")
  list(APPEND KAPPA3D_LIB_SOURCES "${KAPPA3D_SOURCE_DIR}/platform/glfw_display.cpp")
endif()
list(APPEND KAPPA3D_LIB_SOURCES ${IMGUI_SOURCES})

add_library(${PROJECT_NAME} ${KAPPA3D_BUILD_TYPE})
add_library(kappa3d::kappa3d ALIAS kappa3d)
target_sources(${PROJECT_NAME} PRIVATE ${KAPPA3D_SOURCES} ${KAPPA3D_LIB_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC ${KAPPA3D_INCLUDE} ${KAPPA3D_LIB_INCLUDE})
target_link_libraries(${PROJECT_NAME} ${KAPPA3D_LIB_LINK})
if (KAPPA3D_ENABLE_GL)
  target_compile_definitions(${PROJECT_NAME} PRIVATE KAPPA3D_ENABLE_GL=1)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
  DEBUG_POSTFIX "d"
  LINKER_LANGUAGE CXX
  CXX_STANDARD 20
  CXX_EXTENSIONS OFF
  EXPORT_NAME kappa3d::kappa3d
  INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if (KAPPA3D_BUILD_TESTS)
  message(STATUS "kappa3d: Building tests")
  add_subdirectory("${KAPPA3D_DIR}/test")
endif()

if (KAPPA3D_BUILD_EXAMPLES)
  message(STATUS "kappa3d: Building examples")
  add_subdirectory("${KAPPA3D_DIR}/examples")
endif()
