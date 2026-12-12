//@file_not_module

//@begin_non_modules
// natl
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// euclase
#include <euclase/pagedSparseSetEcs.h>

// own
#include "ecsTests.h"

using small_paged_sparse_set_ecs_type =
    euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry, euclase::SmallPagedSparseSetEcsT<8>::type>;
struct SmallPagedSparseSetEcsTestSuite : test::EcsTestSuite<small_paged_sparse_set_ecs_type> {};
NATL_REGISTER_TESTS(SmallPagedSparseSetEcsTestSuite, test::EcsTestSuiteTests);

NATL_TESTS_MAIN();
