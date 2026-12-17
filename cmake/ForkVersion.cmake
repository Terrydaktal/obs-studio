# Keep public build identity independent from upstream numeric ABI versions.
function(fork_version_target target)
  if(NOT TARGET fork-build-version)
    find_program(FORK_BASH bash)
    if(NOT FORK_BASH)
      message(FATAL_ERROR "Bash is required to generate the fork build version")
    endif()
    add_custom_target(fork-build-version
      COMMAND "${FORK_BASH}" "${CMAKE_SOURCE_DIR}/scripts/generate-build-header.sh"
              "${CMAKE_BINARY_DIR}/fork-version.h"
      BYPRODUCTS "${CMAKE_BINARY_DIR}/fork-version.h"
                 "${CMAKE_BINARY_DIR}/BUILD-VERSION" "${CMAKE_BINARY_DIR}/BUILD-ID"
                 "${CMAKE_BINARY_DIR}/SOURCE-VERSION" "${CMAKE_BINARY_DIR}/SOURCE-COMMIT"
      VERBATIM)
  endif()
  add_dependencies(${target} fork-build-version)
  target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}")
endfunction()
