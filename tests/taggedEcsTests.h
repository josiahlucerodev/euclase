#pragma once

// natl
#include <natl/util/typeTraits.h>
#include <natl/util/utility.h>

// euclase
#include <euclase/tagEcs.h>

// own
#include "ecsTests.h"
//@export
namespace test {
    template<natl::Size N> using TestTag = euclase::Tag<natl::IntegralConstant<natl::Size, N>>;
    using PlayerTag = TestTag<0>;
    using SelectedTag = TestTag<1>;
    using FrozenTag = TestTag<2>;
    template<typename test_suite_type> struct TaggedEcsTestSuiteTests {
        using ecs_type = typename test_suite_type::ecs_type;
        using entity_id = typename ecs_type::entity_id;
        using tag_storage = typename test_suite_type::tag_storage;
        using tagged_type = euclase::TagEcs<ecs_type, tag_storage>;
        static void registryAndCapacityTest(test_suite_type& ts) noexcept {
            using Registry = euclase::GlobalTagRegistry<natl::ui8, struct CapacityKey, 2>;
            using Storage = euclase::BitmapTags<2, Registry>;
            using A = TestTag<100>;
            using B = TestTag<101>;
            using C = TestTag<102>;
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            euclase::TagEcs<ecs_type, Storage> tagged(ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            auto cache = tagged.makeQueryCache(euclase::with<A>());
            ts.assertFalse(tagged.template isComponentRegistered<A>());
            ts.assertFalse(tagged.template hasComponent<A>(a));
            ts.assertEqual(Registry::size(), natl::ui8(0));
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(0));
            ts.assertTrue(tagged.template registerComponent<A>());
            ts.assertFalse(tagged.template registerComponent<A>());
            ts.assertTrue(tagged.template addComponent<A>(a).hasValue());
            ts.assertTrue(tagged.template addComponent<B>(a).hasValue());
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
            ts.assertFalse(tagged.template addComponent<C>(b).hasValue());
            ts.assertFalse(ecs.template hasComponent<Storage>(b));
            ts.assertFalse(tagged.template registerComponent<C>());
            ts.assertFalse(tagged.template setComponent<C>(a).hasValue());
            ts.assertFalse(tagged.template cloneOrSetComponent<C>(a, b).hasValue());
            auto swapped = tagged.template swapEnsureComponent<C>(a, b);
            ts.assertFalse(swapped.template get<0>().hasValue());
            ts.assertFalse(swapped.template get<1>().hasValue());
            ts.assertEqual(ecs.template getComponent<Storage>(a)->size(), natl::Size(2));
            ts.assertTrue(tagged.template removeComponent<B>(a));
            ts.assertFalse(tagged.template addComponent<C>(a).hasValue());
            auto moved = tagged.template moveSetComponent<A>(b, a);
            ts.assertTrue(moved.hasValue());
            ts.assertFalse(tagged.template hasComponent<A>(a));
            ts.assertTrue(tagged.template hasComponent<A>(b));
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
        }
        NATL_REGISTER_TEST(registryAndCapacityTest);
        constexpr static void aggregateAndReferenceTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            entity_id a = ecs.createEntity();
            ts.assertTrue(ecs.template addComponent<C1>(a, natl::Size(10)).hasValue());
            tagged_type tagged(ecs);
            ts.assertTrue(&tagged.ecs() == &ecs);
            auto result = tagged.applyOperations(a, euclase::add<PlayerTag>(), euclase::add<SelectedTag>(),
                euclase::set<C1>(natl::Size(42)), euclase::add<FrozenTag>());
            ts.assertTrue(result.template get<0>().hasValue());
            ts.assertTrue(result.template get<1>().hasValue());
            ts.assertTrue(result.template get<2>().hasValue());
            ts.assertTrue(result.template get<3>().hasValue());
            ts.assertEqual(result.template get<2>()->value, natl::Size(42));
            ts.assertFalse(ecs.template isComponentRegistered<PlayerTag>());
            ts.assertFalse(ecs.template isComponentRegistered<SelectedTag>());
            ts.assertTrue(ecs.template isComponentRegistered<tag_storage>());
            auto aggregate = ecs.template getComponent<tag_storage>(a);
            ts.assertTrue(aggregate.hasValue());
            if (!aggregate.hasValue()) {
                return;
            }
            ts.assertEqual(aggregate->size(), natl::Size(3));
            ts.assertTrue(tagged.template addComponent<TestTag<3>>(a).hasValue());
            ts.assertTrue(tagged.template addComponent<TestTag<4>>(a).hasValue());
            ts.assertEqual(ecs.template getComponent<tag_storage>(a)->size(), natl::Size(5));
            ts.assertTrue(tagged.template removeComponent<TestTag<4>>(a));
            tagged_type second(ecs);
            ts.assertTrue(second.template hasComponent<PlayerTag>(a));
            ts.assertTrue(second.template removeComponent<SelectedTag>(a));
            ts.assertFalse(tagged.template hasComponent<SelectedTag>(a));
            ts.assertEqual(ecs.template getComponent<tag_storage>(a)->size(), natl::Size(3));
            ts.assertTrue(tagged.template hasComponent<FrozenTag>(a));
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(42));
        }
        NATL_REGISTER_TEST(aggregateAndReferenceTest);
        struct CountingWorld : ecs_type {
            natl::Size tagGets = 0;
            natl::Size tagAdds = 0;
            natl::Size ordinaryPacks = 0;
            template<typename... O>
            auto cacheApplyOperations(
                typename ecs_type::template apply_ops_cache<O...>& cache, entity_id e, O&&... ops) noexcept {
                ++ordinaryPacks;
                return ecs_type::template cacheApplyOperations<O...>(cache, e, natl::forward<O>(ops)...);
            }
            template<typename C>
            natl::OptionPtr<C> cacheGetComponent(
                typename ecs_type::template apply_ops_cache<euclase::GetComponent<C>>& cache, entity_id e) noexcept {
                if constexpr (natl::IsSame<C, tag_storage>) {
                    ++tagGets;
                }
                return ecs_type::template cacheGetComponent<C>(cache, e);
            }
            template<typename C, typename... A>
            natl::OptionPtr<C> cacheAddComponent(
                typename ecs_type::template apply_ops_cache<euclase::AddComponent<C>>& cache, entity_id e,
                A&&... args) noexcept {
                if constexpr (natl::IsSame<C, tag_storage>) {
                    ++tagAdds;
                }
                return ecs_type::template cacheAddComponent<C>(cache, e, natl::forward<A>(args)...);
            }
        };
        static void batchedTagLookupTest(test_suite_type& ts) noexcept {
            CountingWorld ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            euclase::TagEcs<CountingWorld, tag_storage> tagged(ecs);
            tagged.template registerComponent<PlayerTag>();
            tagged.template registerComponent<SelectedTag>();
            tagged.template registerComponent<FrozenTag>();
            entity_id a = ecs.createEntity(), b = ecs.createEntity();
            auto absent = tagged.applyOperations(
                a, euclase::has<PlayerTag>(), euclase::get<SelectedTag>(), euclase::remove<FrozenTag>());
            ts.assertFalse(absent.template get<0>());
            ts.assertFalse(absent.template get<1>().hasValue());
            ts.assertFalse(absent.template get<2>());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(0));
            ts.assertFalse(ecs.template hasComponent<tag_storage>(a));

            auto cache = tagged.makeApplyOpsCache(euclase::add<PlayerTag>(), euclase::add<SelectedTag>(),
                euclase::add<FrozenTag>(), euclase::set<C1>(natl::Size(10)));
            auto addAll = [&](entity_id e, natl::Size value) noexcept {
                ecs.tagGets = 0;
                ecs.tagAdds = 0;
                return tagged.cacheApplyOperations(cache, e, euclase::add<PlayerTag>(), euclase::add<SelectedTag>(),
                    euclase::add<FrozenTag>(), euclase::set<C1>(value));
            };
            auto first = addAll(a, 10);
            ts.assertTrue(first.template get<0>().hasValue());
            ts.assertTrue(first.template get<1>().hasValue());
            ts.assertTrue(first.template get<2>().hasValue());
            ts.assertTrue(first.template get<3>().hasValue());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(1));
            auto duplicate = addAll(a, 20);
            ts.assertFalse(duplicate.template get<0>().hasValue());
            ts.assertFalse(duplicate.template get<1>().hasValue());
            ts.assertFalse(duplicate.template get<2>().hasValue());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(0));
            auto second = addAll(b, 30);
            ts.assertTrue(second.template get<0>().hasValue());
            ts.assertTrue(second.template get<1>().hasValue());
            ts.assertTrue(second.template get<2>().hasValue());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(1));
            ts.assertTrue(ecs.template removeComponent<tag_storage>(b));
            auto restored = addAll(b, 40);
            ts.assertTrue(restored.template get<0>().hasValue());
            ts.assertTrue(restored.template get<1>().hasValue());
            ts.assertTrue(restored.template get<2>().hasValue());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(1));

            ecs.tagGets = 0;
            ecs.tagAdds = 0;
            auto removed = tagged.applyOperations(
                a, euclase::remove<PlayerTag>(), euclase::take<SelectedTag>(), euclase::has<FrozenTag>());
            ts.assertTrue(removed.template get<0>());
            ts.assertTrue(removed.template get<1>().hasValue());
            ts.assertTrue(removed.template get<2>());
            ts.assertEqual(ecs.tagGets, natl::Size(1));
            ts.assertEqual(ecs.tagAdds, natl::Size(0));
            ts.assertTrue(tagged.template hasComponent<PlayerTag>(b));
            ts.assertTrue(tagged.template hasComponent<SelectedTag>(b));

            entity_id c = ecs.createEntity();
            auto swapped = tagged.applyOperations(
                b, euclase::has<SelectedTag>(), euclase::swap<PlayerTag>(c), euclase::remove<FrozenTag>());
            ts.assertTrue(swapped.template get<0>());
            ts.assertFalse(swapped.template get<1>().template get<0>().hasValue());
            ts.assertTrue(swapped.template get<1>().template get<1>().hasValue());
            ts.assertTrue(swapped.template get<2>());
            ts.assertFalse(tagged.template hasComponent<PlayerTag>(b));
            ts.assertFalse(tagged.template hasComponent<FrozenTag>(b));
            ts.assertTrue(tagged.template hasComponent<SelectedTag>(b));
            ts.assertTrue(tagged.template hasComponent<PlayerTag>(c));
            ts.assertFalse(tagged.template hasComponent<SelectedTag>(c));
        }
        NATL_REGISTER_TEST(batchedTagLookupTest);
        constexpr static void basicAndCachedTagOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            entity_id a = ecs.createEntity();
            ts.assertFalse(tagged.template getComponent<PlayerTag>(a).hasValue());
            ts.assertFalse(tagged.template removeComponent<PlayerTag>(a));
            ts.assertFalse(tagged.template replaceComponent<PlayerTag>(a).hasValue());
            auto cache = tagged.makeApplyOpsCache(euclase::add<PlayerTag>(), euclase::set<C1>(natl::Size(1)));
            auto result =
                tagged.cacheApplyOperations(cache, a, euclase::add<PlayerTag>(), euclase::set<C1>(natl::Size(1)));
            ts.assertTrue(result.template get<0>().hasValue());
            ts.assertEqual(result.template get<1>()->value, natl::Size(1));
            auto repeated =
                tagged.cacheApplyOperations(cache, a, euclase::add<PlayerTag>(), euclase::set<C1>(natl::Size(2)));
            ts.assertFalse(repeated.template get<0>().hasValue());
            ts.assertEqual(repeated.template get<1>()->value, natl::Size(2));
            ts.assertTrue(tagged.template replaceComponent<PlayerTag>(a).hasValue());
            ts.assertTrue(tagged.template setComponent<PlayerTag>(a).hasValue());
            ts.assertTrue(tagged.template getOrAddComponent<PlayerTag>(a).hasValue());
            ts.assertTrue(tagged.template getComponent<PlayerTag>(a).hasValue());
            natl::Size updates = 0;
            auto functor = [&](PlayerTag&) noexcept {
                ++updates;
            };
            ts.assertTrue(tagged.template updateComponent<PlayerTag>(a, functor).hasValue());
            ts.assertTrue(tagged.template takeComponent<PlayerTag>(a).hasValue());
            ts.assertFalse(tagged.template takeComponent<PlayerTag>(a).hasValue());
            ts.assertFalse(tagged.template updateComponent<PlayerTag>(a, functor).hasValue());
            ts.assertTrue(tagged.template updateOrAddComponent<PlayerTag>(a, functor).hasValue());
            ts.assertEqual(updates, natl::Size(1));
            ts.assertTrue(tagged.template updateOrSetComponent<PlayerTag>(a, functor).hasValue());
            ts.assertEqual(updates, natl::Size(2));
            ts.assertTrue(tagged.template removeComponent<PlayerTag>(a));
            ts.assertTrue(tagged.template updateOrSetComponent<PlayerTag>(a, functor).hasValue());
            ts.assertEqual(updates, natl::Size(2));
            ts.assertTrue(tagged.template removeComponent<PlayerTag>(a));
            ts.assertTrue(tagged.template getOrAddComponent<PlayerTag>(a).hasValue());
            ts.assertTrue(tagged.template hasComponent<PlayerTag>(a));
        }
        NATL_REGISTER_TEST(basicAndCachedTagOperationsTest);
        constexpr static void swapTagPresenceMatrixTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            tagged.template addComponent<SelectedTag>(a);
            for (natl::Size mask = 0; mask < 4; ++mask) {
                const natl::Bool hasA = (mask & 1) != 0;
                const natl::Bool hasB = (mask & 2) != 0;
                auto reset = [&]() noexcept {
                    tagged.template removeComponent<PlayerTag>(a);
                    tagged.template removeComponent<PlayerTag>(b);
                    if (hasA) {
                        tagged.template addComponent<PlayerTag>(a);
                    }
                    if (hasB) {
                        tagged.template addComponent<PlayerTag>(b);
                    }
                };
                reset();
                auto swapped = tagged.template swapComponent<PlayerTag>(a, b);
                ts.assertEqual(swapped.template get<0>().hasValue(), hasB);
                ts.assertEqual(swapped.template get<1>().hasValue(), hasA);
                ts.assertEqual(tagged.template hasComponent<PlayerTag>(a), hasB);
                ts.assertEqual(tagged.template hasComponent<PlayerTag>(b), hasA);
                reset();
                auto existing = tagged.template swapExistingComponent<PlayerTag>(a, b);
                ts.assertEqual(existing.template get<0>().hasValue(), hasA);
                ts.assertEqual(existing.template get<1>().hasValue(), hasB);
                reset();
                auto ensured = tagged.template swapEnsureComponent<PlayerTag>(a, b);
                ts.assertTrue(ensured.template get<0>().hasValue());
                ts.assertTrue(ensured.template get<1>().hasValue());
                ts.assertTrue(tagged.template hasComponent<PlayerTag>(a));
                ts.assertTrue(tagged.template hasComponent<PlayerTag>(b));
                ts.assertTrue(tagged.template hasComponent<SelectedTag>(a));
                ts.assertFalse(tagged.template hasComponent<SelectedTag>(b));
            }
            auto self = tagged.template swapComponent<PlayerTag>(a, a);
            ts.assertTrue(self.template get<0>().hasValue());
            ts.assertTrue(self.template get<1>().hasValue());
        }
        NATL_REGISTER_TEST(swapTagPresenceMatrixTest);
        constexpr static void moveAndCloneTagPolicyMatrixTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            entity_id dst = ecs.createEntity();
            entity_id src = ecs.createEntity();
            tagged.template addComponent<SelectedTag>(dst);
            tagged.template addComponent<FrozenTag>(src);
            for (natl::Size mask = 0; mask < 4; ++mask) {
                const natl::Bool hasDst = (mask & 1) != 0;
                const natl::Bool hasSrc = (mask & 2) != 0;
                auto check = [&](auto operation, natl::Bool policyAllowed, natl::Bool fallback,
                                 natl::Bool move) noexcept {
                    tagged.template removeComponent<PlayerTag>(dst);
                    tagged.template removeComponent<PlayerTag>(src);
                    if (hasDst) {
                        tagged.template addComponent<PlayerTag>(dst);
                    }
                    if (hasSrc) {
                        tagged.template addComponent<PlayerTag>(src);
                    }
                    const natl::Bool success = policyAllowed && (hasSrc || fallback);
                    auto result = tagged.applyOperations(dst, operation());
                    ts.assertEqual(result.template get<0>().hasValue(), success);
                    ts.assertEqual(tagged.template hasComponent<PlayerTag>(dst), hasDst || success);
                    ts.assertEqual(tagged.template hasComponent<PlayerTag>(src), hasSrc && !(move && success));
                    ts.assertTrue(tagged.template hasComponent<SelectedTag>(dst));
                    ts.assertTrue(tagged.template hasComponent<FrozenTag>(src));
                };
                check([&] { return euclase::moveAdd<PlayerTag>(src); }, !hasDst, false, true);
                check([&] { return euclase::moveReplace<PlayerTag>(src); }, hasDst, false, true);
                check([&] { return euclase::moveSet<PlayerTag>(src); }, true, false, true);
                check([&] { return euclase::moveOrAdd<PlayerTag>(src); }, !hasDst, true, true);
                check([&] { return euclase::moveOrReplace<PlayerTag>(src); }, hasDst, true, true);
                check([&] { return euclase::moveOrSet<PlayerTag>(src); }, true, true, true);
                check([&] { return euclase::cloneAdd<PlayerTag>(src); }, !hasDst, false, false);
                check([&] { return euclase::cloneReplace<PlayerTag>(src); }, hasDst, false, false);
                check([&] { return euclase::cloneSet<PlayerTag>(src); }, true, false, false);
                check([&] { return euclase::cloneOrAdd<PlayerTag>(src); }, !hasDst, true, false);
                check([&] { return euclase::cloneOrReplace<PlayerTag>(src); }, hasDst, true, false);
                check([&] { return euclase::cloneOrSet<PlayerTag>(src); }, true, true, false);
            }
            tagged.template setComponent<PlayerTag>(dst);
            ts.assertTrue(tagged.template moveSetComponent<PlayerTag>(dst, dst).hasValue());
            ts.assertFalse(tagged.template moveAddComponent<PlayerTag>(dst, dst).hasValue());
            ts.assertTrue(tagged.template hasComponent<PlayerTag>(dst));
        }
        NATL_REGISTER_TEST(moveAndCloneTagPolicyMatrixTest);
        constexpr static void mixedTagQueriesAndCacheTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            entity_id empty = ecs.createEntity();
            tagged.applyOperations(a, euclase::add<PlayerTag>(), euclase::add<SelectedTag>(),
                euclase::add<C1>(natl::Size(42)), euclase::add<C2>(natl::Size(5)));
            tagged.applyOperations(b, euclase::add<PlayerTag>(), euclase::add<C1>(natl::Size(10)));
            auto cache = tagged.makeQueryCache(euclase::with<PlayerTag>(), euclase::without<FrozenTag>());
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(2));
            tagged.template addComponent<FrozenTag>(a);
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
            tagged.template removeComponent<FrozenTag>(a);
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(2));
            ts.assertEqual(tagged.queryCount(euclase::without<PlayerTag>()), natl::Size(1));
            ts.assertTrue(tagged.queryMatch(empty, euclase::without<PlayerTag>()));
            ts.assertEqual(tagged.queryCount(euclase::option<PlayerTag>()), natl::Size(3));
            natl::Size visited = 0;
            natl::Size written = tagged.queryForEach(
                [&](const entity_id& id, C1& c1, const C2& c2, natl::OptionPtr<FrozenTag> marker) noexcept {
                    ts.assertTrue(id == a);
                    ts.assertFalse(marker.hasValue());
                    c1.value += c2.value;
                    ++visited;
                },
                euclase::with<PlayerTag>(), euclase::with<SelectedTag>(), euclase::write<C1>(), euclase::read<C2>(),
                euclase::option<FrozenTag>());
            ts.assertEqual(written, natl::Size(1));
            ts.assertEqual(visited, natl::Size(1));
            ts.assertEqual(ecs.template getComponent<C1>(a)->value, natl::Size(47));
            natl::Size rangeCount = 0;
            for (auto result :
                tagged.queryRange(euclase::with<PlayerTag>(), euclase::read<C1>(), euclase::option<SelectedTag>())) {
                ts.assertTrue(result.template get<1>() != nullptr);
                ++rangeCount;
            }
            ts.assertEqual(rangeCount, natl::Size(2));
            natl::Size tagReads = 0;
            tagged.queryForEach([&](const entity_id&, const PlayerTag&, SelectedTag&) noexcept { ++tagReads; },
                euclase::read<PlayerTag>(), euclase::write<SelectedTag>());
            ts.assertEqual(tagReads, natl::Size(1));
        }
        NATL_REGISTER_TEST(mixedTagQueriesAndCacheTest);
        constexpr static void tagEntityLifecycleAndBulkOperationsTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            entity_id a = ecs.createEntity();
            entity_id b = ecs.createEntity();
            tagged.applyOperations(
                a, euclase::add<PlayerTag>(), euclase::add<SelectedTag>(), euclase::add<C1>(natl::Size(4)));
            tagged.applyOperations(b, euclase::add<FrozenTag>(), euclase::add<C2>(natl::Size(8)));
            entity_id clone = ecs.cloneEntity(a);
            ts.assertTrue(tagged.template removeComponent<SelectedTag>(clone));
            ts.assertTrue(tagged.template hasComponent<SelectedTag>(a));
            ts.assertTrue(tagged.mergeEntity(a, b));
            ts.assertTrue(tagged.template hasComponent<FrozenTag>(a));
            ts.assertTrue(tagged.template hasComponent<PlayerTag>(a));
            ts.assertFalse(tagged.template hasComponent<FrozenTag>(b));
            ts.assertTrue(ecs.template hasComponent<C2>(a));
            ts.assertEqual(
                tagged.queryRemoveAll(euclase::with<PlayerTag>(), euclase::without<FrozenTag>()), natl::Size(1));
            ts.assertFalse(tagged.template hasComponent<PlayerTag>(clone));
            ts.assertTrue(ecs.template hasComponent<C1>(clone));
            ts.assertEqual(tagged.queryClearAll(euclase::with<FrozenTag>()), natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C1>(a));
            ts.assertFalse(ecs.template hasComponent<C2>(a));
            ts.assertEqual(tagged.queryCount(euclase::with<FrozenTag>()), natl::Size(0));
            tagged.template addComponent<SelectedTag>(b);
            ts.assertEqual(tagged.queryDestroyAll(euclase::with<SelectedTag>()), natl::Size(1));
            ts.assertFalse(ecs.isEntityAlive(b));
            entity_id recycled = ecs.createEntity();
            ts.assertFalse(tagged.template hasComponent<SelectedTag>(recycled));
            ecs.clear();
            ts.assertEqual(ecs.entityCount(), natl::Size(0));
            entity_id fresh = ecs.createEntity();
            ts.assertTrue(tagged.template addComponent<PlayerTag>(fresh).hasValue());
        }
        NATL_REGISTER_TEST(tagEntityLifecycleAndBulkOperationsTest);
        static void nativeForwardingAndCacheRefreshTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            using Late = TestTag<700>;
            using W = euclase::WithComponent<C1>;
            auto cache = tagged.makeQueryCache(euclase::with<C1>(), euclase::with<C2>());
            static_assert(natl::IsSame<typename tagged_type::template query_iterator<W>,
                typename ecs_type::template query_iterator<W>>);
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(0));
            ts.assertEqual(tagged.cacheQueryRemoveAll(cache), natl::Size(0));
            auto a = ecs.createEntity(), b = ecs.createEntity();
            ecs.template addComponent<C1>(a, natl::Size(4));
            ecs.template addComponent<C2>(a, natl::Size(5));
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
            ecs.template addComponent<C3>(a, natl::Size(6));
            ecs.template addComponent<C1>(b, natl::Size(7));
            ecs.template addComponent<C2>(b, natl::Size(8));
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(2));
            auto late = tagged.makeQueryCache(euclase::with<C1>(), euclase::with<NeverRegisteredValue>());
            ts.assertEqual(tagged.cacheQueryCount(late), natl::Size(0));
            ts.assertTrue(tagged.template registerComponent<NeverRegisteredValue>());
            tagged.template addComponent<NeverRegisteredValue>(a, natl::Size(9));
            ts.assertEqual(tagged.cacheQueryCount(late), natl::Size(1));
            auto mixed = tagged.makeQueryCache(euclase::with<C1>(), euclase::with<Late>());
            ts.assertEqual(tagged.cacheQueryCount(mixed), natl::Size(0));
            tagged.template addComponent<Late>(a);
            ts.assertEqual(tagged.cacheQueryCount(mixed), natl::Size(1));
            natl::Size n = 0;
            for (auto result : tagged.queryRange(euclase::read<C1>(), euclase::option<C2>())) {
                ts.assertTrue(result.template get<2>().hasValue());
                ++n;
            }
            ts.assertEqual(n, natl::Size(2));
            ecs.clear();
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(0));
            auto fresh = ecs.createEntity();
            ecs.template addComponent<C1>(fresh, natl::Size(1));
            ecs.template addComponent<C2>(fresh, natl::Size(2));
            tagged.template addComponent<Late>(fresh);
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
            ts.assertEqual(tagged.cacheQueryCount(mixed), natl::Size(1));
            ts.assertEqual(tagged.cacheQueryRemoveAll(cache), natl::Size(1));
            ts.assertFalse(ecs.template hasComponent<C1>(fresh));
            ts.assertTrue(tagged.template hasComponent<Late>(fresh));
        }
        NATL_REGISTER_TEST(nativeForwardingAndCacheRefreshTest);
        static void joinedTagFilterShortCircuitTest(test_suite_type& ts) noexcept {
            CountingWorld ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            euclase::TagEcs<CountingWorld, tag_storage> tagged(ecs);
            auto a = ecs.createEntity(), b = ecs.createEntity(), c = ecs.createEntity();
            for (auto e : natl::Array<decltype(a), 3> {a, b, c}) {
                ecs.template addComponent<C1>(e, natl::Size(1));
                tagged.template addComponent<PlayerTag>(e);
            }
            tagged.template addComponent<FrozenTag>(b);
            tagged.template removeComponent<PlayerTag>(c);
            auto cache =
                tagged.makeQueryCache(euclase::with<PlayerTag>(), euclase::without<FrozenTag>(), euclase::read<C1>());
            ecs.ordinaryPacks = 0;
            ecs.tagGets = 0;
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(1));
            ts.assertEqual(ecs.ordinaryPacks, natl::Size(1));
            ts.assertEqual(ecs.tagGets, natl::Size(3));
            tagged.template removeComponent<FrozenTag>(b);
            ecs.ordinaryPacks = 0;
            ts.assertEqual(tagged.cacheQueryCount(cache), natl::Size(2));
            ts.assertEqual(ecs.ordinaryPacks, natl::Size(2));
        }
        NATL_REGISTER_TEST(joinedTagFilterShortCircuitTest);
        constexpr static void tagMembershipStressTest(test_suite_type& ts) noexcept {
            ecs_type ecs;
            initializeTestEcs<test_suite_type>(ts, ecs);
            tagged_type tagged(ecs);
            constexpr natl::Size count = 4'096;
            natl::Array<entity_id, count> entities {};
            auto cache = tagged.makeQueryCache(euclase::with<PlayerTag>(), euclase::without<FrozenTag>());
            for (natl::Size i = 0; i < count; ++i) {
                entities[i] = ecs.createEntity();
                ecs.template addComponent<C1>(entities[i], i);
                if (i % 2 == 0) {
                    tagged.template addComponent<PlayerTag>(entities[i]);
                }
                if (i % 3 == 0) {
                    tagged.template addComponent<FrozenTag>(entities[i]);
                }
            }
            for (natl::Size wave = 0; wave < 4; ++wave) {
                natl::Size expected = 0;
                for (natl::Size i = 0; i < count; ++i) {
                    const natl::Bool player = (i + wave) % 2 == 0;
                    const natl::Bool frozen = (i + wave) % 3 == 0;
                    if (player) {
                        tagged.template setComponent<PlayerTag>(entities[i]);
                    } else {
                        tagged.template removeComponent<PlayerTag>(entities[i]);
                    }
                    if (frozen) {
                        tagged.template setComponent<FrozenTag>(entities[i]);
                    } else {
                        tagged.template removeComponent<FrozenTag>(entities[i]);
                    }
                    if (player && !frozen) {
                        ++expected;
                    }
                    ts.assertEqual(tagged.template hasComponent<PlayerTag>(entities[i]), player);
                    ts.assertEqual(tagged.template hasComponent<FrozenTag>(entities[i]), frozen);
                    ts.assertEqual(ecs.template getComponent<C1>(entities[i])->value, i);
                }
                ts.assertEqual(tagged.cacheQueryCount(cache), expected);
            }
            ts.assertEqual(ecs.entityCount(), count);
        }
        NATL_REGISTER_TEST(tagMembershipStressTest);
    };
} // namespace test
