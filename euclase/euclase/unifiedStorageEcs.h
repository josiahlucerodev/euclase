#pragma once

// natl
#include <natl/container/flatHashMap.h>
#include <natl/container/persistentHashMap.h>
#include <natl/processing/generator.h>
#include <natl/util/inplacePolymorphic.h>

// own
#include "component.h"
#include "componentRegistry.h"
#include "ecs.h"
#include "entity.h"
//@export
namespace euclase {
    template<typename EntityId, typename ComponentId> struct UnifiedStorageComponentStorageI {
    public:
        using entity_id = EntityId;
        using component_id = ComponentId;
        using entity_func = natl::Function<natl::Bool(EntityId)>;

        component_id mComponentId;
        UnifiedStorageComponentStorageI(component_id componentId) noexcept : mComponentId(componentId) {}
        virtual ~UnifiedStorageComponentStorageI() noexcept = default;

        virtual natl::Size size() noexcept = 0;
        virtual void reserve(natl::Size amount) noexcept = 0;
        virtual void clear() noexcept = 0;
        virtual void foreachEntity(entity_func& entityFunc) noexcept = 0;
        virtual natl::Generator<entity_id> entityIter() noexcept = 0;
        virtual natl::Bool contains(entity_id entityId) noexcept = 0;
        virtual natl::Byte* add(entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* set(entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* replace(entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Bool remove(entity_id entityId) noexcept = 0;
        virtual natl::Byte* get(entity_id entityId) noexcept = 0;
        virtual natl::Byte* getOrAdd(entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Bool has(entity_id entityId) noexcept = 0;
        virtual natl::Bool take(entity_id entityId, natl::Byte* dst) noexcept = 0;
        virtual natl::Byte* update(entity_id entityId) noexcept = 0;
        virtual natl::Tuple<natl::Byte*, natl::Bool> updateOrAdd(
            entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Tuple<natl::Byte*, natl::Bool> updateOrSet(
            entity_id entityId, natl::Byte* component) noexcept = 0;
        virtual natl::Tuple<natl::Byte*, natl::Byte*> swap(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Tuple<natl::Byte*, natl::Byte*> swapExisting(
            entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Tuple<natl::Byte*, natl::Byte*> swapEnsure(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* moveAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* moveReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* moveSet(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* moveOrAdd(entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* moveOrReplace(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* moveOrSet(entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* cloneAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* cloneReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* cloneSet(entity_id dstEntityId, entity_id srcEntityId) noexcept = 0;
        virtual natl::Byte* cloneOrAdd(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* cloneOrReplace(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
        virtual natl::Byte* cloneOrSet(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept = 0;
    };
    template<typename EntityRegistry, typename ComponentRegistry, typename Alloc,
        template<typename, typename, typename> typename ComponentStorage>
        requires(
            IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry> && natl::IsAllocatorC<Alloc>)
    struct UnifiedStorageEcsImpl
        : public EcsModuleCacheEnhancer<
              UnifiedStorageEcsImpl<EntityRegistry, ComponentRegistry, Alloc, ComponentStorage>> {
    public:
        template<typename OtherEntityRegistry, typename OtherComponentRegistry>
        using rebind = UnifiedStorageEcsImpl<OtherEntityRegistry, OtherComponentRegistry, Alloc, ComponentStorage>;

        using entity_registry = EntityRegistry;
        using entity_id = entity_registry::entity_id;
        using component_registry = ComponentRegistry;
        using component_id = component_registry::component_id;
        using component_info = component_registry::component_info;
        using alloc = Alloc;
        using size_type = typename entity_id::value_type;
        using self_type = UnifiedStorageEcsImpl;

    private:
        using component_storage_i = UnifiedStorageComponentStorageI<entity_id, component_id>;
        template<typename Component> using component_storage = ComponentStorage<Component, entity_id, component_id>;
        using inplace_component_storage = natl::FullInplacePolymorphic<component_storage_i, 64, 8>;

    public:
        template<typename... ComponentOps> struct ApplyOpsCache {
            natl::Tuple<component_storage<typename ComponentOps::component_type>*...> mComponentStorages;
        };
        template<typename... ComponentOps> using apply_ops_cache = ApplyOpsCache<ComponentOps...>;
        template<typename... ComponentQueries> struct QueryCache {
            natl::Tuple<component_storage<typename ComponentQueries::component_type>*...> mComponentStorages;
            StandardQueryCategory mQueryCategory;
            natl::Bool mSmallestCandidateStoragePopulated;
            component_storage_i* mSmallestCandidateStorage;
            natl::Bool mEntitiesPopulated;
            natl::FlatHashSetAlloc<entity_id, alloc> mEntitiesSet;
        };
        template<typename... ComponentQueries> using query_cache = QueryCache<ComponentQueries...>;
        template<typename Result, typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        struct QueryIterator {
            using query_result = Result;

            using iterator = QueryIterator;
            using difference_type = natl::PtrDiff;
            using value_type = query_result;
            using reference = value_type&;
            using const_reference = const value_type&;
            using pointer = value_type*;
            using const_pointer = const value_type*;
            using iterator_category = natl::ForwardIteratorTag;
            using size_type = natl::Size;

            using filtered_component_queries_tp = ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>;

            using filtered_component_queries_with_cid_tp =
                filtered_component_queries_tp::template add_front<component_id>;
            using filtered_component_queries_with_cinfo_tp =
                filtered_component_queries_tp::template add_front<component_info>;

            using sub_ignore_mask = natl::InstantiateWithTypePack<ComponentsIgnoreMask, filtered_component_queries_tp>;

            using sub_component_ids =
                natl::InstantiateWithTypePack<ComponentIds, filtered_component_queries_with_cid_tp>;

            using sub_component_infos =
                natl::InstantiateWithTypePack<ComponentInfos, filtered_component_queries_with_cinfo_tp>;

        private:
            using query_result_generator = natl::Generator<query_result>;
            struct QueryData {
            public:
                UnifiedStorageEcsImpl* mEcs;
                natl::Bool mHasLocalCache;
                query_cache<ComponentQueries...> mLocalCache;
                query_cache<ComponentQueries...>* mExternalCache;
                ComponentsIgnoreMask<ComponentQueries...> mIgnoreMask;
                ComponentInfos<component_info, ComponentQueries...> mComponentInfos;
                query_result mInitialResult;
            };
            natl::Bool mIsEnd;
            natl::Bool mUseExternalCache;
            natl::Size mQueryIndex;
            UnifiedStorageEcsImpl* mEcs;
            query_cache<ComponentQueries...>* mExternalCache;
            ComponentsIgnoreMask<ComponentQueries...> mIgnoreMask;
            ComponentInfos<component_info, ComponentQueries...> mComponentInfos;
            query_result mQueryResult;
            query_result_generator mQueryGenerator;
            typename query_result_generator::iterator mQueryIter;

        public:
            QueryIterator() noexcept
                : mIsEnd(true), mUseExternalCache(false), mQueryIndex(0), mEcs(nullptr), mExternalCache(nullptr) {}
            QueryIterator(UnifiedStorageEcsImpl* ecs, query_cache<ComponentQueries...>&& localCache,
                const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
                const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
                query_result result = {}) noexcept
                : mIsEnd(true), mUseExternalCache(false), mQueryIndex(0), mEcs(ecs), mExternalCache(nullptr),
                  mIgnoreMask(ignoreMask), mComponentInfos(componentInfos) {
                QueryData queryData;
                queryData.mEcs = ecs;
                queryData.mHasLocalCache = true;
                queryData.mLocalCache = natl::move(localCache);
                queryData.mExternalCache = nullptr;
                queryData.mIgnoreMask = ignoreMask;
                queryData.mComponentInfos = componentInfos;
                queryData.mInitialResult = natl::move(result);

                init(natl::move(queryData));
            }
            QueryIterator(UnifiedStorageEcsImpl* ecs, query_cache<ComponentQueries...>* externalCache,
                const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
                const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
                query_result result = {}) noexcept
                : mIsEnd(true), mUseExternalCache(true), mQueryIndex(0), mEcs(ecs), mExternalCache(externalCache),
                  mIgnoreMask(ignoreMask), mComponentInfos(componentInfos) {
                QueryData queryData;
                queryData.mEcs = ecs;
                queryData.mHasLocalCache = false;
                queryData.mExternalCache = externalCache;
                queryData.mIgnoreMask = ignoreMask;
                queryData.mComponentInfos = componentInfos;
                queryData.mInitialResult = natl::move(result);

                init(natl::move(queryData));
            }
            QueryIterator(const QueryIterator& other) noexcept
                : mIsEnd(true), mUseExternalCache(other.mUseExternalCache), mQueryIndex(0), mEcs(other.mEcs),
                  mExternalCache(other.mExternalCache), mIgnoreMask(other.mIgnoreMask),
                  mComponentInfos(other.mComponentInfos), mQueryResult(other.mQueryResult), mQueryGenerator() {
                reconstruct(other.mQueryIndex);
            }
            QueryIterator(QueryIterator&& other) noexcept = default;
            QueryIterator& operator=(const QueryIterator& other) noexcept {
                if (this == &other) {
                    return *this;
                }

                QueryIterator newIterator(other);
                *this = natl::move(newIterator);
                return *this;
            }
            QueryIterator& operator=(QueryIterator&& other) noexcept = default;
            iterator& operator++() noexcept {
                if (mIsEnd) {
                    return *this;
                }

                ++mQueryIter;
                ++mQueryIndex;

                if (mQueryIter == mQueryGenerator.end()) {
                    mIsEnd = true;
                    return *this;
                }

                mQueryResult = *mQueryIter;
                return *this;
            }
            constexpr reference operator*() noexcept { return mQueryResult; }
            constexpr pointer operator->() noexcept { return &mQueryResult; }
            natl::Bool operator==(EndQueryIterator) const noexcept { return mIsEnd; }
            natl::Bool operator!=(EndQueryIterator) const noexcept { return !mIsEnd; }
            constexpr entity_id entityId() const noexcept { return mQueryResult.template get<0>(); }

        private:
            void reconstruct(natl::Size queryIndex) noexcept {
                mQueryIndex = 0;

                if (mEcs == nullptr) {
                    mIsEnd = true;
                    return;
                }

                QueryData queryData;
                queryData.mEcs = mEcs;
                queryData.mIgnoreMask = mIgnoreMask;
                queryData.mComponentInfos = mComponentInfos;
                queryData.mInitialResult = mQueryResult;

                if (mUseExternalCache && mExternalCache != nullptr && mExternalCache->mEntitiesPopulated) {
                    queryData.mHasLocalCache = false;
                    queryData.mExternalCache = mExternalCache;
                } else {
                    mUseExternalCache = false;
                    mExternalCache = nullptr;

                    queryData.mHasLocalCache = true;
                    queryData.mLocalCache =
                        mEcs->template makeQueryCache<ComponentQueries...>(mIgnoreMask, mComponentInfos);
                    queryData.mExternalCache = nullptr;
                }

                init(natl::move(queryData));

                while (mQueryIndex < queryIndex && !mIsEnd) {
                    ++(*this);
                }
            }
            void init(QueryData&& queryData) noexcept {
                mIsEnd = false;
                mQueryGenerator = query(natl::move(queryData));
                mQueryIter = mQueryGenerator.begin();

                if (mQueryIter == mQueryGenerator.end()) {
                    mIsEnd = true;
                } else {
                    mQueryResult = *mQueryIter;
                }
            }
            static query_result makeQueryResult(const query_result& initialResult) noexcept {
                if constexpr (natl::IsSameC<query_result, QueryResult<entity_id, ComponentQueries...>>) {
                    return {};
                } else {
                    return initialResult;
                }
            }
            static natl::Bool populateQueryResult(query_cache<ComponentQueries...>& cache,
                const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask, entity_id entityId,
                query_result& queryResult) noexcept {
                queryResult.template get<0>() = entityId;
                return natl::indexForAll(
                    [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                        if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                            return true;
                        }

                        using component_type = ComponentQuery::component_type;
                        component_storage<component_type>* componentStorage =
                            cache.mComponentStorages.template get<vI>();

                        if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>) {
                            if (componentStorage == nullptr) {
                                return false;
                            }

                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(entityId));
                            if (component == nullptr) {
                                return false;
                            }

                            constexpr natl::Size argIndex = 1
                                                          + natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV,
                                                              ComponentQuery, filtered_component_queries_tp>;
                            queryResult.template get<argIndex>() = component;
                            return true;
                        } else if constexpr (IsOptionComponentC<ComponentQuery>) {
                            constexpr natl::Size argIndex = 1
                                                          + natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV,
                                                              ComponentQuery, filtered_component_queries_tp>;

                            if (componentStorage == nullptr) {
                                queryResult.template get<argIndex>() = nullptr;
                            } else {
                                queryResult.template get<argIndex>() =
                                    reinterpret_cast<component_type*>(componentStorage->get(entityId));
                            }
                            return true;
                        } else if constexpr (IsWithComponentC<ComponentQuery>) {
                            return componentStorage != nullptr && componentStorage->contains(entityId);
                        } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                            return componentStorage == nullptr || !componentStorage->contains(entityId);
                        } else {
                            natl::unreachable();
                        }
                    },
                    natl::TypePack<ComponentQueries...> {});
            }
            natl::Generator<query_result> query(QueryData queryData) noexcept {
                if (queryData.mEcs == nullptr) {
                    co_return;
                }

                query_cache<ComponentQueries...>* cachePtr =
                    queryData.mHasLocalCache ? &queryData.mLocalCache : queryData.mExternalCache;
                if (cachePtr == nullptr) {
                    co_return;
                }

                query_cache<ComponentQueries...>& cache = *cachePtr;

                if (cache.mEntitiesPopulated) {
                    for (entity_id entityId : cache.mEntitiesSet) {
                        query_result queryResult = makeQueryResult(queryData.mInitialResult);
                        if (populateQueryResult(cache, queryData.mIgnoreMask, entityId, queryResult)) {
                            co_yield queryResult;
                        }
                    }
                    co_return;
                }

                cache.mEntitiesSet.clear();

                if (cache.mQueryCategory == StandardQueryCategory::noRestriction) {
                    for (auto idAndComponentStorage : queryData.mEcs->mComponentStorages) {
                        component_storage_i* componentStorage = idAndComponentStorage.value().get();

                        for (entity_id entityId : componentStorage->entityIter()) {
                            if (!cache.mEntitiesSet.insert(entityId).insertSuccessful()) {
                                continue;
                            }

                            query_result queryResult = makeQueryResult(queryData.mInitialResult);
                            if (populateQueryResult(cache, queryData.mIgnoreMask, entityId, queryResult)) {
                                co_yield queryResult;
                            }
                        }
                    }
                } else if (cache.mQueryCategory == StandardQueryCategory::hasWhitelist) {
                    if (!cache.mSmallestCandidateStoragePopulated) {
                        queryData.mEcs->template populateCacheSmallestCandidate<ComponentQueries...>(
                            cache, queryData.mIgnoreMask, queryData.mComponentInfos);
                    }

                    if (cache.mSmallestCandidateStorage != nullptr) {
                        for (entity_id entityId : cache.mSmallestCandidateStorage->entityIter()) {
                            query_result queryResult = makeQueryResult(queryData.mInitialResult);
                            if (!populateQueryResult(cache, queryData.mIgnoreMask, entityId, queryResult)) {
                                continue;
                            }

                            co_yield queryResult;
                        }
                    }
                } else if (cache.mQueryCategory == StandardQueryCategory::blacklist) {
                    natl::FlatHashSetAlloc<entity_id, alloc> entitiesSet;
                    typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                        entitiesSet.insert(entityId);
                        return true;
                    };

                    for (auto idAndComponentStorage : queryData.mEcs->mComponentStorages) {
                        component_storage_i* componentStorage = idAndComponentStorage.value().get();
                        componentStorage->foreachEntity(entityFunc);
                    }

                    for (entity_id entityId : entitiesSet) {
                        query_result queryResult = makeQueryResult(queryData.mInitialResult);
                        if (populateQueryResult(cache, queryData.mIgnoreMask, entityId, queryResult)) {
                            co_yield queryResult;
                        }
                    }
                } else {
                    natl::unreachable();
                }
            }
        };
        template<typename... ComponentQueries>
        using query_iterator = QueryIterator<QueryResult<entity_id, ComponentQueries...>, ComponentQueries...>;

        template<typename... ComponentQueries>
        using query_range = QueryRange<query_iterator<ComponentQueries...>, entity_id, ComponentQueries...>;

    private:
        natl::PersistentHashMapAlloc<component_id, inplace_component_storage> mComponentStorages;

    public:
        UnifiedStorageEcsImpl() noexcept = default;
        UnifiedStorageEcsImpl(const UnifiedStorageEcsImpl& other) noexcept = delete;
        UnifiedStorageEcsImpl(UnifiedStorageEcsImpl&& other) noexcept
            : mComponentStorages(natl::move(other.mComponentStorages)) {}
        ~UnifiedStorageEcsImpl() noexcept = default;

        UnifiedStorageEcsImpl& operator=(const UnifiedStorageEcsImpl& other) noexcept = delete;
        UnifiedStorageEcsImpl& operator=(UnifiedStorageEcsImpl&& other) noexcept {
            mComponentStorages = natl::move(other.mComponentStorages);
            return self();
        }
        UnifiedStorageEcsImpl& assign(UnifiedStorageEcsImpl&& other) noexcept {
            mComponentStorages = natl::move(other.mComponentStorages);
            return self();
        }
        constexpr self_type& self() noexcept { return *this; }
        constexpr const self_type& self() const noexcept { return *this; }
        template<typename C>
            requires(IsComponentC<C>)
        void registerComponent(component_info& componentInfo) noexcept {
            inplace_component_storage componentStorage;
            componentStorage.template construct<component_storage<C>>(componentInfo.componentId());
            mComponentStorages.insert(componentInfo.componentId(), natl::move(componentStorage));
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        void reserveComponent(component_info& componentInfo, natl::Size amount) noexcept {
            auto keyValueOption = mComponentStorages.find(componentInfo.componentId());
            if (!keyValueOption.hasValue()) {
                return;
            }
            component_storage<Component>* componentStorage =
                static_cast<component_storage<Component>*>(keyValueOption.value().value().get());
            componentStorage->reserve(amount);
        }
        natl::Size componentPopulation(const component_info& info) noexcept {
            auto storage = mComponentStorages.find(info.componentId());
            return storage.hasValue() ? storage.value().value().get()->size() : 0;
        }
        template<typename C, typename F> void visitRequiredComponent(const component_info& info, F&& f) noexcept {
            auto storage = mComponentStorages.find(info.componentId());
            if (!storage.hasValue()) {
                return;
            }
            typename component_storage_i::entity_func visitor = [&](entity_id id) -> natl::Bool {
                return f(id);
            };
            storage.value().value().get()->foreachEntity(visitor);
        }
        void clear() noexcept {
            for (auto idAndComponentStorage : mComponentStorages) {
                component_storage_i* componentStorage = idAndComponentStorage.value().get();
                componentStorage->clear();
            }
        }
        natl::Bool createEntity(entity_id) noexcept { return true; }
        natl::Bool destroyEntity(entity_id entityId) noexcept { return clearEntity(entityId); }
        natl::Bool clearEntity(entity_id entityId) noexcept {
            for (auto idAndComponentStorage : mComponentStorages) {
                idAndComponentStorage.value().get()->remove(entityId);
            }
            return true;
        }
        natl::Bool swapEntity(entity_id aEntityId, entity_id bEntityId) noexcept {
            if (aEntityId == bEntityId) {
                return true;
            }
            for (auto idAndComponentStorage : mComponentStorages) {
                idAndComponentStorage.value().get()->swap(aEntityId, bEntityId);
            }
            return true;
        }
        natl::Bool moveEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (dstEntityId == srcEntityId) {
                return true;
            }
            clearEntity(dstEntityId);
            for (auto idAndComponentStorage : mComponentStorages) {
                idAndComponentStorage.value().get()->moveSet(dstEntityId, srcEntityId);
            }
            return true;
        }
        natl::Bool cloneEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (dstEntityId == srcEntityId) {
                return true;
            }
            clearEntity(dstEntityId);
            for (auto idAndComponentStorage : mComponentStorages) {
                idAndComponentStorage.value().get()->cloneSet(dstEntityId, srcEntityId);
            }
            return true;
        }
        natl::Bool mergeEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (dstEntityId == srcEntityId) {
                return true;
            }
            for (auto idAndComponentStorage : mComponentStorages) {
                component_storage_i* componentStorage = idAndComponentStorage.value().get();
                if (!componentStorage->contains(srcEntityId)) {
                    continue;
                }
                if (componentStorage->contains(dstEntityId)) {
                    componentStorage->remove(srcEntityId);
                } else {
                    componentStorage->moveAdd(dstEntityId, srcEntityId);
                }
            }
            return true;
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        apply_ops_cache<ComponentOps...> makeApplyOpsCache(const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept {
            apply_ops_cache<ComponentOps...> cache;
            populateCache<apply_ops_cache<ComponentOps...>, ComponentOps...>(cache, ignoreMask, componentInfos);
            return cache;
        }
        template<typename... ComponentOps, typename Result>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        void cacheApplyOperations(apply_ops_cache<ComponentOps...>& cache,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>&, Result& result, const entity_id& entity,
            ComponentOps&&... componentOps) noexcept {
            auto action = [&]<natl::Size vI, typename ComponentOp>(ComponentOp&& componentOp) {
                if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                    return;
                }

                using component_type = ComponentOp::component_type;
                component_storage<component_type>* componentStorage = cache.mComponentStorages.template get<vI>();
                if (componentStorage == nullptr) {
                    return;
                }

                auto& operationResult = result.template get<vI>();
                auto toComponentPtr = [](natl::Byte* component) -> component_type* {
                    return reinterpret_cast<component_type*>(component);
                };

                if constexpr (IsAddComponentC<ComponentOp>) {
                    operationResult =
                        toComponentPtr(componentStorage->add(entity, reinterpret_cast<natl::Byte*>(&componentOp.data)));
                } else if constexpr (IsSetComponentC<ComponentOp>) {
                    operationResult =
                        toComponentPtr(componentStorage->set(entity, reinterpret_cast<natl::Byte*>(&componentOp.data)));
                } else if constexpr (IsReplaceComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(
                        componentStorage->replace(entity, reinterpret_cast<natl::Byte*>(&componentOp.data)));
                } else if constexpr (IsRemoveComponentC<ComponentOp>) {
                    operationResult = componentStorage->remove(entity);
                } else if constexpr (IsGetComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->get(entity));
                } else if constexpr (IsGetOrAddComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(
                        componentStorage->getOrAdd(entity, reinterpret_cast<natl::Byte*>(&componentOp.data)));
                } else if constexpr (IsHasComponentC<ComponentOp>) {
                    operationResult = componentStorage->has(entity);
                } else if constexpr (IsTakeComponentC<ComponentOp>) {
                    alignas(component_type) natl::Byte takenStorage[sizeof(component_type)];
                    if (componentStorage->take(entity, takenStorage)) {
                        component_type* taken = reinterpret_cast<component_type*>(takenStorage);
                        operationResult = natl::Option<component_type>(natl::move(*taken));
                        natl::deconstruct(taken);
                    }
                } else if constexpr (IsUpdateComponentC<ComponentOp>) {
                    component_type* component = toComponentPtr(componentStorage->update(entity));
                    if (component != nullptr) {
                        componentOp.mFunctor(*component);
                        operationResult = component;
                    }
                } else if constexpr (IsUpdateOrAddComponentC<ComponentOp>) {
                    auto updateResult =
                        componentStorage->updateOrAdd(entity, reinterpret_cast<natl::Byte*>(&componentOp.mDefault));
                    component_type* component = toComponentPtr(updateResult.template get<0>());
                    if (component != nullptr && updateResult.template get<1>()) {
                        componentOp.mFunctor(*component);
                    }
                    operationResult = component;
                } else if constexpr (IsUpdateOrSetComponentC<ComponentOp>) {
                    auto updateResult =
                        componentStorage->updateOrSet(entity, reinterpret_cast<natl::Byte*>(&componentOp.mDefault));
                    component_type* component = toComponentPtr(updateResult.template get<0>());
                    if (component != nullptr && updateResult.template get<1>()) {
                        componentOp.mFunctor(*component);
                    }
                    operationResult = component;
                } else if constexpr (IsSwapComponentC<ComponentOp>) {
                    auto swapResult = componentStorage->swap(entity, componentOp.mEntityId);
                    operationResult.template get<0>() = toComponentPtr(swapResult.template get<0>());
                    operationResult.template get<1>() = toComponentPtr(swapResult.template get<1>());
                } else if constexpr (IsSwapExistingComponentC<ComponentOp>) {
                    auto swapResult = componentStorage->swapExisting(entity, componentOp.mEntityId);
                    operationResult.template get<0>() = toComponentPtr(swapResult.template get<0>());
                    operationResult.template get<1>() = toComponentPtr(swapResult.template get<1>());
                } else if constexpr (IsSwapEnsureComponentC<ComponentOp>) {
                    auto swapResult = componentStorage->swapEnsure(
                        entity, componentOp.mEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault));
                    operationResult.template get<0>() = toComponentPtr(swapResult.template get<0>());
                    operationResult.template get<1>() = toComponentPtr(swapResult.template get<1>());
                } else if constexpr (IsMoveAddComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveAdd(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsMoveReplaceComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveReplace(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsMoveSetComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveSet(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsMoveOrAddComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveOrAdd(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                } else if constexpr (IsMoveOrReplaceComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveOrReplace(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                } else if constexpr (IsMoveOrSetComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->moveOrSet(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                } else if constexpr (IsCloneAddComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneAdd(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsCloneReplaceComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneReplace(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsCloneSetComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneSet(entity, componentOp.mSrcEntityId));
                } else if constexpr (IsCloneOrAddComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneOrAdd(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                } else if constexpr (IsCloneOrReplaceComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneOrReplace(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                } else if constexpr (IsCloneOrSetComponentC<ComponentOp>) {
                    operationResult = toComponentPtr(componentStorage->cloneOrSet(
                        entity, componentOp.mSrcEntityId, reinterpret_cast<natl::Byte*>(&componentOp.mDefault)));
                }
            };

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                (action.template operator()<vIndices, ComponentOps>(natl::forward<ComponentOps>(componentOps)), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_cache<ComponentQueries...> makeQueryCache(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            query_cache<ComponentQueries...> cache;
            populateCache<query_cache<ComponentQueries...>, ComponentQueries...>(cache, ignoreMask, componentInfos);

            const StandardQueryCategory queryCategory = getStandardQueryCategory<ComponentQueries...>(ignoreMask);
            cache.mQueryCategory = queryCategory;
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mSmallestCandidateStorage = nullptr;
            cache.mEntitiesPopulated = false;

            return cache;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryAny(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;

            natl::Bool any = false;
            cacheUnpopulatedForEachEntity(cache, ignoreMask, componentInfos, [&](entity_id) -> natl::Bool {
                any = true;
                return false;
            });
            return any;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryNone(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;

            natl::Bool none = true;
            cacheUnpopulatedForEachEntity(cache, ignoreMask, componentInfos, [&](entity_id) -> natl::Bool {
                none = false;
                return false;
            });
            return none;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryCount(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;

            natl::Size count = 0;
            cacheUnpopulatedForEachEntity(cache, ignoreMask, componentInfos, [&](entity_id) -> natl::Bool {
                count += 1;
                return true;
            });
            return count;
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size cacheQueryForEach(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Functor&& func) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;
            auto invoke = [&](entity_id entityId) {
                [&]<typename... ComponentQueriesWithArg>(natl::TypePack<ComponentQueriesWithArg...>) {
                    func(entityId,
                        getQueryArg<query_cache<ComponentQueries...>, ComponentQueriesWithArg, ComponentQueries...>(
                            cache, entityId)...);
                }(ComponentQueriesThatResultInArgsTypePack<ComponentQueries...> {});
            };

            natl::Size count = 0;
            cacheUnpopulatedForEachEntity(cache, ignoreMask, componentInfos, [&](entity_id entityId) -> natl::Bool {
                count += 1;
                invoke(entityId);
                return true;
            });
            return count;
        }
        template<typename... ComponentQueries, typename Result = QueryResult<entity_id, ComponentQueries...>>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        QueryIterator<Result, ComponentQueries...> queryIter(
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Result result = {}) noexcept {
            query_cache<ComponentQueries...> cache = makeQueryCache<ComponentQueries...>(ignoreMask, componentInfos);
            return QueryIterator<Result, ComponentQueries...>(
                this, natl::move(cache), ignoreMask, componentInfos, natl::move(result));
        }
        template<typename... ComponentQueries, typename Result = QueryResult<entity_id, ComponentQueries...>>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        QueryIterator<Result, ComponentQueries...> cacheQueryIter(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Result result = {}) noexcept {
            query_cache<ComponentQueries...> localCache {};
            localCache.mComponentStorages = cache.mComponentStorages;
            localCache.mQueryCategory = cache.mQueryCategory;
            localCache.mSmallestCandidateStoragePopulated = false;
            localCache.mSmallestCandidateStorage = nullptr;
            localCache.mEntitiesPopulated = false;
            return QueryIterator<Result, ComponentQueries...>(
                this, natl::move(localCache), ignoreMask, componentInfos, natl::move(result));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryMatch(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>&, entity_id entityId) noexcept {
            return natl::indexForAll(
                [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                        return true;
                    }

                    using component_type = ComponentQuery::component_type;
                    component_storage<component_type>* componentStorage = cache.mComponentStorages.template get<vI>();

                    if constexpr (IsWithComponentC<ComponentQuery>) {
                        return componentStorage != nullptr && componentStorage->contains(entityId);
                    } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                        return componentStorage == nullptr || !componentStorage->contains(entityId);
                    } else {
                        natl::unreachable();
                    }
                },
                natl::TypePack<ComponentQueries...> {});
        }
        template<typename ComponentQuery>
        using ToRemoveComponentT = ComponentObjectTransform<ComponentQuery, RemoveComponent>;
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryRemoveAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;
            populateCacheEntities<ComponentQueries...>(cache, ignoreMask, componentInfos);

            if (cache.mEntitiesSet.isEmpty()) {
                cache.mEntitiesPopulated = false;
                return 0;
            }

            using with_components_tp =
                natl::TypePackRemoveElementsIf<IsWithoutOrIgnoreComponentV, natl::TypePack<ComponentQueries...>>;
            using remove_components_tp = decltype([]<typename... Q>(natl::TypePack<Q...>) {
                return natl::TypePack<RemoveComponent<typename Q::component_type>...> {};
            }(with_components_tp {}));

            auto subIgnoreMask = getSubIgnoreMask<with_components_tp, ComponentQueries...>(ignoreMask);
            auto subComponentInfos =
                getSubComponentInfos<component_info, with_components_tp, ComponentQueries...>(componentInfos);
            auto applyOpsCache = [&]<typename... RemoveComponents>(natl::TypePack<RemoveComponents...>) {
                return makeApplyOpsCache<RemoveComponents...>(subIgnoreMask, subComponentInfos);
            }(remove_components_tp {});

            for (entity_id entityId : cache.mEntitiesSet) {
                [&]<typename... RemoveComponents>(natl::TypePack<RemoveComponents...>) {
                    OperationsResult<RemoveComponents...> result {};
                    cacheApplyOperations<RemoveComponents...>(
                        applyOpsCache, subIgnoreMask, subComponentInfos, result, entityId, RemoveComponents()...);
                }(remove_components_tp {});
            }

            const natl::Size count = cache.mEntitiesSet.size();
            cache.mEntitiesSet.clear();
            cache.mEntitiesPopulated = false;
            return count;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryClearAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;
            populateCacheEntities<ComponentQueries...>(cache, ignoreMask, componentInfos);

            for (entity_id entityId : cache.mEntitiesSet) {
                clearEntity(entityId);
            }

            const natl::Size count = cache.mEntitiesSet.size();
            cache.mEntitiesSet.clear();
            cache.mEntitiesPopulated = false;
            return count;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryDestroyAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
            auto&& destroyEntityFunc) noexcept {
            cache.mSmallestCandidateStoragePopulated = false;
            cache.mEntitiesPopulated = false;
            populateCacheEntities<ComponentQueries...>(cache, ignoreMask, componentInfos);

            for (entity_id entityId : cache.mEntitiesSet) {
                destroyEntity(entityId);
                destroyEntityFunc(entityId);
            }

            const natl::Size count = cache.mEntitiesSet.size();
            cache.mEntitiesSet.clear();
            cache.mEntitiesPopulated = false;
            return count;
        }

    private:
        template<typename CacheType, typename... ComponentObjects>
        void populateCache(CacheType& cache, const ComponentsIgnoreMask<ComponentObjects...>& ignoreMask,
            const ComponentInfos<component_info, ComponentObjects...>& componentInfos) noexcept {
            natl::indexFor(
                [&]<natl::Size vI, typename ComponentObject>() {
                    using component_type = ComponentObject::component_type;
                    component_storage<component_type>* componentStorage = nullptr;

                    if constexpr (!IsIgnoreComponentObjectC<ComponentObject>) {
                        if (!ignoreMask[vI]) {
                            const component_info& componentInfo = componentInfos[vI];
                            auto keyValueOption = mComponentStorages.find(componentInfo.componentId());
                            if (keyValueOption.hasValue()) {
                                componentStorage = static_cast<component_storage<component_type>*>(
                                    keyValueOption.value().value().get());
                            }
                        }
                    }

                    cache.mComponentStorages.template get<vI>() = componentStorage;
                },
                natl::TypePack<ComponentObjects...> {});
        }
        template<typename... ComponentQueries>
        static void populateCacheSmallestCandidate(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>&) noexcept {
            component_storage_i* smallestCandidateStorage = nullptr;
            natl::Size smallestSize = natl::Limits<natl::Size>::max();

            natl::indexForAll(
                [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                    if (ignoreMask[vI]) {
                        return true;
                    }

                    if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                  || IsWithComponentC<ComponentQuery>) {
                        using component_type = ComponentQuery::component_type;
                        component_storage<component_type>* componentStorage =
                            cache.mComponentStorages.template get<vI>();

                        if (componentStorage == nullptr) {
                            smallestCandidateStorage = nullptr;
                            return false;
                        }

                        const natl::Size size = componentStorage->size();
                        if (size == 0) {
                            smallestCandidateStorage = nullptr;
                            return false;
                        }

                        if (size < smallestSize) {
                            smallestSize = size;
                            smallestCandidateStorage = componentStorage;
                        }
                    }

                    return true;
                },
                natl::TypePack<ComponentQueries...> {});

            cache.mSmallestCandidateStorage = smallestCandidateStorage;
            cache.mSmallestCandidateStoragePopulated = true;
        }
        template<typename... ComponentQueries>
        void populateCacheEntities(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            if (cache.mEntitiesPopulated) {
                return;
            }

            cache.mEntitiesSet.clear();

            if (cache.mQueryCategory == StandardQueryCategory::noRestriction) {
                typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                    cache.mEntitiesSet.insert(entityId);
                    return true;
                };
                for (auto idAndComponentStorage : mComponentStorages) {
                    component_storage_i* componentStorage = idAndComponentStorage.value().get();
                    componentStorage->foreachEntity(entityFunc);
                }
            } else if (cache.mQueryCategory == StandardQueryCategory::hasWhitelist) {
                if (!cache.mSmallestCandidateStoragePopulated) {
                    populateCacheSmallestCandidate<ComponentQueries...>(cache, ignoreMask, componentInfos);
                }

                if (cache.mSmallestCandidateStorage != nullptr) {
                    typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                        const natl::Bool match = natl::indexForAll(
                            [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                                if (ignoreMask[vI]
                                    || IsOptionComponentC<ComponentQuery> || IsIgnoreComponentObjectC<ComponentQuery>) {
                                    return true;
                                }

                                using component_type = ComponentQuery::component_type;
                                component_storage<component_type>* componentStorage =
                                    cache.mComponentStorages.template get<vI>();

                                if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                              || IsWithComponentC<ComponentQuery>) {
                                    return componentStorage != nullptr && componentStorage->contains(entityId);
                                } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                                    return componentStorage == nullptr || !componentStorage->contains(entityId);
                                } else {
                                    natl::unreachable();
                                }
                            },
                            natl::TypePack<ComponentQueries...> {});

                        if (match) {
                            cache.mEntitiesSet.insert(entityId);
                        }
                        return true;
                    };

                    cache.mSmallestCandidateStorage->foreachEntity(entityFunc);
                }
            } else if (cache.mQueryCategory == StandardQueryCategory::blacklist) {
                natl::FlatHashSetAlloc<entity_id, alloc> entitiesSet;
                typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                    entitiesSet.insert(entityId);
                    return true;
                };
                for (auto idAndComponentStorage : mComponentStorages) {
                    component_storage_i* componentStorage = idAndComponentStorage.value().get();
                    componentStorage->foreachEntity(entityFunc);
                }

                for (entity_id entityId : entitiesSet) {
                    const natl::Bool match = natl::indexForAll(
                        [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                            if (ignoreMask[vI]
                                || IsOptionComponentC<ComponentQuery> || IsIgnoreComponentObjectC<ComponentQuery>) {
                                return true;
                            }

                            using component_type = ComponentQuery::component_type;
                            component_storage<component_type>* componentStorage =
                                cache.mComponentStorages.template get<vI>();

                            if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                          || IsWithComponentC<ComponentQuery>) {
                                return componentStorage != nullptr && componentStorage->contains(entityId);
                            } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                                return componentStorage == nullptr || !componentStorage->contains(entityId);
                            } else {
                                natl::unreachable();
                            }
                        },
                        natl::TypePack<ComponentQueries...> {});

                    if (match) {
                        cache.mEntitiesSet.insert(entityId);
                    }
                }
            } else {
                natl::unreachable();
            }

            cache.mEntitiesPopulated = true;
        }
        template<typename... ComponentQueries, typename Functor>
        void cacheUnpopulatedForEachEntity(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Functor&& functor) noexcept {
            if (cache.mEntitiesPopulated) {
                for (entity_id entityId : cache.mEntitiesSet) {
                    if (!functor(entityId)) {
                        return;
                    }
                }
                return;
            }

            cache.mEntitiesSet.clear();

            if (cache.mQueryCategory == StandardQueryCategory::noRestriction) {
                natl::Bool continueIteration = true;
                typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                    if (cache.mEntitiesSet.insert(entityId).insertSuccessful()) {
                        continueIteration = functor(entityId);
                    }
                    return continueIteration;
                };

                for (auto idAndComponentStorage : mComponentStorages) {
                    if (!continueIteration) {
                        break;
                    }
                    component_storage_i* componentStorage = idAndComponentStorage.value().get();
                    componentStorage->foreachEntity(entityFunc);
                }
            } else if (cache.mQueryCategory == StandardQueryCategory::hasWhitelist) {
                if (!cache.mSmallestCandidateStoragePopulated) {
                    populateCacheSmallestCandidate<ComponentQueries...>(cache, ignoreMask, componentInfos);
                }

                if (cache.mSmallestCandidateStorage != nullptr) {
                    typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                        const natl::Bool match = natl::indexForAll(
                            [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                                if (ignoreMask[vI]
                                    || IsOptionComponentC<ComponentQuery> || IsIgnoreComponentObjectC<ComponentQuery>) {
                                    return true;
                                }

                                using component_type = ComponentQuery::component_type;
                                component_storage<component_type>* componentStorage =
                                    cache.mComponentStorages.template get<vI>();

                                if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                              || IsWithComponentC<ComponentQuery>) {
                                    return componentStorage != nullptr && componentStorage->contains(entityId);
                                } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                                    return componentStorage == nullptr || !componentStorage->contains(entityId);
                                } else {
                                    natl::unreachable();
                                }
                            },
                            natl::TypePack<ComponentQueries...> {});

                        if (!match) {
                            return true;
                        }

                        return functor(entityId);
                    };

                    cache.mSmallestCandidateStorage->foreachEntity(entityFunc);
                }
            } else if (cache.mQueryCategory == StandardQueryCategory::blacklist) {
                natl::FlatHashSetAlloc<entity_id, alloc> entitiesSet;
                typename component_storage_i::entity_func entityFunc = [&](entity_id entityId) -> natl::Bool {
                    entitiesSet.insert(entityId);
                    return true;
                };
                for (auto idAndComponentStorage : mComponentStorages) {
                    component_storage_i* componentStorage = idAndComponentStorage.value().get();
                    componentStorage->foreachEntity(entityFunc);
                }

                for (entity_id entityId : entitiesSet) {
                    const natl::Bool match = natl::indexForAll(
                        [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                            if (ignoreMask[vI]
                                || IsOptionComponentC<ComponentQuery> || IsIgnoreComponentObjectC<ComponentQuery>) {
                                return true;
                            }

                            using component_type = ComponentQuery::component_type;
                            component_storage<component_type>* componentStorage =
                                cache.mComponentStorages.template get<vI>();

                            if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                          || IsWithComponentC<ComponentQuery>) {
                                return componentStorage != nullptr && componentStorage->contains(entityId);
                            } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                                return componentStorage == nullptr || !componentStorage->contains(entityId);
                            } else {
                                natl::unreachable();
                            }
                        },
                        natl::TypePack<ComponentQueries...> {});

                    if (match && !functor(entityId)) {
                        return;
                    }
                }
            } else {
                natl::unreachable();
            }
        }
        template<typename CacheType, typename ComponentQuery, typename... ComponentQueries>
        static ComponentQueryArg<ComponentQuery> getQueryArg(CacheType& cache, entity_id entityId) noexcept {
            constexpr natl::Size index = natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV, ComponentQuery,
                natl::TypePack<ComponentQueries...>>;

            using component_type = ComponentQuery::component_type;
            component_storage<component_type>* componentStorage = cache.mComponentStorages.template get<index>();
            if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>) {
                component_type* component = reinterpret_cast<component_type*>(componentStorage->get(entityId));
                return *component;
            } else {
                if (componentStorage == nullptr) {
                    return nullptr;
                }

                component_type* component = reinterpret_cast<component_type*>(componentStorage->get(entityId));
                return component;
            }
        }
    };
} // namespace euclase
