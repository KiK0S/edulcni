if(TARGET edulcni-viewer)
  return()
endif()

if(NOT DEFINED EDULCNI_ROOT)
  message(FATAL_ERROR "EDULCNI_ROOT is required to build edulcni-viewer")
endif()

add_executable(edulcni-viewer
  "${EDULCNI_ROOT}/apps/viewer/main.cpp"
  "${EDULCNI_ROOT}/apps/viewer/live_server.cpp"
  "${EDULCNI_ROOT}/apps/viewer/engine_bridge.cpp"
  "${EDULCNI_ROOT}/src/live/protocol.cpp"
)

target_include_directories(edulcni-viewer PRIVATE
  "${EDULCNI_ROOT}/include"
  "${EDULCNI_ROOT}/apps/viewer"
)
target_compile_features(edulcni-viewer PRIVATE cxx_std_20)
target_link_libraries(edulcni-viewer PRIVATE engine_platform)
set_target_properties(edulcni-viewer PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${EDULCNI_ROOT}/out"
)
