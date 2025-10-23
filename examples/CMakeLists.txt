
set(EXAMPLE_TARGETS "")

file(GLOB children RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *)
foreach(child ${children})
  if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${child})
    add_subdirectory(${child})
    list(APPEND EXAMPLE_TARGETS ${child})
  endif()
endforeach()


set(EXAMPLE_TARGETS "${EXAMPLE_TARGETS}" PARENT_SCOPE)
