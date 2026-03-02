cmake_minimum_required(VERSION 3.16)
project(DiedCorrectly LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/include")
set(SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/src")

file(GLOB_RECURSE PROJECT_HEADERS
  "${INCLUDE_DIR}/*.h"
  "${INCLUDE_DIR}/*.hpp"
)
file(GLOB_RECURSE PROJECT_SOURCES
  "${SRC_DIR}/*.cpp"
)

add_subdirectory(external)

add_executable(${PROJECT_NAME}
  ${PROJECT_SOURCES}
  ${PROJECT_HEADERS}
  main.cpp
)

target_include_directories(${PROJECT_NAME}
  PRIVATE
  ${INCLUDE_DIR}
)

target_link_libraries(${PROJECT_NAME}
  PRIVATE
  ftxui::screen
  ftxui::dom
  ftxui::component
)
