//@file_not_module

//@begin_non_modules
// natl
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// euclase
#include <euclase/archetypeEcs.h>

// own
#include "ecsTests.h"

using archetype_ecs_type = euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry,
    euclase::ArchetypeEcsT<test::TestComponentSignature>::type>;
struct ArchetypeEcsTestSuite : test::EcsTestSuite<archetype_ecs_type> {};
NATL_REGISTER_TESTS(ArchetypeEcsTestSuite, test::EcsTestSuiteTests);

NATL_TESTS_MAIN();
