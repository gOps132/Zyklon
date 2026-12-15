#
#   Made by Epilan Gian Cedrick G.
#
#   Main Zyklon sandbox application
#

cmake_minimum_required(VERSION 3.14)
project(Sandbox C CXX)

set(SOURCE
	src/Sandbox.cpp
)

add_executable(${PROJECT_NAME} ${SOURCE})

target_link_libraries(${PROJECT_NAME}
	${ZYKLON_EXAMPLE_TARGET}
)

set_target_properties(${PROJECT_NAME} PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/${PROJECT_NAME}-${CMAKE_BUILD_TYPE}"
)
