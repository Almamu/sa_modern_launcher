# A source tree without an exact stable release tag is a development build.
set(launcher_version "0.0.0")
find_package(Git QUIET)
if(Git_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
  execute_process(COMMAND "${GIT_EXECUTABLE}" describe --tags --exact-match --match "v[0-9]*" HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE launcher_tag OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(launcher_tag MATCHES "^v(0|[1-9][0-9]*)[.](0|[1-9][0-9]*)[.](0|[1-9][0-9]*)$")
    string(SUBSTRING "${launcher_tag}" 1 -1 launcher_version)
  endif()
endif()
if(DEFINED ENV{SA_RELEASE_VERSION} AND NOT "$ENV{SA_RELEASE_VERSION}" STREQUAL launcher_version)
  message(FATAL_ERROR "Checkout version ${launcher_version} differs from requested tag version $ENV{SA_RELEASE_VERSION}")
endif()
if(CMAKE_SCRIPT_MODE_FILE AND DEFINED ENV{GITHUB_OUTPUT})
  file(APPEND "$ENV{GITHUB_OUTPUT}" "version=${launcher_version}\n")
endif()
