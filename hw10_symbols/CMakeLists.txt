cmake_minimum_required(VERSION 3.10)
project(hw10_symbols CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(alpha SHARED alpha.cpp)
add_library(beta SHARED beta.cpp)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE alpha beta ${CMAKE_DL_LIBS})
set_target_properties(app PROPERTIES BUILD_RPATH "$ORIGIN")

add_executable(test test.cpp)
target_link_libraries(test PRIVATE alpha beta ${CMAKE_DL_LIBS})
set_target_properties(test PROPERTIES BUILD_RPATH "$ORIGIN")

