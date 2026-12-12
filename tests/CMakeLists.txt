#TESTS
set(RESOURCE_PATH ${CMAKE_CURRENT_SOURCE_DIR})

function(euclase_add_test TestName TestFile)
    get_filename_component(TestFileDir "${TestFile}" DIRECTORY)
    set(TEST_ARGS "--timeout" "60" "--resource-path" "${CMAKE_CURRENT_SOURCE_DIR}/${TestFileDir}")
    # -- STD --

    #EXE
	add_executable(${TestName} ${TestFile})
	exe_emscripten_setup(${TestName} TRUE)
    nact_add_test(${TestName} ${TEST_ARGS})


	#OPTION
	set_target_properties(${TestName} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/test")
	set_target_properties(${TestName} PROPERTIES CXX_STANDARD 20)
	set_target_properties(${TestName} PROPERTIES CXX_STANDARD_REQUIRED On)
    #target_enable_cpp_va_opt(${TestName})

	if(NACTEMPLATE_PROFILE)
		ENABLE_PROFILING(${TestName})
	endif()

	if(NACTEMPLATE_WARNINGS)
		ENABLE_WARNINGS(${TestName} TRUE)
	endif()

    SET_STANDARD_OUTPUT_SUB(${TestName} "tests/${TestFileDir}")

	#LINK
	target_link_libraries(${TestName}
		euclase)

    target_include_directories(${TestName}
        PUBLIC
        "$CACHE{EUCLASE_INCLUDE_DIR}"
        $<BUILD_INTERFACE:$CACHE{EUCLASE_INCLUDE_DIR}>
         "$CACHE{NATL_INCLUDE_DIR}"
        $<BUILD_INTERFACE:$CACHE{NATL_INCLUDE_DIR}>)

    #SOURCES
    foreach(target_header IN LISTS ARGN)
		target_sources(euclase
			PRIVATE
				$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/${target_header}>
				$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/${target_header}>)
	endforeach()

    # -- MODULES --
    if(NOT NACTEMPLATE_NO_MODULES AND NOT EUCLASE_NO_MODULES)
        #EXE
        set(TestNameModules "${TestName}_Modules")
        add_executable(${TestNameModules} "modules/tests/${TestFile}m")
        exe_emscripten_setup(${TestNameModules} TRUE)
        nact_add_test(${TestNameModules} ${TEST_ARGS})

        #OPTION
        set_target_properties(${TestNameModules} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/test/modules")
        set_target_properties(${TestNameModules} PROPERTIES CXX_STANDARD 20)
        set_target_properties(${TestNameModules} PROPERTIES CXX_STANDARD_REQUIRED On)
        set_target_properties(${TestNameModules} PROPERTIES CXX_MODULE_STD OFF)
        #target_enable_cpp_va_opt(${TestNameModules})

        if(NACTEMPLATE_PROFILE)
            ENABLE_PROFILING(${TestNameModules})
        endif()

        if(NACTEMPLATE_WARNINGS)
            ENABLE_WARNINGS(${TestNameModules} TRUE)
        endif()

        SET_STANDARD_OUTPUT_SUB(${TestNameModules} "tests/modules/${TestFileDir}")

        #LINK
	    target_link_libraries(${TestNameModules}
		    euclaseModules)

        target_include_directories(${TestNameModules}
            PUBLIC
            "$CACHE{EUCLASE_INCLUDE_DIR}"
            $<BUILD_INTERFACE:$CACHE{EUCLASE_INCLUDE_DIR}>
            "$CACHE{NATL_INCLUDE_DIR}"
            $<BUILD_INTERFACE:$CACHE{NATL_INCLUDE_DIR}>)

        target_include_directories(${TestNameModules}
            PUBLIC
            "$CACHE{EUCLASE_MODULES_INCLUDE_DIR}"
            $<BUILD_INTERFACE:$CACHE{EUCLASE_MODULES_INCLUDE_DIR}>
            "$CACHE{NATL_MODULES_INCLUDE_DIR}"
            $<BUILD_INTERFACE:$CACHE{NATL_MODULES_INCLUDE_DIR}>)

        #SOURCES
        foreach(arg IN LISTS ARGN)
            get_filename_component(argName ${arg} NAME_WE)
            get_filename_component(argDir ${arg} DIRECTORY)
            set(moduleArg "modules/tests/${argDir}/${argName}.ixx")

            target_sources(${TestNameModules}
		        PUBLIC
			        FILE_SET CXX_MODULES FILES
				    ${moduleArg})
        endforeach()
    endif()
endfunction()

#basic
EUCLASE_ADD_TEST(ComponentRegistryUT componentRegistry_utest.cpp)
EUCLASE_ADD_TEST(ArchetypeEcsUT archetypeEcs_utest.cpp ecsTests.h)
EUCLASE_ADD_TEST(PagedArchetypeEcsUT pagedArchetypeEcs_utest.cpp ecsTests.h)
EUCLASE_ADD_TEST(HashEcsUT hashEcs_utest.cpp ecsTests.h)
EUCLASE_ADD_TEST(PagedSparseSetEcsUT pagedSparseSetEcs_utest.cpp ecsTests.h)
EUCLASE_ADD_TEST(SmallPagedSparseSetEcsUT smallPagedSparseSetEcs_utest.cpp ecsTests.h)
EUCLASE_ADD_TEST(HierarchyUT hierarchy_utest.cpp ecsTests.h)

#hybrid
EUCLASE_ADD_TEST(HybridEcsUT hybridEcs_utest.cpp ecsTests.h hybridEcsTests.h)
EUCLASE_ADD_TEST(ReverseHybridEcsUT reverseHybridEcs_utest.cpp ecsTests.h hybridEcsTests.h)

#tag storage
EUCLASE_ADD_TEST(TagsStorageUT tagsStorage_utest.cpp)

#id tagged ecs
EUCLASE_ADD_TEST(TaggedHashEcsUT taggedHashEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(TaggedArchetypeEcsUT taggedArchetypeEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(TaggedPagedArchetypeEcsUT taggedPagedArchetypeEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(TaggedHybridEcsUT taggedHybridEcs_utest.cpp ecsTests.h hybridEcsTests.h taggedEcsTests.h)

#bitmap tagged ecs
EUCLASE_ADD_TEST(BitmapTaggedHashEcsUT bitmapTaggedHashEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(BitmapTaggedArchetypeEcsUT bitmapTaggedArchetypeEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(BitmapTaggedPagedArchetypeEcsUT bitmapTaggedPagedArchetypeEcs_utest.cpp ecsTests.h taggedEcsTests.h)
EUCLASE_ADD_TEST(BitmapTaggedHybridEcsUT bitmapTaggedHybridEcs_utest.cpp ecsTests.h hybridEcsTests.h taggedEcsTests.h)