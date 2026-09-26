cmake_minimum_required(VERSION 3.20)

project(MCM VERSION 1.3.0 LANGUAGES CXX)

set(COMMONLIBF4RD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../CommonLibF4RD/CommonLibF4" CACHE PATH "CommonLibF4RD source directory")

if (NOT TARGET CommonLibF4)
	add_subdirectory("${COMMONLIBF4RD_ROOT}" CommonLibF4)
endif ()

find_package(fmt REQUIRED CONFIG)
find_package(spdlog REQUIRED CONFIG)

include(cmake/sourcelist.cmake)

configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)

add_library(${PROJECT_NAME} SHARED ${SOURCES} "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "mcm")

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(${PROJECT_NAME} PRIVATE CommonLibF4::CommonLibF4 fmt::fmt spdlog::spdlog)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

if (MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /MP /utf-8 /permissive- /Zc:preprocessor /W4)

	# Keep local source paths out of the shipped DLL (log source locations, asserts).
	cmake_path(ABSOLUTE_PATH CMAKE_CURRENT_SOURCE_DIR NORMALIZE OUTPUT_VARIABLE PROJECT_ROOT_DIR)
	cmake_path(GET PROJECT_ROOT_DIR PARENT_PATH PORTS_DIR)
	cmake_path(GET PORTS_DIR PARENT_PATH WORKSPACE_DIR)
	file(TO_NATIVE_PATH "${WORKSPACE_DIR}/" WORKSPACE_DIR_NATIVE)
	target_compile_options(${PROJECT_NAME} PRIVATE "/d1trimfile:${WORKSPACE_DIR_NATIVE}")
endif ()
