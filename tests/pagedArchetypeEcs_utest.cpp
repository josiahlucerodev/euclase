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
using paged_archetype_ecs_type = euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry,
    euclase::PagedArchetypeEcsT<test::TestComponentSignature>::type>;
struct PagedArchetypeEcsTestSuite : test::EcsTestSuite<paged_archetype_ecs_type> {};
NATL_REGISTER_TESTS(PagedArchetypeEcsTestSuite, test::EcsTestSuiteTests);

NATL_TESTS_MAIN();
