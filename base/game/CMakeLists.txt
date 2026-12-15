dreamcomp_add_port(floiganbros
  TITLE "Floigan Bros.: Episode 1"
  OUTPUT_NAME floigan-bros-recomp
  SOURCES ${PROJECT_SOURCE_DIR}/src/floiganbros.cpp)

# Recompiled calls use the native stack. Leave room for deeply nested guest code.
if(WIN32 AND TARGET floiganbros_boot)
  if(MSVC)
    target_link_options(floiganbros_boot PRIVATE /STACK:67108864)
  elseif(MINGW)
    target_link_options(floiganbros_boot PRIVATE -Wl,--stack,67108864)
  endif()
endif()

if(TARGET floiganbros_boot)
  target_include_directories(floiganbros_boot PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gen")
endif()
