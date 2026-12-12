#pragma once

// natl
#include <natl/container/array.h>
#include <natl/container/dynArray.h>
#include <natl/util/limits.h>
#include <natl/util/tuple.h>
#include <natl/util/typePack.h>
#include <natl/util/typeTraits.h>

// own
#include "ecs.h"
#include "joinedQuery.h"
#include "tags.h"
//@export
namespace euclase {
    template<typename T> consteval natl::ui64 getTagTypeHash() noexcept {
        return natl::getHashCodeOfType<T>();
    }
    namespace impl {
        template<typename T> inline T tagMarker {};
        template<typename T> natl::OptionPtr<T> marker(natl::Bool present) noexcept {
            return present ? &tagMarker<T> : nullptr;
        }
        template<typename O> constexpr natl::Bool tagObject = IsTagC<typename O::component_type>;
        template<typename... S> struct ConcatIndices;
        template<> struct ConcatIndices<> {
            using type = natl::IndexSequence<>;
        };
        template<natl::Size... I, natl::Size... J, typename... Rest>
        struct ConcatIndices<natl::IndexSequence<I...>, natl::IndexSequence<J...>, Rest...>
            : ConcatIndices<natl::IndexSequence<I..., J...>, Rest...> {};
        template<typename S> struct ConcatIndices<S> {
            using type = S;
        };
        template<typename... O, natl::Size... I>
        auto normalIndices(natl::IndexSequence<I...>) -> typename ConcatIndices<
            natl::Conditional<tagObject<O>, natl::IndexSequence<>, natl::IndexSequence<I>>...>::type;
        template<typename... O>
        using normal_indices = decltype(normalIndices<O...>(natl::MakeIndexSequenceFor<O...> {}));
        template<typename Storage, typename = void> struct TagQueryMask {
            static constexpr natl::Bool enabled = false;
            void reset() noexcept {}
            template<typename Id> void require(Id) noexcept {}
            template<typename Id> void exclude(Id) noexcept {}
            template<typename Ptr> natl::Bool matches(Ptr&) const noexcept { return true; }
        };
        template<typename Storage>
            requires(Storage::supportsQueryMasks)
        struct TagQueryMask<Storage, natl::Void<typename Storage::query_mask>> {
            static constexpr natl::Bool enabled = true;
            typename Storage::query_mask value {};
            void reset() noexcept { value = {}; }
            template<typename Id> void require(Id id) noexcept { value.require(id); }
            template<typename Id> void exclude(Id id) noexcept { value.exclude(id); }
            template<typename Ptr> natl::Bool matches(Ptr& physical) const noexcept {
                if (value.impossible) {
                    return false;
                }
                if (physical.hasValue()) {
                    return physical.value().matches(value);
                }
                return !value.hasRequired;
            }
        };
        template<typename E, typename Tuple, typename Seq> struct NormalCache;
        template<typename E, typename Tuple> struct NormalCache<E, Tuple, natl::IndexSequence<>> {
            struct type {};
        };
        template<typename E, typename Tuple, natl::Size I, natl::Size... J>
        struct NormalCache<E, Tuple, natl::IndexSequence<I, J...>> {
            using type =
                typename E::template apply_ops_cache<natl::TupleElement<I, Tuple>, natl::TupleElement<J, Tuple>...>;
        };
    }
    // Non-owning facade over an existing Ecs, including hybrid worlds.
    template<typename World, typename TagStorage = Tags> struct TagEcs {
        using ecs_type = World;
        using tag_storage = TagStorage;
        using tag_registry = typename TagStorage::tag_registry;
        using tag_id = typename TagStorage::tag_id;
        using entity_id = typename World::entity_id;
        using component_id = typename World::component_id;
        using component_info = typename World::component_info;
        using entity_registry = typename World::entity_registry;
        using component_registry = typename World::component_registry;
        World& mEcs;
        explicit TagEcs(World& ecs) noexcept : mEcs(ecs) { mEcs.template registerComponent<TagStorage>(); }
        World& ecs() noexcept { return mEcs; }
        auto& module() noexcept { return mEcs.module(); }
        template<typename C, natl::Size I = 0> natl::Bool registerComponent() noexcept {
            if constexpr (IsTagC<C>) {
                static_assert(I == 0);
                if (TagStorage::validId(TagStorage::template findId<C>())) {
                    return false;
                }
                return TagStorage::validId(TagStorage::template getOrAddId<C>());
            } else {
                return mEcs.template registerComponent<C, I>();
            }
        }
        template<typename C> natl::Bool isComponentRegistered() noexcept {
            if constexpr (IsTagC<C>) {
                return TagStorage::validId(TagStorage::template findId<C>());
            } else {
                return mEcs.template isComponentRegistered<C>();
            }
        }
        template<typename C> void reserveComponent(natl::Size n) noexcept {
            if constexpr (IsTagC<C>) {
                mEcs.template reserveComponent<TagStorage>(n);
            } else {
                mEcs.template reserveComponent<C>(n);
            }
        }
        void reserveEntities(natl::Size n) noexcept { mEcs.reserveEntities(n); }
        void clear() noexcept { mEcs.clear(); }
        entity_id createEntity() noexcept { return mEcs.createEntity(); }
        natl::Bool destroyEntity(entity_id e) noexcept { return mEcs.destroyEntity(e); }
        natl::Bool clearEntity(entity_id e) noexcept { return mEcs.clearEntity(e); }
        natl::Bool swapEntity(entity_id a, entity_id b) noexcept { return mEcs.swapEntity(a, b); }
        natl::Bool moveEntity(entity_id a, entity_id b) noexcept { return mEcs.moveEntity(a, b); }
        entity_id cloneEntity(entity_id e) noexcept { return mEcs.cloneEntity(e); }
        natl::Size entityCount() const noexcept { return mEcs.entityCount(); }
        natl::Bool mergeEntity(entity_id a, entity_id b) noexcept {
            if (!mEcs.isEntityAlive(a) || !mEcs.isEntityAlive(b)) {
                return false;
            }
            if (a == b) {
                return mEcs.mergeEntity(a, b);
            }
            auto dst = mEcs.template getComponent<TagStorage>(a), src = mEcs.template getComponent<TagStorage>(b);
            if (dst.hasValue() && src.hasValue()) {
                dst.value().unite(src.value());
            }
            return mEcs.mergeEntity(a, b);
        }

    private:
        struct TagLookup {
            entity_id entity {};
            natl::OptionPtr<TagStorage> storage {};
            natl::Bool valid = false;
        };
        template<typename Cache>
        natl::OptionPtr<TagStorage> lookupTags(entity_id e, Cache& c, TagLookup& lookup) noexcept {
            if (!lookup.valid || lookup.entity != e) {
                lookup.storage = mEcs.template cacheGetComponent<TagStorage>(c.tagGet, e);
                lookup.entity = e;
                lookup.valid = true;
            }
            return lookup.storage;
        }
        template<typename Cache> natl::Bool hasTag(entity_id e, Cache& c, TagLookup& lookup, tag_id id) noexcept {
            if (!TagStorage::validId(id)) {
                return false;
            }
            auto p = lookupTags(e, c, lookup);
            return p.hasValue() && p.value().containsId(id);
        }
        template<typename T, typename Cache>
        natl::Bool putTag(entity_id e, natl::Bool present, Cache& c, TagLookup& lookup, tag_id& id) noexcept {
            if (present && !TagStorage::validId(id)) {
                id = TagStorage::template getOrAddId<T>();
            }
            if (!TagStorage::validId(id)) {
                return !present;
            }
            auto p = lookupTags(e, c, lookup);
            if (present) {
                if (!p.hasValue()) {
                    lookup.valid = false;
                    p = mEcs.template cacheAddComponent<TagStorage>(c.tagAdd, e);
                    lookup.storage = p;
                    lookup.entity = e;
                    lookup.valid = true;
                }
                if (!p.hasValue()) {
                    return false;
                }
                return p.value().addId(id) || p.value().containsId(id);
            } else if (p.hasValue()) {
                p.value().removeId(id);
            }
            return true;
        }
        template<typename O, typename Cache>
        auto tagOperation(entity_id e, O& op, Cache& c, TagLookup& lookup) noexcept
            -> OperationsResultElementResult<O> {
            using T = typename O::component_type;
            using R = OperationsResultElementResult<O>;
            if constexpr (IsIgnoreComponentObjectC<O>) {
                return R {};
            } else {
                if (!mEcs.isEntityAlive(e)) {
                    return R {};
                }
                auto id = TagStorage::template findId<T>();
                natl::Bool a = hasTag(e, c, lookup, id);
                auto ptr = [](natl::Bool present) {
                    return impl::marker<T>(present);
                };
                if constexpr (IsHasComponentC<O>) {
                    return a;
                } else if constexpr (IsGetComponentC<O>) {
                    return ptr(a);
                } else if constexpr (IsRemoveComponentC<O>) {
                    if (a) {
                        putTag<T>(e, false, c, lookup, id);
                    }
                    return a;
                } else if constexpr (IsTakeComponentC<O>) {
                    if (!a) {
                        return R {};
                    }
                    putTag<T>(e, false, c, lookup, id);
                    return R(T {});
                } else if constexpr (IsAddComponentC<O>) {
                    if (a) {
                        return ptr(false);
                    }
                    return ptr(putTag<T>(e, true, c, lookup, id));
                } else if constexpr (IsReplaceComponentC<O>) {
                    return ptr(a);
                } else if constexpr (IsSetComponentC<O> || IsGetOrAddComponentC<O>) {
                    if (!a) {
                        return ptr(putTag<T>(e, true, c, lookup, id));
                    }
                    return ptr(true);
                } else if constexpr (IsUpdateComponentC<O> || IsUpdateOrAddComponentC<O>
                                     || IsUpdateOrSetComponentC<O>) {
                    if (a) {
                        lookup.valid = false;
                        T local {};
                        op.mFunctor(local);
                        return ptr(true);
                    }
                    if constexpr (!IsUpdateComponentC<O>) {
                        return ptr(putTag<T>(e, true, c, lookup, id));
                    } else {
                        return ptr(false);
                    }
                } else if constexpr (IsSwapComponentC<O> || IsSwapExistingComponentC<O> || IsSwapEnsureComponentC<O>) {
                    auto other = op.mEntityId;
                    if (!mEcs.isEntityAlive(other)) {
                        return R {ptr(a), ptr(false)};
                    }
                    natl::Bool b = hasTag(other, c, lookup, id);
                    if constexpr (IsSwapEnsureComponentC<O>) {
                        if (!a) {
                            a = putTag<T>(e, true, c, lookup, id);
                        }
                        if (!b) {
                            b = putTag<T>(other, true, c, lookup, id);
                        }
                        return R {ptr(a), ptr(b)};
                    } else if constexpr (IsSwapExistingComponentC<O>) {
                        return R {ptr(a), ptr(b)};
                    } else {
                        if (e != other && a != b) {
                            if (a) {
                                if (!putTag<T>(other, true, c, lookup, id)) {
                                    return R {ptr(a), ptr(b)};
                                }
                                putTag<T>(e, false, c, lookup, id);
                            } else {
                                if (!putTag<T>(e, true, c, lookup, id)) {
                                    return R {ptr(a), ptr(b)};
                                }
                                putTag<T>(other, false, c, lookup, id);
                            }
                            return R {ptr(b), ptr(a)};
                        }
                        return R {ptr(a), ptr(b)};
                    }
                } else {
                    constexpr natl::Bool addPolicy = IsMoveAddComponentC<O> || IsMoveOrAddComponentC<O>
                                                  || IsCloneAddComponentC<O> || IsCloneOrAddComponentC<O>;
                    constexpr natl::Bool replacePolicy = IsMoveReplaceComponentC<O> || IsMoveOrReplaceComponentC<O>
                                                      || IsCloneReplaceComponentC<O> || IsCloneOrReplaceComponentC<O>;
                    constexpr natl::Bool fallback = IsMoveOrAddComponentC<O> || IsMoveOrReplaceComponentC<O>
                                                 || IsMoveOrSetComponentC<O> || IsCloneOrAddComponentC<O>
                                                 || IsCloneOrReplaceComponentC<O> || IsCloneOrSetComponentC<O>;
                    constexpr natl::Bool move = IsMoveAddComponentC<O> || IsMoveReplaceComponentC<O>
                                             || IsMoveSetComponentC<O> || IsMoveOrAddComponentC<O>
                                             || IsMoveOrReplaceComponentC<O> || IsMoveOrSetComponentC<O>;
                    if ((addPolicy && a) || (replacePolicy && !a)) {
                        return ptr(false);
                    }
                    auto src = op.mSrcEntityId;
                    if (!mEcs.isEntityAlive(src)) {
                        return ptr(false);
                    }
                    natl::Bool b = hasTag(src, c, lookup, id);
                    if (!b && !fallback) {
                        return ptr(false);
                    }
                    if (!a && !putTag<T>(e, true, c, lookup, id)) {
                        return ptr(false);
                    }
                    if (move && b && src != e) {
                        putTag<T>(src, false, c, lookup, id);
                    }
                    return ptr(true);
                }
            }
        }

    public:
        template<typename... O> struct ApplyOpsCache {
            using normal_cache = typename impl::NormalCache<World, natl::Tuple<O...>, impl::normal_indices<O...>>::type;
            normal_cache normal {};
            typename World::template apply_ops_cache<GetComponent<TagStorage>> tagGet {};
            typename World::template apply_ops_cache<AddComponent<TagStorage>> tagAdd {};
        };
        template<typename... O> using apply_ops_cache = ApplyOpsCache<O...>;
        template<typename... O> apply_ops_cache<O...> makeApplyOpsCache() noexcept {
            apply_ops_cache<O...> c {};
            if constexpr ((impl::tagObject<O> || ...)) {
                c.tagGet = mEcs.template makeApplyOpsCache<GetComponent<TagStorage>>();
                c.tagAdd = mEcs.template makeApplyOpsCache<AddComponent<TagStorage>>();
            }
            [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                if constexpr (sizeof...(I) > 0) {
                    c.normal = mEcs.template makeApplyOpsCache<natl::TupleElement<I, natl::Tuple<O...>>...>();
                }
            }(impl::normal_indices<O...> {});
            return c;
        }
        template<typename... O>
            requires(sizeof...(O) > 0)
        apply_ops_cache<O...> makeApplyOpsCache(O...) noexcept {
            return makeApplyOpsCache<O...>();
        }
        template<typename... O>
            requires(IsValidComponentOperationsC<O...>)
        OperationsResult<O...> cacheApplyOperations(apply_ops_cache<O...>& c, const entity_id& e, O&&... ops) noexcept {
            static_assert(
                !((impl::tagObject<O> || ...) && (natl::IsSame<typename O::component_type, TagStorage> || ...)),
                "Do not mix physical TagStorage and logical tags in one operation pack");
            if constexpr (!(impl::tagObject<O> || ...)) {
                return mEcs.template cacheApplyOperations<O...>(c.normal, e, natl::forward<O>(ops)...);
            } else {
                OperationsResult<O...> result {};
                natl::Tuple<O&...> tuple(ops...);
                if constexpr ((impl::tagObject<O> || ...)) {
                    TagLookup lookup {};
                    [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                        auto one = [&]<natl::Size J, typename X>() {
                            if constexpr (impl::tagObject<X>) {
                                result.template get<J>() = tagOperation(e, tuple.template get<J>(), c, lookup);
                            }
                        };
                        (one.template operator()<I, O>(), ...);
                    }(natl::MakeIndexSequenceFor<O...> {});
                }
                // Execute the normal pack together, after tag mutations, so returned ordinary pointers are not invalidated by adding TagStorage.
                [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    if constexpr (sizeof...(I) > 0) {
                        auto r =
                            mEcs.template cacheApplyOperations<natl::TupleElement<I, natl::Tuple<O...>>...>(c.normal, e,
                                natl::forward<natl::TupleElement<I, natl::Tuple<O...>>>(tuple.template get<I>())...);
                        [&]<natl::Size... J>(natl::IndexSequence<J...>) {
                            ((result.template get<I>() = natl::move(r.template get<J>())), ...);
                        }(natl::MakeIndexSequence<sizeof...(I)> {});
                    }
                }(impl::normal_indices<O...> {});
                return result;
            }
        }
        template<typename... O>
            requires(IsValidComponentOperationsC<O...>)
        OperationsResult<O...> applyOperations(const entity_id& e, O&&... ops) noexcept {
            auto c = makeApplyOpsCache<O...>();
            return cacheApplyOperations<O...>(c, e, natl::forward<O>(ops)...);
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> addComponent(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<AddComponent<Component>>(
                entityId, AddComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheAddComponent(apply_ops_cache<AddComponent<Component>>& cache,
            entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<AddComponent<Component>>(
                cache, entityId, AddComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> setComponent(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<SetComponent<Component>>(
                entityId, SetComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheSetComponent(apply_ops_cache<SetComponent<Component>>& cache,
            entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<SetComponent<Component>>(
                cache, entityId, SetComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> replaceComponent(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<ReplaceComponent<Component>>(
                entityId, ReplaceComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheReplaceComponent(apply_ops_cache<ReplaceComponent<Component>>& cache,
            entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<ReplaceComponent<Component>>(
                cache, entityId, ReplaceComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Bool removeComponent(entity_id entityId) noexcept {
            return applyOperations<RemoveComponent<Component>>(entityId, RemoveComponent<Component>())
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Bool cacheRemoveComponent(
            apply_ops_cache<RemoveComponent<Component>>& cache, entity_id entityId) noexcept {
            return cacheApplyOperations<RemoveComponent<Component>>(cache, entityId, RemoveComponent<Component>())
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> getComponent(entity_id entityId) noexcept {
            return applyOperations<GetComponent<Component>>(entityId, GetComponent<Component>()).template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheGetComponent(
            apply_ops_cache<GetComponent<Component>>& cache, entity_id entityId) noexcept {
            return cacheApplyOperations<GetComponent<Component>>(cache, entityId, GetComponent<Component>())
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> getOrAddComponent(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<GetOrAddComponent<Component>>(
                entityId, GetOrAddComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheGetOrAddComponent(apply_ops_cache<GetOrAddComponent<Component>>& cache,
            entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<GetOrAddComponent<Component>>(
                cache, entityId, GetOrAddComponent<Component>(natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Bool hasComponent(entity_id entityId) noexcept {
            return applyOperations<HasComponent<Component>>(entityId, HasComponent<Component>()).template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Bool cacheHasComponent(apply_ops_cache<HasComponent<Component>>& cache, entity_id entityId) noexcept {
            return cacheApplyOperations<HasComponent<Component>>(cache, entityId, HasComponent<Component>())
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Option<Component> takeComponent(entity_id entityId) noexcept {
            return applyOperations<TakeComponent<Component>>(entityId, TakeComponent<Component>()).template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Option<Component> cacheTakeComponent(
            apply_ops_cache<TakeComponent<Component>>& cache, entity_id entityId) noexcept {
            return cacheApplyOperations<TakeComponent<Component>>(cache, entityId, TakeComponent<Component>())
                .template get<0>();
        }
        template<typename Component, typename Functor>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> updateComponent(entity_id entityId, Functor functor) noexcept {
            return applyOperations<UpdateComponent<Component, Functor>>(
                entityId, UpdateComponent<Component, Functor>(natl::move(functor)))
                .template get<0>();
        }
        template<typename Component, typename Functor>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheUpdateComponent(
            apply_ops_cache<UpdateComponent<Component, Functor>>& cache, entity_id entityId, Functor functor) noexcept {
            return cacheApplyOperations<UpdateComponent<Component, Functor>>(
                cache, entityId, UpdateComponent<Component, Functor>(natl::move(functor)))
                .template get<0>();
        }
        template<typename Component, typename Functor, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> updateOrAddComponent(
            entity_id entityId, Functor functor, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<UpdateOrAddComponent<Component, Functor>>(
                entityId, UpdateOrAddComponent<Component, Functor>(
                              natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename Functor, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheUpdateOrAddComponent(
            apply_ops_cache<UpdateOrAddComponent<Component, Functor>>& cache, entity_id entityId, Functor functor,
            ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<UpdateOrAddComponent<Component, Functor>>(cache, entityId,
                UpdateOrAddComponent<Component, Functor>(
                    natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename Functor, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> updateOrSetComponent(
            entity_id entityId, Functor functor, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<UpdateOrSetComponent<Component, Functor>>(
                entityId, UpdateOrSetComponent<Component, Functor>(
                              natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename Functor, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheUpdateOrSetComponent(
            apply_ops_cache<UpdateOrSetComponent<Component, Functor>>& cache, entity_id entityId, Functor functor,
            ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<UpdateOrSetComponent<Component, Functor>>(cache, entityId,
                UpdateOrSetComponent<Component, Functor>(
                    natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> swapComponent(
            entity_id entityId, entity_id otherEntityId) noexcept {
            return applyOperations<SwapComponent<Component, entity_id>>(
                entityId, SwapComponent<Component, entity_id>(otherEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> cacheSwapComponent(
            apply_ops_cache<SwapComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id otherEntityId) noexcept {
            return cacheApplyOperations<SwapComponent<Component, entity_id>>(
                cache, entityId, SwapComponent<Component, entity_id>(otherEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> swapExistingComponent(
            entity_id entityId, entity_id otherEntityId) noexcept {
            return applyOperations<SwapExistingComponent<Component, entity_id>>(
                entityId, SwapExistingComponent<Component, entity_id>(otherEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> cacheSwapExistingComponent(
            apply_ops_cache<SwapExistingComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id otherEntityId) noexcept {
            return cacheApplyOperations<SwapExistingComponent<Component, entity_id>>(
                cache, entityId, SwapExistingComponent<Component, entity_id>(otherEntityId))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> swapEnsureComponent(
            entity_id entityId, entity_id otherEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<SwapEnsureComponent<Component, entity_id>>(
                entityId, SwapEnsureComponent<Component, entity_id>(
                              otherEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>> cacheSwapEnsureComponent(
            apply_ops_cache<SwapEnsureComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id otherEntityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<SwapEnsureComponent<Component, entity_id>>(cache, entityId,
                SwapEnsureComponent<Component, entity_id>(
                    otherEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveAddComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<MoveAddComponent<Component, entity_id>>(
                entityId, MoveAddComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveAddComponent(apply_ops_cache<MoveAddComponent<Component, entity_id>>& cache,
            entity_id entityId, entity_id srcEntityId) noexcept {
            return cacheApplyOperations<MoveAddComponent<Component, entity_id>>(
                cache, entityId, MoveAddComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveReplaceComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<MoveReplaceComponent<Component, entity_id>>(
                entityId, MoveReplaceComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveReplaceComponent(
            apply_ops_cache<MoveReplaceComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId) noexcept {
            return cacheApplyOperations<MoveReplaceComponent<Component, entity_id>>(
                cache, entityId, MoveReplaceComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveSetComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<MoveSetComponent<Component, entity_id>>(
                entityId, MoveSetComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveSetComponent(apply_ops_cache<MoveSetComponent<Component, entity_id>>& cache,
            entity_id entityId, entity_id srcEntityId) noexcept {
            return cacheApplyOperations<MoveSetComponent<Component, entity_id>>(
                cache, entityId, MoveSetComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveOrAddComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<MoveOrAddComponent<Component, entity_id>>(entityId,
                MoveOrAddComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveOrAddComponent(
            apply_ops_cache<MoveOrAddComponent<Component, entity_id>>& cache, entity_id entityId, entity_id srcEntityId,
            ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<MoveOrAddComponent<Component, entity_id>>(cache, entityId,
                MoveOrAddComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveOrReplaceComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<MoveOrReplaceComponent<Component, entity_id>>(
                entityId, MoveOrReplaceComponent<Component, entity_id>(
                              srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveOrReplaceComponent(
            apply_ops_cache<MoveOrReplaceComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<MoveOrReplaceComponent<Component, entity_id>>(cache, entityId,
                MoveOrReplaceComponent<Component, entity_id>(
                    srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> moveOrSetComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<MoveOrSetComponent<Component, entity_id>>(entityId,
                MoveOrSetComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheMoveOrSetComponent(
            apply_ops_cache<MoveOrSetComponent<Component, entity_id>>& cache, entity_id entityId, entity_id srcEntityId,
            ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<MoveOrSetComponent<Component, entity_id>>(cache, entityId,
                MoveOrSetComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneAddComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<CloneAddComponent<Component, entity_id>>(
                entityId, CloneAddComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneAddComponent(
            apply_ops_cache<CloneAddComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId) noexcept {
            return cacheApplyOperations<CloneAddComponent<Component, entity_id>>(
                cache, entityId, CloneAddComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneReplaceComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<CloneReplaceComponent<Component, entity_id>>(
                entityId, CloneReplaceComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneReplaceComponent(
            apply_ops_cache<CloneReplaceComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId) noexcept {
            return cacheApplyOperations<CloneReplaceComponent<Component, entity_id>>(
                cache, entityId, CloneReplaceComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneSetComponent(entity_id entityId, entity_id srcEntityId) noexcept {
            return applyOperations<CloneSetComponent<Component, entity_id>>(
                entityId, CloneSetComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneSetComponent(
            apply_ops_cache<CloneSetComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId) noexcept {
            return cacheApplyOperations<CloneSetComponent<Component, entity_id>>(
                cache, entityId, CloneSetComponent<Component, entity_id>(srcEntityId))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneOrAddComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<CloneOrAddComponent<Component, entity_id>>(entityId,
                CloneOrAddComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneOrAddComponent(
            apply_ops_cache<CloneOrAddComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<CloneOrAddComponent<Component, entity_id>>(cache, entityId,
                CloneOrAddComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneOrReplaceComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<CloneOrReplaceComponent<Component, entity_id>>(
                entityId, CloneOrReplaceComponent<Component, entity_id>(
                              srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneOrReplaceComponent(
            apply_ops_cache<CloneOrReplaceComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<CloneOrReplaceComponent<Component, entity_id>>(cache, entityId,
                CloneOrReplaceComponent<Component, entity_id>(
                    srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cloneOrSetComponent(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return applyOperations<CloneOrSetComponent<Component, entity_id>>(entityId,
                CloneOrSetComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename Component, typename... ConstructArgs>
            requires(IsComponentC<Component>)
        natl::OptionPtr<Component> cacheCloneOrSetComponent(
            apply_ops_cache<CloneOrSetComponent<Component, entity_id>>& cache, entity_id entityId,
            entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            return cacheApplyOperations<CloneOrSetComponent<Component, entity_id>>(cache, entityId,
                CloneOrSetComponent<Component, entity_id>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...))
                .template get<0>();
        }
        template<typename... Q>
        static constexpr natl::Bool nativeQuery = (!(impl::tagObject<Q> || ...)) && (impl::requiredQuery<Q> || ...);
        template<typename... Q> struct Access {
            TagEcs* view = nullptr;
            apply_ops_cache<impl::query_get<Q>...> cache {};
            natl::Array<tag_id, sizeof...(Q)> ids {};
            [[no_unique_address]] impl::TagQueryMask<TagStorage> masks {};
            void prepare() noexcept {
                masks.reset();
                [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    auto one = [&]<natl::Size J, typename X>() {
                        using C = typename X::component_type;
                        if constexpr (IsTagC<C>) {
                            ids[J] = TagStorage::template findId<C>();
                            if constexpr (decltype(masks)::enabled && !IsIgnoreComponentObjectC<X>) {
                                if constexpr (impl::requiredQuery<X>) {
                                    masks.require(ids[J]);
                                } else if constexpr (IsWithoutComponentC<X>) {
                                    masks.exclude(ids[J]);
                                }
                            }
                        }
                    };
                    (one.template operator()<I, Q>(), ...);
                }(natl::MakeIndexSequenceFor<Q...> {});
            }
            template<typename Result> natl::Bool match(entity_id id, Result& out) noexcept {
                OperationsResult<impl::query_get<Q>...> result {};
                natl::OptionPtr<TagStorage> physical {};
                if constexpr ((impl::tagObject<Q> || ...)) {
                    physical = view->mEcs.template cacheGetComponent<TagStorage>(cache.tagGet, id);
                }
                if (!masks.matches(physical)) {
                    return false;
                }
                const natl::Bool passes = [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    auto one = [&]<natl::Size J, typename X>() {
                        using C = typename X::component_type;
                        if constexpr (IsTagC<C> && !IsIgnoreComponentObjectC<X> && !IsOptionComponentC<X>) {
                            const natl::Bool present = [&] {
                                if constexpr (decltype(masks)::enabled) {
                                    return impl::requiredQuery<X>;
                                } else {
                                    return physical.hasValue() && physical.value().containsId(ids[J]);
                                }
                            }();
                            result.template get<J>() = impl::marker<C>(present);
                            if constexpr (impl::requiredQuery<X>) {
                                return present;
                            } else if constexpr (IsWithoutComponentC<X>) {
                                return !present;
                            }
                        }
                        return true;
                    };
                    return (one.template operator()<I, Q>() && ...);
                }(natl::MakeIndexSequenceFor<Q...> {});
                if (!passes) {
                    return false;
                }
                [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    if constexpr (sizeof...(I) > 0) {
                        using All = natl::Tuple<impl::query_get<Q>...>;
                        auto r = view->mEcs.template cacheApplyOperations<natl::TupleElement<I, All>...>(
                            cache.normal, id, natl::TupleElement<I, All> {}...);
                        [&]<natl::Size... J>(natl::IndexSequence<J...>) {
                            ((result.template get<I>() = r.template get<J>()), ...);
                        }(natl::MakeIndexSequence<sizeof...(I)> {});
                    }
                }(impl::normal_indices<impl::query_get<Q>...> {});
                [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    auto one = [&]<natl::Size J, typename X>() {
                        using C = typename X::component_type;
                        if constexpr (IsTagC<C> && IsOptionComponentC<X>) {
                            result.template get<J>() =
                                impl::marker<C>(physical.hasValue() && physical.value().containsId(ids[J]));
                        }
                    };
                    (one.template operator()<I, Q>(), ...);
                }(natl::MakeIndexSequenceFor<Q...> {});
                return impl::fillJoined<Q...>(id, result, out);
            }
        };
        template<typename... Q> Access<Q...> access() noexcept {
            return {this, makeApplyOpsCache<impl::query_get<Q>...>()};
        }
        template<typename... Q, typename F>
        void candidates(F&& f, const natl::Array<tag_id, sizeof...(Q)>* ids = nullptr) noexcept {
            if constexpr (!(impl::requiredQuery<Q> || ...)) {
                mEcs.forEachLiveEntity(f);
            } else {
                constexpr auto none = sizeof...(Q);
                natl::Size best = none;
                natl::Size bestSize = natl::Limits<natl::Size>::max();
                natl::Bool measuredTags = false;
                [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                    auto choose = [&]<natl::Size J, typename X>() {
                        if constexpr (impl::requiredQuery<X>) {
                            if (bestSize == 0) {
                                return;
                            }
                            using C = typename X::component_type;
                            using Physical = natl::Conditional<IsTagC<C>, TagStorage, C>;
                            if constexpr (IsTagC<C>) {
                                if (!TagStorage::validId(ids ? (*ids)[J] : TagStorage::template findId<C>())) {
                                    bestSize = 0;
                                    return;
                                }
                                if (measuredTags) {
                                    return;
                                }
                                measuredTags = true;
                            }
                            const auto count = [&] {
                                if constexpr (requires { mEcs.template componentPopulation<Physical>(); }) {
                                    return mEcs.template componentPopulation<Physical>();
                                } else {
                                    return mEcs.template queryCount<WithComponent<Physical>>();
                                }
                            }();
                            if (best == none || count < bestSize) {
                                best = J;
                                bestSize = count;
                            }
                        }
                    };
                    (choose.template operator()<I, Q>(), ...);
                    if (bestSize == 0) {
                        return;
                    }
                    auto visit = [&]<natl::Size J, typename X>() {
                        if constexpr (impl::requiredQuery<X>) {
                            using C = typename X::component_type;
                            using Physical = natl::Conditional<IsTagC<C>, TagStorage, C>;
                            if (best == J) {
                                mEcs.template forEachWith<Physical>(f);
                            }
                        }
                    };
                    (visit.template operator()<I, Q>(), ...);
                }(natl::MakeIndexSequenceFor<Q...> {});
            }
        }
        template<typename... Q> struct QueryCache {
            natl::Conditional<nativeQuery<Q...>, typename World::template query_cache<Q...>, Access<Q...>> lookup;
            natl::Bool isValid() const noexcept {
                if constexpr (nativeQuery<Q...>) {
                    return lookup.isValid();
                } else {
                    return lookup.view != nullptr;
                }
            }
        };
        template<typename... Q> using query_cache = QueryCache<Q...>;
        template<typename... Q>
            requires(IsValidComponentQueriesC<Q...>)
        query_cache<Q...> makeQueryCache() noexcept {
            if constexpr (nativeQuery<Q...>) {
                return {mEcs.template makeQueryCache<Q...>()};
            } else {
                return {access<Q...>()};
            }
        }
        template<typename... Q>
            requires(IsValidComponentQueriesC<Q...>)
        query_cache<Q...> makeQueryCache(Q...) noexcept {
            return makeQueryCache<Q...>();
        }
        template<typename... Q>
        using query_iterator = natl::Conditional<nativeQuery<Q...>, typename World::template query_iterator<Q...>,
            impl::JoinedIterator<entity_id, QueryResult<entity_id, Q...>, Access<Q...>, Q...>>;
        template<typename... Q> using query_range = QueryRange<query_iterator<Q...>, entity_id, Q...>;
        template<typename... Q> query_iterator<Q...> cacheQueryIter(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template cacheQueryIter<Q...>(c.lookup);
            } else {
                c.lookup.prepare();
                natl::DynArray<entity_id> ids;
                candidates<Q...>(
                    [&](entity_id id) {
                        ids.pushBack(id);
                        return true;
                    },
                    &c.lookup.ids);
                return {natl::move(ids), c.lookup};
            }
        }
        template<typename... Q, typename F> natl::Size cacheQueryForEach(query_cache<Q...>& c, F&& f) noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template cacheQueryForEach<Q...>(c.lookup, natl::forward<F>(f));
            } else {
                natl::Size count = 0;
                auto& a = c.lookup;
                a.prepare();
                QueryResult<entity_id, Q...> r {};
                candidates<Q...>(
                    [&](entity_id id) {
                        if (a.match(id, r)) {
                            impl::invokeJoined<Q...>(r, f);
                            ++count;
                        }
                        return true;
                    },
                    &a.ids);
                return count;
            }
        }
        template<typename... Q> natl::Bool cacheQueryMatch(query_cache<Q...>& c, entity_id id) noexcept {
            if (!mEcs.isEntityAlive(id)) {
                return false;
            }
            if constexpr (nativeQuery<Q...> && IsValidComponentQueriesForQueriedOpC<Q...>) {
                return mEcs.template cacheQueryMatch<Q...>(c.lookup, id);
            } else {
                QueryResult<entity_id, Q...> r {};
                if constexpr (nativeQuery<Q...>) {
                    auto a = access<Q...>();
                    return a.match(id, r);
                } else {
                    c.lookup.prepare();
                    return c.lookup.match(id, r);
                }
            }
        }
        template<typename... Q> natl::Bool cacheQueryAny(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...> && IsValidComponentQueriesForQueriedOpC<Q...>) {
                return mEcs.template cacheQueryAny<Q...>(c.lookup);
            } else if constexpr (nativeQuery<Q...>) {
                return cacheQueryIter<Q...>(c) != EndQueryIterator {};
            } else {
                natl::Bool found = false;
                QueryResult<entity_id, Q...> r {};
                c.lookup.prepare();
                candidates<Q...>(
                    [&](entity_id id) {
                        found = c.lookup.match(id, r);
                        return !found;
                    },
                    &c.lookup.ids);
                return found;
            }
        }
        template<typename... Q> natl::Bool cacheQueryNone(query_cache<Q...>& c) noexcept {
            return !cacheQueryAny<Q...>(c);
        }
        template<typename... Q> natl::Size cacheQueryCount(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...> && IsValidComponentQueriesForQueriedOpC<Q...>) {
                return mEcs.template cacheQueryCount<Q...>(c.lookup);
            } else {
                return cacheQueryForEach<Q...>(c, [](auto&&...) {});
            }
        }
        template<typename... Q, typename F> natl::Size mutate(query_cache<Q...>& c, F&& f) noexcept {
            natl::DynArray<entity_id> ids;
            cacheQueryForEach<Q...>(c, [&](entity_id id, auto&&...) { ids.pushBack(id); });
            for (auto id : ids) {
                f(id);
            }
            return ids.size();
        }
        template<typename... Q>
            requires(IsValidComponentQueriesForQueriedOpC<Q...>)
        natl::Size cacheQueryRemoveAll(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template cacheQueryRemoveAll<Q...>(c.lookup);
            } else {
                using with_queries = natl::TypePackRemoveElementsIf<IsWithoutOrIgnoreComponentV, natl::TypePack<Q...>>;
                return [&]<typename... W>(natl::TypePack<W...>) {
                    auto ops = makeApplyOpsCache<RemoveComponent<typename W::component_type>...>();
                    return mutate<Q...>(c, [&](entity_id id) {
                        cacheApplyOperations(ops, id, RemoveComponent<typename W::component_type> {}...);
                    });
                }(with_queries {});
            }
        }
        template<typename... Q>
            requires(IsValidComponentQueriesForQueriedOpC<Q...>)
        natl::Size cacheQueryClearAll(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template cacheQueryClearAll<Q...>(c.lookup);
            } else {
                return mutate<Q...>(c, [&](entity_id id) { clearEntity(id); });
            }
        }
        template<typename... Q>
            requires(IsValidComponentQueriesForQueriedOpC<Q...>)
        natl::Size cacheQueryDestroyAll(query_cache<Q...>& c) noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template cacheQueryDestroyAll<Q...>(c.lookup);
            } else {
                return mutate<Q...>(c, [&](entity_id id) { destroyEntity(id); });
            }
        }
        template<typename... Q> auto cacheQueryRange(query_cache<Q...>& c) noexcept {
            return query_range<Q...>(cacheQueryIter<Q...>(c));
        }
        template<typename... Q, typename F> natl::Size queryForEach(F&& f) noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryForEach<Q...>(c, natl::forward<F>(f));
        }
        template<typename... Q, typename F>
            requires(sizeof...(Q) > 0)
        natl::Size queryForEach(F&& f, Q...) noexcept {
            return queryForEach<Q...>(natl::forward<F>(f));
        }
        template<typename... Q, typename F>
            requires(sizeof...(Q) > 0)
        natl::Size cacheQueryForEach(query_cache<Q...>& c, F&& f, Q...) noexcept {
            return cacheQueryForEach<Q...>(c, natl::forward<F>(f));
        }
        template<typename... Q> natl::Bool queryMatch(entity_id id) noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryMatch<Q...>(c, id);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        natl::Bool queryMatch(entity_id id, Q...) noexcept {
            return queryMatch<Q...>(id);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        natl::Bool cacheQueryMatch(query_cache<Q...>& c, entity_id id, Q...) noexcept {
            return cacheQueryMatch<Q...>(c, id);
        }
        template<typename... Q> auto queryIter() noexcept {
            if constexpr (nativeQuery<Q...>) {
                return mEcs.template queryIter<Q...>();
            } else {
                auto c = makeQueryCache<Q...>();
                return cacheQueryIter<Q...>(c);
            }
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryIter(Q...) noexcept {
            return queryIter<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryIter(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryIter<Q...>(c);
        }
        template<typename... Q> auto queryRange() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryRange<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryRange(Q...) noexcept {
            return queryRange<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryRange(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryRange<Q...>(c);
        }
        template<typename... Q> auto queryAny() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryAny<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryAny(Q...) noexcept {
            return queryAny<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryAny(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryAny<Q...>(c);
        }
        template<typename... Q> auto queryNone() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryNone<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryNone(Q...) noexcept {
            return queryNone<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryNone(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryNone<Q...>(c);
        }
        template<typename... Q> auto queryCount() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryCount<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryCount(Q...) noexcept {
            return queryCount<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryCount(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryCount<Q...>(c);
        }
        template<typename... Q> auto queryRemoveAll() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryRemoveAll<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryRemoveAll(Q...) noexcept {
            return queryRemoveAll<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryRemoveAll(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryRemoveAll<Q...>(c);
        }
        template<typename... Q> auto queryClearAll() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryClearAll<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryClearAll(Q...) noexcept {
            return queryClearAll<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryClearAll(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryClearAll<Q...>(c);
        }
        template<typename... Q> auto queryDestroyAll() noexcept {
            auto c = makeQueryCache<Q...>();
            return cacheQueryDestroyAll<Q...>(c);
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto queryDestroyAll(Q...) noexcept {
            return queryDestroyAll<Q...>();
        }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto cacheQueryDestroyAll(query_cache<Q...>& c, Q...) noexcept {
            return cacheQueryDestroyAll<Q...>(c);
        }
        template<typename... Q> auto makeCacheHelper() noexcept { return EcsQueryCacheHelper<TagEcs, Q...>(*this); }
        template<typename... Q>
            requires(sizeof...(Q) > 0)
        auto makeCacheHelper(Q...) noexcept {
            return makeCacheHelper<Q...>();
        }
        template<typename... Q> auto makeCacheHelper(query_cache<Q...>&& c) noexcept {
            return EcsQueryCacheHelper<TagEcs, Q...>(*this, natl::move(c));
        }
    };
    template<typename E> TagEcs(E&) -> TagEcs<E>;
    template<typename E, typename Storage = Tags> using TaggedEcs = TagEcs<E, Storage>;
    template<typename E, typename Registry = GlobalTagRegistry<>, natl::Size InlineCount = 4>
        requires(IsTagRegistryC<Registry>)
    using IdTagEcs = TagEcs<E, IdTags<Registry, InlineCount>>;
    template<typename E, natl::Size BitSize = 256, typename Registry = typename BitmapTags<BitSize>::tag_registry>
        requires(IsTagRegistryC<Registry>)
    using BitmapTagEcs = TagEcs<E, BitmapTags<BitSize, Registry>>;
    template<typename E, typename Storage = Tags> using TagEcsImpl = TagEcs<E, Storage>;
}
