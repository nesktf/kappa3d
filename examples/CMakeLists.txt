cmake_minimum_required(VERSION 3.25)

set(KAPPA3D_EXAMPLE_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")

file(GLOB KAPPA3D_EXAMPLE_COMMON_SOURCES CONFIGURE_DEPENDS
  "${KAPPA3D_EXAMPLE_COMMON_DIR}/*.c"
  "${KAPPA3D_EXAMPLE_COMMON_DIR}/*.cpp"
)

function(kappa3d_add_example target_name)
  add_executable(${target_name} ${ARGN} ${KAPPA3D_EXAMPLE_COMMON_SOURCES})
  target_link_libraries(${target_name} PRIVATE kappa3d)
  target_include_directories(${target_name} PRIVATE "${KAPPA3D_EXAMPLE_COMMON_DIR}")
  set_target_properties(${target_name} PROPERTIES
    CXX_STANDARD 20
    CXX_EXTENSIONS OFF
    LINKER_LANGUAGE CXX
  )
endfunction()

file(GLOB example_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
foreach(example_source IN LISTS example_sources)
  get_filename_component(example_name "${example_source}" NAME_WE)
  kappa3d_add_example(${example_name} "${example_source}")
endforeach()
