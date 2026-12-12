#SOURCES
include(CMakeSources.cmake)

# -- EUCLASE --

#LIBARY
set(EUCLASE_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH INTERNAL)
add_library(euclase)

#OPTIONS
set_target_properties(euclase PROPERTIES UNITY_BUILD ON)
set_target_properties(euclase PROPERTIES CXX_STANDARD 20)
#target_enable_cpp_va_opt(euclase)

if(NACTEMPLATE_WARNINGS)
	ENABLE_WARNINGS(euclase TRUE)
endif()

if(NACTEMPLATE_PROFILING)
	ENABLE_PROFILING(euclase)
endif()

SET_STANDARD_OUTPUT(euclase)

#LINK
target_link_libraries(euclase
	natl)

target_include_directories(euclase
    PUBLIC
        "$CACHE{NATL_INCLUDE_DIR}"
    $<BUILD_INTERFACE:$CACHE{NATL_INCLUDE_DIR}>)

#SOURCES
foreach(target_header IN LISTS CPP_HEADER_FILES)
	target_sources(euclase
		PRIVATE
			$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/${target_header}>)
endforeach()

foreach(target_source IN LISTS CPP_SOURCE_FILES)
	target_sources(euclase
		PRIVATE
			$<BUILD_INTERFACE:${target_source}>
	)
endforeach()

# -- euclase MODULES --
if(NOT NACTEMPLATE_NO_MODULES AND NOT EUCLASE_NO_MODULES)
	message("euclase: modules")
	#LIBARY
	set(EUCLASE_MODULES_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/modules" CACHE PATH INTERNAL)
	add_library(euclaseModules)

	#OPTIONS
	set_target_properties(euclaseModules PROPERTIES UNITY_BUILD OFF)
	set_target_properties(euclaseModules PROPERTIES CXX_STANDARD 20)
	set_target_properties(euclaseModules PROPERTIES CXX_STANDARD_REQUIRED On)
	set_target_properties(euclaseModules PROPERTIES CXX_MODULE_STD OFF)
	#target_enable_cpp_va_opt(euclaseModules)

	if(NACTEMPLATE_WARNINGS)
		ENABLE_WARNINGS(euclaseModules TRUE)
	endif()

	if(NACTEMPLATE_PROFILING)
		ENABLE_PROFILING(euclaseModules)
	endif()

	SET_STANDARD_OUTPUT(euclaseModules)

	#LINK
	target_link_libraries(euclaseModules
		PUBLIC
		natlModules)

	target_include_directories(euclase
		PUBLIC
        "$CACHE{NATL_INCLUDE_DIR}"
		$<BUILD_INTERFACE:$CACHE{NATL_INCLUDE_DIR}>)

    target_include_directories(euclaseModules
        PUBLIC
        "$CACHE{NATL_MODULES_INCLUDE_DIR}"
        $<BUILD_INTERFACE:$CACHE{NATL_MODULES_INCLUDE_DIR}>)

	#SOURCES
	foreach(target_header IN LISTS CPP_MODULE_HEADER_FILES)
		target_sources(euclaseModules
			PRIVATE
				$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/${target_header}>)
	endforeach()

	foreach(target_source IN LISTS CPP_MODULE_SOURCE_FILES)
		target_sources(euclaseModules
			PRIVATE
				$<BUILD_INTERFACE:${target_source}>)
	endforeach()

	target_sources(euclaseModules
		PUBLIC
			FILE_SET CXX_MODULES FILES ${CPP_MODULE_INTERFACE_FILES})

	foreach(target_implementation IN LISTS CPP_MODULE_IMPLEMENTATION_FILES)
		set_source_files_properties(${target_implementation}
			PROPERTIES CXX_MODULE_TYPE "implementation")
		target_sources(euclaseModules
			PRIVATE
			$<BUILD_INTERFACE:${target_implementation}>)
	endforeach()
endif()