cmake_minimum_required(VERSION 3.25)
include(FetchContent)

project(kappa3d_test CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_DEBUG "$ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -O0 -g2 -ggdb -Wno-psabi")
set(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -O3 -Wno-psabi")

file(GLOB_RECURSE KAPPA3D_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/**.cpp")

find_package(Catch2 3 QUIET)
if (NOT TARGET Catch2::Catch2WithMain)
  message(STATUS "kappa3d_test: Fetching Catch2 contents...")
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
  )
  FetchContent_MakeAvailable(Catch2)
endif()

set(CATCH_BUILD_TESTING OFF)
enable_testing()

add_executable(${PROJECT_NAME} ${KAPPA3D_TEST_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 20)

target_link_libraries(${PROJECT_NAME} PRIVATE kappa3d Catch2::Catch2WithMain)

set_target_properties(${PROJECT_NAME} PROPERTIES
  LINKER_LANGUAGE CXX
  CXX_STANDARD 20
  CXX_EXTENSIONS OFF
)

if (DEFINED catch2_SOURCE_DIR)
  list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()
include(CTest)
include(Catch)
catch_discover_tests(${PROJECT_NAME})
