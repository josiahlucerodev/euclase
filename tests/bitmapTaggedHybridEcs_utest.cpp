//@file_not_module

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// backend
#include "hybridEcsTests.h"

// own
#include "taggedEcsTests.h"

using tagged_world_type = test::TestHybridEcs;
struct BitmapTaggedHybridEcsTestSuite : test::EcsTestSuite<tagged_world_type, test::HybridEcsTestInitializer<>> {
    using tag_storage = euclase::BitmapTags<256>;
};
NATL_REGISTER_TESTS(BitmapTaggedHybridEcsTestSuite, test::TaggedEcsTestSuiteTests);

NATL_TESTS_MAIN();
