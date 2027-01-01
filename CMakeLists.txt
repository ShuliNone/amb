cmake_minimum_required(VERSION 3.21)
project(amb DESCRIPTION "Application Message Bus" LANGUAGES CXX)

option(AMB_BUILD_TESTS "Build AMB tests" ${PROJECT_IS_TOP_LEVEL})
option(AMB_BUILD_EXAMPLES "Build AMB examples" ${PROJECT_IS_TOP_LEVEL})

file(GLOB_RECURSE AMB_HEADERS CONFIGURE_DEPENDS
    "amb/*.h"
    "amb/*.hpp"
    "amb/*.inl"
)

file(GLOB_RECURSE AMB_SOURCES CONFIGURE_DEPENDS
    "amb/*.cpp"
)

if(AMB_SOURCES)
    add_library(amb STATIC ${AMB_HEADERS} ${AMB_SOURCES})
	target_compile_features(amb PUBLIC cxx_std_23)
    target_include_directories(amb PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    add_library(amb INTERFACE ${AMB_HEADERS})
	target_compile_features(amb INTERFACE cxx_std_23)
    target_include_directories(amb INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_library(amb::amb ALIAS amb)

if(AMB_BUILD_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()
