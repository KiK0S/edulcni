if(TARGET edulcni-viewer)
  return()
endif()

if(NOT DEFINED EDULCNI_ROOT)
  message(FATAL_ERROR "EDULCNI_ROOT is required to build edulcni-viewer")
endif()

add_executable(edulcni-viewer
  "${EDULCNI_ROOT}/apps/viewer/main.cpp"
  "${EDULCNI_ROOT}/apps/viewer/recording_source.cpp"
  "${EDULCNI_ROOT}/apps/viewer/engine_bridge.cpp"
  "${EDULCNI_ROOT}/src/live/protocol.cpp"
)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Emscripten")
  target_sources(edulcni-viewer PRIVATE
    "${EDULCNI_ROOT}/apps/viewer/live_server.cpp"
  )
endif()

target_include_directories(edulcni-viewer PRIVATE
  "${EDULCNI_ROOT}/include"
  "${EDULCNI_ROOT}/apps/viewer"
)
target_compile_features(edulcni-viewer PRIVATE cxx_std_20)
target_link_libraries(edulcni-viewer PRIVATE engine_platform)
set_target_properties(edulcni-viewer PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${EDULCNI_ROOT}/out"
)
if(CMAKE_SYSTEM_NAME STREQUAL "Emscripten")
  target_link_options(edulcni-viewer PRIVATE
    "-sALLOW_MEMORY_GROWTH=1"
    "-sEXIT_RUNTIME=0"
    "-sUSE_SDL=2"
    "-sEXPORTED_RUNTIME_METHODS=['FS']"
    "-sINCOMING_MODULE_JS_API=['arguments','canvas','preRun','print','printErr']"
  )
  set_target_properties(edulcni-viewer PROPERTIES
    OUTPUT_NAME "edulcni-viewer"
    SUFFIX ".js"
  )
endif()

add_executable(edulcni-viewer-layout-test
  "${EDULCNI_ROOT}/tests/engine_bridge_regression.cpp"
  "${EDULCNI_ROOT}/apps/viewer/engine_bridge.cpp"
  "${EDULCNI_ROOT}/src/live/protocol.cpp"
)
target_include_directories(edulcni-viewer-layout-test PRIVATE
  "${EDULCNI_ROOT}/include"
  "${EDULCNI_ROOT}/apps/viewer"
)
target_compile_features(edulcni-viewer-layout-test PRIVATE cxx_std_20)
target_link_libraries(edulcni-viewer-layout-test PRIVATE engine_platform)
set_target_properties(edulcni-viewer-layout-test PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${EDULCNI_ROOT}/build/producer-tests"
)
