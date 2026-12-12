# With MINGW, Tests that don't depend on main DLL link dynamically to all
# standard libraries.

include(FetchContent)
FetchContent_Declare(
  googletest
  # Specify the commit you depend on and update it regularly.
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt
    ON
    CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include_directories(../src)

set(NATIVE_TARGETS "")

function(new_make_test)
  cmake_parse_arguments(MY_FN "" "NAME" "SRC;LIB" ${ARGN})
  add_executable("${MY_FN_NAME}" ${MY_FN_SRC})
  target_link_libraries("${MY_FN_NAME}" PRIVATE gtest_main ${MY_FN_LIB})
  add_test(NAME ${MY_FN_NAME} COMMAND ${MY_FN_NAME})
  install(TARGETS "${MY_FN_NAME}" RUNTIME)
  list(APPEND NATIVE_TARGETS "${MY_FN_NAME}")
endfunction()

# Tests that don't depend on the main DLL
add_library(common_multi STATIC common_multi.cpp)
target_link_libraries(common_multi PUBLIC ra2yrcpp_core ZLIB::ZLIB
                                          ${PROTOBUF_EXTRA_LIBS})

new_make_test(
  NAME test_instrumentation_service
  SRC test_instrumentation_service.cpp
  LIB ra2yrcpp_core "${PROTO_LIB}" ZLIB::ZLIB ${PROTOBUF_EXTRA_LIBS})

new_make_test(
  NAME test_multi_client
  SRC test_multi_client.cpp
  LIB common_multi)

new_make_test(
  NAME test_is_stress_test
  SRC test_is_stress_test.cpp
  LIB common_multi)

new_make_test(
  NAME test_protocol
  SRC test_protocol.cpp
  LIB ra2yrcpp_core "${PROTO_LIB}" ZLIB::ZLIB ${PROTOBUF_EXTRA_LIBS})

add_library(tests_native INTERFACE ${NATIVE_TARGETS})

target_compile_options(tests_native INTERFACE ${RA2YRCPP_EXTRA_FLAGS})
target_link_options(tests_native INTERFACE ${RA2YRCPP_EXTRA_FLAGS})
