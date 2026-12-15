cmake_minimum_required(VERSION 3.24)
project(floiganbros_recomp VERSION 0.1.0 LANGUAGES C CXX)

# Floigan Bros.: Episode 1 (Dreamcast) as a native port, built with dreamcomp.
set(DREAMCOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../tools/dreamcomp" CACHE PATH "dreamcomp checkout")
if(NOT EXISTS "${DREAMCOMP_DIR}/cmake/DreamcompPort.cmake")
  message(FATAL_ERROR "dreamcomp not found at ${DREAMCOMP_DIR}")
endif()
add_subdirectory(${DREAMCOMP_DIR} dreamcomp)
add_subdirectory(game)
