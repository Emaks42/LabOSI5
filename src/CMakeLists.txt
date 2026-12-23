cmake_minimum_required(VERSION 3.10)
project(lab4)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g3")
endif()
if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Os -g0")
endif()


if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message("Build for Linux")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -fsanitize=address -g")
  set(SOURCE_LIB os_interaction/POSIX)
endif ()


if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
  message("Build for Windows")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Wall /WX /fsanitize=address /Zi")
  set(SOURCE_LIB os_interaction/Windows)
endif ()

add_executable(${CMAKE_PROJECT_NAME}_static_link main_direct_link.cpp)
add_executable(${CMAKE_PROJECT_NAME}_dynamic_link main_dynamic_link.cpp)

include_directories(os_interaction/basic)
include_directories(${SOURCE_LIB})

add_library(${CMAKE_PROJECT_NAME}_lib_static lib1.cpp)
add_library(${CMAKE_PROJECT_NAME}_lib_dynamic ${SOURCE_LIB}/os.cpp)

add_library(${CMAKE_PROJECT_NAME}_lib1 SHARED lib1.cpp)
add_library(${CMAKE_PROJECT_NAME}_lib2 SHARED lib2.cpp)

target_link_libraries(${CMAKE_PROJECT_NAME}_static_link PRIVATE ${CMAKE_PROJECT_NAME}_lib_static)
target_link_libraries(${CMAKE_PROJECT_NAME}_dynamic_link PRIVATE ${CMAKE_PROJECT_NAME}_lib_dynamic)