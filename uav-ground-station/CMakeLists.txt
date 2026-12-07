cmake_minimum_required(VERSION 3.16)
project(uav_ground_station LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(gcs
  src/crc.cpp
  src/codec.cpp
  src/parser.cpp
  src/geo.cpp
  src/vehicle_state.cpp
  src/monitor.cpp
)
target_include_directories(gcs PUBLIC include)

add_executable(ground_station app/main.cpp)
target_link_libraries(ground_station PRIVATE gcs)

enable_testing()
add_executable(gcs_tests
  tests/test_crc.cpp
  tests/test_codec_parser.cpp
  tests/test_geo.cpp
  tests/test_vehicle_monitor.cpp
  tests/test_main.cpp
)
target_link_libraries(gcs_tests PRIVATE gcs)
add_test(NAME gcs_tests COMMAND gcs_tests)
