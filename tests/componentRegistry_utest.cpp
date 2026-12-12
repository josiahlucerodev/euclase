//@file_not_module

//@begin_non_modules
// natl
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// eclause
#include <euclase/ecs.h>
// component n
template<natl::Size N> struct C {
    natl::Array<natl::ui8, N> m;
};
// random component
template<auto unique =
             []() {
             }>
struct RC {
    natl::Array<natl::ui8, 16> m;
};
struct C1 : public C<1> {};
struct C2 : public C<2> {};
// non trivial component
struct NTC {
    C<16> m;
    NTC() {}
    NTC(NTC&&) {}
    ~NTC() {}
    NTC& operator=(NTC&&) { return *this; }
};
template<typename ComponentRegistry>
    requires(euclase::IsComponentRegistryC<ComponentRegistry>)
struct ComponentRegistryTestSuite : public natl::TestSuite<ComponentRegistryTestSuite<ComponentRegistry>> {
    using component_registry_type = ComponentRegistry;
};
template<typename test_suite_type =
             ComponentRegistryTestSuite<euclase::GlobalComponentRegistry<euclase::ComponentId16>>>
struct ComponentRegistryTestSuiteTests {
    using component_registry_type = test_suite_type::component_registry_type;
    constexpr static void tests(test_suite_type& ts) noexcept {
        component_registry_type registry;
        registry.template add<RC<>>();
        registry.template add<RC<>>();
        registry.template add<RC<>>();
        registry.template add<RC<>>();
        registry.template add<RC<>>();
        registry.template add<C1>();
        registry.template add<C2>();
        registry.template add<RC<>>();

        ts.assertTrue(registry.template has<C1>());
        ts.assertTrue(registry.template has<C2>());
        ts.assertFalse(registry.template has<RC<>>());

        ts.assertNotEqual(registry.template get<C1>()->componentId(), registry.template get<C2>()->componentId());
        ts.assertFalse(registry.template get<RC<>>().hasValue());
    }
    NATL_REGISTER_TEST(tests);
};
struct GlobalComponentRegistryTestSuite
    : public ComponentRegistryTestSuite<euclase::GlobalComponentRegistry<euclase::ComponentId16>> {};
NATL_REGISTER_TESTS(GlobalComponentRegistryTestSuite, ComponentRegistryTestSuiteTests);
struct HashMapInstanceComponentRegistryTestSuite
    : public ComponentRegistryTestSuite<euclase::HashMapInstanceComponentRegistry<euclase::ComponentId16>> {};
NATL_REGISTER_TESTS(HashMapInstanceComponentRegistryTestSuite, ComponentRegistryTestSuiteTests);
struct ArrayInstanceComponentRegistryTestSuite
    : public ComponentRegistryTestSuite<euclase::ArrayInstanceComponentRegistry<8, euclase::ComponentId16>> {};
NATL_REGISTER_TESTS(ArrayInstanceComponentRegistryTestSuite, ComponentRegistryTestSuiteTests);
struct ComponentInfoRegistryTestSuite : public natl::TestSuite<ComponentInfoRegistryTestSuite> {};
NATL_TESTS_MAIN();
