cmake_minimum_required(VERSION 3.16)
project(JsCalLib LANGUAGES CXX)

option(JSCAL_BUILD_EXAMPLES "Build example targets" OFF)

add_library(jscal STATIC
    src/calibration.cpp
)

target_include_directories(jscal
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(jscal PUBLIC cxx_std_17)

if(JSCAL_BUILD_EXAMPLES)
    add_executable(jscal_example examples/basic.cpp)
    target_link_libraries(jscal_example PRIVATE jscal)
endif()
