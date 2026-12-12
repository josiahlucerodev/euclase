//@file_not_module

//@begin_non_modules
// natl
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// euclase
#include <euclase/hashEcs.h>

// own
#include "ecsTests.h"

using hash_ecs_type =
    euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry, euclase::FlatHashEcsT<>::type>;
struct HashEcsTestSuite : test::EcsTestSuite<hash_ecs_type> {};
NATL_REGISTER_TESTS(HashEcsTestSuite, test::EcsTestSuiteTests);

NATL_TESTS_MAIN();
