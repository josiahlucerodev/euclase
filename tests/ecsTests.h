#pragma once

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>

// euclase
#include <euclase/ecs.h>
//@export
namespace test {
    using TestComponentSignature =
        euclase::PreHashedComponentSignature<euclase::HybridComponentSignature<euclase::ComponentId16, 512>>;
    using TestEntityRegistry = euclase::SmallRecyclingEntityRegistry<euclase::EntityId16>;
    using TestComponentRegistry = euclase::HashMapInstanceComponentRegistry<euclase::ComponentId16>;
    struct C1 {
        natl::Size value = 0;
        constexpr C1() noexcept = default;
        constexpr C1(natl::Size v) noexcept : value(v) {}
    };
    struct C2 {
        natl::Size value = 0;
        constexpr C2() noexcept = default;
        constexpr C2(natl::Size v) noexcept : value(v) {}
    };
    struct C3 {
        natl::Size value = 0;
        constexpr C3() noexcept = default;
        constexpr C3(natl::Size v) noexcept : value(v) {}
    };
    struct C4 {
        natl::Size value = 0;
        constexpr C4() noexcept = default;
        constexpr C4(natl::Size v) noexcept : value(v) {}
    };
    struct UnusedValue {
        natl::Size value = 0;
        constexpr UnusedValue() noexcept = default;
        constexpr UnusedValue(natl::Size v) noexcept : value(v) {}
    };
    struct NeverRegisteredValue {
        natl::Size value = 0;
        constexpr NeverRegisteredValue() noexcept = default;
        constexpr NeverRegisteredValue(natl::Size v) noexcept : value(v) {}
    };
    struct EmptyTag {};
    struct alignas(64) OverAlignedValue {
        natl::Size value = 0;
        natl::Array<natl::ui8, 257> payload {};
        constexpr OverAlignedValue() noexcept = default;
        constexpr OverAlignedValue(natl::Size v) noexcept : value(v) {}
    };
    template<typename Ecs> struct EcsTestInitializer {
        constexpr static void initialize(Ecs&) noexcept {}
        template<typename Component, typename TestSuite>
        constexpr static void registerComponent(TestSuite& ts, Ecs& ecs) noexcept {
            ts.assertTrue(ecs.template registerComponent<Component>());
        }
    };
    template<typename Ecs, typename Initializer = EcsTestInitializer<Ecs>>
    struct EcsTestSuite : public natl::TestSuite<EcsTestSuite<Ecs, Initializer>> {
        using ecs_type = Ecs;
        using initializer_type = Initializer;
        constexpr static void initializeEcs(ecs_type& ecs) noexcept { initializer_type::initialize(ecs); }
        template<typename Component, typename TestSuite>
        constexpr static void registerTestComponent(TestSuite& ts, ecs_type& ecs) noexcept {
            initializer_type::template registerComponent<Component>(ts, ecs);
        }
    };
    template<typename TestSuite>
    constexpr void initializeTestEcs(TestSuite& ts, typename TestSuite::ecs_type& ecs) noexcept {
        TestSuite::initializeEcs(ecs);
        TestSuite::template registerTestComponent<C1>(ts, ecs);
        TestSuite::template registerTestComponent<C2>(ts, ecs);
        TestSuite::template registerTestComponent<C3>(ts, ecs);
        TestSuite::template registerTestComponent<C4>(ts, ecs);
        TestSuite::template registerTestComponent<UnusedValue>(ts, ecs);
        TestSuite::template registerTestComponent<EmptyTag>(ts, ecs);
        TestSuite::template registerTestComponent<OverAlignedValue>(ts, ecs);
    }
    template<typename test_suite_type> struct EcsTestSuiteTests {
        using ecs_type = typename test_suite_type::ecs_type;
        using entity_id = typename ecs_type::entity_id;

    public:
        constexpr static void componentRegistrationTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            ts.assertTrue(ecs.template isComponentRegistered<C1>());
            ts.assertTrue(ecs.template isComponentRegistered<C2>());
            ts.assertTrue(ecs.template isComponentRegistered<C3>());
            ts.assertTrue(ecs.template isComponentRegistered<C4>());
            ts.assertTrue(ecs.template isComponentRegistered<UnusedValue>());
            ts.assertTrue(ecs.template isComponentRegistered<EmptyTag>());
            ts.assertTrue(ecs.template isComponentRegistered<OverAlignedValue>());
            ts.assertFalse(ecs.template isComponentRegistered<NeverRegisteredValue>());
            ecs.template registerComponent<C1>();
            ecs.template registerComponent<EmptyTag>();
            ts.assertTrue(ecs.template isComponentRegistered<C1>());
            ts.assertTrue(ecs.template isComponentRegistered<EmptyTag>());
            ts.assertFalse(ecs.template isComponentRegistered<NeverRegisteredValue>());
        }
        NATL_REGISTER_TEST(componentRegistrationTest);
        constexpr static void entityLifecycleTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            ts.assertEqual(ecs.entityCount(), natl::Size(0));
            entity_id firstEntity = ecs.createEntity();
            entity_id secondEntity = ecs.createEntity();
            ts.assertEqual(ecs.entityCount(), natl::Size(2));
            ts.assertTrue(ecs.destroyEntity(firstEntity));
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
            for (natl::Size i = 0; i < 512; ++i) {
                entity_id entity = ecs.createEntity();
                ts.assertTrue(ecs.destroyEntity(entity));
            }
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
        }
        NATL_REGISTER_TEST(entityLifecycleTest);
        constexpr static void destroyedEntityStateDoesNotLeakTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id oldEntity = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(oldEntity, natl::Size(1)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(oldEntity, natl::Size(2)).hasValue());
            ts.assertTrue(ecs.template addComponent<EmptyTag>(oldEntity).hasValue());
            ts.assertTrue(ecs.destroyEntity(oldEntity));
            entity_id freshEntity = ecs.createEntity();
            ts.assertFalse(ecs.template hasComponent<C1>(freshEntity));
            ts.assertFalse(ecs.template hasComponent<C2>(freshEntity));
            ts.assertFalse(ecs.template hasComponent<EmptyTag>(freshEntity));
            ts.assertTrue(ecs.template setComponent<C1>(freshEntity, natl::Size(1)).hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(freshEntity)->value, natl::Size(1));
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
            ts.assertTrue(ecs.template hasComponent<C1>(freshEntity));
        }
        NATL_REGISTER_TEST(destroyedEntityStateDoesNotLeakTest);
        constexpr static void singleComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            ts.assertFalse(ecs.template hasComponent<C1>(entity));
            ts.assertFalse(ecs.template getComponent<C1>(entity).hasValue());
            ts.assertFalse(ecs.template removeComponent<C1>(entity));
            ts.assertFalse(ecs.template replaceComponent<C1>(entity, natl::Size(1)).hasValue());
            auto added = ecs.template addComponent<C1>(entity, natl::Size(1));
            ts.assertTrue(added.hasValue());
            ts.assertEqual(added->value, natl::Size(1));
            ts.assertTrue(ecs.template hasComponent<C1>(entity));
            auto set = ecs.template setComponent<C1>(entity, natl::Size(2));
            ts.assertTrue(set.hasValue());
            ts.assertEqual(set->value, natl::Size(2));
            auto replaced = ecs.template replaceComponent<C1>(entity, natl::Size(3));
            ts.assertTrue(replaced.hasValue());
            ts.assertEqual(replaced->value, natl::Size(3));
            auto got = ecs.template getComponent<C1>(entity);
            ts.assertTrue(got.hasValue());
            ts.assertEqual(got->value, natl::Size(3));
            auto gotOrAddExisting = ecs.template getOrAddComponent<C1>(entity, natl::Size(100));
            ts.assertTrue(gotOrAddExisting.hasValue());
            ts.assertEqual(gotOrAddExisting->value, natl::Size(3));
            ts.assertTrue(ecs.template removeComponent<C1>(entity));
            ts.assertFalse(ecs.template hasComponent<C1>(entity));
            ts.assertFalse(ecs.template getComponent<C1>(entity).hasValue());
            auto gotOrAddNew = ecs.template getOrAddComponent<C1>(entity, natl::Size(4));
            ts.assertTrue(gotOrAddNew.hasValue());
            ts.assertEqual(gotOrAddNew->value, natl::Size(4));
            ts.assertTrue(ecs.template addComponent<EmptyTag>(entity).hasValue());
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(entity));
            ts.assertTrue(ecs.template removeComponent<EmptyTag>(entity));
            auto overAligned = ecs.template addComponent<OverAlignedValue>(entity, natl::Size(1));
            ts.assertTrue(overAligned.hasValue());
            ts.assertEqual(overAligned->value, natl::Size(1));
        }
        NATL_REGISTER_TEST(singleComponentOperationsTest);
        constexpr static void unregisteredComponentBehaviorTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(entity, natl::Size(1)).hasValue());
            ts.assertFalse(ecs.template isComponentRegistered<NeverRegisteredValue>());
            ts.assertFalse(ecs.template addComponent<NeverRegisteredValue>(entity, natl::Size(1)).hasValue());
            ts.assertFalse(ecs.template setComponent<NeverRegisteredValue>(entity, natl::Size(2)).hasValue());
            ts.assertFalse(ecs.template replaceComponent<NeverRegisteredValue>(entity, natl::Size(3)).hasValue());
            ts.assertFalse(ecs.template getOrAddComponent<NeverRegisteredValue>(entity, natl::Size(4)).hasValue());
            ts.assertFalse(ecs.template getComponent<NeverRegisteredValue>(entity).hasValue());
            ts.assertFalse(ecs.template hasComponent<NeverRegisteredValue>(entity));
            ts.assertFalse(ecs.template removeComponent<NeverRegisteredValue>(entity));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<NeverRegisteredValue>>(), natl::Size(0));
            ts.assertFalse(ecs.template queryAny<euclase::WithComponent<NeverRegisteredValue>>());
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C1>,
                               euclase::WithoutComponent<NeverRegisteredValue>>()),
                natl::Size(1));
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C1>>()), natl::Size(1));
            ts.assertTrue(
                (ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithoutComponent<NeverRegisteredValue>>(
                    entity)));
        }
        NATL_REGISTER_TEST(unregisteredComponentBehaviorTest);
        constexpr static void applyOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            auto result = ecs.applyOperations(entity, euclase::set<C1>(natl::Size(1)), euclase::add<C2>(natl::Size(2)),
                euclase::getOrAdd<C3>(natl::Size(3)), euclase::has<EmptyTag>(), euclase::remove<C4>());
            ts.assertTrue(result.template get<0>().hasValue());
            ts.assertTrue(result.template get<1>().hasValue());
            ts.assertTrue(result.template get<2>().hasValue());
            ts.assertFalse(result.template get<3>());
            ts.assertFalse(result.template get<4>());
            ts.assertEqual(result.template get<0>()->value, natl::Size(1));
            ts.assertEqual(result.template get<1>()->value, natl::Size(2));
            ts.assertEqual(result.template get<2>()->value, natl::Size(3));
            auto result2 = ecs.applyOperations(entity, euclase::remove<C1>(), euclase::replace<C2>(natl::Size(2)),
                euclase::get<C3>(), euclase::add<EmptyTag>(), euclase::getOrAdd<C4>(natl::Size(4)));
            ts.assertTrue(result2.template get<0>());
            ts.assertTrue(result2.template get<1>().hasValue());
            ts.assertTrue(result2.template get<2>().hasValue());
            ts.assertTrue(result2.template get<3>().hasValue());
            ts.assertTrue(result2.template get<4>().hasValue());
            ts.assertFalse(ecs.template hasComponent<C1>(entity));
            ts.assertEqual(result2.template get<1>()->value, natl::Size(2));
            ts.assertEqual(result2.template get<2>()->value, natl::Size(3));
            ts.assertEqual(result2.template get<4>()->value, natl::Size(4));
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(entity));
        }
        NATL_REGISTER_TEST(applyOperationsTest);
        constexpr static void repeatedComponentTransitionsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            for (natl::Size i = 0; i < 128; ++i) {
                ts.assertTrue(ecs.template setComponent<C1>(entity, i).hasValue());
                ts.assertTrue(ecs.template setComponent<C2>(entity, i + 100).hasValue());
                ts.assertTrue(ecs.template setComponent<C3>(entity, i + 200).hasValue());
                ts.assertTrue(ecs.template setComponent<OverAlignedValue>(entity, i + 300).hasValue());
                if ((i % 2) == 0) {
                    ecs.template setComponent<EmptyTag>(entity);
                } else {
                    ecs.template removeComponent<EmptyTag>(entity);
                }
                ts.assertTrue(ecs.template removeComponent<C2>(entity));
                ts.assertFalse(ecs.template hasComponent<C2>(entity));
                ts.assertTrue(ecs.template getComponent<C1>(entity).hasValue());
                ts.assertEqual(ecs.template getComponent<C1>(entity)->value, i);
                ts.assertTrue(ecs.template getComponent<C3>(entity).hasValue());
                ts.assertEqual(ecs.template getComponent<C3>(entity)->value, i + 200);
                ts.assertTrue(ecs.template getComponent<OverAlignedValue>(entity).hasValue());
                ts.assertEqual(ecs.template getComponent<OverAlignedValue>(entity)->value, i + 300);
            }
            ts.assertFalse(ecs.template hasComponent<C2>(entity));
        }
        NATL_REGISTER_TEST(repeatedComponentTransitionsTest);
        constexpr static void queryFilteringAndPredicatesTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 96;
            natl::Array<entity_id, count> entities {};
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ecs.template addComponent<C1>(entities[i], i);
                if ((i % 2) == 0) {
                    ecs.template addComponent<C2>(entities[i], i * 10);
                }
                if ((i % 3) == 0) {
                    ecs.template addComponent<C3>(entities[i], i * 100);
                }
                if ((i % 5) == 0) {
                    ecs.template addComponent<EmptyTag>(entities[i]);
                }
                if ((i % 7) == 0) {
                    ecs.template addComponent<C4>(entities[i], i);
                }
            }
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual(
                ecs.template queryCount<euclase::WithComponent<C1>, euclase::WithComponent<C2>>(), natl::Size(48));
            ts.assertEqual(
                ecs.template queryCount<euclase::WithComponent<C1>, euclase::WithoutComponent<C2>>(), natl::Size(48));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual(
                ecs.template queryCount<euclase::WithComponent<C1>, euclase::WithComponent<C3>>(), natl::Size(32));
            ts.assertTrue(ecs.template queryAny<euclase::WithComponent<C3>>());
            ts.assertFalse(ecs.template queryNone<euclase::WithComponent<C3>>());
            ts.assertFalse(ecs.template queryAny<euclase::WithComponent<UnusedValue>>());
            ts.assertTrue(ecs.template queryNone<euclase::WithComponent<UnusedValue>>());
            ts.assertTrue(
                (ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithComponent<C2>>(entities[0])));
            ts.assertFalse(
                (ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithComponent<C2>>(entities[1])));
            ts.assertTrue(
                (ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithComponent<C3>>(entities[3])));
            ts.assertFalse(
                (ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithComponent<C3>>(entities[4])));
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(queryFilteringAndPredicatesTest);
        constexpr static void queryArgumentsAndWritesTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 96;
            for (natl::Size i = 0; i < count; ++i) {
                entity_id entity = ecs.createEntity();
                ecs.template addComponent<C1>(entity, i);
                if ((i % 2) == 0) {
                    ecs.template addComponent<C2>(entity, i * 10);
                }
            }
            natl::Size optionalVisited = 0;
            natl::Size optionalPresent = 0;
            natl::Size optionalQueryCount =
                ecs.template queryForEach<euclase::ReadComponent<C1>, euclase::OptionComponent<C2>>(
                    [&](const entity_id&, const C1& c1, natl::OptionPtr<C2> c2) noexcept {
                        ++optionalVisited;
                        if (c2) {
                            ++optionalPresent;
                            ts.assertEqual(c2->value, c1.value * 10);
                        }
                    });
            ts.assertEqual(optionalQueryCount, count);
            ts.assertEqual(optionalVisited, count);
            ts.assertEqual(optionalPresent, natl::Size(48));
            natl::Size writeCount = ecs.template queryForEach<euclase::WriteComponent<C1>, euclase::WithComponent<C2>>(
                [](const entity_id&, C1& c1) noexcept { c1.value += 100; });
            ts.assertEqual(writeCount, natl::Size(48));
            natl::Size validationCount = 0;
            ecs.template queryForEach<euclase::ReadComponent<C1>>([&](const entity_id&, const C1& c1) noexcept {
                const natl::Size original = (c1.value >= 100) ? (c1.value - 100) : c1.value;
                if ((original % 2) == 0) {
                    ts.assertEqual(c1.value, original + 100);
                } else {
                    ts.assertEqual(c1.value, original);
                }
                ++validationCount;
            });
            ts.assertEqual(validationCount, count);
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(queryArgumentsAndWritesTest);
        constexpr static void queryIteratorAndRangeTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 64;
            for (natl::Size i = 0; i < count; ++i) {
                entity_id entity = ecs.createEntity();
                ecs.template addComponent<C1>(entity, i);
                if ((i % 2) == 0) {
                    ecs.template addComponent<C2>(entity, i);
                }
            }
            natl::Size rangeCount = 0;
            for (auto result : ecs.queryRange(euclase::with<C1>(), euclase::with<C2>())) {
                (void) result;
                ++rangeCount;
            }
            ts.assertEqual(rangeCount, natl::Size(32));
            auto iter = ecs.template queryIter<euclase::ReadComponent<C1>, euclase::OptionComponent<C2>>();
            (void) iter;
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(queryIteratorAndRangeTest);
        constexpr static void clearEntityComponentsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            ecs.template addComponent<C1>(entity, natl::Size(1));
            ecs.template addComponent<C2>(entity, natl::Size(2));
            ecs.template addComponent<EmptyTag>(entity);
            ts.assertTrue(ecs.clearEntity(entity));
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C1>(entity));
            ts.assertFalse(ecs.template hasComponent<C2>(entity));
            ts.assertFalse(ecs.template hasComponent<EmptyTag>(entity));
        }
        NATL_REGISTER_TEST(clearEntityComponentsTest);
        constexpr static void cloneEntityIndependenceTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id source = ecs.createEntity();
            ecs.template addComponent<C1>(source, natl::Size(1));
            ecs.template addComponent<C2>(source, natl::Size(2));
            ecs.template addComponent<C3>(source, natl::Size(3));
            ecs.template addComponent<OverAlignedValue>(source, natl::Size(4));
            ecs.template addComponent<EmptyTag>(source);
            entity_id clone = ecs.cloneEntity(source);
            ts.assertEqual(ecs.entityCount(), natl::Size(2));
            ts.assertTrue(ecs.template hasComponent<C1>(clone));
            ts.assertTrue(ecs.template hasComponent<C2>(clone));
            ts.assertTrue(ecs.template hasComponent<C3>(clone));
            ts.assertTrue(ecs.template hasComponent<OverAlignedValue>(clone));
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(clone));
            ts.assertEqual(ecs.template getComponent<C1>(clone)->value, natl::Size(1));
            ts.assertEqual(ecs.template getComponent<C2>(clone)->value, natl::Size(2));
            ts.assertEqual(ecs.template getComponent<C3>(clone)->value, natl::Size(3));
            ts.assertEqual(ecs.template getComponent<OverAlignedValue>(clone)->value, natl::Size(4));
            ecs.template getComponent<C1>(clone)->value = 100;
            ecs.template getComponent<OverAlignedValue>(clone)->value = 100;
            ts.assertEqual(ecs.template getComponent<C1>(source)->value, natl::Size(1));
            ts.assertEqual(ecs.template getComponent<C1>(clone)->value, natl::Size(100));
            ts.assertEqual(ecs.template getComponent<OverAlignedValue>(source)->value, natl::Size(4));
            ts.assertEqual(ecs.template getComponent<OverAlignedValue>(clone)->value, natl::Size(100));
        }
        NATL_REGISTER_TEST(cloneEntityIndependenceTest);
        constexpr static void queryClearAllTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 20;
            natl::Array<entity_id, count> entities {};
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ecs.template addComponent<C1>(entities[i], i);
                if ((i % 2) == 0) {
                    ecs.template addComponent<C2>(entities[i], i);
                    ecs.template addComponent<C3>(entities[i], i + 100);
                    ecs.template addComponent<EmptyTag>(entities[i]);
                }
            }
            natl::Size cleared = ecs.template queryClearAll<euclase::WithComponent<C1>, euclase::WithComponent<C2>>();
            ts.assertEqual(cleared, natl::Size(10));
            ts.assertEqual(ecs.entityCount(), count);
            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 2) == 0) {
                    ts.assertFalse(ecs.template hasComponent<C1>(entities[i]));
                    ts.assertFalse(ecs.template hasComponent<C2>(entities[i]));
                    ts.assertFalse(ecs.template hasComponent<C3>(entities[i]));
                    ts.assertFalse(ecs.template hasComponent<EmptyTag>(entities[i]));
                } else {
                    ts.assertTrue(ecs.template hasComponent<C1>(entities[i]));
                }
            }
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(10));
        }
        NATL_REGISTER_TEST(queryClearAllTest);
        constexpr static void queryDestroyAllSynchronizesRegistryTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 20;
            natl::Array<entity_id, count> entities {};
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ecs.template addComponent<C1>(entities[i], i);
                if ((i % 2) == 0) {
                    ecs.template addComponent<C2>(entities[i], i);
                }
            }
            natl::Size destroyed =
                ecs.template queryDestroyAll<euclase::WithComponent<C1>, euclase::WithComponent<C2>>();
            ts.assertEqual(destroyed, natl::Size(10));
            ts.assertEqual(ecs.entityCount(), natl::Size(10));
            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 2) == 0) {
                } else {
                }
            }
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(10));
        }
        NATL_REGISTER_TEST(queryDestroyAllSynchronizesRegistryTest);
        constexpr static void clearSynchronizesRegistryTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            natl::Array<entity_id, 8> entities {};
            for (natl::Size i = 0; i < natl::Size(8); ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                ts.assertTrue(ecs.template hasComponent<C1>(entities[i]));
            }
            ts.assertEqual(ecs.entityCount(), natl::Size(8));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(8));
            ecs.clear();
            ts.assertEqual(ecs.entityCount(), natl::Size(0));
            for (natl::Size i = 0; i < natl::Size(8); ++i) {
                ts.assertFalse(ecs.template hasComponent<C1>(entities[i]));
            }
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(0));
            const entity_id freshEntity = ecs.createEntity();
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C1>(freshEntity));
            ts.assertTrue(ecs.template addComponent<C1>(freshEntity, natl::Size(1)).hasValue());
            ts.assertTrue(ecs.template hasComponent<C1>(freshEntity));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(1));
        }
        NATL_REGISTER_TEST(clearSynchronizesRegistryTest);
        constexpr static void largeScaleMixedWorkloadTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 4'096;
            natl::Array<entity_id, count> entities {};
            natl::Size expectedC2 = 0;
            natl::Size expectedC3 = 0;
            natl::Size expectedC4 = 0;
            natl::Size expectedTag = 0;
            natl::Size expectedWrite = 0;
            natl::Size expectedDestroy = 0;
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 2) == 0) {
                    ++expectedC2;
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 100).hasValue());
                }
                if ((i % 3) == 0) {
                    ++expectedC3;
                    ts.assertTrue(ecs.template addComponent<C3>(entities[i], i + 200).hasValue());
                }
                if ((i % 5) == 0) {
                    ++expectedC4;
                    ts.assertTrue(ecs.template addComponent<C4>(entities[i], i + 300).hasValue());
                }
                if ((i % 7) == 0) {
                    ++expectedTag;
                    ts.assertTrue(ecs.template addComponent<EmptyTag>(entities[i]).hasValue());
                }
                if (((i % 2) == 0) && ((i % 3) == 0) && ((i % 5) != 0)) {
                    ++expectedWrite;
                }
                if (((i % 7) == 0) && ((i % 5) != 0)) {
                    ++expectedDestroy;
                }
            }
            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), expectedC2);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C3>>()), expectedC3);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C4>>()), expectedC4);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<EmptyTag>>()), expectedTag);
            natl::Size writeCount = ecs.template queryForEach<euclase::WriteComponent<C1>, euclase::WithComponent<C2>,
                euclase::WithComponent<C3>, euclase::WithoutComponent<C4>>(
                [](const entity_id&, C1& c1) noexcept { c1.value += 100; });
            ts.assertEqual(writeCount, expectedWrite);
            natl::Size expectedChecksum = 0;
            for (natl::Size i = 0; i < count; ++i) {
                auto c1 = ecs.template getComponent<C1>(entities[i]);
                ts.assertTrue(c1.hasValue());
                const natl::Bool wasWritten = ((i % 2) == 0) && ((i % 3) == 0) && ((i % 5) != 0);
                const natl::Size expectedValue = wasWritten ? (i + 100) : i;
                ts.assertEqual(c1->value, expectedValue);
                expectedChecksum += expectedValue;
            }
            natl::Size actualChecksum = 0;
            natl::Size checksumCount = ecs.template queryForEach<euclase::ReadComponent<C1>>(
                [&](const entity_id&, const C1& c1) noexcept { actualChecksum += c1.value; });
            ts.assertEqual(checksumCount, count);
            ts.assertEqual(actualChecksum, expectedChecksum);
            natl::Size destroyed = ecs.template queryDestroyAll<euclase::WithComponent<C1>,
                euclase::WithComponent<EmptyTag>, euclase::WithoutComponent<C4>>();
            ts.assertEqual(destroyed, expectedDestroy);
            ts.assertEqual(ecs.entityCount(), count - expectedDestroy);
            for (natl::Size i = 0; i < count; ++i) {
                const natl::Bool shouldBeDestroyed = ((i % 7) == 0) && ((i % 5) != 0);
                if (shouldBeDestroyed) {
                } else {
                }
            }
            for (natl::Size i = 0; i < expectedDestroy; ++i) {
                entity_id replacement = ecs.createEntity();
                ts.assertFalse(ecs.template hasComponent<C1>(replacement));
                ts.assertFalse(ecs.template hasComponent<C2>(replacement));
                ts.assertFalse(ecs.template hasComponent<C3>(replacement));
                ts.assertFalse(ecs.template hasComponent<C4>(replacement));
                ts.assertFalse(ecs.template hasComponent<EmptyTag>(replacement));
                ts.assertTrue(ecs.template addComponent<C1>(replacement, natl::Size(100) + i).hasValue());
            }
            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertTrue(ecs.template queryNone<euclase::WithComponent<UnusedValue>>());
        }
        NATL_REGISTER_TEST(largeScaleMixedWorkloadTest);
        constexpr static void adversarialComponentTransitionMatrixTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size cycles = 8;
            constexpr natl::Size masksPerCycle = 64;
            entity_id entity = ecs.createEntity();
            for (natl::Size cycle = 0; cycle < cycles; ++cycle) {
                natl::Size previousMask = 0;
                natl::Size expectedC1 = 0;
                natl::Size expectedC2 = 0;
                natl::Size expectedC3 = 0;
                natl::Size expectedC4 = 0;
                natl::Size expectedOverAligned = 0;
                for (natl::Size step = 0; step < masksPerCycle; ++step) {
                    const natl::Size mask = step ^ (step >> 1);
                    const natl::Size changed = mask ^ previousMask;
                    const natl::Size marker = (cycle * 10'000) + (step * 100);
                    if ((changed & natl::Size(1)) != 0) {
                        if ((mask & natl::Size(1)) != 0) {
                            expectedC1 = marker + 1;
                            ts.assertTrue(ecs.template addComponent<C1>(entity, expectedC1).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<C1>(entity));
                        }
                    }
                    if ((changed & natl::Size(2)) != 0) {
                        if ((mask & natl::Size(2)) != 0) {
                            expectedC2 = marker + 2;
                            ts.assertTrue(ecs.template addComponent<C2>(entity, expectedC2).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<C2>(entity));
                        }
                    }
                    if ((changed & natl::Size(4)) != 0) {
                        if ((mask & natl::Size(4)) != 0) {
                            expectedC3 = marker + 3;
                            ts.assertTrue(ecs.template addComponent<C3>(entity, expectedC3).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<C3>(entity));
                        }
                    }
                    if ((changed & natl::Size(8)) != 0) {
                        if ((mask & natl::Size(8)) != 0) {
                            expectedC4 = marker + 4;
                            ts.assertTrue(ecs.template addComponent<C4>(entity, expectedC4).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<C4>(entity));
                        }
                    }
                    if ((changed & natl::Size(16)) != 0) {
                        if ((mask & natl::Size(16)) != 0) {
                            ts.assertTrue(ecs.template addComponent<EmptyTag>(entity).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<EmptyTag>(entity));
                        }
                    }
                    if ((changed & natl::Size(32)) != 0) {
                        if ((mask & natl::Size(32)) != 0) {
                            expectedOverAligned = marker + 6;
                            ts.assertTrue(
                                ecs.template addComponent<OverAlignedValue>(entity, expectedOverAligned).hasValue());
                        } else {
                            ts.assertTrue(ecs.template removeComponent<OverAlignedValue>(entity));
                        }
                    }
                    const natl::Bool hasC1 = (mask & natl::Size(1)) != 0;
                    const natl::Bool hasC2 = (mask & natl::Size(2)) != 0;
                    const natl::Bool hasC3 = (mask & natl::Size(4)) != 0;
                    const natl::Bool hasC4 = (mask & natl::Size(8)) != 0;
                    const natl::Bool hasTag = (mask & natl::Size(16)) != 0;
                    const natl::Bool hasOverAligned = (mask & natl::Size(32)) != 0;
                    ts.assertEqual(ecs.template hasComponent<C1>(entity), hasC1);
                    ts.assertEqual(ecs.template hasComponent<C2>(entity), hasC2);
                    ts.assertEqual(ecs.template hasComponent<C3>(entity), hasC3);
                    ts.assertEqual(ecs.template hasComponent<C4>(entity), hasC4);
                    ts.assertEqual(ecs.template hasComponent<EmptyTag>(entity), hasTag);
                    ts.assertEqual(ecs.template hasComponent<OverAlignedValue>(entity), hasOverAligned);
                    if (hasC1) {
                        auto c1 = ecs.template getComponent<C1>(entity);
                        ts.assertTrue(c1.hasValue());
                        ts.assertEqual(c1->value, expectedC1);
                        expectedC1 = marker + 100;
                        c1->value = expectedC1;
                    } else {
                        ts.assertFalse(ecs.template getComponent<C1>(entity).hasValue());
                    }
                    if (hasC2) {
                        auto c2 = ecs.template getComponent<C2>(entity);
                        ts.assertTrue(c2.hasValue());
                        ts.assertEqual(c2->value, expectedC2);
                        expectedC2 = marker + 200;
                        c2->value = expectedC2;
                    } else {
                        ts.assertFalse(ecs.template getComponent<C2>(entity).hasValue());
                    }
                    if (hasC3) {
                        auto c3 = ecs.template getComponent<C3>(entity);
                        ts.assertTrue(c3.hasValue());
                        ts.assertEqual(c3->value, expectedC3);
                        expectedC3 = marker + 300;
                        c3->value = expectedC3;
                    } else {
                        ts.assertFalse(ecs.template getComponent<C3>(entity).hasValue());
                    }
                    if (hasC4) {
                        auto c4 = ecs.template getComponent<C4>(entity);
                        ts.assertTrue(c4.hasValue());
                        ts.assertEqual(c4->value, expectedC4);
                        expectedC4 = marker + 400;
                        c4->value = expectedC4;
                    } else {
                        ts.assertFalse(ecs.template getComponent<C4>(entity).hasValue());
                    }
                    if (hasOverAligned) {
                        auto overAligned = ecs.template getComponent<OverAlignedValue>(entity);
                        ts.assertTrue(overAligned.hasValue());
                        ts.assertEqual(overAligned->value, expectedOverAligned);
                        expectedOverAligned = marker + 500;
                        overAligned->value = expectedOverAligned;
                    } else {
                        ts.assertFalse(ecs.template getComponent<OverAlignedValue>(entity).hasValue());
                    }
                    const natl::Bool expectedMatch = hasC1 && hasC2 && !hasC3;
                    ts.assertEqual((ecs.template queryMatch<euclase::WithComponent<C1>, euclase::WithComponent<C2>,
                                       euclase::WithoutComponent<C3>>(entity)),
                        expectedMatch);
                    ts.assertEqual((ecs.template queryCount<euclase::WithComponent<OverAlignedValue>>()),
                        hasOverAligned ? natl::Size(1) : natl::Size(0));
                    previousMask = mask;
                }
                entity_id staleEntity = entity;
                ts.assertTrue(ecs.destroyEntity(staleEntity));
                ts.assertEqual(ecs.entityCount(), natl::Size(0));
                entity_id entity = ecs.createEntity();
                ts.assertFalse(ecs.template hasComponent<C1>(entity));
                ts.assertFalse(ecs.template hasComponent<C2>(entity));
                ts.assertFalse(ecs.template hasComponent<C3>(entity));
                ts.assertFalse(ecs.template hasComponent<C4>(entity));
                ts.assertFalse(ecs.template hasComponent<EmptyTag>(entity));
                ts.assertFalse(ecs.template hasComponent<OverAlignedValue>(entity));
            }
        }
        NATL_REGISTER_TEST(adversarialComponentTransitionMatrixTest);
        constexpr static void clearEntityAndRebuildTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(entity, natl::Size(1)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(entity, natl::Size(2)).hasValue());
            ts.assertTrue(ecs.template addComponent<C3>(entity, natl::Size(3)).hasValue());
            ts.assertTrue(ecs.template addComponent<EmptyTag>(entity).hasValue());
            ts.assertTrue(ecs.clearEntity(entity));
            ts.assertFalse(ecs.template hasComponent<C1>(entity));
            ts.assertFalse(ecs.template hasComponent<C2>(entity));
            ts.assertFalse(ecs.template hasComponent<C3>(entity));
            ts.assertFalse(ecs.template hasComponent<EmptyTag>(entity));
            ts.assertTrue(ecs.template addComponent<C4>(entity, natl::Size(4)).hasValue());
            ts.assertTrue(ecs.template addComponent<OverAlignedValue>(entity, natl::Size(5)).hasValue());
            ts.assertEqual(ecs.template getComponent<C4>(entity)->value, natl::Size(4));
            ts.assertEqual(ecs.template getComponent<OverAlignedValue>(entity)->value, natl::Size(5));
            ts.assertEqual(ecs.entityCount(), natl::Size(1));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), natl::Size(1));
        }
        NATL_REGISTER_TEST(clearEntityAndRebuildTest);
        constexpr static void optionalQueryTracksRemovalsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 256;
            natl::Array<entity_id, count> entities {};
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 2) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i * 10).hasValue());
                }
            }
            for (natl::Size i = 0; i < count; i += 4) {
                ts.assertTrue(ecs.template removeComponent<C2>(entities[i]));
            }

            natl::Size visited = 0;
            natl::Size present = 0;
            natl::Size queryCount = ecs.template queryForEach<euclase::ReadComponent<C1>, euclase::OptionComponent<C2>>(
                [&](const entity_id&, const C1& c1, natl::OptionPtr<C2> c2) noexcept {
                    ++visited;
                    const natl::Bool shouldHaveC2 = ((c1.value % 2) == 0) && ((c1.value % 4) != 0);
                    const natl::Bool hasC2 = c2 ? true : false;
                    ts.assertEqual(hasC2, shouldHaveC2);
                    if (c2) {
                        ++present;
                        ts.assertEqual(c2->value, c1.value * 10);
                    }
                });
            ts.assertEqual(queryCount, count);
            ts.assertEqual(visited, count);
            ts.assertEqual(present, natl::Size(64));
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), natl::Size(64));
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(optionalQueryTracksRemovalsTest);
        constexpr static void structuralChangesKeepQueriesSynchronizedTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 384;
            natl::Array<entity_id, count> entities {};
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 2) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 100).hasValue());
                }
                if ((i % 3) == 0) {
                    ts.assertTrue(ecs.template addComponent<C3>(entities[i], i + 200).hasValue());
                }
            }
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), natl::Size(192));
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C3>>()), natl::Size(128));
            ts.assertEqual(
                (ecs.template queryCount<euclase::WithComponent<C2>, euclase::WithComponent<C3>>()), natl::Size(64));

            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 4) == 0) {
                    ts.assertTrue(ecs.template removeComponent<C2>(entities[i]));
                }
                if ((i % 5) == 0) {
                    ts.assertTrue(ecs.template setComponent<C4>(entities[i], i + 300).hasValue());
                }
                if ((i % 7) == 0) {
                    ts.assertTrue(ecs.template setComponent<EmptyTag>(entities[i]).hasValue());
                }
            }

            natl::Size expectedC2 = 0;
            natl::Size expectedC4 = 0;
            natl::Size expectedTaggedWithoutC3 = 0;
            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 2) == 0 && (i % 4) != 0) {
                    ++expectedC2;
                }
                if ((i % 5) == 0) {
                    ++expectedC4;
                }
                if ((i % 7) == 0 && (i % 3) != 0) {
                    ++expectedTaggedWithoutC3;
                }
            }
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), expectedC2);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C4>>()), expectedC4);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<EmptyTag>, euclase::WithoutComponent<C3>>()),
                expectedTaggedWithoutC3);

            for (natl::Size i = 0; i < count; ++i) {
                ts.assertEqual(ecs.template hasComponent<C2>(entities[i]), ((i % 2) == 0 && (i % 4) != 0));
                ts.assertEqual(ecs.template hasComponent<C4>(entities[i]), (i % 5) == 0);
                ts.assertEqual(ecs.template hasComponent<EmptyTag>(entities[i]), (i % 7) == 0);
            }
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(structuralChangesKeepQueriesSynchronizedTest);
        constexpr static void entityChurnAcrossWavesTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 1'024;
            constexpr natl::Size waves = 8;
            natl::Array<entity_id, count> entities {};
            for (natl::Size wave = 0; wave < waves; ++wave) {
                for (natl::Size i = 0; i < count; ++i) {
                    entities[i] = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entities[i], wave * count + i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entities[i], i).hasValue());
                    }
                }
                ts.assertEqual(ecs.entityCount(), count);
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
                ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), count / 2);
                for (natl::Size i = 0; i < count; ++i) {
                    ts.assertTrue(ecs.destroyEntity(entities[i]));
                }
                ts.assertEqual(ecs.entityCount(), natl::Size(0));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(0));
                ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), natl::Size(0));
            }
            ts.assertTrue(ecs.template queryNone<euclase::WithComponent<C1>>());
        }
        NATL_REGISTER_TEST(entityChurnAcrossWavesTest);
        constexpr static void queryDestroyThenRepopulateTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 600;
            natl::Array<entity_id, count> entities {};
            natl::Size expectedDestroyed = 0;
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 3) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i).hasValue());
                }
                if ((i % 5) == 0) {
                    ts.assertTrue(ecs.template addComponent<C3>(entities[i], i).hasValue());
                }
                if ((i % 3) == 0 && (i % 5) != 0) {
                    ++expectedDestroyed;
                }
            }
            auto destroyed = ecs.template queryDestroyAll<euclase::WithComponent<C2>, euclase::WithoutComponent<C3>>();
            ts.assertEqual(destroyed, expectedDestroyed);
            ts.assertEqual(ecs.entityCount(), count - expectedDestroyed);
            for (natl::Size i = 0; i < expectedDestroyed; ++i) {
                entity_id entity = ecs.createEntity();
                ts.assertFalse(ecs.template hasComponent<C1>(entity));
                ts.assertFalse(ecs.template hasComponent<C2>(entity));
                ts.assertFalse(ecs.template hasComponent<C3>(entity));
                ts.assertTrue(ecs.template addComponent<C1>(entity, natl::Size(100) + i).hasValue());
            }
            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertTrue(ecs.template queryNone<euclase::WithComponent<UnusedValue>>());
        }
        NATL_REGISTER_TEST(queryDestroyThenRepopulateTest);
        constexpr static void largeScaleAddRemoveQueryStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 16'384;
            natl::Array<entity_id, count> entities {};

            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 2) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 100).hasValue());
                }
                if ((i % 3) == 0) {
                    ts.assertTrue(ecs.template addComponent<C3>(entities[i], i + 200).hasValue());
                }
                if ((i % 5) == 0) {
                    ts.assertTrue(ecs.template addComponent<EmptyTag>(entities[i]).hasValue());
                }
            }
            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), natl::Size(8'192));

            natl::Size initialC3 = 0;
            natl::Size initialC2C3 = 0;
            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 3) == 0) {
                    ++initialC3;
                }
                if ((i % 2) == 0 && (i % 3) == 0) {
                    ++initialC2C3;
                }
            }
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C3>>()), initialC3);
            ts.assertEqual(
                (ecs.template queryCount<euclase::WithComponent<C2>, euclase::WithComponent<C3>>()), initialC2C3);

            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 4) == 0) {
                    ts.assertTrue(ecs.template removeComponent<C2>(entities[i]));
                }
                if ((i % 9) == 0) {
                    ts.assertTrue(ecs.template removeComponent<C3>(entities[i]));
                }
                if ((i % 7) == 0) {
                    ts.assertTrue(ecs.template addComponent<C4>(entities[i], i + 300).hasValue());
                }
            }

            natl::Size expectedC2 = 0;
            natl::Size expectedC3 = 0;
            natl::Size expectedC4 = 0;
            natl::Size expectedWrite = 0;
            for (natl::Size i = 0; i < count; ++i) {
                const natl::Bool hasC2 = ((i % 2) == 0) && ((i % 4) != 0);
                const natl::Bool hasC3 = ((i % 3) == 0) && ((i % 9) != 0);
                const natl::Bool hasC4 = (i % 7) == 0;
                const natl::Bool hasTag = (i % 5) == 0;
                if (hasC2) {
                    ++expectedC2;
                }
                if (hasC3) {
                    ++expectedC3;
                }
                if (hasC4) {
                    ++expectedC4;
                }
                if (hasC2 && hasC3 && !hasTag) {
                    ++expectedWrite;
                }
            }
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), expectedC2);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C3>>()), expectedC3);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C4>>()), expectedC4);

            natl::Size written = ecs.template queryForEach<euclase::WriteComponent<C1>, euclase::WithComponent<C2>,
                euclase::WithComponent<C3>, euclase::WithoutComponent<EmptyTag>>(
                [](const entity_id&, C1& c1) noexcept { c1.value += 100; });
            ts.assertEqual(written, expectedWrite);

            for (natl::Size i = 0; i < count; ++i) {
                const natl::Bool hasC2 = ((i % 2) == 0) && ((i % 4) != 0);
                const natl::Bool hasC3 = ((i % 3) == 0) && ((i % 9) != 0);
                const natl::Bool hasC4 = (i % 7) == 0;
                const natl::Bool hasTag = (i % 5) == 0;
                const natl::Bool wasWritten = hasC2 && hasC3 && !hasTag;
                ts.assertEqual(ecs.template hasComponent<C2>(entities[i]), hasC2);
                ts.assertEqual(ecs.template hasComponent<C3>(entities[i]), hasC3);
                ts.assertEqual(ecs.template hasComponent<C4>(entities[i]), hasC4);
                ts.assertEqual(ecs.template hasComponent<EmptyTag>(entities[i]), hasTag);
                ts.assertEqual(ecs.template getComponent<C1>(entities[i])->value, i + (wasWritten ? 100 : 0));
            }

            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 8) == 0 && !ecs.template hasComponent<C2>(entities[i])) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 400).hasValue());
                }
                if ((i % 11) == 0 && ecs.template hasComponent<C4>(entities[i])) {
                    ts.assertTrue(ecs.template removeComponent<C4>(entities[i]));
                }
            }

            natl::Size finalC2 = 0;
            natl::Size finalC4 = 0;
            natl::Size finalComplex = 0;
            for (natl::Size i = 0; i < count; ++i) {
                natl::Bool hasC2 = ((i % 2) == 0) && ((i % 4) != 0);
                if ((i % 8) == 0 && !hasC2) {
                    hasC2 = true;
                }
                const natl::Bool hasC3 = ((i % 3) == 0) && ((i % 9) != 0);
                const natl::Bool hasC4 = (i % 7) == 0 && (i % 11) != 0;
                if (hasC2) {
                    ++finalC2;
                }
                if (hasC4) {
                    ++finalC4;
                }
                if (hasC2 && hasC3 && hasC4) {
                    ++finalComplex;
                }
            }
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>>()), finalC2);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C4>>()), finalC4);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C2>, euclase::WithComponent<C3>,
                               euclase::WithComponent<C4>>()),
                finalComplex);
            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
        }
        NATL_REGISTER_TEST(largeScaleAddRemoveQueryStressTest);
        constexpr static void takeAndUpdateComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();

            auto emptyTake = ecs.template takeComponent<C1>(entity);
            ts.assertFalse(emptyTake.hasValue());

            auto missingUpdate = ecs.template updateComponent<C1>(entity, [](C1& c1) noexcept { c1.value += 100; });
            ts.assertFalse(missingUpdate.hasValue());

            auto updateOrAdd =
                ecs.template updateOrAddComponent<C1>(entity, [](C1& c1) noexcept { c1.value += 100; }, natl::Size(10));
            ts.assertTrue(updateOrAdd.hasValue());
            ts.assertEqual(updateOrAdd->value, natl::Size(10));

            auto updateExisting =
                ecs.template updateOrAddComponent<C1>(entity, [](C1& c1) noexcept { c1.value += 5; }, natl::Size(999));
            ts.assertTrue(updateExisting.hasValue());
            ts.assertEqual(updateExisting->value, natl::Size(15));

            auto updateOrSetExisting =
                ecs.template updateOrSetComponent<C1>(entity, [](C1& c1) noexcept { c1.value *= 2; }, natl::Size(999));
            ts.assertTrue(updateOrSetExisting.hasValue());
            ts.assertEqual(updateOrSetExisting->value, natl::Size(30));

            auto taken = ecs.template takeComponent<C1>(entity);
            ts.assertTrue(taken.hasValue());
            ts.assertEqual(taken.value().value, natl::Size(30));
            ts.assertFalse(ecs.template hasComponent<C1>(entity));

            auto updateOrSetNew =
                ecs.template updateOrSetComponent<C1>(entity, [](C1& c1) noexcept { c1.value += 100; }, natl::Size(7));
            ts.assertTrue(updateOrSetNew.hasValue());
            ts.assertEqual(updateOrSetNew->value, natl::Size(7));

            auto updated = ecs.template updateComponent<C1>(entity, [](C1& c1) noexcept { c1.value += 1; });
            ts.assertTrue(updated.hasValue());
            ts.assertEqual(updated->value, natl::Size(8));

            auto batchResult = ecs.applyOperations(entity, euclase::update<C1>([](C1& c1) noexcept { c1.value += 2; }),
                euclase::updateOrAdd<C2>([](C2& c2) noexcept { c2.value += 100; }, natl::Size(20)),
                euclase::updateOrSet<C3>([](C3& c3) noexcept { c3.value += 100; }, natl::Size(30)));
            ts.assertTrue(batchResult.template get<0>().hasValue());
            ts.assertTrue(batchResult.template get<1>().hasValue());
            ts.assertTrue(batchResult.template get<2>().hasValue());
            ts.assertEqual(batchResult.template get<0>()->value, natl::Size(10));
            ts.assertEqual(batchResult.template get<1>()->value, natl::Size(20));
            ts.assertEqual(batchResult.template get<2>()->value, natl::Size(30));
        }
        NATL_REGISTER_TEST(takeAndUpdateComponentOperationsTest);
        constexpr static void swapComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            entity_id c = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C1>(a, natl::Size(1)).hasValue());
            ts.assertTrue(ecs.template addComponent<C1>(b, natl::Size(2)).hasValue());

            auto swapped = ecs.template swapComponent<C1>(a, b);
            ts.assertTrue(swapped.template get<0>().hasValue());
            ts.assertTrue(swapped.template get<1>().hasValue());
            ts.assertEqual(swapped.template get<0>()->value, natl::Size(2));
            ts.assertEqual(swapped.template get<1>()->value, natl::Size(1));
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(2));
            ts.assertEqual(ecs.template getComponent<C1>(b)->value, natl::Size(1));

            auto existingSwap = ecs.template swapExistingComponent<C1>(a, b);
            ts.assertTrue(existingSwap.template get<0>().hasValue());
            ts.assertTrue(existingSwap.template get<1>().hasValue());
            ts.assertEqual(existingSwap.template get<0>()->value, natl::Size(1));
            ts.assertEqual(existingSwap.template get<1>()->value, natl::Size(2));

            ts.assertTrue(ecs.template removeComponent<C1>(b));
            auto failedExistingSwap = ecs.template swapExistingComponent<C1>(a, b);
            ts.assertTrue(failedExistingSwap.template get<0>().hasValue());
            ts.assertFalse(failedExistingSwap.template get<1>().hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C1>(b));

            auto oneSidedSwap = ecs.template swapComponent<C1>(a, b);
            ts.assertFalse(oneSidedSwap.template get<0>().hasValue());
            ts.assertTrue(oneSidedSwap.template get<1>().hasValue());
            ts.assertFalse(ecs.template hasComponent<C1>(a));
            ts.assertEqual(ecs.template getComponent<C1>(b)->value, natl::Size(1));

            auto ensuredSwap = ecs.template swapEnsureComponent<C1>(a, b, natl::Size(99));
            ts.assertTrue(ensuredSwap.template get<0>().hasValue());
            ts.assertTrue(ensuredSwap.template get<1>().hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(1));
            ts.assertEqual(ecs.template getComponent<C1>(b)->value, natl::Size(99));

            auto ensureBothMissing = ecs.template swapEnsureComponent<C2>(a, c, natl::Size(55));
            ts.assertTrue(ensureBothMissing.template get<0>().hasValue());
            ts.assertTrue(ensureBothMissing.template get<1>().hasValue());
            ts.assertEqual(ecs.template getComponent<C2>(a)->value, natl::Size(55));
            ts.assertEqual(ecs.template getComponent<C2>(c)->value, natl::Size(55));

            auto sameEntitySwap = ecs.template swapComponent<C1>(b, b);
            ts.assertTrue(sameEntitySwap.template get<0>().hasValue());
            ts.assertTrue(sameEntitySwap.template get<1>().hasValue());
            ts.assertEqual(sameEntitySwap.template get<0>()->value, natl::Size(99));
            ts.assertEqual(sameEntitySwap.template get<1>()->value, natl::Size(99));

            ts.assertTrue(ecs.template addComponent<EmptyTag>(a).hasValue());
            auto tagSwap = ecs.template swapComponent<EmptyTag>(a, c);
            ts.assertFalse(tagSwap.template get<0>().hasValue());
            ts.assertTrue(tagSwap.template get<1>().hasValue());
            ts.assertFalse(ecs.template hasComponent<EmptyTag>(a));
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(c));
        }
        NATL_REGISTER_TEST(swapComponentOperationsTest);
        constexpr static void moveComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id dst = ecs.createEntity();
            entity_id src = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(10)).hasValue());
            auto moveAdded = ecs.template moveAddComponent<C1>(dst, src);
            ts.assertTrue(moveAdded.hasValue());
            ts.assertEqual(moveAdded->value, natl::Size(10));
            ts.assertFalse(ecs.template hasComponent<C1>(src));

            ts.assertTrue(ecs.template setComponent<C1>(dst, natl::Size(20)).hasValue());
            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(30)).hasValue());
            auto failedAdd = ecs.template moveAddComponent<C1>(dst, src);
            ts.assertFalse(failedAdd.hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(dst)->value, natl::Size(20));
            ts.assertEqual(ecs.template getComponent<C1>(src)->value, natl::Size(30));

            auto moveReplaced = ecs.template moveReplaceComponent<C1>(dst, src);
            ts.assertTrue(moveReplaced.hasValue());
            ts.assertEqual(moveReplaced->value, natl::Size(30));
            ts.assertFalse(ecs.template hasComponent<C1>(src));

            ts.assertTrue(ecs.template removeComponent<C1>(dst));
            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(40)).hasValue());
            auto failedReplace = ecs.template moveReplaceComponent<C1>(dst, src);
            ts.assertFalse(failedReplace.hasValue());
            ts.assertFalse(ecs.template hasComponent<C1>(dst));
            ts.assertEqual(ecs.template getComponent<C1>(src)->value, natl::Size(40));

            auto moveSetNew = ecs.template moveSetComponent<C1>(dst, src);
            ts.assertTrue(moveSetNew.hasValue());
            ts.assertEqual(moveSetNew->value, natl::Size(40));
            ts.assertFalse(ecs.template hasComponent<C1>(src));

            ts.assertTrue(ecs.template setComponent<C1>(dst, natl::Size(50)).hasValue());
            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(60)).hasValue());
            auto moveSetExisting = ecs.template moveSetComponent<C1>(dst, src);
            ts.assertTrue(moveSetExisting.hasValue());
            ts.assertEqual(moveSetExisting->value, natl::Size(60));
            ts.assertFalse(ecs.template hasComponent<C1>(src));

            ts.assertTrue(ecs.template removeComponent<C1>(dst));
            auto fallbackAdd = ecs.template moveOrAddComponent<C1>(dst, src, natl::Size(70));
            ts.assertTrue(fallbackAdd.hasValue());
            ts.assertEqual(fallbackAdd->value, natl::Size(70));

            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(71)).hasValue());
            auto failedFallbackAdd = ecs.template moveOrAddComponent<C1>(dst, src, natl::Size(72));
            ts.assertFalse(failedFallbackAdd.hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(src)->value, natl::Size(71));

            ts.assertTrue(ecs.template removeComponent<C1>(src));
            auto fallbackReplace = ecs.template moveOrReplaceComponent<C1>(dst, src, natl::Size(80));
            ts.assertTrue(fallbackReplace.hasValue());
            ts.assertEqual(fallbackReplace->value, natl::Size(80));

            ts.assertTrue(ecs.template removeComponent<C1>(dst));
            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(81)).hasValue());
            auto failedFallbackReplace = ecs.template moveOrReplaceComponent<C1>(dst, src, natl::Size(82));
            ts.assertFalse(failedFallbackReplace.hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(src)->value, natl::Size(81));

            ts.assertTrue(ecs.template removeComponent<C1>(src));
            auto fallbackSet = ecs.template moveOrSetComponent<C1>(dst, src, natl::Size(90));
            ts.assertTrue(fallbackSet.hasValue());
            ts.assertEqual(fallbackSet->value, natl::Size(90));

            ts.assertTrue(ecs.template addComponent<C1>(src, natl::Size(91)).hasValue());
            auto movedOrSet = ecs.template moveOrSetComponent<C1>(dst, src, natl::Size(92));
            ts.assertTrue(movedOrSet.hasValue());
            ts.assertEqual(movedOrSet->value, natl::Size(91));
            ts.assertFalse(ecs.template hasComponent<C1>(src));

            ts.assertTrue(ecs.template addComponent<EmptyTag>(src).hasValue());
            auto movedTag = ecs.template moveAddComponent<EmptyTag>(dst, src);
            ts.assertTrue(movedTag.hasValue());
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(dst));
            ts.assertFalse(ecs.template hasComponent<EmptyTag>(src));
        }
        NATL_REGISTER_TEST(moveComponentOperationsTest);
        constexpr static void cloneComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id dst = ecs.createEntity();
            entity_id src = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C2>(src, natl::Size(10)).hasValue());
            auto cloneAdded = ecs.template cloneAddComponent<C2>(dst, src);
            ts.assertTrue(cloneAdded.hasValue());
            ts.assertEqual(cloneAdded->value, natl::Size(10));
            ts.assertEqual(ecs.template getComponent<C2>(src)->value, natl::Size(10));

            ts.assertTrue(ecs.template setComponent<C2>(src, natl::Size(20)).hasValue());
            auto failedAdd = ecs.template cloneAddComponent<C2>(dst, src);
            ts.assertFalse(failedAdd.hasValue());
            ts.assertEqual(ecs.template getComponent<C2>(dst)->value, natl::Size(10));

            auto cloneReplaced = ecs.template cloneReplaceComponent<C2>(dst, src);
            ts.assertTrue(cloneReplaced.hasValue());
            ts.assertEqual(cloneReplaced->value, natl::Size(20));
            ts.assertEqual(ecs.template getComponent<C2>(src)->value, natl::Size(20));

            ts.assertTrue(ecs.template removeComponent<C2>(dst));
            auto failedReplace = ecs.template cloneReplaceComponent<C2>(dst, src);
            ts.assertFalse(failedReplace.hasValue());
            ts.assertEqual(ecs.template getComponent<C2>(src)->value, natl::Size(20));

            auto cloneSetNew = ecs.template cloneSetComponent<C2>(dst, src);
            ts.assertTrue(cloneSetNew.hasValue());
            ts.assertEqual(cloneSetNew->value, natl::Size(20));

            ts.assertTrue(ecs.template setComponent<C2>(src, natl::Size(30)).hasValue());
            auto cloneSetExisting = ecs.template cloneSetComponent<C2>(dst, src);
            ts.assertTrue(cloneSetExisting.hasValue());
            ts.assertEqual(cloneSetExisting->value, natl::Size(30));
            ts.assertEqual(ecs.template getComponent<C2>(src)->value, natl::Size(30));

            ts.assertTrue(ecs.template removeComponent<C2>(dst));
            ts.assertTrue(ecs.template removeComponent<C2>(src));
            auto fallbackAdd = ecs.template cloneOrAddComponent<C2>(dst, src, natl::Size(40));
            ts.assertTrue(fallbackAdd.hasValue());
            ts.assertEqual(fallbackAdd->value, natl::Size(40));

            auto failedFallbackAdd = ecs.template cloneOrAddComponent<C2>(dst, src, natl::Size(41));
            ts.assertFalse(failedFallbackAdd.hasValue());

            auto fallbackReplace = ecs.template cloneOrReplaceComponent<C2>(dst, src, natl::Size(50));
            ts.assertTrue(fallbackReplace.hasValue());
            ts.assertEqual(fallbackReplace->value, natl::Size(50));

            ts.assertTrue(ecs.template removeComponent<C2>(dst));
            auto failedFallbackReplace = ecs.template cloneOrReplaceComponent<C2>(dst, src, natl::Size(51));
            ts.assertFalse(failedFallbackReplace.hasValue());

            auto fallbackSet = ecs.template cloneOrSetComponent<C2>(dst, src, natl::Size(60));
            ts.assertTrue(fallbackSet.hasValue());
            ts.assertEqual(fallbackSet->value, natl::Size(60));

            ts.assertTrue(ecs.template setComponent<C2>(src, natl::Size(70)).hasValue());
            auto clonedOrSet = ecs.template cloneOrSetComponent<C2>(dst, src, natl::Size(71));
            ts.assertTrue(clonedOrSet.hasValue());
            ts.assertEqual(clonedOrSet->value, natl::Size(70));
            ts.assertEqual(ecs.template getComponent<C2>(src)->value, natl::Size(70));

            ts.assertTrue(ecs.template addComponent<EmptyTag>(src).hasValue());
            auto clonedTag = ecs.template cloneAddComponent<EmptyTag>(dst, src);
            ts.assertTrue(clonedTag.hasValue());
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(dst));
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(src));

            ts.assertTrue(ecs.template setComponent<OverAlignedValue>(src, natl::Size(123)).hasValue());
            auto clonedAligned = ecs.template cloneSetComponent<OverAlignedValue>(dst, src);
            ts.assertTrue(clonedAligned.hasValue());
            ts.assertEqual(clonedAligned->value, natl::Size(123));
            ts.assertEqual(ecs.template getComponent<OverAlignedValue>(src)->value, natl::Size(123));
        }
        NATL_REGISTER_TEST(cloneComponentOperationsTest);
        constexpr static void batchedCrossEntityOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id dst = ecs.createEntity();
            entity_id moveSrc = ecs.createEntity();
            entity_id cloneSrc = ecs.createEntity();
            entity_id swapEntity = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C1>(moveSrc, natl::Size(11)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(cloneSrc, natl::Size(22)).hasValue());
            ts.assertTrue(ecs.template addComponent<C3>(dst, natl::Size(3)).hasValue());
            ts.assertTrue(ecs.template addComponent<C3>(swapEntity, natl::Size(33)).hasValue());

            auto result = ecs.applyOperations(dst, euclase::moveAdd<C1>(moveSrc), euclase::cloneSet<C2>(cloneSrc),
                euclase::swap<C3>(swapEntity), euclase::set<C4>(natl::Size(44)), euclase::add<EmptyTag>());

            ts.assertTrue(result.template get<0>().hasValue());
            ts.assertTrue(result.template get<1>().hasValue());
            ts.assertTrue(result.template get<2>().template get<0>().hasValue());
            ts.assertTrue(result.template get<2>().template get<1>().hasValue());
            ts.assertTrue(result.template get<3>().hasValue());
            ts.assertTrue(result.template get<4>().hasValue());

            ts.assertEqual(ecs.template getComponent<C1>(dst)->value, natl::Size(11));
            ts.assertFalse(ecs.template hasComponent<C1>(moveSrc));
            ts.assertEqual(ecs.template getComponent<C2>(dst)->value, natl::Size(22));
            ts.assertEqual(ecs.template getComponent<C2>(cloneSrc)->value, natl::Size(22));
            ts.assertEqual(ecs.template getComponent<C3>(dst)->value, natl::Size(33));
            ts.assertEqual(ecs.template getComponent<C3>(swapEntity)->value, natl::Size(3));
            ts.assertEqual(ecs.template getComponent<C4>(dst)->value, natl::Size(44));
            ts.assertTrue(ecs.template hasComponent<EmptyTag>(dst));

            entity_id combinedSrc = ecs.createEntity();
            entity_id combinedDst = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(combinedSrc, natl::Size(101)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(combinedSrc, natl::Size(202)).hasValue());

            auto combined =
                ecs.applyOperations(combinedDst, euclase::moveAdd<C1>(combinedSrc), euclase::cloneAdd<C2>(combinedSrc));
            ts.assertTrue(combined.template get<0>().hasValue());
            ts.assertTrue(combined.template get<1>().hasValue());
            ts.assertEqual(ecs.template getComponent<C1>(combinedDst)->value, natl::Size(101));
            ts.assertEqual(ecs.template getComponent<C2>(combinedDst)->value, natl::Size(202));
            ts.assertFalse(ecs.template hasComponent<C1>(combinedSrc));
            ts.assertEqual(ecs.template getComponent<C2>(combinedSrc)->value, natl::Size(202));
        }
        NATL_REGISTER_TEST(batchedCrossEntityOperationsTest);
        constexpr static void unregisteredNewComponentOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();

            ts.assertFalse(ecs.template takeComponent<NeverRegisteredValue>(a).hasValue());
            ts.assertFalse(
                ecs.template updateComponent<NeverRegisteredValue>(
                       a, [](NeverRegisteredValue& value) noexcept { value.value += 1; })
                    .hasValue());
            ts.assertFalse(
                ecs.template updateOrAddComponent<NeverRegisteredValue>(
                       a, [](NeverRegisteredValue& value) noexcept { value.value += 1; }, natl::Size(1))
                    .hasValue());
            ts.assertFalse(
                ecs.template updateOrSetComponent<NeverRegisteredValue>(
                       a, [](NeverRegisteredValue& value) noexcept { value.value += 1; }, natl::Size(1))
                    .hasValue());

            auto swapResult = ecs.template swapComponent<NeverRegisteredValue>(a, b);
            ts.assertFalse(swapResult.template get<0>().hasValue());
            ts.assertFalse(swapResult.template get<1>().hasValue());

            auto ensureResult = ecs.template swapEnsureComponent<NeverRegisteredValue>(a, b, natl::Size(1));
            ts.assertFalse(ensureResult.template get<0>().hasValue());
            ts.assertFalse(ensureResult.template get<1>().hasValue());

            ts.assertFalse(ecs.template moveSetComponent<NeverRegisteredValue>(a, b).hasValue());
            ts.assertFalse(ecs.template moveOrSetComponent<NeverRegisteredValue>(a, b, natl::Size(1)).hasValue());
            ts.assertFalse(ecs.template cloneSetComponent<NeverRegisteredValue>(a, b).hasValue());
            ts.assertFalse(ecs.template cloneOrSetComponent<NeverRegisteredValue>(a, b, natl::Size(1)).hasValue());
        }
        NATL_REGISTER_TEST(unregisteredNewComponentOperationsTest);
        constexpr static void cachedComponentHelpersTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id entity = ecs.createEntity();
            entity_id other = ecs.createEntity();

            auto addCache = ecs.makeApplyOpsCache(euclase::add<C1>(natl::Size(1)));
            ts.assertTrue(ecs.template cacheAddComponent<C1>(addCache, entity, natl::Size(1)).hasValue());

            auto setCache = ecs.makeApplyOpsCache(euclase::set<C1>(natl::Size(2)));
            ts.assertEqual(ecs.template cacheSetComponent<C1>(setCache, entity, natl::Size(2))->value, natl::Size(2));

            auto replaceCache = ecs.makeApplyOpsCache(euclase::replace<C1>(natl::Size(3)));
            ts.assertEqual(
                ecs.template cacheReplaceComponent<C1>(replaceCache, entity, natl::Size(3))->value, natl::Size(3));

            auto getCache = ecs.makeApplyOpsCache(euclase::get<C1>());
            ts.assertEqual(ecs.template cacheGetComponent<C1>(getCache, entity)->value, natl::Size(3));

            auto hasCache = ecs.makeApplyOpsCache(euclase::has<C1>());
            ts.assertTrue(ecs.template cacheHasComponent<C1>(hasCache, entity));

            auto removeCache = ecs.makeApplyOpsCache(euclase::remove<C1>());
            ts.assertTrue(ecs.template cacheRemoveComponent<C1>(removeCache, entity));

            auto getOrAddCache = ecs.makeApplyOpsCache(euclase::getOrAdd<C1>(natl::Size(4)));
            ts.assertEqual(
                ecs.template cacheGetOrAddComponent<C1>(getOrAddCache, entity, natl::Size(4))->value, natl::Size(4));

            auto takeCache = ecs.makeApplyOpsCache(euclase::take<C1>());
            auto taken = ecs.template cacheTakeComponent<C1>(takeCache, entity);
            ts.assertTrue(taken.hasValue());
            ts.assertEqual(taken.value().value, natl::Size(4));

            auto updateFunctor = [](C1& c1) noexcept {
                c1.value += 1;
            };
            ts.assertTrue(ecs.template setComponent<C1>(entity, natl::Size(5)).hasValue());
            auto updateCache = ecs.makeApplyOpsCache(euclase::update<C1>(updateFunctor));
            ts.assertEqual(
                ecs.template cacheUpdateComponent<C1>(updateCache, entity, updateFunctor)->value, natl::Size(6));

            auto updateOrAddFunctor = [](C2& c2) noexcept {
                c2.value += 10;
            };
            auto updateOrAddCache = ecs.makeApplyOpsCache(euclase::updateOrAdd<C2>(updateOrAddFunctor, natl::Size(20)));
            ts.assertEqual(
                ecs.template cacheUpdateOrAddComponent<C2>(updateOrAddCache, entity, updateOrAddFunctor, natl::Size(20))
                    ->value,
                natl::Size(20));

            auto updateOrSetFunctor = [](C3& c3) noexcept {
                c3.value += 10;
            };
            auto updateOrSetCache = ecs.makeApplyOpsCache(euclase::updateOrSet<C3>(updateOrSetFunctor, natl::Size(30)));
            ts.assertEqual(
                ecs.template cacheUpdateOrSetComponent<C3>(updateOrSetCache, entity, updateOrSetFunctor, natl::Size(30))
                    ->value,
                natl::Size(30));

            ts.assertTrue(ecs.template setComponent<C1>(other, natl::Size(100)).hasValue());
            auto swapCache = ecs.makeApplyOpsCache(euclase::swap<C1>(other));
            auto swapped = ecs.template cacheSwapComponent<C1>(swapCache, entity, other);
            ts.assertEqual(swapped.template get<0>()->value, natl::Size(100));
            ts.assertEqual(swapped.template get<1>()->value, natl::Size(6));

            auto swapExistingCache = ecs.makeApplyOpsCache(euclase::swapExisting<C1>(other));
            auto swappedExisting = ecs.template cacheSwapExistingComponent<C1>(swapExistingCache, entity, other);
            ts.assertEqual(swappedExisting.template get<0>()->value, natl::Size(6));
            ts.assertEqual(swappedExisting.template get<1>()->value, natl::Size(100));

            ts.assertFalse(ecs.template removeComponent<C2>(other));
            auto swapEnsureCache = ecs.makeApplyOpsCache(euclase::swapEnsure<C2>(other, natl::Size(200)));
            auto swapEnsured =
                ecs.template cacheSwapEnsureComponent<C2>(swapEnsureCache, entity, other, natl::Size(200));
            ts.assertTrue(swapEnsured.template get<0>().hasValue());
            ts.assertTrue(swapEnsured.template get<1>().hasValue());

            entity_id moveSrc = ecs.createEntity();
            entity_id moveDst = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C1>(moveSrc, natl::Size(301)).hasValue());
            auto moveAddCache = ecs.makeApplyOpsCache(euclase::moveAdd<C1>(moveSrc));
            ts.assertEqual(
                ecs.template cacheMoveAddComponent<C1>(moveAddCache, moveDst, moveSrc)->value, natl::Size(301));

            ts.assertTrue(ecs.template setComponent<C1>(moveSrc, natl::Size(302)).hasValue());
            auto moveReplaceCache = ecs.makeApplyOpsCache(euclase::moveReplace<C1>(moveSrc));
            ts.assertEqual(
                ecs.template cacheMoveReplaceComponent<C1>(moveReplaceCache, moveDst, moveSrc)->value, natl::Size(302));

            ts.assertTrue(ecs.template setComponent<C1>(moveSrc, natl::Size(303)).hasValue());
            auto moveSetCache = ecs.makeApplyOpsCache(euclase::moveSet<C1>(moveSrc));
            ts.assertEqual(
                ecs.template cacheMoveSetComponent<C1>(moveSetCache, moveDst, moveSrc)->value, natl::Size(303));

            auto moveOrAddCache = ecs.makeApplyOpsCache(euclase::moveOrAdd<C2>(moveSrc, natl::Size(304)));
            ts.assertEqual(
                ecs.template cacheMoveOrAddComponent<C2>(moveOrAddCache, moveDst, moveSrc, natl::Size(304))->value,
                natl::Size(304));

            auto moveOrReplaceCache = ecs.makeApplyOpsCache(euclase::moveOrReplace<C2>(moveSrc, natl::Size(305)));
            ts.assertEqual(
                ecs.template cacheMoveOrReplaceComponent<C2>(moveOrReplaceCache, moveDst, moveSrc, natl::Size(305))
                    ->value,
                natl::Size(305));

            auto moveOrSetCache = ecs.makeApplyOpsCache(euclase::moveOrSet<C3>(moveSrc, natl::Size(306)));
            ts.assertEqual(
                ecs.template cacheMoveOrSetComponent<C3>(moveOrSetCache, moveDst, moveSrc, natl::Size(306))->value,
                natl::Size(306));

            entity_id cloneSrc = ecs.createEntity();
            entity_id cloneDst = ecs.createEntity();

            ts.assertTrue(ecs.template addComponent<C1>(cloneSrc, natl::Size(401)).hasValue());
            auto cloneAddCache = ecs.makeApplyOpsCache(euclase::cloneAdd<C1>(cloneSrc));
            ts.assertEqual(
                ecs.template cacheCloneAddComponent<C1>(cloneAddCache, cloneDst, cloneSrc)->value, natl::Size(401));

            ts.assertTrue(ecs.template setComponent<C1>(cloneSrc, natl::Size(402)).hasValue());
            auto cloneReplaceCache = ecs.makeApplyOpsCache(euclase::cloneReplace<C1>(cloneSrc));
            ts.assertEqual(ecs.template cacheCloneReplaceComponent<C1>(cloneReplaceCache, cloneDst, cloneSrc)->value,
                natl::Size(402));

            ts.assertTrue(ecs.template setComponent<C1>(cloneSrc, natl::Size(403)).hasValue());
            auto cloneSetCache = ecs.makeApplyOpsCache(euclase::cloneSet<C1>(cloneSrc));
            ts.assertEqual(
                ecs.template cacheCloneSetComponent<C1>(cloneSetCache, cloneDst, cloneSrc)->value, natl::Size(403));

            auto cloneOrAddCache = ecs.makeApplyOpsCache(euclase::cloneOrAdd<C2>(cloneSrc, natl::Size(404)));
            ts.assertEqual(
                ecs.template cacheCloneOrAddComponent<C2>(cloneOrAddCache, cloneDst, cloneSrc, natl::Size(404))->value,
                natl::Size(404));

            auto cloneOrReplaceCache = ecs.makeApplyOpsCache(euclase::cloneOrReplace<C2>(cloneSrc, natl::Size(405)));
            ts.assertEqual(
                ecs.template cacheCloneOrReplaceComponent<C2>(cloneOrReplaceCache, cloneDst, cloneSrc, natl::Size(405))
                    ->value,
                natl::Size(405));

            auto cloneOrSetCache = ecs.makeApplyOpsCache(euclase::cloneOrSet<C3>(cloneSrc, natl::Size(406)));
            ts.assertEqual(
                ecs.template cacheCloneOrSetComponent<C3>(cloneOrSetCache, cloneDst, cloneSrc, natl::Size(406))->value,
                natl::Size(406));

            auto batchCache =
                ecs.makeApplyOpsCache(euclase::set<C1>(natl::Size(500)), euclase::set<C4>(natl::Size(504)));
            auto batchResult = ecs.cacheApplyOperations(
                batchCache, entity, euclase::set<C1>(natl::Size(500)), euclase::set<C4>(natl::Size(504)));
            ts.assertEqual(batchResult.template get<0>()->value, natl::Size(500));
            ts.assertEqual(batchResult.template get<1>()->value, natl::Size(504));

            auto explicitCache = ecs.template makeApplyOpsCache<euclase::HasComponent<C4>>();
            ts.assertTrue(ecs.template cacheHasComponent<C4>(explicitCache, entity));
        }
        NATL_REGISTER_TEST(cachedComponentHelpersTest);
        constexpr static void entityTransferOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            ecs.reserveEntities(natl::Size(128));
            ecs.template reserveComponent<C1>(natl::Size(128));
            ecs.template reserveComponent<NeverRegisteredValue>(natl::Size(128));
            auto& module = ecs.module();
            (void) module;

            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(a, natl::Size(1)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(b, natl::Size(2)).hasValue());
            ts.assertTrue(ecs.swapEntity(a, b));
            ts.assertFalse(ecs.template hasComponent<C1>(a));
            ts.assertEqual(ecs.template getComponent<C2>(a)->value, natl::Size(2));
            ts.assertEqual(ecs.template getComponent<C1>(b)->value, natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C2>(b));

            entity_id moveSrc = ecs.createEntity();
            entity_id moveDst = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(moveSrc, natl::Size(10)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(moveSrc, natl::Size(20)).hasValue());
            ts.assertTrue(ecs.template addComponent<C3>(moveDst, natl::Size(30)).hasValue());
            ts.assertTrue(ecs.moveEntity(moveDst, moveSrc));
            ts.assertEqual(ecs.template getComponent<C1>(moveDst)->value, natl::Size(10));
            ts.assertEqual(ecs.template getComponent<C2>(moveDst)->value, natl::Size(20));
            ts.assertFalse(ecs.template hasComponent<C3>(moveDst));
            ts.assertFalse(ecs.template hasComponent<C1>(moveSrc));
            ts.assertFalse(ecs.template hasComponent<C2>(moveSrc));

            entity_id mergeSrc = ecs.createEntity();
            entity_id mergeDst = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(mergeSrc, natl::Size(100)).hasValue());
            ts.assertTrue(ecs.template addComponent<C2>(mergeSrc, natl::Size(200)).hasValue());
            ts.assertTrue(ecs.template addComponent<C1>(mergeDst, natl::Size(10)).hasValue());
            ts.assertTrue(ecs.template addComponent<C3>(mergeDst, natl::Size(300)).hasValue());
            ts.assertTrue(ecs.mergeEntity(mergeDst, mergeSrc));
            ts.assertEqual(ecs.template getComponent<C1>(mergeDst)->value, natl::Size(10));
            ts.assertEqual(ecs.template getComponent<C2>(mergeDst)->value, natl::Size(200));
            ts.assertEqual(ecs.template getComponent<C3>(mergeDst)->value, natl::Size(300));
            ts.assertFalse(ecs.template hasComponent<C1>(mergeSrc));
            ts.assertFalse(ecs.template hasComponent<C2>(mergeSrc));
        }
        NATL_REGISTER_TEST(entityTransferOperationsTest);
        constexpr static void queryRemoveAllTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 20;
            natl::Array<entity_id, count> entities {};

            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                if ((i % 2) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 100).hasValue());
                    ts.assertTrue(ecs.template addComponent<C3>(entities[i], i + 200).hasValue());
                }
            }

            natl::Size removed = ecs.queryRemoveAll(euclase::with<C1>(), euclase::with<C2>());
            ts.assertEqual(removed, natl::Size(10));
            ts.assertEqual(ecs.entityCount(), count);

            for (natl::Size i = 0; i < count; ++i) {
                if ((i % 2) == 0) {
                    ts.assertFalse(ecs.template hasComponent<C1>(entities[i]));
                    ts.assertFalse(ecs.template hasComponent<C2>(entities[i]));
                    ts.assertTrue(ecs.template hasComponent<C3>(entities[i]));
                } else {
                    ts.assertTrue(ecs.template hasComponent<C1>(entities[i]));
                }
            }

            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(10));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), natl::Size(10));
        }
        NATL_REGISTER_TEST(queryRemoveAllTest);
        constexpr static void queryForEachCacheOperationsTest(test_suite_type& ts) noexcept {
            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                constexpr natl::Size count = 12;
                natl::Array<entity_id, count> entities {};
                for (natl::Size i = 0; i < count; ++i) {
                    entities[i] = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entities[i], i + 100).hasValue());
                    }
                }

                auto explicitCache = ecs.template makeQueryCache<euclase::WithComponent<C1>>();
                ts.assertTrue(explicitCache.isValid());
                ts.assertEqual(ecs.cacheQueryCount(explicitCache), count);

                auto cache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C2>());
                ts.assertTrue(cache.isValid());
                ts.assertTrue(ecs.cacheQueryAny(cache, euclase::with<C1>(), euclase::with<C2>()));
                ts.assertFalse(ecs.cacheQueryNone(cache, euclase::with<C1>(), euclase::with<C2>()));
                ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(6));
                ts.assertTrue(ecs.cacheQueryMatch(cache, entities[0], euclase::with<C1>(), euclase::with<C2>()));
                ts.assertFalse(ecs.cacheQueryMatch(cache, entities[1], euclase::with<C1>(), euclase::with<C2>()));

                natl::Size queryCount = 0;
                natl::Size queried = ecs.cacheQueryForEach(
                    cache, [&](const entity_id&) noexcept { ++queryCount; }, euclase::with<C1>(), euclase::with<C2>());
                ts.assertEqual(queried, natl::Size(6));
                ts.assertEqual(queryCount, natl::Size(6));

                natl::Size iterCount = 0;
                auto iter = ecs.cacheQueryIter(cache, euclase::with<C1>(), euclase::with<C2>());
                while (iter != euclase::EndQueryIterator {}) {
                    ++iterCount;
                    ++iter;
                }
                ts.assertEqual(iterCount, natl::Size(6));

                natl::Size rangeCount = 0;
                for (auto result : ecs.cacheQueryRange(cache, euclase::with<C1>(), euclase::with<C2>())) {
                    (void) result;
                    ++rangeCount;
                }
                ts.assertEqual(rangeCount, natl::Size(6));

                natl::Size removed = ecs.cacheQueryRemoveAll(cache, euclase::with<C1>(), euclase::with<C2>());
                ts.assertEqual(removed, natl::Size(6));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(6));

                auto invalidCache = ecs.makeQueryCache(euclase::with<NeverRegisteredValue>());
                ts.assertFalse(invalidCache.isValid());
                ts.assertFalse(ecs.cacheQueryAny(invalidCache));
                ts.assertEqual(ecs.cacheQueryCount(invalidCache), natl::Size(0));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                constexpr natl::Size count = 8;
                for (natl::Size i = 0; i < count; ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i * 10).hasValue());
                    }
                }

                auto cache = ecs.makeQueryCache(euclase::read<C1>(), euclase::option<C2>());
                natl::Size present = 0;
                natl::Size queried = ecs.cacheQueryForEach(
                    cache,
                    [&](const entity_id&, const C1& c1, natl::OptionPtr<C2> c2) noexcept {
                        if (c2.hasValue()) {
                            ++present;
                            ts.assertEqual(c2->value, c1.value * 10);
                        }
                    },
                    euclase::read<C1>(), euclase::option<C2>());
                ts.assertEqual(queried, count);
                ts.assertEqual(present, natl::Size(4));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                constexpr natl::Size count = 10;
                for (natl::Size i = 0; i < count; ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                auto clearCache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C2>());
                ts.assertEqual(
                    ecs.cacheQueryClearAll(clearCache, euclase::with<C1>(), euclase::with<C2>()), natl::Size(5));
                ts.assertEqual(ecs.entityCount(), count);
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                constexpr natl::Size count = 10;
                for (natl::Size i = 0; i < count; ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                auto destroyCache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C2>());
                ts.assertEqual(
                    ecs.cacheQueryDestroyAll(destroyCache, euclase::with<C1>(), euclase::with<C2>()), natl::Size(5));
                ts.assertEqual(ecs.entityCount(), natl::Size(5));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(5));
            }
        }
        NATL_REGISTER_TEST(queryForEachCacheOperationsTest);
        constexpr static void queryCacheHelperTest(test_suite_type& ts) noexcept {
            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                constexpr natl::Size count = 10;
                natl::Array<entity_id, count> entities {};
                for (natl::Size i = 0; i < count; ++i) {
                    entities[i] = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entities[i], i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entities[i], i).hasValue());
                    }
                }

                auto helper = ecs.template makeCacheHelper<euclase::WithComponent<C1>, euclase::WithComponent<C2>>();
                ts.assertTrue(helper.queryAny());
                ts.assertFalse(helper.queryNone());
                ts.assertEqual(helper.queryCount(), natl::Size(5));
                ts.assertTrue(helper.queryMatch(entities[0]));
                ts.assertFalse(helper.queryMatch(entities[1]));

                natl::Size queriedCount = 0;
                ts.assertEqual(helper.queryForEach([&](const entity_id&) noexcept { ++queriedCount; }), natl::Size(5));
                ts.assertEqual(queriedCount, natl::Size(5));

                natl::Size iterCount = 0;
                auto iter = helper.queryIter();
                while (iter != euclase::EndQueryIterator {}) {
                    ++iterCount;
                    ++iter;
                }
                ts.assertEqual(iterCount, natl::Size(5));

                ts.assertEqual(helper.queryRemoveAll(), natl::Size(5));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                for (natl::Size i = 0; i < natl::Size(6); ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                auto helper =
                    euclase::makeCacheHelper<ecs_type, euclase::WithComponent<C1>, euclase::WithComponent<C2>>(ecs);
                ts.assertEqual(helper.queryClearAll(), natl::Size(3));
                ts.assertEqual(ecs.entityCount(), natl::Size(6));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                for (natl::Size i = 0; i < natl::Size(6); ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                auto helper = ecs.makeCacheHelper(euclase::with<C1>(), euclase::with<C2>());
                ts.assertEqual(helper.queryDestroyAll(), natl::Size(3));
                ts.assertEqual(ecs.entityCount(), natl::Size(3));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(3));
            }
        }
        NATL_REGISTER_TEST(queryCacheHelperTest);
        constexpr static void queryObjectOverloadsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            constexpr natl::Size count = 12;

            for (natl::Size i = 0; i < count; ++i) {
                entity_id entity = ecs.createEntity();
                ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                if ((i % 2) == 0) {
                    ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                }
            }

            ts.assertTrue(ecs.queryAny(euclase::with<C1>()));
            ts.assertFalse(ecs.queryNone(euclase::with<C1>()));
            ts.assertTrue(ecs.queryNone(euclase::with<UnusedValue>()));
            ts.assertEqual(ecs.queryCount(euclase::with<C1>(), euclase::without<C2>()), natl::Size(6));

            natl::Size queried = 0;
            ts.assertEqual(ecs.queryForEach([&](const entity_id&, const C1&) noexcept { ++queried; },
                               euclase::read<C1>(), euclase::with<C2>()),
                natl::Size(6));
            ts.assertEqual(queried, natl::Size(6));

            auto iter = ecs.queryIter(euclase::read<C1>(), euclase::option<C2>());
            natl::Size iterCount = 0;
            while (iter != euclase::EndQueryIterator {}) {
                ++iterCount;
                ++iter;
            }
            ts.assertEqual(iterCount, count);
        }
        NATL_REGISTER_TEST(queryObjectOverloadsTest);
        constexpr static void destructiveQueryObjectOverloadsTest(test_suite_type& ts) noexcept {
            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                for (natl::Size i = 0; i < natl::Size(8); ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                ts.assertEqual(ecs.queryClearAll(euclase::with<C1>(), euclase::with<C2>()), natl::Size(4));
                ts.assertEqual(ecs.entityCount(), natl::Size(8));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), natl::Size(0));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(4));
            }

            {
                ecs_type ecs;
                initializeTestEcs<test_suite_type>(ts, ecs);
                for (natl::Size i = 0; i < natl::Size(8); ++i) {
                    entity_id entity = ecs.createEntity();
                    ts.assertTrue(ecs.template addComponent<C1>(entity, i).hasValue());
                    if ((i % 2) == 0) {
                        ts.assertTrue(ecs.template addComponent<C2>(entity, i).hasValue());
                    }
                }

                ts.assertEqual(ecs.queryDestroyAll(euclase::with<C1>(), euclase::with<C2>()), natl::Size(4));
                ts.assertEqual(ecs.entityCount(), natl::Size(4));
                ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), natl::Size(4));
            }
        }
        NATL_REGISTER_TEST(destructiveQueryObjectOverloadsTest);
        constexpr static void largeScaleBatchedCrossEntityStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 2'048;
            natl::Array<entity_id, count> destinations {};
            natl::Array<entity_id, count> moveSources {};
            natl::Array<entity_id, count> cloneSources {};
            natl::Array<entity_id, count> swapEntities {};

            for (natl::Size i = 0; i < count; ++i) {
                destinations[i] = ecs.createEntity();
                moveSources[i] = ecs.createEntity();
                cloneSources[i] = ecs.createEntity();
                swapEntities[i] = ecs.createEntity();

                ts.assertTrue(ecs.template addComponent<C1>(moveSources[i], i + 1'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(cloneSources[i], i + 2'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(destinations[i], i + 3'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(swapEntities[i], i + 4'000).hasValue());
            }

            for (natl::Size i = 0; i < count; ++i) {
                auto result = ecs.applyOperations(destinations[i], euclase::moveAdd<C1>(moveSources[i]),
                    euclase::cloneSet<C2>(cloneSources[i]), euclase::swap<C3>(swapEntities[i]),
                    euclase::set<C4>(i + 5'000), euclase::add<EmptyTag>());

                ts.assertTrue(result.template get<0>().hasValue());
                ts.assertTrue(result.template get<1>().hasValue());
                ts.assertTrue(result.template get<2>().template get<0>().hasValue());
                ts.assertTrue(result.template get<2>().template get<1>().hasValue());
                ts.assertTrue(result.template get<3>().hasValue());
                ts.assertTrue(result.template get<4>().hasValue());

                auto c1 = ecs.template getComponent<C1>(destinations[i]);
                auto c2 = ecs.template getComponent<C2>(destinations[i]);
                auto c3 = ecs.template getComponent<C3>(destinations[i]);
                auto c4 = ecs.template getComponent<C4>(destinations[i]);

                ts.assertTrue(c1.hasValue());
                ts.assertTrue(c2.hasValue());
                ts.assertTrue(c3.hasValue());
                ts.assertTrue(c4.hasValue());

                ts.assertEqual(c1->value, i + 1'000);
                ts.assertEqual(c2->value, i + 2'000);
                ts.assertEqual(c3->value, i + 4'000);
                ts.assertEqual(c4->value, i + 5'000);

                ts.assertFalse(ecs.template hasComponent<C1>(moveSources[i]));
                ts.assertEqual(ecs.template getComponent<C2>(cloneSources[i])->value, i + 2'000);
                ts.assertEqual(ecs.template getComponent<C3>(swapEntities[i])->value, i + 3'000);
                ts.assertTrue(ecs.template hasComponent<EmptyTag>(destinations[i]));
            }

            ts.assertEqual(ecs.entityCount(), count * 4);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<EmptyTag>>(), count);
        }
        NATL_REGISTER_TEST(largeScaleBatchedCrossEntityStressTest);
        constexpr static void sharedExternalArchetypeRelocationStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 1'024;
            natl::Array<entity_id, count> destinations {};
            natl::Array<entity_id, count> sourceA {};
            natl::Array<entity_id, count> sourceB {};

            for (natl::Size i = 0; i < count; ++i) {
                destinations[i] = ecs.createEntity();
                sourceA[i] = ecs.createEntity();
                sourceB[i] = ecs.createEntity();

                // Keep both sources in the same archetype.
                ts.assertTrue(ecs.template addComponent<C1>(sourceA[i], i + 10'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(sourceA[i], i + 20'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(sourceA[i], i + 30'000).hasValue());

                ts.assertTrue(ecs.template addComponent<C1>(sourceB[i], i + 40'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(sourceB[i], i + 50'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(sourceB[i], i + 60'000).hasValue());
            }

            for (natl::Size i = 0; i < count; ++i) {
                // sourceA and sourceB both structurally leave the same old archetype.
                auto result = ecs.applyOperations(destinations[i], euclase::moveAdd<C1>(sourceA[i]),
                    euclase::moveAdd<C2>(sourceB[i]), euclase::cloneAdd<C3>(sourceA[i]), euclase::set<C4>(i + 70'000),
                    euclase::add<EmptyTag>());

                ts.assertTrue(result.template get<0>().hasValue());
                ts.assertTrue(result.template get<1>().hasValue());
                ts.assertTrue(result.template get<2>().hasValue());
                ts.assertTrue(result.template get<3>().hasValue());
                ts.assertTrue(result.template get<4>().hasValue());

                ts.assertEqual(ecs.template getComponent<C1>(destinations[i])->value, i + 10'000);
                ts.assertEqual(ecs.template getComponent<C2>(destinations[i])->value, i + 50'000);
                ts.assertEqual(ecs.template getComponent<C3>(destinations[i])->value, i + 30'000);
                ts.assertEqual(ecs.template getComponent<C4>(destinations[i])->value, i + 70'000);
                ts.assertTrue(ecs.template hasComponent<EmptyTag>(destinations[i]));

                ts.assertFalse(ecs.template hasComponent<C1>(sourceA[i]));
                ts.assertTrue(ecs.template hasComponent<C2>(sourceA[i]));
                ts.assertTrue(ecs.template hasComponent<C3>(sourceA[i]));
                ts.assertEqual(ecs.template getComponent<C2>(sourceA[i])->value, i + 20'000);
                ts.assertEqual(ecs.template getComponent<C3>(sourceA[i])->value, i + 30'000);

                ts.assertTrue(ecs.template hasComponent<C1>(sourceB[i]));
                ts.assertFalse(ecs.template hasComponent<C2>(sourceB[i]));
                ts.assertTrue(ecs.template hasComponent<C3>(sourceB[i]));
                ts.assertEqual(ecs.template getComponent<C1>(sourceB[i])->value, i + 40'000);
                ts.assertEqual(ecs.template getComponent<C3>(sourceB[i])->value, i + 60'000);
            }

            ts.assertEqual(ecs.entityCount(), count * 3);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), count * 3);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<EmptyTag>>(), count);
        }
        NATL_REGISTER_TEST(sharedExternalArchetypeRelocationStressTest);
        constexpr static void sameExternalEntityDeduplicationStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 1'024;
            natl::Array<entity_id, count> destinations {};
            natl::Array<entity_id, count> sources {};

            for (natl::Size i = 0; i < count; ++i) {
                destinations[i] = ecs.createEntity();
                sources[i] = ecs.createEntity();

                ts.assertTrue(ecs.template addComponent<C1>(sources[i], i + 100).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(sources[i], i + 200).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(sources[i], i + 300).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(destinations[i], i + 400).hasValue());
            }

            for (natl::Size i = 0; i < count; ++i) {
                // The same external entity participates in move, clone and swap.
                auto result = ecs.applyOperations(destinations[i], euclase::moveAdd<C1>(sources[i]),
                    euclase::cloneAdd<C2>(sources[i]), euclase::swap<C3>(sources[i]), euclase::set<C4>(i + 500),
                    euclase::add<EmptyTag>());

                ts.assertTrue(result.template get<0>().hasValue());
                ts.assertTrue(result.template get<1>().hasValue());
                ts.assertTrue(result.template get<2>().template get<0>().hasValue());
                ts.assertTrue(result.template get<2>().template get<1>().hasValue());
                ts.assertTrue(result.template get<3>().hasValue());
                ts.assertTrue(result.template get<4>().hasValue());

                ts.assertEqual(ecs.template getComponent<C1>(destinations[i])->value, i + 100);
                ts.assertEqual(ecs.template getComponent<C2>(destinations[i])->value, i + 200);
                ts.assertEqual(ecs.template getComponent<C3>(destinations[i])->value, i + 300);
                ts.assertEqual(ecs.template getComponent<C4>(destinations[i])->value, i + 500);

                ts.assertFalse(ecs.template hasComponent<C1>(sources[i]));
                ts.assertEqual(ecs.template getComponent<C2>(sources[i])->value, i + 200);
                ts.assertEqual(ecs.template getComponent<C3>(sources[i])->value, i + 400);
            }

            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), count);
        }
        NATL_REGISTER_TEST(sameExternalEntityDeduplicationStressTest);
        constexpr static void failedCrossEntityOperationsPreserveSourcesStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 1'024;
            natl::Array<entity_id, count> destinations {};
            natl::Array<entity_id, count> sources {};

            for (natl::Size i = 0; i < count; ++i) {
                destinations[i] = ecs.createEntity();
                sources[i] = ecs.createEntity();

                ts.assertTrue(ecs.template addComponent<C1>(destinations[i], i + 1'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C4>(destinations[i], i + 4'000).hasValue());

                ts.assertTrue(ecs.template addComponent<C1>(sources[i], i + 11'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(sources[i], i + 12'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C4>(sources[i], i + 14'000).hasValue());
            }

            for (natl::Size i = 0; i < count; ++i) {
                auto result = ecs.applyOperations(destinations[i],
                    // add fails because destination already contains C1
                    euclase::moveAdd<C1>(sources[i]),
                    // replace fails because destination does not contain C2
                    euclase::moveReplace<C2>(sources[i]),
                    // clone add also fails because destination already contains C4
                    euclase::cloneAdd<C4>(sources[i]), euclase::set<C3>(i + 3'000), euclase::add<EmptyTag>());

                ts.assertFalse(result.template get<0>().hasValue());
                ts.assertFalse(result.template get<1>().hasValue());
                ts.assertFalse(result.template get<2>().hasValue());
                ts.assertTrue(result.template get<3>().hasValue());
                ts.assertTrue(result.template get<4>().hasValue());

                ts.assertEqual(ecs.template getComponent<C1>(destinations[i])->value, i + 1'000);
                ts.assertFalse(ecs.template hasComponent<C2>(destinations[i]));
                ts.assertEqual(ecs.template getComponent<C3>(destinations[i])->value, i + 3'000);
                ts.assertEqual(ecs.template getComponent<C4>(destinations[i])->value, i + 4'000);
                ts.assertTrue(ecs.template hasComponent<EmptyTag>(destinations[i]));

                // Failed move operations must not consume their sources.
                ts.assertEqual(ecs.template getComponent<C1>(sources[i])->value, i + 11'000);
                ts.assertEqual(ecs.template getComponent<C2>(sources[i])->value, i + 12'000);
                ts.assertEqual(ecs.template getComponent<C4>(sources[i])->value, i + 14'000);
            }

            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), count * 2);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<EmptyTag>>(), count);
        }
        NATL_REGISTER_TEST(failedCrossEntityOperationsPreserveSourcesStressTest);
        constexpr static void cachedCrossEntityBatchReuseStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 1'024;
            natl::Array<entity_id, count> destinations {};
            natl::Array<entity_id, count> moveSources {};
            natl::Array<entity_id, count> cloneSources {};
            natl::Array<entity_id, count> swapEntities {};

            for (natl::Size i = 0; i < count; ++i) {
                destinations[i] = ecs.createEntity();
                moveSources[i] = ecs.createEntity();
                cloneSources[i] = ecs.createEntity();
                swapEntities[i] = ecs.createEntity();

                ts.assertTrue(ecs.template addComponent<C1>(moveSources[i], i + 1'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C2>(cloneSources[i], i + 2'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(destinations[i], i + 3'000).hasValue());
                ts.assertTrue(ecs.template addComponent<C3>(swapEntities[i], i + 4'000).hasValue());

                // Alternate primary old signatures while reusing one operation cache.
                if ((i % 2) != 0) {
                    ts.assertTrue(ecs.template addComponent<UnusedValue>(destinations[i], i + 6'000).hasValue());
                }
            }

            auto cache =
                ecs.makeApplyOpsCache(euclase::moveAdd<C1>(moveSources[0]), euclase::cloneSet<C2>(cloneSources[0]),
                    euclase::swap<C3>(swapEntities[0]), euclase::set<C4>(natl::Size(0)), euclase::add<EmptyTag>());

            for (natl::Size i = 0; i < count; ++i) {
                auto result = ecs.cacheApplyOperations(cache, destinations[i], euclase::moveAdd<C1>(moveSources[i]),
                    euclase::cloneSet<C2>(cloneSources[i]), euclase::swap<C3>(swapEntities[i]),
                    euclase::set<C4>(i + 5'000), euclase::add<EmptyTag>());

                ts.assertTrue(result.template get<0>().hasValue());
                ts.assertTrue(result.template get<1>().hasValue());
                ts.assertTrue(result.template get<2>().template get<0>().hasValue());
                ts.assertTrue(result.template get<2>().template get<1>().hasValue());
                ts.assertTrue(result.template get<3>().hasValue());
                ts.assertTrue(result.template get<4>().hasValue());

                ts.assertEqual(ecs.template getComponent<C1>(destinations[i])->value, i + 1'000);
                ts.assertEqual(ecs.template getComponent<C2>(destinations[i])->value, i + 2'000);
                ts.assertEqual(ecs.template getComponent<C3>(destinations[i])->value, i + 4'000);
                ts.assertEqual(ecs.template getComponent<C4>(destinations[i])->value, i + 5'000);
                ts.assertEqual(ecs.template hasComponent<UnusedValue>(destinations[i]), (i % 2) != 0);

                ts.assertFalse(ecs.template hasComponent<C1>(moveSources[i]));
                ts.assertEqual(ecs.template getComponent<C2>(cloneSources[i])->value, i + 2'000);
                ts.assertEqual(ecs.template getComponent<C3>(swapEntities[i])->value, i + 3'000);
            }

            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C4>>(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<UnusedValue>>(), count / 2);
            ts.assertEqual((ecs.template queryCount<euclase::WithComponent<C1>, euclase::WithComponent<UnusedValue>>()),
                count / 2);
        }
        NATL_REGISTER_TEST(cachedCrossEntityBatchReuseStressTest);
        constexpr static void crossEntityDeterministicStateMachineStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);

            constexpr natl::Size count = 128;
            constexpr natl::Size steps = 4'096;

            natl::Array<entity_id, count> entities {};
            natl::Array<natl::Bool, count> hasC1 {};
            natl::Array<natl::Size, count> c1Values {};
            natl::Array<natl::Bool, count> touched {};

            natl::Size touchedCount = 0;

            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();

                if ((i % 3) == 0) {
                    hasC1[i] = true;
                    c1Values[i] = 10'000 + i;
                    ts.assertTrue(ecs.template addComponent<C1>(entities[i], c1Values[i]).hasValue());
                }
            }

            for (natl::Size step = 0; step < steps; ++step) {
                natl::Size a = ((step * 17) + 3) % count;
                natl::Size b = ((step * 43) + 11) % count;
                if (a == b) {
                    b = (b + 1) % count;
                }

                const natl::Size fallback = 1'000'000 + step;
                const natl::Size operation = step % 6;

                const natl::Bool oldHasA = hasC1[a];
                const natl::Bool oldHasB = hasC1[b];
                const natl::Size oldValueA = c1Values[a];
                const natl::Size oldValueB = c1Values[b];

                if (operation == 0) {
                    auto result = ecs.applyOperations(entities[a], euclase::swap<C1>(entities[b]),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    hasC1[a] = oldHasB;
                    hasC1[b] = oldHasA;
                    if (oldHasB) {
                        c1Values[a] = oldValueB;
                    }
                    if (oldHasA) {
                        c1Values[b] = oldValueA;
                    }
                } else if (operation == 1) {
                    auto result = ecs.applyOperations(entities[a], euclase::moveSet<C1>(entities[b]),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    if (oldHasB) {
                        hasC1[a] = true;
                        c1Values[a] = oldValueB;
                        hasC1[b] = false;
                    }
                } else if (operation == 2) {
                    auto result = ecs.applyOperations(entities[a], euclase::cloneSet<C1>(entities[b]),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    if (oldHasB) {
                        hasC1[a] = true;
                        c1Values[a] = oldValueB;
                    }
                } else if (operation == 3) {
                    auto result = ecs.applyOperations(entities[a], euclase::moveOrSet<C1>(entities[b], fallback),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<0>().hasValue());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    hasC1[a] = true;
                    if (oldHasB) {
                        c1Values[a] = oldValueB;
                        hasC1[b] = false;
                    } else {
                        c1Values[a] = fallback;
                    }
                } else if (operation == 4) {
                    auto result = ecs.applyOperations(entities[a], euclase::cloneOrSet<C1>(entities[b], fallback),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<0>().hasValue());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    hasC1[a] = true;
                    c1Values[a] = oldHasB ? oldValueB : fallback;
                } else {
                    auto result = ecs.applyOperations(entities[a], euclase::swapEnsure<C1>(entities[b], fallback),
                        euclase::set<C2>(step), euclase::set<C3>(step + 1), euclase::getOrAdd<EmptyTag>());
                    ts.assertTrue(result.template get<0>().template get<0>().hasValue());
                    ts.assertTrue(result.template get<0>().template get<1>().hasValue());
                    ts.assertTrue(result.template get<1>().hasValue());
                    ts.assertTrue(result.template get<2>().hasValue());
                    ts.assertTrue(result.template get<3>().hasValue());

                    hasC1[a] = true;
                    hasC1[b] = true;
                    if (oldHasA && oldHasB) {
                        c1Values[a] = oldValueB;
                        c1Values[b] = oldValueA;
                    } else if (oldHasA) {
                        c1Values[a] = fallback;
                        c1Values[b] = oldValueA;
                    } else if (oldHasB) {
                        c1Values[a] = oldValueB;
                        c1Values[b] = fallback;
                    } else {
                        c1Values[a] = fallback;
                        c1Values[b] = fallback;
                    }
                }

                if (!touched[a]) {
                    touched[a] = true;
                    ++touchedCount;
                }

                auto c2 = ecs.template getComponent<C2>(entities[a]);
                auto c3 = ecs.template getComponent<C3>(entities[a]);
                ts.assertTrue(c2.hasValue());
                ts.assertTrue(c3.hasValue());
                ts.assertEqual(c2->value, step);
                ts.assertEqual(c3->value, step + 1);
                ts.assertTrue(ecs.template hasComponent<EmptyTag>(entities[a]));

                // Repeated full validation catches delayed row/location corruption.
                if ((step % 64) == 63) {
                    natl::Size expectedC1Count = 0;
                    for (natl::Size i = 0; i < count; ++i) {
                        auto c1 = ecs.template getComponent<C1>(entities[i]);
                        ts.assertEqual(c1.hasValue(), hasC1[i]);
                        if (hasC1[i]) {
                            ++expectedC1Count;
                            ts.assertEqual(c1->value, c1Values[i]);
                        }
                    }

                    ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), expectedC1Count);
                }
            }

            natl::Size expectedC1Count = 0;
            for (natl::Size i = 0; i < count; ++i) {
                auto c1 = ecs.template getComponent<C1>(entities[i]);
                ts.assertEqual(c1.hasValue(), hasC1[i]);
                if (hasC1[i]) {
                    ++expectedC1Count;
                    ts.assertEqual(c1->value, c1Values[i]);
                }
            }

            ts.assertEqual(ecs.entityCount(), count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C1>>(), expectedC1Count);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C2>>(), touchedCount);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<C3>>(), touchedCount);
            ts.assertEqual(ecs.template queryCount<euclase::WithComponent<EmptyTag>>(), touchedCount);
        }
        NATL_REGISTER_TEST(crossEntityDeterministicStateMachineStressTest);
    };
} // namespace test
