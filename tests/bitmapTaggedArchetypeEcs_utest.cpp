//@file_not_module

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// backend
#include <euclase/archetypeEcs.h>

// own
#include "taggedEcsTests.h"

using tagged_world_type = euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry,
    euclase::ArchetypeEcsT<test::TestComponentSignature>::type>;
struct BitmapTaggedArchetypeEcsTestSuite : test::EcsTestSuite<tagged_world_type> {
    using tag_storage = euclase::BitmapTags<256>;
};
NATL_REGISTER_TESTS(BitmapTaggedArchetypeEcsTestSuite, test::TaggedEcsTestSuiteTests);

NATL_TESTS_MAIN();
