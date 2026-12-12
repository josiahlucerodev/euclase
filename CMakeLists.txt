#VERSION
cmake_minimum_required (VERSION 3.28)

set(NACTEMPLATE_NO_MODULES ON CACHE BOOL "" FORCE)

#PROJECT
project(euclase)

#DEPENDENCIES
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR) #IS ROOT
	#NACTEMPLATE
	include(externals/nactemplate/externals_nactemplate.cmake)

	#NATL
	add_subdirectory(externals/natl)
else()
	#NACMAKE
	if(NOT TARGET nactemplate)
		message(FATAL_ERROR "euclase: requires nactemplate")
	endif()

	#NATL
	if(NOT TARGET natl)
		message(FATAL_ERROR "euclase: requires natl")
	endif()
endif()

CHECK_IF_IS_ROOT(EUCLASE_IS_ROOT)

#PROJECT LIBRARY
add_subdirectory(euclase)

#TEST
if(EUCLASE_IS_ROOT)
	message("euclase: tests")
	enable_testing()
	include(CTest)
	configure_parallel_testing()
	add_subdirectory(tests)
endif()