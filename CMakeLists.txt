cmake_minimum_required(VERSION 3.26)
project(SuiteSpot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/extern/BakkesModSDK/include)

file(GLOB_RECURSE SUITESPOT_SRC
     "${CMAKE_SOURCE_DIR}/src/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/*.cc"
     "${CMAKE_SOURCE_DIR}/src/*.cxx"
     "${CMAKE_SOURCE_DIR}/include/*.h"
     "${CMAKE_SOURCE_DIR}/src/*.h")

if (WIN32)
  add_library(SuiteSpot MODULE ${SUITESPOT_SRC})
  target_compile_definitions(SuiteSpot PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
  target_link_libraries(SuiteSpot PRIVATE ws2_32 user32 advapi32 version shell32)
  set_target_properties(SuiteSpot PROPERTIES OUTPUT_NAME "SuiteSpot" SUFFIX ".dll")
else()
  add_library(SuiteSpot OBJECT ${SUITESPOT_SRC})
endif()
