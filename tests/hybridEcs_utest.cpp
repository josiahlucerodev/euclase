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

struct HybridEcsTestSuite : test::EcsTestSuite<test::TestHybridEcs, test::HybridEcsTestInitializer<>> {};
NATL_REGISTER_TESTS(HybridEcsTestSuite, test::EcsTestSuiteTests);
struct HybridEcsTestSuiteRouting : HybridEcsTestSuite {};
NATL_REGISTER_TESTS(HybridEcsTestSuiteRouting, test::HybridEcsTestSuiteTests);

NATL_TESTS_MAIN();
