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

using paged_sparse_set_ecs_type =
    euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry, euclase::PagedSparseSetEcsT<>::type>;
struct PagedSparseSetEcsTestSuite : test::EcsTestSuite<paged_sparse_set_ecs_type> {};
NATL_REGISTER_TESTS(PagedSparseSetEcsTestSuite, test::EcsTestSuiteTests);

NATL_TESTS_MAIN();
