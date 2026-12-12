//@file_not_module

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// own
#include "hybridEcsTests.h"
struct ReverseHybridEcsTestSuite : test::EcsTestSuite<test::TestHybridEcs, test::HybridEcsTestInitializer<true>> {};
NATL_REGISTER_TESTS(ReverseHybridEcsTestSuite, test::EcsTestSuiteTests);
struct ReverseHybridEcsTestSuiteRouting : ReverseHybridEcsTestSuite {};
NATL_REGISTER_TESTS(ReverseHybridEcsTestSuiteRouting, test::HybridEcsTestSuiteTests);

NATL_TESTS_MAIN();
