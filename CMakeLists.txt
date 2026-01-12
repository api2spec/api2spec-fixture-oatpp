cmake_minimum_required(VERSION 3.15)
project(api2spec-fixture-oatpp)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(
  oatpp
  GIT_REPOSITORY https://github.com/oatpp/oatpp.git
  GIT_TAG 1.3.0
)
FetchContent_MakeAvailable(oatpp)

add_executable(server main.cpp)
target_link_libraries(server oatpp)
