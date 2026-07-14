cmake_minimum_required(VERSION 3.20)
project(cpp_image_toolkit VERSION 0.1.0 LANGUAGES CXX)

option(IMGTOOL_BUILD_TESTS "Build unit tests" ON)
option(IMGTOOL_BUILD_BENCHMARKS "Build microbenchmarks" ON)
option(IMGTOOL_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(imgtool src/filters.cpp src/io.cpp)
add_library(imgtool::imgtool ALIAS imgtool)
target_include_directories(imgtool PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_compile_features(imgtool PUBLIC cxx_std_20)
target_compile_options(imgtool PRIVATE $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>)

if(IMGTOOL_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(imgtool PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(imgtool PUBLIC -fsanitize=address,undefined)
endif()

add_executable(imgtool_cli apps/imgtool.cpp)
set_target_properties(imgtool_cli PROPERTIES OUTPUT_NAME imgtool)
target_link_libraries(imgtool_cli PRIVATE imgtool::imgtool)

if(IMGTOOL_BUILD_TESTS)
  enable_testing()
  add_executable(imgtool_tests tests/test_filters.cpp)
  target_link_libraries(imgtool_tests PRIVATE imgtool::imgtool)
  add_test(NAME imgtool_tests COMMAND imgtool_tests)
endif()

if(IMGTOOL_BUILD_BENCHMARKS)
  add_executable(imgtool_bench benchmarks/bench_filters.cpp)
  target_link_libraries(imgtool_bench PRIVATE imgtool::imgtool)
endif()

include(GNUInstallDirs)
install(TARGETS imgtool imgtool_cli EXPORT imgtoolTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT imgtoolTargets NAMESPACE imgtool:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/imgtool)
