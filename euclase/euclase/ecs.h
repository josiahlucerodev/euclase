#pragma once

// own
#include "component.h"
#include "componentRegistry.h"
#include "entity.h"
#include "entityRegistry.h"
//@export
namespace euclase {
    template<typename EcsType>
    concept IsEcsC =
        requires(EcsType& ecs, typename EcsType::entity_id entityId, natl::Size amount) {
            typename EcsType::entity_registry;
            typename EcsType::component_registry;
            typename EcsType::component_id;
            typename EcsType::component_info;
            { ecs.createEntity() } -> natl::SameAs<typename EcsType::entity_id>;
            { ecs.destroyEntity(entityId) } -> natl::SameAs<natl::Bool>;
            { ecs.clearEntity(entityId) } -> natl::SameAs<natl::Bool>;
            { ecs.cloneEntity(entityId) } -> natl::SameAs<typename EcsType::entity_id>;
            { ecs.entityCount() } -> natl::SameAs<natl::Size>;
            { ecs.clear() } -> natl::SameAs<void>;
            { ecs.reserveEntities(amount) } -> natl::SameAs<void>;
            { ecs.template registerComponent<natl::i64>() } -> natl::SameAs<natl::Bool>;
            { ecs.template isComponentRegistered<natl::i64>() } -> natl::SameAs<natl::Bool>;
            { ecs.template addComponent<natl::i64>(entityId) } -> natl::SameAs<natl::OptionPtr<natl::i64>>;
            { ecs.template setComponent<natl::i64>(entityId) } -> natl::SameAs<natl::OptionPtr<natl::i64>>;
            { ecs.template getComponent<natl::i64>(entityId) } -> natl::SameAs<natl::OptionPtr<natl::i64>>;
            { ecs.template hasComponent<natl::i64>(entityId) } -> natl::SameAs<natl::Bool>;
            { ecs.template removeComponent<natl::i64>(entityId) } -> natl::SameAs<natl::Bool>;
            {
                ecs.template makeApplyOpsCache<GetComponent<natl::i64>>()
            } -> natl::SameAs<typename EcsType::template apply_ops_cache<GetComponent<natl::i64>>>;
            {
                ecs.template makeQueryCache<WithComponent<natl::i64>>()
            } -> natl::SameAs<typename EcsType::template query_cache<WithComponent<natl::i64>>>;
        }
        && IsEntityIdC<typename EcsType::entity_id>
        && IsComponentIdC<typename EcsType::component_id>
        && IsComponentInfoC<typename EcsType::component_info>
        && IsEntityRegistryC<typename EcsType::entity_registry>
        && IsComponentRegistryC<typename EcsType::component_registry>;
    template<typename EcsType> constexpr inline natl::Bool IsEcs = IsEcsC<EcsType>;
    template<typename EcsType> struct IsEcsV : natl::BoolConstant<IsEcsC<EcsType>> {};

    template<typename Ecs, typename... ComponentQueries>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    struct EcsQueryCacheHelper {
    private:
        Ecs& mEcs;
        typename Ecs::template query_cache<ComponentQueries...> mCache;

    public:
        EcsQueryCacheHelper(Ecs& ecs, typename Ecs::template query_cache<ComponentQueries...>&& cache) noexcept
            : mEcs(ecs), mCache(natl::move(cache)) {}
        EcsQueryCacheHelper(Ecs& ecs) noexcept
            : mEcs(ecs), mCache(ecs.template makeQueryCache<ComponentQueries...>()) {}

    public:
        natl::Bool queryAny() noexcept { return mEcs.template cacheQueryAny<ComponentQueries...>(mCache); }
        natl::Bool queryNone() noexcept { return mEcs.template cacheQueryNone<ComponentQueries...>(mCache); }
        natl::Size queryCount() noexcept { return mEcs.template cacheQueryCount<ComponentQueries...>(mCache); }
        template<typename Functor>
            requires(IsTypeQueryFunctionC<Functor, typename Ecs::entity_id, ComponentQueries...>)
        natl::Size queryForEach(Functor&& func) noexcept {
            return mEcs.template cacheQueryForEach<ComponentQueries...>(mCache, natl::forward<Functor>(func));
        }
        auto queryIter() noexcept { return mEcs.template cacheQueryIter<ComponentQueries...>(mCache); }
        natl::Bool queryMatch(auto entityId) noexcept {
            return mEcs.template cacheQueryMatch<ComponentQueries...>(mCache, entityId);
        }
        natl::Size queryRemoveAll() noexcept { return mEcs.template cacheQueryRemoveAll<ComponentQueries...>(mCache); }
        natl::Size queryClearAll() noexcept { return mEcs.template cacheQueryClearAll<ComponentQueries...>(mCache); }
        natl::Size queryDestroyAll() noexcept {
            return mEcs.template cacheQueryDestroyAll<ComponentQueries...>(mCache);
        }
    };
    template<typename Ecs, typename... ComponentQueries>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper(Ecs& ecs) noexcept {
        return EcsQueryCacheHelper<Ecs, ComponentQueries...>(ecs);
    }
    template<typename Ecs, typename... ComponentQueries>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper(
        Ecs& ecs, typename Ecs::template query_cache<ComponentQueries...>&& cache) noexcept {
        return EcsQueryCacheHelper<Ecs, ComponentQueries...>(ecs, natl::move(cache));
    }
    template<typename EntityId> constexpr void ecsEntityDestoryFuncNoop(const EntityId&) noexcept {
    }
    template<typename EntityRegistry, typename ComponentRegistry, template<typename, typename> typename EcsModule>
        requires(IsEntityRegistryC<EntityRegistry>
                 && (IsComponentRegistryC<ComponentRegistry> || IsMultiEcsComponentRegistryC<ComponentRegistry>) )
    struct Ecs {
    public:
        using entity_registry = EntityRegistry;
        using entity_id = entity_registry::entity_id;
        using component_registry = ComponentRegistry;
        using component_id = component_registry::component_id;
        using component_info = component_registry::component_info;
        using ecs_module = EcsModule<entity_registry, component_registry>;

        constexpr inline static natl::Bool isMulti = IsMultiEcsComponentRegistryC<component_registry>;
        template<typename... ComponentOps> struct ApplyOpsCache {
            natl::Size mRevision = 0;
            ComponentsIgnoreMask<ComponentOps...> mIgnoreMask;
            ComponentInfos<component_info, ComponentOps...> mComponentInfos;
            ecs_module::template apply_ops_cache<ComponentOps...> mModuleCache;
        };
        template<typename... ComponentOps> using apply_ops_cache = ApplyOpsCache<ComponentOps...>;
        template<typename... ComponentQueries> struct QueryCache {
            natl::Bool mIsValid = false;
            natl::Size mRevision = 0;
            ComponentsIgnoreMask<ComponentQueries...> mIgnoreMask;
            ComponentInfos<component_info, ComponentQueries...> mComponentInfos;
            ecs_module::template query_cache<ComponentQueries...> mModuleCache;
            constexpr natl::Bool isValid() const noexcept { return mIsValid; }
        };
        template<typename... ComponentQueries> using query_cache = QueryCache<ComponentQueries...>;

        template<typename... ComponentQueries>
        using query_iterator = ecs_module::template query_iterator<ComponentQueries...>;
        template<typename... ComponentQueries>
        using query_range = ecs_module::template query_range<ComponentQueries...>;
        // template<typename... ComponentQueries>

    private:
        entity_registry mEntityRegistry;
        component_registry mComponentRegistry;
        ecs_module mEcsModule;
        natl::Size mCacheRevision = 1;

    public:
        Ecs() noexcept {
            if constexpr (requires { mEcsModule.init(mEntityRegistry); }) {
                mEcsModule.init(mEntityRegistry);
            }
        };
        ~Ecs() noexcept {};
        ecs_module& module() noexcept { return mEcsModule; }
        template<typename C, natl::Size vModuleIndex = 0>
            requires(IsComponentC<C>)
        natl::Bool registerComponent() noexcept {
            if constexpr (isMulti && requires { ecs_module::modulesNum; }) {
                static_assert(vModuleIndex < ecs_module::modulesNum, "Invalid hybrid module index");
            } else {
                static_assert(vModuleIndex == 0);
            }
            if (!mComponentRegistry.template has<C>()) {
                component_info& componentInfo = mComponentRegistry.template add<C>();
                if constexpr (isMulti) {
                    componentInfo.mEcsIndex = static_cast<EcsIndex>(vModuleIndex);
                }
                mEcsModule.template registerComponent<C>(componentInfo);
                ++mCacheRevision;
                return true;
            } else {
                return false;
            }
        }
        template<typename C>
            requires(IsComponentC<C>)
        natl::Bool isComponentRegistered() noexcept {
            return mComponentRegistry.template has<C>();
        }
        void reserveEntities(natl::Size amount) noexcept { mEntityRegistry.reserve(amount); }
        template<typename Component>
            requires(IsComponentC<Component>)
        void reserveComponent(natl::Size amount) noexcept {
            natl::OptionPtr<component_info> optionComponentInfo = mComponentRegistry.template get<Component>();
            if (!optionComponentInfo.hasValue()) {
                return;
            }
            mEcsModule.template reserveComponent<Component>(optionComponentInfo.value(), amount);
        }
        void clear() noexcept {
            mEcsModule.clear();
            mEntityRegistry.clear();
            ++mCacheRevision;
        }
        entity_id createEntity() noexcept {
            entity_id entityId = mEntityRegistry.create();
            if (entityId == InvalidEntityId<entity_id>) {
                return entityId;
            }
            if (!mEcsModule.createEntity(entityId)) {
                mEntityRegistry.destroy(entityId);
                return InvalidEntityId<entity_id>;
            }
            return entityId;
        }
        natl::Bool destroyEntity(entity_id entityId) noexcept {
            if (!isEntityAlive(entityId)) {
                return false;
            }
            mEcsModule.destroyEntity(entityId);
            return mEntityRegistry.destroy(entityId);
        }
        natl::Bool clearEntity(entity_id entityId) noexcept {
            return isEntityAlive(entityId) && mEcsModule.clearEntity(entityId);
        }
        natl::Bool swapEntity(entity_id aEntityId, entity_id bEntityId) noexcept {
            if (!isEntityAlive(aEntityId) || !isEntityAlive(bEntityId)) {
                return false;
            }
            return mEcsModule.swapEntity(aEntityId, bEntityId);
        }
        natl::Bool moveEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (!isEntityAlive(dstEntityId) || !isEntityAlive(srcEntityId)) {
                return false;
            }
            return mEcsModule.moveEntity(dstEntityId, srcEntityId);
        }
        entity_id cloneEntity(entity_id entityId) noexcept {
            if (!isEntityAlive(entityId)) {
                return InvalidEntityId<entity_id>;
            }
            entity_id cloneEntityId = mEntityRegistry.create();
            if (cloneEntityId == InvalidEntityId<entity_id>) {
                return cloneEntityId;
            }

            if (!mEcsModule.createEntity(cloneEntityId) || !mEcsModule.cloneEntity(cloneEntityId, entityId)) {
                mEcsModule.destroyEntity(cloneEntityId);
                mEntityRegistry.destroy(cloneEntityId);
                return InvalidEntityId<entity_id>;
            }
            return cloneEntityId;
        }
        natl::Bool mergeEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (!isEntityAlive(dstEntityId) || !isEntityAlive(srcEntityId)) {
                return false;
            }
            return mEcsModule.mergeEntity(dstEntityId, srcEntityId);
        }
        natl::Size entityCount() const noexcept { return mEntityRegistry.size(); }
        natl::Bool isEntityAlive(entity_id id) const noexcept {
            if constexpr (requires { mEntityRegistry.contains(id); }) {
                return mEntityRegistry.contains(id);
            } else {
                return id != InvalidEntityId<entity_id>;
            }
        }
        template<typename F> void forEachLiveEntity(F&& f) noexcept {
            if constexpr (requires { mEntityRegistry.forEachLive(f); }) {
                mEntityRegistry.forEachLive(f);
            } else {
                static_assert(
                    requires { mEntityRegistry.forEachLive(f); },
                    "Queries without a required component need an enumerable entity registry");
            }
        }
        template<typename C> natl::Size componentPopulation() noexcept {
            auto info = mComponentRegistry.template get<C>();
            if (!info.hasValue()) {
                return 0;
            }
            if constexpr (requires { mEcsModule.template componentPopulation<C>(info.value()); }) {
                return mEcsModule.template componentPopulation<C>(info.value());
            } else if constexpr (requires { mEcsModule.componentPopulation(info.value()); }) {
                return mEcsModule.componentPopulation(info.value());
            } else {
                return queryCount<WithComponent<C>>();
            }
        }
        // Internal streaming driver for joined/tag queries. A false callback result stops enumeration.
        template<typename C, typename F> void forEachWith(F&& f) noexcept {
            auto info = mComponentRegistry.template get<C>();
            if (!info.hasValue()) {
                return;
            }
            if constexpr (requires { mEcsModule.template visitRequiredComponent<C>(info.value(), f); }) {
                mEcsModule.template visitRequiredComponent<C>(info.value(), f);
            } else {
                auto it = queryIter<WithComponent<C>>();
                for (; it != EndQueryIterator {}; ++it) {
                    if (!f(it.entityId())) {
                        break;
                    }
                }
            }
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        apply_ops_cache<ComponentOps...> makeApplyOpsCache() noexcept {
            apply_ops_cache<ComponentOps...> cache {};
            cache.mRevision = mCacheRevision;
            cache.mComponentInfos = getComponentInfos<ComponentOps...>(cache.mIgnoreMask);
            cache.mModuleCache =
                mEcsModule.template makeApplyOpsCache<ComponentOps...>(cache.mIgnoreMask, cache.mComponentInfos);
            return cache;
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        apply_ops_cache<ComponentOps...> makeApplyOpsCache(ComponentOps...) noexcept {
            return makeApplyOpsCache<ComponentOps...>();
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        OperationsResult<ComponentOps...> applyOperations(
            const entity_id& entity, ComponentOps&&... componentOp) noexcept {
            OperationsResult<ComponentOps...> result {};
            if (!isEntityAlive(entity)) {
                return result;
            }
            ComponentsIgnoreMask<ComponentOps...> ignoreMask;
            ComponentInfos<component_info, ComponentOps...> componentInfos =
                getComponentInfos<ComponentOps...>(ignoreMask);
            mEcsModule.template applyOperations<ComponentOps...>(
                ignoreMask, componentInfos, result, entity, natl::forward<ComponentOps>(componentOp)...);
            return result;
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        OperationsResult<ComponentOps...> cacheApplyOperations(
            apply_ops_cache<ComponentOps...>& cache, const entity_id& entity, ComponentOps&&... componentOp) noexcept {
            OperationsResult<ComponentOps...> result {};
            if (!isEntityAlive(entity)) {
                return result;
            }
            if (cache.mRevision != mCacheRevision) {
                cache = makeApplyOpsCache<ComponentOps...>();
            }
            mEcsModule.template cacheApplyOperations<ComponentOps...>(cache.mModuleCache, cache.mIgnoreMask,
                cache.mComponentInfos, result, entity, natl::forward<ComponentOps>(componentOp)...);
            return result;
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
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_cache<ComponentQueries...> makeQueryCache() noexcept {
            query_cache<ComponentQueries...> cache {};
            cache.mRevision = mCacheRevision;
            cache.mIsValid = validQueryComponentInfos<ComponentQueries...>(cache.mIgnoreMask, cache.mComponentInfos);
            if (cache.mIsValid) {
                cache.mModuleCache =
                    mEcsModule.template makeQueryCache<ComponentQueries...>(cache.mIgnoreMask, cache.mComponentInfos);
            }
            return cache;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_cache<ComponentQueries...> makeQueryCache(ComponentQueries...) noexcept {
            return makeQueryCache<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryAny() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Bool(false), [&](auto& ignoreMask, auto& components) -> natl::Bool {
                    return mEcsModule.template queryAny<ComponentQueries...>(ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryAny(ComponentQueries...) noexcept {
            return queryAny<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryAny(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Bool(false), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Bool {
                    return mEcsModule.template cacheQueryAny<ComponentQueries...>(cache, ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryAny(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryAny<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryNone() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Bool(true), [&](auto& ignoreMask, auto& components) -> natl::Bool {
                    return mEcsModule.template queryNone<ComponentQueries...>(ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryNone(ComponentQueries...) noexcept {
            return queryNone<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryNone(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Bool(true), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Bool {
                    return mEcsModule.template cacheQueryNone<ComponentQueries...>(cache, ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryNone(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryNone<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryCount() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Size(0), [&](auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template queryCount<ComponentQueries...>(ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryCount(ComponentQueries...) noexcept {
            return queryCount<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryCount(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Size(0), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template cacheQueryCount<ComponentQueries...>(cache, ignoreMask, components);
                });
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size queryForEach(Functor&& func) noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Size(0), [&](auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template queryForEach<ComponentQueries...>(
                        ignoreMask, components, natl::forward<Functor>(func));
                });
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size queryForEach(Functor&& func, ComponentQueries...) noexcept {
            return queryForEach<ComponentQueries...>(natl::forward<Functor>(func));
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size cacheQueryForEach(query_cache<ComponentQueries...>& cache, Functor&& func) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Size(0), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template cacheQueryForEach<ComponentQueries...>(
                        cache, ignoreMask, components, natl::forward<Functor>(func));
                });
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size cacheQueryForEach(
            query_cache<ComponentQueries...>& cache, Functor&& func, ComponentQueries...) noexcept {
            return cacheQueryForEach<ComponentQueries...>(cache, natl::forward<Functor>(func));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_iterator<ComponentQueries...> queryIter() noexcept {
            return runQueryOp<ComponentQueries...>(query_iterator<ComponentQueries...> {},
                [&](auto& ignoreMask, auto& components) -> query_iterator<ComponentQueries...> {
                    return mEcsModule.template queryIter<ComponentQueries...>(
                        ignoreMask, components, QueryResult<entity_id, ComponentQueries...> {});
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_iterator<ComponentQueries...> queryIter(ComponentQueries...) noexcept {
            return queryIter<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_iterator<ComponentQueries...> cacheQueryIter(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(cache, query_iterator<ComponentQueries...> {},
                [&](auto& cache, auto& ignoreMask, auto& components) -> query_iterator<ComponentQueries...> {
                    return mEcsModule.template cacheQueryIter<ComponentQueries...>(
                        cache, ignoreMask, components, QueryResult<entity_id, ComponentQueries...> {});
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_iterator<ComponentQueries...> cacheQueryIter(
            query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryIter<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto queryRange() noexcept {
            return query_range<ComponentQueries...>(queryIter<ComponentQueries...>());
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto queryRange(ComponentQueries...) noexcept {
            return queryRange<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto cacheQueryRange(query_cache<ComponentQueries...>& cache) noexcept {
            return query_range<ComponentQueries...>(cacheQueryIter<ComponentQueries...>(cache));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto cacheQueryRange(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryRange<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryMatch(entity_id entityId) noexcept {
            return runQueryOp<ComponentQueries...>(false, [&](auto& ignoreMask, auto& components) -> natl::Bool {
                return mEcsModule.template queryMatch<ComponentQueries...>(ignoreMask, components, entityId);
            });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryMatch(query_cache<ComponentQueries...>& cache, entity_id entityId) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, false, [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Bool {
                    return mEcsModule.template cacheQueryMatch<ComponentQueries...>(
                        cache, ignoreMask, components, entityId);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryMatch(
            query_cache<ComponentQueries...>& cache, entity_id entityId, ComponentQueries...) noexcept {
            return cacheQueryMatch<ComponentQueries...>(cache, entityId);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryRemoveAll() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Size(0), [&](auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template queryRemoveAll<ComponentQueries...>(ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryRemoveAll(ComponentQueries...) noexcept {
            return queryRemoveAll<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryRemoveAll(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Size(0), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template cacheQueryRemoveAll<ComponentQueries...>(cache, ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryRemoveAll(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryRemoveAll<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryClearAll() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Size(0), [&](auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template queryClearAll<ComponentQueries...>(ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryClearAll(ComponentQueries...) noexcept {
            return queryClearAll<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryClearAll(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Size(0), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template cacheQueryClearAll<ComponentQueries...>(cache, ignoreMask, components);
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryClearAll(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryClearAll<ComponentQueries...>(cache);
        }
        void ecsEntityDestroyFunc(const entity_id& entityId) noexcept { mEntityRegistry.destroy(entityId); }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryDestroyAll() noexcept {
            return runQueryOp<ComponentQueries...>(
                natl::Size(0), [&](auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template queryDestroyAll<ComponentQueries...>(
                        ignoreMask, components, [this](const entity_id& entityId) { ecsEntityDestroyFunc(entityId); });
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryDestroyAll(ComponentQueries...) noexcept {
            return queryDestroyAll<ComponentQueries...>();
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryDestroyAll(query_cache<ComponentQueries...>& cache) noexcept {
            return runCacheQueryOp<ComponentQueries...>(
                cache, natl::Size(0), [&](auto& cache, auto& ignoreMask, auto& components) -> natl::Size {
                    return mEcsModule.template cacheQueryDestroyAll<ComponentQueries...>(cache, ignoreMask, components,
                        [this](const entity_id& entityId) { ecsEntityDestroyFunc(entityId); });
                });
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryDestroyAll(query_cache<ComponentQueries...>& cache, ComponentQueries...) noexcept {
            return cacheQueryDestroyAll<ComponentQueries...>(cache);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper() noexcept {
            return EcsQueryCacheHelper<Ecs, ComponentQueries...>(*this);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper(ComponentQueries...) noexcept {
            return EcsQueryCacheHelper<Ecs, ComponentQueries...>(*this);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper(
            query_cache<ComponentQueries...>&& cache) noexcept {
            return EcsQueryCacheHelper<Ecs, ComponentQueries...>(*this, natl::move(cache));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        EcsQueryCacheHelper<Ecs, ComponentQueries...> makeCacheHelper(
            query_cache<ComponentQueries...>&& cache, ComponentQueries...) noexcept {
            return EcsQueryCacheHelper<Ecs, ComponentQueries...>(*this, natl::move(cache));
        }

    private:
        template<typename... ComponentObjects>
        ComponentInfos<component_info, ComponentObjects...> getComponentInfos(
            ComponentsIgnoreMask<ComponentObjects...>& ignoreMask) noexcept {
            ComponentInfos<component_info, ComponentObjects...> componentInfos {};
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentObject>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentObject>) {
                    using component_type = ComponentObject::component_type;
                    component_info& componentInfo = componentInfos[vI];
                    if constexpr (IsIgnoreComponentObjectC<ComponentObject>) {
                        componentInfo.componentId() = InvalidComponentId<component_id>;
                        ignoreMask[vI] = true;
                    } else {
                        natl::OptionPtr<component_info> optionComponentInfo =
                            mComponentRegistry.template get<component_type>();
                        if (optionComponentInfo.hasValue()) {
                            componentInfo = optionComponentInfo.value();
                            ignoreMask[vI] = false;
                        } else {
                            ignoreMask[vI] = true;
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentObjects>()), ...);
            }(natl::MakeIndexSequenceFor<ComponentObjects...> {});
            return componentInfos;
        }
        template<typename... ComponentQueries>
        natl::Bool validQueryComponentInfos(ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            natl::Bool success = [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) -> natl::Bool {
                auto action = [&]<natl::Size vI, typename ComponentQuery>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentQuery>) -> natl::Bool {
                    using component_type = ComponentQuery::component_type;
                    component_info& componentInfo = componentInfos[vI];
                    if constexpr (IsIgnoreComponentObjectC<ComponentQuery>) {
                        componentInfo.componentId() = InvalidComponentId<component_id>;
                        ignoreMask[vI] = true;
                    } else {
                        natl::OptionPtr<component_info> optionComponentInfo =
                            mComponentRegistry.template get<component_type>();
                        if (optionComponentInfo.hasValue()) {
                            componentInfo = optionComponentInfo.value();
                            ignoreMask[vI] = false;
                        } else {
                            componentInfo.componentId() = InvalidComponentId<component_id>;
                            ignoreMask[vI] = true;
                        }
                    }

                    if constexpr (IsReadComponentC<ComponentQuery>
                                  || IsWriteComponentC<ComponentQuery>
                                  || IsWithComponentC<ComponentQuery>) {
                        return componentInfo.componentId() != InvalidComponentId<component_id>;
                    }

                    return true;
                };
                return (
                    action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentQueries>()) && ...);
            }(natl::MakeIndexSequenceFor<ComponentQueries...> {});
            return success;
        }
        template<typename... ComponentQueries, typename Functor, typename ReturnValue>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        ReturnValue runQueryOp(const ReturnValue& errorReturn, Functor&& functor) noexcept {
            ComponentsIgnoreMask<ComponentQueries...> ignoreMask;
            ComponentInfos<component_info, ComponentQueries...> componentInfos {};
            if (!validQueryComponentInfos<ComponentQueries...>(ignoreMask, componentInfos)) {
                return errorReturn;
            }
            return functor(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries, typename Functor, typename ReturnValue>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        ReturnValue runCacheQueryOp(
            query_cache<ComponentQueries...>& cache, const ReturnValue& errorReturn, Functor&& functor) noexcept {
            if (cache.mRevision != mCacheRevision) {
                cache = makeQueryCache<ComponentQueries...>();
            }
            if (!cache.isValid()) {
                return errorReturn;
            }
            return functor(cache.mModuleCache, cache.mIgnoreMask, cache.mComponentInfos);
        }
    };
    template<typename ComponentInfo, typename SubComponentObjectsTypePack, typename... ComponentObjects>
        requires(natl::IsTypePackC<SubComponentObjectsTypePack>)
    auto getSubComponentInfos(const ComponentInfos<ComponentInfo, ComponentObjects...>& componentInfos) noexcept {
        return [&]<typename... SubComponentObjects>(natl::TypePack<SubComponentObjects...>) {
            ComponentInfos<ComponentInfo, SubComponentObjects...> subComponentInfos;
            natl::indexFor(
                [&]<natl::Size vI, typename SubComponentObject>() {
                    constexpr natl::Size subIndex = vI;
                    constexpr natl::Size index = natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV,
                        SubComponentObject, natl::TypePack<ComponentObjects...>>;
                    static_assert(index != natl::IndexNotFound::value);
                    subComponentInfos[subIndex] = componentInfos[index];
                },
                SubComponentObjectsTypePack {});
            return subComponentInfos;
        }(SubComponentObjectsTypePack {});
    }
    template<typename SubComponentObjectsTypePack, typename... ComponentObjects>
        requires(natl::IsTypePackC<SubComponentObjectsTypePack>)
    auto getSubIgnoreMask(const ComponentsIgnoreMask<ComponentObjects...>& ignoreMask) noexcept {
        return [&]<typename... SubComponentObjects>(natl::TypePack<SubComponentObjects...>) {
            ComponentsIgnoreMask<SubComponentObjects...> subIgnoreMask {};
            natl::indexFor(
                [&]<natl::Size vI, typename SubComponentObject>() {
                    constexpr natl::Size subIndex = vI;
                    constexpr natl::Size index = natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV,
                        SubComponentObject, natl::TypePack<ComponentObjects...>>;
                    static_assert(index != natl::IndexNotFound::value);
                    subIgnoreMask[subIndex] = ignoreMask[index];
                },
                SubComponentObjectsTypePack {});
            return subIgnoreMask;
        }(SubComponentObjectsTypePack {});
    }
    template<typename EcsModule> struct EcsModuleCacheEnhancer {
    public:
        using Derived = EcsModule;
        Derived& derived() noexcept { return static_cast<Derived&>(*this); }
        const Derived& derived() const noexcept { return static_cast<const Derived&>(*this); }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        void applyOperations(auto& ignoreMask, auto& componentInfos, auto& result, auto& entity,
            ComponentOps&&... componentOps) noexcept {
            typename EcsModule::template apply_ops_cache<ComponentOps...> cache =
                derived().template makeApplyOpsCache<ComponentOps...>(ignoreMask, componentInfos);
            return derived().template cacheApplyOperations<ComponentOps...>(
                cache, ignoreMask, componentInfos, result, entity, natl::forward<ComponentOps>(componentOps)...);
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        void cacheApplyOperations(auto& cache, auto& ignoreMask, auto& componentInfos, auto& result, auto& entity,
            ComponentOps&&... componentOps) noexcept {
            return derived().template applyOperations<ComponentOps...>(
                ignoreMask, componentInfos, result, entity, natl::forward<ComponentOps>(componentOps)...);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryAny(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryAny<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryAny(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryAny<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryNone(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryNone<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryNone(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryNone<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryCount(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryCount<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryCount(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryCount<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        natl::Size queryForEach(auto& ignoreMask, auto& componentInfos, Functor&& func) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryForEach<ComponentQueries...>(
                cache, ignoreMask, componentInfos, natl::forward<Functor>(func));
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        natl::Size cacheQueryForEach(auto& cache, auto& ignoreMask, auto& componentInfos, Functor&& func) noexcept {
            return derived().template queryForEach<ComponentQueries...>(
                ignoreMask, componentInfos, natl::forward<Functor>(func));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto queryIter(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryIter<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries, typename Result>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto queryIter(auto& ignoreMask, auto& componentInfos, Result result) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryIter<ComponentQueries...>(
                cache, ignoreMask, componentInfos, natl::move(result));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        auto cacheQueryIter(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryIter<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryMatch(auto& ignoreMask, auto& componentInfos, auto entityId) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryMatch<ComponentQueries...>(cache, ignoreMask, componentInfos, entityId);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryMatch(auto& cache, auto& ignoreMask, auto& componentInfos, auto entityId) noexcept {
            return derived().template queryMatch<ComponentQueries...>(ignoreMask, componentInfos, entityId);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryRemoveAll(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryRemoveAll<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryRemoveAll(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryRemoveAll<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryClearAll(auto& ignoreMask, auto& componentInfos) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryClearAll<ComponentQueries...>(cache, ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryClearAll(auto& cache, auto& ignoreMask, auto& componentInfos) noexcept {
            return derived().template queryClearAll<ComponentQueries...>(ignoreMask, componentInfos);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size queryDestroyAll(auto& ignoreMask, auto& componentInfos, auto&& destoryEntityFunc) noexcept {
            typename EcsModule::template query_cache<ComponentQueries...> cache =
                derived().template makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return derived().template cacheQueryDestroyAll<ComponentQueries...>(
                cache, ignoreMask, componentInfos, destoryEntityFunc);
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryDestroyAll(
            auto& cache, auto& ignoreMask, auto& componentInfos, auto&& destoryEntityFunc) noexcept {
            return derived().template queryDestroyAll<ComponentQueries...>(
                ignoreMask, componentInfos, destoryEntityFunc);
        }
    };
} // namespace euclase
