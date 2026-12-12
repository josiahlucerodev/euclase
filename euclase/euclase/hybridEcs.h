#pragma once

// natl
#include <natl/container/array.h>
#include <natl/container/dynArray.h>
#include <natl/container/variant.h>
#include <natl/util/limits.h>
#include <natl/util/tuple.h>
#include <natl/util/typePack.h>

// own
#include "ecs.h"
#include "joinedQuery.h"
//@export
namespace euclase {
    template<typename EntityRegistry, typename ComponentRegistry, template<typename, typename> typename... EcsModules>
        requires(IsEntityRegistryC<EntityRegistry> && IsMultiEcsComponentRegistryC<ComponentRegistry>)
    struct HybridEcsImpl : EcsModuleCacheEnhancer<HybridEcsImpl<EntityRegistry, ComponentRegistry, EcsModules...>> {
        template<typename ER, typename CR> using rebind = HybridEcsImpl<ER, CR, EcsModules...>;
        using entity_registry = EntityRegistry;
        using entity_id = typename EntityRegistry::entity_id;
        using component_registry = ComponentRegistry;
        using component_id = typename ComponentRegistry::component_id;
        using component_info = typename ComponentRegistry::component_info;
        using self_type = HybridEcsImpl;
        using ecs_type = self_type;
        static constexpr natl::Size modulesNum = sizeof...(EcsModules);
        static_assert(modulesNum > 0 && modulesNum <= natl::Limits<EcsIndex>::max() + natl::Size(1));
        static constexpr natl::Bool isMulti = true;
        using modules_tuple = natl::Tuple<EcsModules<EntityRegistry, ComponentRegistry>...>;
        modules_tuple mModules;
        EntityRegistry* mEntities = nullptr;
        void init(EntityRegistry& entities) noexcept { mEntities = &entities; }
        template<natl::Size I> auto& getModule() noexcept { return mModules.template get<I>(); }
        template<natl::Size I> static constexpr EcsIndex getModuleEcsIndex() noexcept {
            return static_cast<EcsIndex>(I);
        }
        auto& getDefaultModule() noexcept { return getModule<0>(); }
        template<typename F, natl::Size... I> void each(F&& f, natl::IndexSequence<I...>) noexcept {
            (f.template operator()<I>(getModule<I>()), ...);
        }
        template<typename F> void each(F&& f) noexcept {
            each(natl::forward<F>(f), natl::MakeIndexSequence<modulesNum> {});
        }
        template<typename C> void registerComponent(component_info& info) noexcept {
            each([&]<natl::Size I>(auto& m) {
                if (info.mEcsIndex == I) {
                    m.template registerComponent<C>(info);
                }
            });
        }
        template<typename C> void reserveComponent(component_info& info, natl::Size n) noexcept {
            each([&]<natl::Size I>(auto& m) {
                if (info.mEcsIndex == I) {
                    m.template reserveComponent<C>(info, n);
                }
            });
        }
        void clear() noexcept {
            each([&]<natl::Size>(auto& m) { m.clear(); });
        }
        natl::Bool createEntity(entity_id id) noexcept {
            natl::Bool ok = true;
            each([&]<natl::Size>(auto& m) {
                if (ok) {
                    ok = m.createEntity(id);
                }
            });
            if (!ok) {
                destroyEntity(id);
            }
            return ok;
        }
        natl::Bool destroyEntity(entity_id id) noexcept {
            each([&]<natl::Size>(auto& m) { m.destroyEntity(id); });
            return true;
        }
        natl::Bool clearEntity(entity_id id) noexcept {
            each([&]<natl::Size>(auto& m) { m.clearEntity(id); });
            return true;
        }
        natl::Bool swapEntity(entity_id a, entity_id b) noexcept {
            each([&]<natl::Size>(auto& m) { m.swapEntity(a, b); });
            return true;
        }
        natl::Bool moveEntity(entity_id a, entity_id b) noexcept {
            each([&]<natl::Size>(auto& m) { m.moveEntity(a, b); });
            return true;
        }
        natl::Bool cloneEntity(entity_id a, entity_id b) noexcept {
            each([&]<natl::Size>(auto& m) { m.cloneEntity(a, b); });
            return true;
        }
        natl::Bool mergeEntity(entity_id a, entity_id b) noexcept {
            each([&]<natl::Size>(auto& m) { m.mergeEntity(a, b); });
            return true;
        }
        template<typename... O> struct ApplyOpsCache {
            natl::Array<ComponentsIgnoreMask<O...>, modulesNum> masks {};
            natl::Array<natl::Bool, modulesNum> active {};
            natl::Tuple<typename EcsModules<EntityRegistry, ComponentRegistry>::template apply_ops_cache<O...>...>
                caches;
        };
        template<typename... O> using apply_ops_cache = ApplyOpsCache<O...>;
        template<typename... O>
        apply_ops_cache<O...> makeApplyOpsCache(
            const ComponentsIgnoreMask<O...>& mask, const ComponentInfos<component_info, O...>& infos) noexcept {
            apply_ops_cache<O...> cache {};
            each([&]<natl::Size I>(auto& m) {
                for (natl::Size j = 0; j < sizeof...(O); ++j) {
                    cache.masks[I][j] = mask[j] || infos[j].mEcsIndex != I;
                    cache.active[I] |= !cache.masks[I][j];
                }
                if (cache.active[I]) {
                    cache.caches.template get<I>() = m.template makeApplyOpsCache<O...>(cache.masks[I], infos);
                }
            });
            return cache;
        }
        template<typename... O, typename Result>
        void cacheApplyOperations(apply_ops_cache<O...>& cache, const ComponentsIgnoreMask<O...>&,
            const ComponentInfos<component_info, O...>& infos, Result& result, const entity_id& id,
            O&&... ops) noexcept {
            each([&]<natl::Size I>(auto& m) {
                if (cache.active[I]) {
                    m.template cacheApplyOperations<O...>(
                        cache.caches.template get<I>(), cache.masks[I], infos, result, id, natl::forward<O>(ops)...);
                }
            });
        }
        template<typename... Q> struct QueryCache {
            ComponentsIgnoreMask<impl::query_get<Q>...> mask {};
            ComponentInfos<component_info, impl::query_get<Q>...> infos {};
            apply_ops_cache<impl::query_get<Q>...> lookup {};
            natl::Size nativeModule = modulesNum;
            natl::Array<natl::Bool, modulesNum> filterModules {};
            natl::Variant<natl::Dummy,
                typename EcsModules<EntityRegistry, ComponentRegistry>::template query_cache<Q...>...>
                nativeCache {natl::Dummy {}};
            natl::Bool impossible = false;
        };
        template<typename... Q> using query_cache = QueryCache<Q...>;
        template<typename... Q>
        query_cache<Q...> makeQueryCache(
            const ComponentsIgnoreMask<Q...>& mask, const ComponentInfos<component_info, Q...>& infos) noexcept {
            query_cache<Q...> c {};
            natl::Size owner = modulesNum;
            natl::Bool mixed = false;
            for (natl::Size i = 0; i < sizeof...(Q); ++i) {
                c.mask[i] = mask[i];
                c.infos[i] = infos[i];
                if (mask[i]) {
                    continue;
                }
                const auto next = static_cast<natl::Size>(infos[i].mEcsIndex);
                if (owner == modulesNum) {
                    owner = next;
                } else if (owner != next) {
                    mixed = true;
                }
            }
            [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                c.impossible = ((impl::requiredQuery<Q> && mask[I]) || ...);
                auto markFilter = [&]<natl::Size J, typename X>() {
                    if constexpr (impl::requiredQuery<X> || IsWithoutComponentC<X>) {
                        if (!mask[J] && infos[J].mEcsIndex < modulesNum) {
                            c.filterModules[infos[J].mEcsIndex] = true;
                        }
                    }
                };
                (markFilter.template operator()<I, Q>(), ...);
            }(natl::MakeIndexSequenceFor<Q...> {});
            if constexpr ((impl::requiredQuery<Q> || ...)) {
                if (!mixed && !c.impossible) {
                    c.nativeModule = owner;
                }
            }
            if (c.nativeModule == modulesNum && !c.impossible) {
                c.lookup = makeApplyOpsCache<impl::query_get<Q>...>(c.mask, c.infos);
            }
            return c;
        }
        template<natl::Size I, typename... Q, typename M>
        auto& nativeCache(query_cache<Q...>& c, M& module, const ComponentsIgnoreMask<Q...>& mask,
            const ComponentInfos<component_info, Q...>& infos) noexcept {
            if (c.nativeCache.getIndex() != I + 1) {
                c.nativeCache.template assign<I + 1>(module.template makeQueryCache<Q...>(mask, infos));
            }
            return c.nativeCache.template get<I + 1>();
        }
        template<typename... Q> struct Access {
            self_type* ecs = nullptr;
            ComponentInfos<component_info, impl::query_get<Q>...> infos {};
            apply_ops_cache<impl::query_get<Q>...> lookup {};
            natl::Array<natl::Bool, modulesNum> filterModules {};
            Access() = default;
            Access(self_type* owner, const query_cache<Q...>& c) noexcept
                : ecs(owner), infos(c.infos), lookup(c.lookup), filterModules(c.filterModules) {}
            template<typename Result> natl::Bool match(entity_id id, Result& result) noexcept {
                OperationsResult<impl::query_get<Q>...> values {};
                natl::Bool passes = true;
                auto visit = [&]<natl::Size I>(auto& module, natl::Bool filters) {
                    if (!passes || !lookup.active[I] || filterModules[I] != filters) {
                        return;
                    }
                    const auto& mask = lookup.masks[I];
                    module.template cacheApplyOperations<impl::query_get<Q>...>(
                        lookup.caches.template get<I>(), mask, infos, values, id, impl::query_get<Q> {}...);
                    if (filters) {
                        passes = [&]<natl::Size... J>(natl::IndexSequence<J...>) {
                            return ((mask[J]
                                        || (impl::requiredQuery<Q>   ? values.template get<J>().hasValue()
                                            : IsWithoutComponentC<Q> ? !values.template get<J>().hasValue()
                                                                     : true))
                                    && ...);
                        }(natl::MakeIndexSequenceFor<Q...> {});
                    }
                };
                ecs->each([&]<natl::Size I>(auto& module) { visit.template operator()<I>(module, true); });
                if (!passes) {
                    return false;
                }
                ecs->each([&]<natl::Size I>(auto& module) { visit.template operator()<I>(module, false); });
                return impl::fillJoined<Q...>(id, values, result);
            }
        };
        template<typename C> natl::Size requiredPopulation(const component_info& info) noexcept {
            natl::Size result = 0;
            each([&]<natl::Size I>(auto& module) {
                if (info.mEcsIndex == I) {
                    if constexpr (requires { module.template componentPopulation<C>(info); }) {
                        result = module.template componentPopulation<C>(info);
                    } else if constexpr (requires { module.componentPopulation(info); }) {
                        result = module.componentPopulation(info);
                    } else {
                        using W = WithComponent<C>;
                        ComponentsIgnoreMask<W> mask {};
                        mask[0] = false;
                        ComponentInfos<component_info, W> infos {};
                        infos[0] = info;
                        result = module.template queryCount<W>(mask, infos);
                    }
                }
            });
            return result;
        }
        template<typename C, typename F> void visitRequiredComponent(const component_info& info, F&& f) noexcept {
            each([&]<natl::Size I>(auto& module) {
                if (info.mEcsIndex == I) {
                    if constexpr (requires { module.template visitRequiredComponent<C>(info, f); }) {
                        module.template visitRequiredComponent<C>(info, f);
                    } else {
                        using W = WithComponent<C>;
                        ComponentsIgnoreMask<W> mask {};
                        mask[0] = false;
                        ComponentInfos<component_info, W> infos {};
                        infos[0] = info;
                        auto it = module.template queryIter<W>(mask, infos);
                        for (; it != EndQueryIterator {}; ++it) {
                            if (!f(it.entityId())) {
                                break;
                            }
                        }
                    }
                }
            });
        }
        template<typename C> natl::Size componentPopulation(const component_info& info) noexcept {
            return requiredPopulation<C>(info);
        }
        template<typename... Q, typename F>
        void candidates(
            const ComponentsIgnoreMask<Q...>& mask, const ComponentInfos<component_info, Q...>& infos, F&& f) noexcept {
            if constexpr (!(impl::requiredQuery<Q> || ...)) {
                if (mEntities) {
                    if constexpr (requires { mEntities->forEachLive(f); }) {
                        mEntities->forEachLive(f);
                    }
                }
            } else {
                constexpr auto none = sizeof...(Q);
                natl::Size best = none;
                natl::Size bestSize = natl::Limits<natl::Size>::max();
                [&]<natl::Size... J>(natl::IndexSequence<J...>) {
                    if (((impl::requiredQuery<Q> && mask[J]) || ...)) {
                        return;
                    }
                    auto choose = [&]<natl::Size K, typename X>() {
                        if constexpr (impl::requiredQuery<X>) {
                            if (bestSize == 0) {
                                return;
                            }
                            const auto count = requiredPopulation<typename X::component_type>(infos[K]);
                            if (best == none || count < bestSize) {
                                best = K;
                                bestSize = count;
                            }
                        }
                    };
                    (choose.template operator()<J, Q>(), ...);
                    if (bestSize == 0) {
                        return;
                    }
                    auto visit = [&]<natl::Size K, typename X>() {
                        if constexpr (impl::requiredQuery<X>) {
                            if (best == K) {
                                visitRequiredComponent<typename X::component_type>(infos[K], f);
                            }
                        }
                    };
                    (visit.template operator()<J, Q>(), ...);
                }(natl::MakeIndexSequenceFor<Q...> {});
            }
        }
        template<typename Result, typename... Q> struct QueryIterator {
            using query_result = Result;
            using value_type = Result;
            using reference = Result&;
            using pointer = Result*;
            using difference_type = natl::PtrDiff;
            using iterator_category = natl::ForwardIteratorTag;
            using size_type = natl::Size;
            using joined_type = impl::JoinedIterator<entity_id, Result, Access<Q...>, Q...>;
            template<typename M>
            using native_type = decltype(natl::declval<M&>().template queryIter<Q...>(
                natl::declval<const ComponentsIgnoreMask<Q...>&>(),
                natl::declval<const ComponentInfos<component_info, Q...>&>(), natl::declval<Result>()));
            natl::Variant<joined_type, native_type<EcsModules<EntityRegistry, ComponentRegistry>>...> iterator;
            QueryIterator() noexcept : iterator(joined_type {}) {}
            template<natl::Size vIndex = 0, typename Variant, typename Functor>
            static decltype(auto) visitIterator(Variant& value, Functor&& func) noexcept {
                if constexpr (vIndex == modulesNum) {
                    return func(value.template get<vIndex>());
                } else {
                    if (value.getIndex() == vIndex) {
                        return func(value.template get<vIndex>());
                    }
                    return visitIterator<vIndex + 1>(value, natl::forward<Functor>(func));
                }
            }
            QueryIterator& operator++() noexcept {
                visitIterator(iterator, [](auto& it) { ++it; });
                return *this;
            }
            reference operator*() noexcept {
                return visitIterator(iterator, [](auto& it) -> reference { return *it; });
            }
            pointer operator->() noexcept { return &**this; }
            entity_id entityId() const noexcept {
                return visitIterator(iterator, [](const auto& it) { return it.entityId(); });
            }
            natl::Bool operator==(EndQueryIterator end) const noexcept {
                return visitIterator(iterator, [&](const auto& it) { return it == end; });
            }
            natl::Bool operator!=(EndQueryIterator end) const noexcept { return !(*this == end); }
        };
        template<typename... Q> using query_iterator = QueryIterator<QueryResult<entity_id, Q...>, Q...>;
        template<typename... Q> using query_range = QueryRange<query_iterator<Q...>, entity_id, Q...>;
        template<typename... Q, typename Result = QueryResult<entity_id, Q...>>
        QueryIterator<Result, Q...> cacheQueryIter(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i, Result result = {}) noexcept {
            QueryIterator<Result, Q...> out {};
            if (c.impossible) {
                return out;
            }
            if (c.nativeModule != modulesNum) {
                each([&]<natl::Size I>(auto& module) {
                    if (c.nativeModule == I) {
                        out.iterator.template assign<I + 1>(module.template queryIter<Q...>(m, i, natl::move(result)));
                    }
                });
            } else {
                natl::DynArray<entity_id> ids;
                candidates<Q...>(m, i, [&](entity_id id) {
                    ids.pushBack(id);
                    return true;
                });
                out.iterator.template assign<0>(typename QueryIterator<Result, Q...>::joined_type(
                    natl::move(ids), Access<Q...> {this, c}, natl::move(result)));
            }
            return out;
        }
        template<typename... Q, typename F>
        natl::Size cacheQueryForEach(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i, F&& f) noexcept {
            natl::Size n = 0;
            if (c.impossible) {
                return n;
            }
            if (c.nativeModule != modulesNum) {
                each([&]<natl::Size I>(auto& module) {
                    if (c.nativeModule == I) {
                        n = module.template cacheQueryForEach<Q...>(
                            nativeCache<I, Q...>(c, module, m, i), m, i, natl::forward<F>(f));
                    }
                });
                return n;
            }
            Access<Q...> access {this, c};
            QueryResult<entity_id, Q...> result {};
            candidates<Q...>(m, i, [&](entity_id id) {
                if (access.match(id, result)) {
                    impl::invokeJoined<Q...>(result, f);
                    ++n;
                }
                return true;
            });
            return n;
        }
        template<typename... Q>
        natl::Bool cacheQueryMatch(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i, entity_id id) noexcept {
            if (c.impossible) {
                return false;
            }
            if (c.nativeModule != modulesNum) {
                natl::Bool match = false;
                each([&]<natl::Size I>(auto& module) {
                    if (c.nativeModule == I) {
                        match = module.template queryMatch<Q...>(m, i, id);
                    }
                });
                return match;
            }
            Access<Q...> access {this, c};
            QueryResult<entity_id, Q...> result {};
            return access.match(id, result);
        }
        template<typename... Q>
        natl::Bool queryMatch(
            const ComponentsIgnoreMask<Q...>& m, const ComponentInfos<component_info, Q...>& i, entity_id id) noexcept {
            auto c = makeQueryCache<Q...>(m, i);
            return cacheQueryMatch<Q...>(c, m, i, id);
        }
        template<typename... Q>
        natl::Bool cacheQueryAny(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i) noexcept {
            if (c.impossible) {
                return false;
            }
            if (c.nativeModule != modulesNum) {
                natl::Bool found = false;
                if constexpr (sizeof...(Q) == 1 && (impl::requiredQuery<Q> && ...)) {
                    return ((requiredPopulation<typename Q::component_type>(i[0]) != 0) && ...);
                } else {
                    each([&]<natl::Size I>(auto& module) {
                        if (c.nativeModule == I) {
                            found = module.template cacheQueryAny<Q...>(nativeCache<I, Q...>(c, module, m, i), m, i);
                        }
                    });
                    return found;
                }
            }
            natl::Bool found = false;
            Access<Q...> access {this, c};
            QueryResult<entity_id, Q...> r {};
            candidates<Q...>(m, i, [&](entity_id id) {
                found = access.match(id, r);
                return !found;
            });
            return found;
        }
        template<typename... Q>
        natl::Bool cacheQueryNone(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i) noexcept {
            return !cacheQueryAny<Q...>(c, m, i);
        }
        template<typename... Q>
        natl::Size cacheQueryCount(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i) noexcept {
            if (c.impossible) {
                return 0;
            }
            if (c.nativeModule != modulesNum) {
                if constexpr (sizeof...(Q) == 1 && (impl::requiredQuery<Q> && ...)) {
                    return (requiredPopulation<typename Q::component_type>(i[0]) + ...);
                } else {
                    natl::Size n = 0;
                    each([&]<natl::Size I>(auto& module) {
                        if (c.nativeModule == I) {
                            n = module.template cacheQueryCount<Q...>(nativeCache<I, Q...>(c, module, m, i), m, i);
                        }
                    });
                    return n;
                }
            }
            return cacheQueryForEach<Q...>(c, m, i, [](auto&&...) {});
        }
        template<typename... Q, typename F>
        natl::Size mutate(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i, F&& f) noexcept {
            natl::DynArray<entity_id> ids;
            cacheQueryForEach<Q...>(c, m, i, [&](entity_id id, auto&&...) { ids.pushBack(id); });
            for (auto id : ids) {
                f(id);
            }
            return ids.size();
        }
        template<typename... Q>
        natl::Size cacheQueryRemoveAll(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i) noexcept {
            using with_queries = natl::TypePackRemoveElementsIf<IsWithoutOrIgnoreComponentV, natl::TypePack<Q...>>;
            auto mask = getSubIgnoreMask<with_queries, Q...>(m);
            auto infos = getSubComponentInfos<component_info, with_queries, Q...>(i);
            return [&]<typename... W>(natl::TypePack<W...>) {
                auto cache = makeApplyOpsCache<RemoveComponent<typename W::component_type>...>(mask, infos);
                return mutate<Q...>(c, m, i, [&](entity_id id) {
                    OperationsResult<RemoveComponent<typename W::component_type>...> result {};
                    cacheApplyOperations<RemoveComponent<typename W::component_type>...>(
                        cache, mask, infos, result, id, RemoveComponent<typename W::component_type> {}...);
                });
            }(with_queries {});
        }
        template<typename... Q>
        natl::Size cacheQueryClearAll(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i) noexcept {
            return mutate<Q...>(c, m, i, [&](entity_id id) { clearEntity(id); });
        }
        template<typename... Q, typename F>
        natl::Size cacheQueryDestroyAll(query_cache<Q...>& c, const ComponentsIgnoreMask<Q...>& m,
            const ComponentInfos<component_info, Q...>& i, F&& f) noexcept {
            return mutate<Q...>(c, m, i, [&](entity_id id) {
                destroyEntity(id);
                f(id);
            });
        }
    };
    template<template<typename, typename> typename... M> struct HybridEcsUnboundT {
        template<typename ER, typename CR> using type = HybridEcsImpl<ER, CR, M...>;
    };
    template<template<typename, typename> typename... M> using HybridEcsT = HybridEcsUnboundT<M...>;
}
