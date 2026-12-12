#pragma once

// natl
#include <natl/util/typeTraits.h>

// euclase
#include <euclase/hybridEcs.h>
#include <euclase/hashEcs.h>
#include <euclase/archetypeEcs.h>

// own
#include "ecsTests.h"
//@export
namespace test {
    using TestHybridModule =
        euclase::HybridEcsT<euclase::FlatHashEcsT<>::type, euclase::ArchetypeEcsT<TestComponentSignature>::type>;
    using TestHybridRegistry =
        euclase::GlobalMultiEcsComponentRegistry<euclase::ComponentId16, struct TestHybridRegistryTag>;
    using TestHybridEcs = euclase::Ecs<TestEntityRegistry, TestHybridRegistry, TestHybridModule::type>;
    template<natl::Bool vReverse = false> struct HybridEcsTestInitializer {
        constexpr static void initialize(TestHybridEcs&) noexcept {}
        template<typename Component, typename TestSuite>
        constexpr static void registerComponent(TestSuite& ts, TestHybridEcs& ecs) noexcept {
            constexpr natl::Size moduleIndex = (natl::IsSame<Component, C2> || natl::IsSame<Component, C4>
                                                   || natl::IsSame<Component, OverAlignedValue>)
                                                 ? 1
                                                 : 0;
            ts.assertTrue((ecs.template registerComponent<Component, vReverse ? 1 - moduleIndex : moduleIndex>()));
        }
    };
    template<typename test_suite_type> struct HybridEcsTestSuiteTests {
        using ecs_type = typename test_suite_type::ecs_type;
        using entity_id = typename ecs_type::entity_id;
        constexpr static void independentModuleRoutingTest(test_suite_type& ts) noexcept {
            ecs_type first;
            ecs_type second;
            ts.assertTrue((first.template registerComponent<C1, 0>()));
            ts.assertTrue((second.template registerComponent<C1, 1>()));
            ts.assertFalse((first.template registerComponent<C1, 1>()));
            entity_id a = first.createEntity();
            entity_id b = second.createEntity();
            ts.assertTrue(first.template addComponent<C1>(a, natl::Size(11)).hasValue());
            ts.assertTrue(second.template addComponent<C1>(b, natl::Size(22)).hasValue());
            ts.assertEqual(first.template getComponent<C1>(a)->value, natl::Size(11));
            ts.assertEqual(second.template getComponent<C1>(b)->value, natl::Size(22));
            ts.assertTrue(first.template removeComponent<C1>(a));
            ts.assertTrue(second.template hasComponent<C1>(b));
        }
        NATL_REGISTER_TEST(independentModuleRoutingTest);
        constexpr static void crossModuleQueryCacheAndEmptyEntitiesTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            entity_id c = ecs.createEntity();
            auto ops = ecs.applyOperations(a, euclase::add<C1>(natl::Size(3)), euclase::add<C2>(natl::Size(4)));
            ts.assertTrue(ops.template get<0>().hasValue());
            ts.assertTrue(ops.template get<1>().hasValue());
            ecs.template addComponent<C1>(b, natl::Size(8));
            auto cache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C2>());
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            ecs.template addComponent<C2>(b, natl::Size(7));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(2));
            auto written = ecs.template queryForEach<euclase::WriteComponent<C1>, euclase::ReadComponent<C2>>(
                [](const entity_id&, C1& x, const C2& y) noexcept { x.value += y.value; });
            ts.assertEqual(written, natl::Size(2));
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(7));
            ts.assertEqual(ecs.template getComponent<C1>(b)->value, natl::Size(15));
            natl::Size visited = 0;
            natl::Size present = 0;
            ecs.template queryForEach<euclase::OptionComponent<C1>, euclase::OptionComponent<C2>>(
                [&](const entity_id& id, natl::OptionPtr<C1> x, natl::OptionPtr<C2> y) noexcept {
                    ++visited;
                    if (x.hasValue() && y.hasValue()) {
                        ++present;
                    }
                    if (id == c) {
                        ts.assertFalse(x.hasValue());
                        ts.assertFalse(y.hasValue());
                    }
                });
            ts.assertEqual(visited, natl::Size(3));
            ts.assertEqual(present, natl::Size(2));
            ts.assertTrue(ecs.template removeComponent<C2>(a));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            ts.assertEqual(ecs.cacheQueryRemoveAll(cache), natl::Size(1));
            ts.assertTrue(ecs.template hasComponent<C1>(a));
            ts.assertFalse(ecs.template hasComponent<C1>(b));
            ts.assertFalse(ecs.template hasComponent<C2>(b));
        }
        NATL_REGISTER_TEST(crossModuleQueryCacheAndEmptyEntitiesTest);
        constexpr static void nativeQueryPathAndFreshCacheTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            auto cache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C3>());
            ts.assertTrue(cache.mModuleCache.nativeModule < ecs.module().modulesNum);
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(0));
            ts.assertTrue(ecs.cacheQueryNone(cache));
            auto a = ecs.createEntity();
            auto b = ecs.createEntity();
            auto c = ecs.createEntity();
            ecs.applyOperations(a, euclase::add<C1>(natl::Size(1)), euclase::add<C3>(natl::Size(10)));
            ecs.applyOperations(b, euclase::add<C1>(natl::Size(2)), euclase::add<C3>(natl::Size(20)));
            ecs.template addComponent<C1>(c, natl::Size(3));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(2));
            ts.assertTrue(ecs.cacheQueryAny(cache));
            ts.assertTrue(ecs.cacheQueryMatch(cache, a));
            ts.assertFalse(ecs.cacheQueryMatch(cache, c));
            ts.assertEqual(ecs.template componentPopulation<C1>(), natl::Size(3));
            auto writes =
                ecs.makeQueryCache(euclase::write<C1>(), euclase::read<C3>(), euclase::option<NeverRegisteredValue>());
            natl::Size count = ecs.cacheQueryForEach(
                writes, [&](entity_id, C1& x, const C3& y, natl::OptionPtr<NeverRegisteredValue> absent) noexcept {
                    ts.assertFalse(absent.hasValue());
                    x.value += y.value;
                });
            ts.assertEqual(count, natl::Size(2));
            natl::Size sum = 0;
            for (auto& result : ecs.cacheQueryRange(writes)) {
                sum += result.template get<1>()->value;
                ts.assertFalse(result.template get<3>().hasValue());
            }
            ts.assertEqual(sum, natl::Size(33));
            ecs.template removeComponent<C3>(a);
            ecs.template addComponent<C3>(c, natl::Size(30));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(2));
            ts.assertFalse(ecs.cacheQueryMatch(cache, a));
            ts.assertTrue(ecs.cacheQueryMatch(cache, c));
            ts.assertEqual(ecs.cacheQueryRemoveAll(cache), natl::Size(2));
            ts.assertEqual(ecs.template componentPopulation<C1>(), natl::Size(1));
            ts.assertEqual(ecs.template componentPopulation<C3>(), natl::Size(0));
        }
        NATL_REGISTER_TEST(nativeQueryPathAndFreshCacheTest);
        static void retainedNativeCacheAndRegistrationTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            auto cache = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<C3>());
            auto late = ecs.makeQueryCache(euclase::with<C1>(), euclase::with<NeverRegisteredValue>());
            auto addCache = ecs.makeApplyOpsCache(euclase::add<NeverRegisteredValue>(natl::Size(0)));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(0));
            ts.assertEqual(ecs.cacheQueryRemoveAll(cache), natl::Size(0));
            auto a = ecs.createEntity();
            ecs.template addComponent<C1>(a, natl::Size(1));
            ecs.template addComponent<C3>(a, natl::Size(2));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            ts.assertEqual(cache.mModuleCache.nativeCache.getIndex(), cache.mModuleCache.nativeModule + 1);
            ecs.template addComponent<C4>(a, natl::Size(3));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            ts.assertEqual(ecs.cacheQueryCount(late), natl::Size(0));
            ts.assertTrue((ecs.template registerComponent<NeverRegisteredValue, 1>()));
            auto added = ecs.cacheApplyOperations(addCache, a, euclase::add<NeverRegisteredValue>(natl::Size(4)));
            ts.assertTrue(added.template get<0>().hasValue());
            ts.assertEqual(ecs.cacheQueryCount(late), natl::Size(1));
            ecs.clear();
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(0));
            auto b = ecs.createEntity();
            ecs.template addComponent<C1>(b, natl::Size(5));
            ecs.template addComponent<C3>(b, natl::Size(6));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            natl::Size visited = 0;
            for (auto result : ecs.cacheQueryRange(cache)) {
                ts.assertEqual(result.template get<0>(), b);
                ++visited;
            }
            ts.assertEqual(visited, natl::Size(1));
        }
        NATL_REGISTER_TEST(retainedNativeCacheAndRegistrationTest);
        constexpr static void smallestDriverTracksCardinalityTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            natl::Array<entity_id, 64> entities {};
            for (natl::Size i = 0; i < entities.size(); ++i) {
                entities[i] = ecs.createEntity();
                ecs.template addComponent<C1>(entities[i], i);
                if (i < 2) {
                    ecs.template addComponent<C2>(entities[i], i);
                }
            }
            using A = euclase::WithComponent<C1>;
            using B = euclase::WithComponent<C2>;
            auto cache = ecs.template makeQueryCache<A, B>();
            ts.assertEqual(cache.mModuleCache.nativeModule, ecs.module().modulesNum);
            auto candidates = [&] {
                natl::Size count = 0;
                ecs.module().template candidates<A, B>(cache.mIgnoreMask, cache.mComponentInfos, [&](entity_id) {
                    ++count;
                    return true;
                });
                return count;
            };
            ts.assertEqual(candidates(), natl::Size(2));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(2));
            for (natl::Size i = 0; i < entities.size(); ++i) {
                if (i > 0) {
                    ecs.template removeComponent<C1>(entities[i]);
                }
                ecs.template setComponent<C2>(entities[i], i);
            }
            ts.assertEqual(candidates(), natl::Size(1));
            ts.assertEqual(ecs.cacheQueryCount(cache), natl::Size(1));
            natl::Size visited = 0;
            for (auto& result : ecs.cacheQueryRange(cache)) {
                ts.assertEqual(result.template get<0>(), entities[0]);
                ++visited;
            }
            ts.assertEqual(visited, natl::Size(1));
            ecs.template removeComponent<C1>(entities[0]);
            ts.assertEqual(candidates(), natl::Size(0));
            ts.assertFalse(ecs.cacheQueryAny(cache));
        }
        NATL_REGISTER_TEST(smallestDriverTracksCardinalityTest);
    };
} // namespace test
