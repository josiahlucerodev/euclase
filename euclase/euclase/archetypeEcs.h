#pragma once

// natl
#include <natl/container/flatHashMap.h>
#include <natl/container/flatHashSet.h>
#include <natl/container/pagedArray.h>
#include <natl/container/pagedSparseArray.h>
#include <natl/container/persistentHashMap.h>
#include <natl/container/smallDynArray.h>
#include <natl/container/variant.h>
#include <natl/util/inplacePolymorphic.h>

// own
#include "component.h"
#include "componentRegistry.h"
#include "ecs.h"
#include "entity.h"
//@export
namespace euclase {
    namespace impl {
        // copy/move operations clone only the type-erased storage identity.
        // stored component instances are intentionally NOT copied/moved.
        // entity component data is transferred explicitly through move().
        template<typename ComponentId> struct ArchetypeComponentStorageI {
        public:
            using component_id = ComponentId;
            component_id mComponentId;
            ArchetypeComponentStorageI(component_id componentId) noexcept : mComponentId(componentId) {};
            virtual ~ArchetypeComponentStorageI() noexcept {};
            virtual natl::Byte* add(natl::Byte* component) noexcept = 0;
            virtual void remove(natl::Size index) noexcept = 0;
            virtual natl::Byte* get(natl::Size index) noexcept = 0;
            virtual void move(natl::Size index, ArchetypeComponentStorageI* dstComponentStorage) noexcept = 0;
            virtual void clone(natl::Size index) noexcept = 0;
        };

        template<typename Component, typename ComponentId, template<typename> typename ArrayType>
        struct ArchetypeArrayBasedComponentStorage;
        template<typename Component, typename ComponentId, template<typename> typename ArrayType>
            requires(!natl::IsEmptyC<Component>)
        struct ArchetypeArrayBasedComponentStorage<Component, ComponentId, ArrayType> final
            : public ArchetypeComponentStorageI<ComponentId> {
        public:
            using component_id = ComponentId;

        private:
            ArrayType<Component> mStorage;

        public:
            ArchetypeArrayBasedComponentStorage(component_id componentId) noexcept
                : ArchetypeComponentStorageI<ComponentId>(componentId) {}
            ArchetypeArrayBasedComponentStorage(const ArchetypeArrayBasedComponentStorage& other) noexcept
                : ArchetypeComponentStorageI<ComponentId>(other.mComponentId) {}
            ArchetypeArrayBasedComponentStorage(ArchetypeArrayBasedComponentStorage&& other) noexcept
                : ArchetypeComponentStorageI<ComponentId>(other.mComponentId) {}
            ~ArchetypeArrayBasedComponentStorage() {};
            ArchetypeArrayBasedComponentStorage& operator=(const ArchetypeArrayBasedComponentStorage& other) noexcept {
                mStorage.clear();
                this->mComponentId = other.mComponentId;
                return *this;
            };
            ArchetypeArrayBasedComponentStorage& operator=(ArchetypeArrayBasedComponentStorage&& other) noexcept {
                mStorage.clear();
                this->mComponentId = other.mComponentId;
                return *this;
            };
            natl::Byte* add(natl::Byte* component) noexcept override {
                Component& typedComponent = *reinterpret_cast<Component*>(component);
                mStorage.pushBack(natl::move(typedComponent));
                return reinterpret_cast<natl::Byte*>(&mStorage.back());
            }
            void remove(natl::Size index) noexcept override {
                if (index == mStorage.backIndex()) {
                    mStorage.popBack();
                } else {
                    mStorage[index] = natl::move(mStorage.back());
                    mStorage.popBack();
                }
            }
            natl::Byte* get(natl::Size index) noexcept override {
                return reinterpret_cast<natl::Byte*>(&mStorage[index]);
            }
            void move(
                natl::Size index, ArchetypeComponentStorageI<ComponentId>* dstComponentStorage) noexcept override {
                ArchetypeArrayBasedComponentStorage* otherComponentStorage =
                    static_cast<ArchetypeArrayBasedComponentStorage*>(dstComponentStorage);
                otherComponentStorage->mStorage.pushBack(natl::move(mStorage[index]));
                remove(index);
            }
            void clone(natl::Size index) noexcept override {
                mStorage.resize(mStorage.size() + 1);
                mStorage.back() = mStorage.at(index);
            }
        };
        template<typename Component, typename ComponentId, template<typename> typename ArrayType>
            requires(natl::IsEmptyC<Component>)
        struct ArchetypeArrayBasedComponentStorage<Component, ComponentId, ArrayType> final
            : public ArchetypeComponentStorageI<ComponentId> {
        public:
            using component_id = ComponentId;

        private:
            Component mStorage;

        public:
            ArchetypeArrayBasedComponentStorage(component_id componentId)
                : ArchetypeComponentStorageI<ComponentId>(componentId) {}
            ArchetypeArrayBasedComponentStorage(const ArchetypeArrayBasedComponentStorage&) noexcept = default;
            ArchetypeArrayBasedComponentStorage(ArchetypeArrayBasedComponentStorage&&) noexcept = default;
            ~ArchetypeArrayBasedComponentStorage() noexcept = default;

            ArchetypeArrayBasedComponentStorage& operator=(
                const ArchetypeArrayBasedComponentStorage&) noexcept = default;
            ArchetypeArrayBasedComponentStorage& operator=(ArchetypeArrayBasedComponentStorage&&) noexcept = default;
            natl::Byte* add(natl::Byte* component) noexcept override {
                return reinterpret_cast<natl::Byte*>(&mStorage);
            }
            void remove(natl::Size index) noexcept override {}
            natl::Byte* get(natl::Size index) noexcept override { return reinterpret_cast<natl::Byte*>(&mStorage); }
            void move(
                natl::Size index, ArchetypeComponentStorageI<ComponentId>* dstComponentStorage) noexcept override {}
            void clone(natl::Size index) noexcept override {}
        };
        template<template<typename> typename ArrayType> struct ArchetypeArrayBasedComponentStorageWrapper {
            template<typename Component, typename ComponentId>
            using type = ArchetypeArrayBasedComponentStorage<Component, ComponentId, ArrayType>;
        };
        template<typename Alloc> struct ArchetypeDynArrayComponentStorageWrapper {
            template<typename Component, typename ComponentId>
            using type = ArchetypeArrayBasedComponentStorage<Component, ComponentId,
                natl::DynArrayUnboundTypeT<Alloc>::template type>;
        };
        template<natl::Size vPageSize, typename Alloc> struct ArchetypePagedArrayComponentStorageWrapper {
            template<typename Component, typename ComponentId>
            using type = ArchetypeArrayBasedComponentStorage<Component, ComponentId,
                natl::PagedArrayUnboundTypeT<vPageSize, Alloc>::template type>;
        };
    }; // namespace impl
    template<typename EntityRegistry, typename ComponentRegistry, typename ComponentSignature, typename Alloc,
        template<typename, typename> typename ComponentStorage>
        requires(IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry>
                 && IsComponentSignatureC<ComponentSignature> && natl::IsAllocatorC<Alloc>)
    struct ArchetypeEcsImpl
        : public EcsModuleCacheEnhancer<
              ArchetypeEcsImpl<EntityRegistry, ComponentRegistry, ComponentSignature, Alloc, ComponentStorage>> {
    public:
        template<typename OtherEntityRegistry, typename OtherComponentRegistry>
        using rebind =
            ArchetypeEcsImpl<OtherEntityRegistry, OtherComponentRegistry, ComponentSignature, Alloc, ComponentStorage>;

        using entity_registry = EntityRegistry;
        using entity_id = entity_registry::entity_id;
        using component_registry = ComponentRegistry;
        using component_id = component_registry::component_id;
        using component_info = component_registry::component_info;
        using component_signature = ComponentSignature;
        using alloc = Alloc;
        using size_type = typename entity_id::value_type;
        using self_type = ArchetypeEcsImpl;

    private:
        using component_storage_i = impl::ArchetypeComponentStorageI<component_id>;
        template<typename Component> using component_storage = ComponentStorage<Component, component_id>;

    private:
        struct Archetype;
        struct Transition {
            component_id mComponentId;
            Archetype* mArchetype;
            natl::Size mCount;
        };
        struct TransitionArray {
        private:
            using transition_storage = natl::Array<Transition, 8>;
            transition_storage mTransitions;
            natl::Size mCount;

        public:
            TransitionArray() noexcept : mCount(0) {};
            natl::OptionPtr<Archetype*> find(component_id componentId) noexcept {
                for (natl::Size i = 0; i < mCount; i++) {
                    Transition& transition = mTransitions[i];
                    if (transition.mComponentId == componentId) {
                        transition.mCount += 1;
                        return &transition.mArchetype;
                    }
                }
                return nullptr;
            }
            void add(component_id componentId, Archetype* archetype) noexcept {
                for (natl::Size i = 0; i < mCount; i++) {
                    Transition& transition = mTransitions[i];
                    if (transition.mComponentId == componentId) {
                        transition.mArchetype = archetype;
                        transition.mCount += 1;
                        return;
                    }
                }
                if (mCount < transition_storage::number) {
                    mTransitions[mCount] = Transition {componentId, archetype, 1};
                    mCount++;
                }
            }
        };
        struct Archetype {
        public:
            using inplace_component_storage = natl::FullInplacePolymorphic<component_storage_i, 64, 8>;
            using entities_array = natl::SmallDynArray<entity_id, 8>;
            using inplace_component_storage_array = natl::SmallDynArray<inplace_component_storage, 8>;

        public:
            ComponentSignature mSignature;
            TransitionArray mAddTransitions;
            TransitionArray mRemoveTransitions;
            entities_array mEntities;
            inplace_component_storage_array mComponentStorages;

        public:
            Archetype() noexcept : mSignature() {};
            constexpr natl::Size hash() const noexcept { return mSignature.hash(); }
            friend natl::Bool operator==(const Archetype& lhs, const Archetype& rhs) noexcept {
                return lhs.mSignature == rhs.mSignature;
            }
        };
        struct EntityLocation {
            Archetype* mArchetype;
            size_type mRow;
            EntityLocation() noexcept : mArchetype(nullptr), mRow(0) {}
            EntityLocation(Archetype* archetype, size_type row) noexcept : mArchetype(archetype), mRow(row) {}
        };
        struct ComponentIdHash {
            constexpr static natl::Size hash(const component_id& componentId) noexcept {
                return natl::hashValue(componentId.value());
            }
        };
        // Query Types
        using archetype_hash_set = natl::FlatHashSetAlloc<Archetype*, alloc>;
        using matching_archetypes_array = natl::SmallDynArray<Archetype*, 128, alloc>;
        template<typename... ComponentQueries>
        using component_storage_array = natl::Array<component_storage_i*, sizeof...(ComponentQueries)>;
        template<typename Result, typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        struct QueryIterator {
        public:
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

            using sub_component_storage_array =
                natl::InstantiateWithTypePack<component_storage_array, filtered_component_queries_tp>;

        private:
            natl::Size mArchetypeIndex;
            natl::Size mEntityIndex;

            matching_archetypes_array mMatchingArchetypes;

            sub_ignore_mask mSubIgnoreMask;
            sub_component_infos mSubComponentInfos;
            sub_component_storage_array mComponentStorages;

            query_result mQueryResult;

        public:
            QueryIterator() noexcept : mArchetypeIndex(0), mEntityIndex(0) {}
            QueryIterator(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
                const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
                matching_archetypes_array& matchingArchetypesIn, query_result result = {}) noexcept
                : mArchetypeIndex(0), mEntityIndex(0), mMatchingArchetypes(natl::move(matchingArchetypesIn)),
                  mQueryResult(natl::move(result)) {
                if (mMatchingArchetypes.isEmpty()) {
                    return;
                }

                mSubIgnoreMask = getSubIgnoreMask<filtered_component_queries_tp, ComponentQueries...>(ignoreMask);

                mSubComponentInfos =
                    getSubComponentInfos<component_info, filtered_component_queries_tp, ComponentQueries...>(
                        componentInfos);

                // first matching archetype may contain zero entities
                seekToNextNonEmptyArchetype();
            }
            constexpr iterator& self() noexcept { return *this; }
            constexpr const iterator& self() const noexcept { return *this; }
            iterator& operator++() noexcept {
                // already at end.
                if (mArchetypeIndex >= mMatchingArchetypes.size()) {
                    return self();
                }

                Archetype* archetype = mMatchingArchetypes[mArchetypeIndex];

                ++mEntityIndex;

                // still inside the same archetype.
                if (mEntityIndex < archetype->mEntities.size()) {
                    populateQueryResult();
                    return self();
                }

                // current archetype is exhausted.
                ++mArchetypeIndex;
                mEntityIndex = 0;

                // skip any following empty archetypes.
                seekToNextNonEmptyArchetype();

                return self();
            }
            constexpr reference operator*() noexcept { return mQueryResult; }
            constexpr pointer operator->() noexcept { return &mQueryResult; }
            natl::Bool operator==(EndQueryIterator) const noexcept {
                return mArchetypeIndex >= mMatchingArchetypes.size();
            }
            natl::Bool operator!=(EndQueryIterator) const noexcept {
                return mArchetypeIndex < mMatchingArchetypes.size();
            }
            constexpr entity_id entityId() const noexcept { return mQueryResult.template get<0>(); }

        private:
            void seekToNextNonEmptyArchetype() noexcept {
                while (mArchetypeIndex < mMatchingArchetypes.size()) {
                    Archetype* archetype = mMatchingArchetypes[mArchetypeIndex];

                    if (!archetype->mEntities.isEmpty()) {
                        mEntityIndex = 0;

                        populateComponentStorages(archetype);
                        populateQueryResult();

                        return;
                    }

                    ++mArchetypeIndex;
                }

                // if reached here, mArchetypeIndex == size(), which represents the end iterator.
                mEntityIndex = 0;
            }
            void populateQueryResult() noexcept {
                Archetype* archetype = mMatchingArchetypes[mArchetypeIndex];

                entity_id entityId = archetype->mEntities[mEntityIndex];

                mQueryResult.template get<0>() = entityId;

                [&]<typename... ComponentQueriesWithArg>(natl::TypePack<ComponentQueriesWithArg...>) {
                    [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                        auto action = [&]<natl::Size vI, typename ComponentQueryWithArg>(
                                          natl::IntegralConstant<natl::Size, vI>,
                                          natl::TypeArg<ComponentQueryWithArg>) {
                            auto& componentStorages = mComponentStorages;

                            if constexpr (IsReadComponentC<ComponentQueryWithArg>) {
                                mQueryResult.template get<vI + 1>() =
                                    &getQueryArg<vI, ComponentQueryWithArg>(componentStorages, mEntityIndex);

                            } else if constexpr (IsWriteComponentC<ComponentQueryWithArg>) {
                                mQueryResult.template get<vI + 1>() =
                                    &getQueryArg<vI, ComponentQueryWithArg>(componentStorages, mEntityIndex);

                            } else {
                                // OptionComponent
                                mQueryResult.template get<vI + 1>() =
                                    getQueryArg<vI, ComponentQueryWithArg>(componentStorages, mEntityIndex);
                            }
                        };

                        (action(
                             natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentQueriesWithArg>()),
                            ...);
                    }(natl::MakeIndexSequenceFor<ComponentQueriesWithArg...> {});
                }(filtered_component_queries_tp {});
            }
            void populateComponentStorages(Archetype* archetype) noexcept {
                [&]<typename... ComponentQueriesWithArg>(natl::TypePack<ComponentQueriesWithArg...>) {
                    mComponentStorages =
                        getComponentStorages<ComponentQueriesWithArg...>(archetype, mSubIgnoreMask, mSubComponentInfos);
                }(filtered_component_queries_tp {});
            }
        };
        struct ApplyOpsCache {
            Archetype* mCachedArchetype;
        };

    public:
        template<typename... ComponentQueries>
        using query_iterator = QueryIterator<QueryResult<entity_id, ComponentQueries...>, ComponentQueries...>;
        template<typename... ComponentQueries> using apply_ops_cache = ApplyOpsCache;
        template<typename... ComponentQueries> struct QueryCache {
            matching_archetypes_array mMatchingArchetypes;
            natl::Size mRevision = 0;
        };
        template<typename... ComponentQueries> using query_cache = QueryCache<ComponentQueries...>;
        template<typename... ComponentQueries>
        using query_range = QueryRange<query_iterator<ComponentQueries...>, entity_id, ComponentQueries...>;

    private:
        natl::PagedSparseArray<EntityLocation, 1'024, alloc> mEntityToLocation;
        natl::PersistentHashMapAlloc<component_signature, Archetype, alloc> mArchetypes;
        natl::FlatHashMap<component_id, archetype_hash_set, ComponentIdHash, natl::CompareEqual<component_id>, alloc>
            mComponentIdToArchetypeMap;
        Archetype* mCachedArchetype;
        natl::Size mQueryRevision = 1;

    public:
        ArchetypeEcsImpl() noexcept : mCachedArchetype(nullptr) {};
        ArchetypeEcsImpl(const ArchetypeEcsImpl& other) noexcept = delete;
        ArchetypeEcsImpl(ArchetypeEcsImpl&& other) noexcept { assign(natl::forward<ArchetypeEcsImpl>(other)); }
        ~ArchetypeEcsImpl() noexcept {};

        ArchetypeEcsImpl& operator=(const ArchetypeEcsImpl& other) noexcept = delete;
        ArchetypeEcsImpl& operator=(ArchetypeEcsImpl&& other) noexcept {
            return assign(natl::forward<ArchetypeEcsImpl>(other));
        }
        ArchetypeEcsImpl& assign(ArchetypeEcsImpl&& other) noexcept {
            mEntityToLocation = natl::move(other.mEntityToLocation);
            mArchetypes = natl::move(other.mArchetypes);
            mCachedArchetype = nullptr;
            mComponentIdToArchetypeMap = natl::move(other.mComponentIdToArchetypeMap);
            other.mCachedArchetype = nullptr;
            ++mQueryRevision;
            ++other.mQueryRevision;
            return self();
        }
        constexpr self_type& self() noexcept { return *this; }
        constexpr const self_type& self() const noexcept { return *this; }
        template<typename C>
            requires(IsComponentC<C>)
        void registerComponent(component_info& componentInfo) noexcept {
            mComponentIdToArchetypeMap.insert(componentInfo.componentId(), archetype_hash_set {});
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        void reserveComponent(component_info&, natl::Size amount) noexcept {
            return;
        }
        natl::Size componentPopulation(const component_info& info) noexcept {
            auto set = mComponentIdToArchetypeMap.find(info.componentId());
            if (!set.hasValue()) {
                return 0;
            }
            natl::Size count = 0;
            for (Archetype* archetype : set.value().value()) {
                count += archetype->mEntities.size();
            }
            return count;
        }
        template<typename C, typename F> void visitRequiredComponent(const component_info& info, F&& f) noexcept {
            auto set = mComponentIdToArchetypeMap.find(info.componentId());
            if (!set.hasValue()) {
                return;
            }
            for (Archetype* archetype : set.value().value()) {
                for (entity_id id : archetype->mEntities) {
                    if (!f(id)) {
                        return;
                    }
                }
            }
        }
        void clear() noexcept {
            mEntityToLocation.clear();
            mArchetypes.clear();
            ++mQueryRevision;
            mCachedArchetype = nullptr;
            mComponentIdToArchetypeMap.clear();
        }
        natl::Bool createEntity(entity_id entityId) noexcept {
            setEntityLocation(entityId, nullptr, 0);
            return true;
        }
        natl::Bool destroyEntity(entity_id entityId) noexcept {
            natl::OptionPtr<EntityLocation> entityLocation = mEntityToLocation.get(entityId.value());
            if (!entityLocation.hasValue()) {
                return false;
            }
            if (entityLocation.value().mArchetype != nullptr) {
                removeEntityFromArchetype(entityLocation.value());
            }
            mEntityToLocation.erase(entityId.value());
            return true;
        }
        natl::Bool clearEntity(entity_id entityId) noexcept {
            natl::OptionPtr<EntityLocation> entityLocationOption = mEntityToLocation.get(entityId.value());
            if (!entityLocationOption.hasValue()) {
                return false;
            }

            EntityLocation& entityLocation = entityLocationOption.value();
            Archetype* archetype = entityLocation.mArchetype;
            if (archetype == nullptr) { // entity was empty
                return false;
            }

            if (entityLocation.mRow == archetype->mEntities.backIndex()) {
                archetype->mEntities.popBack();
            } else {
                entity_id backEntity = archetype->mEntities.back();
                archetype->mEntities[entityLocation.mRow] = backEntity;
                archetype->mEntities.popBack();
                setEntityLocation(backEntity, archetype, entityLocation.mRow);
            }

            for (natl::Size i = 0; i < archetype->mComponentStorages.size(); i++) {
                component_storage_i* componentStorage = archetype->mComponentStorages[i].get();
                componentStorage->remove(entityLocation.mRow);
            }

            entityLocation.mRow = 0;
            entityLocation.mArchetype = nullptr;
            return true;
        }
        natl::Bool swapEntity(entity_id aEntityId, entity_id bEntityId) noexcept {
            natl::OptionPtr<EntityLocation> aLocationOption = mEntityToLocation.get(aEntityId.value());
            natl::OptionPtr<EntityLocation> bLocationOption = mEntityToLocation.get(bEntityId.value());

            if (aEntityId == bEntityId) {
                return aLocationOption.hasValue();
            }

            if (!aLocationOption.hasValue() && !bLocationOption.hasValue()) {
                return false;
            }

            if (!aLocationOption.hasValue()) {
                return moveEntity(aEntityId, bEntityId);
            }

            if (!bLocationOption.hasValue()) {
                return moveEntity(bEntityId, aEntityId);
            }

            EntityLocation& aLocation = aLocationOption.value();
            EntityLocation& bLocation = bLocationOption.value();

            if (aLocation.mArchetype != nullptr) {
                aLocation.mArchetype->mEntities[aLocation.mRow] = bEntityId;
            }

            if (bLocation.mArchetype != nullptr) {
                bLocation.mArchetype->mEntities[bLocation.mRow] = aEntityId;
            }

            natl::swap(aLocation, bLocation);
            return true;
        }
        natl::Bool moveEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            natl::OptionPtr<EntityLocation> dstLocationOption = mEntityToLocation.get(dstEntityId.value());
            natl::OptionPtr<EntityLocation> srcLocationOption = mEntityToLocation.get(srcEntityId.value());

            if (dstEntityId == srcEntityId) {
                return dstLocationOption.hasValue();
            }

            if (!dstLocationOption.hasValue() && !srcLocationOption.hasValue()) {
                return false;
            }

            if (dstLocationOption.hasValue() && dstLocationOption.value().mArchetype != nullptr) {
                removeEntityFromArchetype(dstLocationOption.value());
            }

            if (!dstLocationOption.hasValue()) {
                mEntityToLocation.insert(dstEntityId.value(), EntityLocation());
            }

            dstLocationOption = mEntityToLocation.get(dstEntityId.value());
            srcLocationOption = mEntityToLocation.get(srcEntityId.value());

            EntityLocation& dstLocation = dstLocationOption.value();
            if (!srcLocationOption.hasValue()) {
                dstLocation = EntityLocation();
                return true;
            }

            EntityLocation& srcLocation = srcLocationOption.value();

            if (srcLocation.mArchetype == nullptr) {
                dstLocation = EntityLocation();
                return true;
            }

            srcLocation.mArchetype->mEntities[srcLocation.mRow] = dstEntityId;

            dstLocation = srcLocation;
            srcLocation = EntityLocation();

            return true;
        }
        natl::Bool cloneEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            if (dstEntityId == srcEntityId) {
                return true;
            }

            natl::OptionPtr<EntityLocation> dstLocationOption = mEntityToLocation.get(dstEntityId.value());
            if (dstLocationOption.hasValue() && dstLocationOption.value().mArchetype != nullptr) {
                removeEntityFromArchetype(dstLocationOption.value());
            }

            natl::OptionPtr<EntityLocation> srcLocationOption = mEntityToLocation.get(srcEntityId.value());
            if (!srcLocationOption.hasValue() || srcLocationOption.value().mArchetype == nullptr) {
                return true;
            }

            EntityLocation& srcLocation = srcLocationOption.value();
            Archetype* archetype = srcLocation.mArchetype;

            archetype->mEntities.pushBack(dstEntityId);
            const natl::Size dstRow = archetype->mEntities.backIndex();

            for (natl::Size i = 0; i < archetype->mComponentStorages.size(); ++i) {
                archetype->mComponentStorages[i].get()->clone(srcLocation.mRow);
            }

            setEntityLocation(dstEntityId, archetype, dstRow);
            return true;
        }
        natl::Bool mergeEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept {
            natl::OptionPtr<EntityLocation> dstLocationOption = mEntityToLocation.get(dstEntityId.value());
            natl::OptionPtr<EntityLocation> srcLocationOption = mEntityToLocation.get(srcEntityId.value());

            if (dstEntityId == srcEntityId) {
                return dstLocationOption.hasValue();
            }
            if (!dstLocationOption.hasValue() && !srcLocationOption.hasValue()) {
                return false;
            }
            if (!srcLocationOption.hasValue() || srcLocationOption.value().mArchetype == nullptr) {
                return true;
            }
            if (!dstLocationOption.hasValue() || dstLocationOption.value().mArchetype == nullptr) {
                return moveEntity(dstEntityId, srcEntityId);
            }

            EntityLocation& dstLocation = dstLocationOption.value();
            EntityLocation& srcLocation = srcLocationOption.value();

            Archetype* dstArchetype = dstLocation.mArchetype;
            Archetype* srcArchetype = srcLocation.mArchetype;

            ComponentSignature mergedSignature = dstArchetype->mSignature;

            for (natl::Size i = 0; i < srcArchetype->mComponentStorages.size(); ++i) {
                mergedSignature.add(srcArchetype->mComponentStorages[i].get()->mComponentId);
            }

            mergedSignature.commit();

            // src contains no components that dst does not already have
            if (mergedSignature == dstArchetype->mSignature) {
                removeEntityFromArchetype(srcLocation);
                return true;
            }

            Archetype* mergedArchetype = mergedArchetypeLookup(dstArchetype, srcArchetype, mergedSignature);

            const natl::Size dstRow = dstLocation.mRow;
            const natl::Size srcRow = srcLocation.mRow;

            // src already has the final signature
            if (mergedArchetype == srcArchetype) {
                srcArchetype->mEntities.pushBack(dstEntityId);

                removeEntityIdFromArchetype(dstArchetype, dstRow);
                for (natl::Size i = 0; i < dstArchetype->mComponentStorages.size(); ++i) {
                    component_storage_i* dstStorage = dstArchetype->mComponentStorages[i].get();
                    dstStorage->move(dstRow, getComponentStorage(srcArchetype, dstStorage->mComponentId));
                }

                removeEntityIdFromArchetype(srcArchetype, srcRow);

                for (natl::Size i = 0; i < srcArchetype->mComponentStorages.size(); ++i) {
                    component_storage_i* srcStorage = srcArchetype->mComponentStorages[i].get();

                    if (dstArchetype->mSignature.has(srcStorage->mComponentId)) {
                        srcStorage->remove(srcRow);
                    }
                }

                setEntityLocation(dstEntityId, srcArchetype, srcRow);

                srcLocationOption = mEntityToLocation.get(srcEntityId.value());
                if (srcLocationOption.hasValue()) {
                    srcLocationOption.value() = EntityLocation();
                }

                return true;
            }

            // need new archetype
            mergedArchetype->mEntities.pushBack(dstEntityId);
            const natl::Size mergedRow = mergedArchetype->mEntities.backIndex();

            removeEntityIdFromArchetype(dstArchetype, dstRow);
            removeEntityIdFromArchetype(srcArchetype, srcRow);

            for (natl::Size i = 0; i < dstArchetype->mComponentStorages.size(); ++i) {
                component_storage_i* dstStorage = dstArchetype->mComponentStorages[i].get();
                dstStorage->move(dstRow, getComponentStorage(mergedArchetype, dstStorage->mComponentId));
            }

            for (natl::Size i = 0; i < srcArchetype->mComponentStorages.size(); ++i) {
                component_storage_i* srcStorage = srcArchetype->mComponentStorages[i].get();
                const component_id componentId = srcStorage->mComponentId;
                if (dstArchetype->mSignature.has(componentId)) { // shared component
                    srcStorage->remove(srcRow);
                } else { // src-only
                    srcStorage->move(srcRow, getComponentStorage(mergedArchetype, componentId));
                }
            }

            setEntityLocation(dstEntityId, mergedArchetype, mergedRow);

            srcLocationOption = mEntityToLocation.get(srcEntityId.value());
            if (srcLocationOption.hasValue()) {
                srcLocationOption.value() = EntityLocation();
            }

            return true;
        }
        template<typename... ComponentOps>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        apply_ops_cache<ComponentOps...> makeApplyOpsCache(const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept {
            apply_ops_cache<ComponentOps...> cache;
            cache.mCachedArchetype = nullptr;
            return cache;
        }
        template<typename... ComponentOps, typename Result>
            requires(IsValidComponentOperationsC<ComponentOps...>)
        void cacheApplyOperations(apply_ops_cache<ComponentOps...>& cache,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, Result& result,
            const entity_id& entity, ComponentOps&&... componentOp) noexcept {
            if constexpr (((IsGetComponentC<ComponentOps> || IsHasComponentC<ComponentOps>
                               || IsIgnoreComponentObjectC<ComponentOps>)
                              && ...)) {
                auto location = mEntityToLocation.get(entity.value());
                if (location.hasValue() && location.value().mArchetype != nullptr) {
                    processEntityInplace(location.value().mArchetype, location.value().mRow, result, ignoreMask,
                        componentInfos, entity, natl::forward<ComponentOps>(componentOp)...);
                } else {
                    processEntityEmpty(
                        result, ignoreMask, componentInfos, entity, natl::forward<ComponentOps>(componentOp)...);
                }
            } else if constexpr (HasCrossEntityComponentOps<ComponentOps...>) {
                processBatchedOperationsWithExternalEntities(
                    cache, ignoreMask, componentInfos, result, entity, natl::forward<ComponentOps>(componentOp)...);
            } else {
                using result_type = Result;

                Archetype* oldArchetype = nullptr;
                Archetype* newArchetype = nullptr;
                ComponentSignature oldSignature = ComponentSignature();
                natl::Size oldEntityRow = 0;

                natl::OptionPtr<EntityLocation> entityLocationOption = mEntityToLocation.get(entity.value());
                if (entityLocationOption.hasValue() && entityLocationOption.value().mArchetype != nullptr) {
                    EntityLocation& entityLocation = entityLocationOption.value();
                    oldSignature = entityLocation.mArchetype->mSignature;
                    oldArchetype = entityLocation.mArchetype;
                    newArchetype = transitionArchetypeLookup<ComponentOps...>(oldArchetype, ignoreMask, componentInfos);
                    oldEntityRow = entityLocation.mRow;
                }

                natl::Bool entityIsEmptied = false;
                if (newArchetype == nullptr) {
                    const ComponentSignature newSignature =
                        updateSignature<result_type, ComponentOps...>(oldSignature, result, ignoreMask, componentInfos);
                    if (newSignature.count() == 0 && oldArchetype != nullptr) {
                        entityIsEmptied = true;
                    }

                    if (newSignature.count() != 0 && newSignature != oldSignature) {
                        newArchetype = archetypeLookup<ComponentOps...>(
                            oldArchetype, newSignature, cache, ignoreMask, componentInfos);
                    }
                }

                if (entityIsEmptied) {
                    processEntityThatsEmptied(entityLocationOption.value(), result, ignoreMask, componentInfos, entity,
                        natl::forward<ComponentOps>(componentOp)...);
                } else if (oldArchetype == nullptr && newArchetype == nullptr) {
                    processEntityEmpty(
                        result, ignoreMask, componentInfos, entity, natl::forward<ComponentOps>(componentOp)...);
                } else if (oldArchetype != nullptr && newArchetype == nullptr) {
                    processEntityInplace(oldArchetype, oldEntityRow, result, ignoreMask, componentInfos, entity,
                        natl::forward<ComponentOps>(componentOp)...);
                } else if (oldArchetype == nullptr && newArchetype != nullptr) {
                    processEntityAtNew(newArchetype, result, ignoreMask, componentInfos, entity,
                        natl::forward<ComponentOps>(componentOp)...);
                } else if (oldArchetype != nullptr && newArchetype != nullptr) {
                    processEntityFromOldToNew(oldArchetype, newArchetype, oldEntityRow, result, ignoreMask,
                        componentInfos, entity, natl::forward<ComponentOps>(componentOp)...);
                } else {
                    natl::unreachable();
                }
            }
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        query_cache<ComponentQueries...> makeQueryCache(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            query_cache<ComponentQueries...> cache;
            cache.mMatchingArchetypes = getMatchingArchetypes<ComponentQueries...>(ignoreMask, componentInfos);
            cache.mRevision = mQueryRevision;
            return cache;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryAny(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            for (Archetype* archetype : cache.mMatchingArchetypes) {
                if (!archetype->mEntities.isEmpty()) {
                    return true;
                }
            }
            return false;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool cacheQueryNone(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            for (Archetype* archetype : cache.mMatchingArchetypes) {
                if (!archetype->mEntities.isEmpty()) {
                    return false;
                }
            }
            return true;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryCount(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            matching_archetypes_array& matchingArchetypes = cache.mMatchingArchetypes;
            natl::Size count = 0;
            for (Archetype* archetype : matchingArchetypes) {
                count += archetype->mEntities.size();
            }
            return count;
        }
        template<typename... ComponentQueries, typename Functor>
            requires(IsValidComponentQueriesC<ComponentQueries...>
                     && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
        natl::Size cacheQueryForEach(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Functor&& func) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            matching_archetypes_array& matchingArchetypes = cache.mMatchingArchetypes;
            if (matchingArchetypes.size() == 0) {
                return 0;
            }
            return applyAllQueryEntities<ComponentQueries...>(
                matchingArchetypes, ignoreMask, componentInfos, natl::forward<Functor>(func));
        }
        template<typename... ComponentQueries, typename Result = QueryResult<entity_id, ComponentQueries...>>
            requires(IsValidComponentQueriesC<ComponentQueries...>)
        QueryIterator<Result, ComponentQueries...> cacheQueryIter(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Result result = {}) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            using query_iterator = QueryIterator<Result, ComponentQueries...>;
            if (cache.mMatchingArchetypes.size() == 0) {
                return query_iterator();
            }
            matching_archetypes_array matchingArchetypes = cache.mMatchingArchetypes;
            return query_iterator(ignoreMask, componentInfos, matchingArchetypes, natl::move(result));
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Bool queryMatch(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, entity_id entityId) noexcept {
            natl::OptionPtr<EntityLocation> entityLocationOption = mEntityToLocation.get(entityId.value());
            if (!entityLocationOption.hasValue() || entityLocationOption.value().mArchetype == nullptr) {
                return false;
            }
            EntityLocation& entityLocation = entityLocationOption.value();
            Archetype& archetype = *entityLocation.mArchetype;

            return processMatch<ComponentQueries...>(ignoreMask, componentInfos, archetype);
        }
        template<typename CO> using ToRemoveComponentT = ComponentObjectTransform<CO, RemoveComponent>;
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryRemoveAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            matching_archetypes_array& matchingArchetypes = cache.mMatchingArchetypes;
            if (matchingArchetypes.size() == 0) {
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

            return [&]<typename... RemoveComponents>(natl::TypePack<RemoveComponents...>) -> natl::Size {
                apply_ops_cache<RemoveComponents...> applyOpsCache =
                    makeApplyOpsCache<RemoveComponents...>(subIgnoreMask, subComponentInfos);

                natl::Size count = 0;
                for (Archetype* archetype : matchingArchetypes) {
                    auto entities = archetype->mEntities;
                    count += entities.size();

                    for (entity_id entity : entities) {
                        OperationsResult<RemoveComponents...> result {};
                        cacheApplyOperations<RemoveComponents...>(
                            applyOpsCache, subIgnoreMask, subComponentInfos, result, entity, RemoveComponents()...);
                    }
                }
                return count;
            }(remove_components_tp {});
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryClearAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            matching_archetypes_array& matchingArchetypes = cache.mMatchingArchetypes;
            if (matchingArchetypes.size() == 0) {
                return 0;
            }
            natl::Size count = 0;
            for (Archetype* archetype : matchingArchetypes) {
                auto entities = archetype->mEntities;
                count += entities.size();
                for (entity_id entity : entities) {
                    clearEntity(entity);
                }
            }
            return count;
        }
        template<typename... ComponentQueries>
            requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
        natl::Size cacheQueryDestroyAll(query_cache<ComponentQueries...>& cache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
            auto&& destroyEntityFunc) noexcept {
            refreshQueryCache(cache, ignoreMask, componentInfos);
            matching_archetypes_array& matchingArchetypes = cache.mMatchingArchetypes;
            if (matchingArchetypes.size() == 0) {
                return 0;
            }
            natl::Size count = 0;
            for (Archetype* archetype : matchingArchetypes) {
                auto entities = archetype->mEntities;
                count += entities.size();
                for (entity_id entity : entities) {
                    destroyEntity(entity);
                }
                for (entity_id entity : entities) {
                    destroyEntityFunc(entity);
                }
            }
            return count;
        }

    private:
        template<typename... Q>
        void refreshQueryCache(query_cache<Q...>& cache, const ComponentsIgnoreMask<Q...>& mask,
            const ComponentInfos<component_info, Q...>& infos) noexcept {
            if (cache.mRevision != mQueryRevision) {
                cache = makeQueryCache<Q...>(mask, infos);
            }
        }
        Archetype* createMergedArchetype(
            Archetype* dstArchetype, Archetype* srcArchetype, ComponentSignature mergedSignature) noexcept {
            ++mQueryRevision;
            Archetype* mergedArchetype = &mArchetypes.insert(mergedSignature, Archetype {}).iter().keyValue().value();

            mergedArchetype->mSignature = mergedSignature;
            mergedArchetype->mComponentStorages.resize(mergedSignature.count());

            natl::Size dstIndex = 0;
            natl::Size srcIndex = 0;
            natl::Size mergedIndex = 0;
            while (dstIndex < dstArchetype->mComponentStorages.size()
                   && srcIndex < srcArchetype->mComponentStorages.size()) {
                component_storage_i* dstStorage = dstArchetype->mComponentStorages[dstIndex].get();
                component_storage_i* srcStorage = srcArchetype->mComponentStorages[srcIndex].get();

                if (dstStorage->mComponentId < srcStorage->mComponentId
                    || dstStorage->mComponentId == srcStorage->mComponentId) {
                    mergedArchetype->mComponentStorages[mergedIndex++] = dstArchetype->mComponentStorages[dstIndex++];
                    if (dstStorage->mComponentId == srcStorage->mComponentId) {
                        srcIndex++;
                    }
                } else {
                    mergedArchetype->mComponentStorages[mergedIndex++] = srcArchetype->mComponentStorages[srcIndex++];
                }
            }

            while (dstIndex < dstArchetype->mComponentStorages.size()) {
                mergedArchetype->mComponentStorages[mergedIndex++] = dstArchetype->mComponentStorages[dstIndex++];
            }
            while (srcIndex < srcArchetype->mComponentStorages.size()) {
                mergedArchetype->mComponentStorages[mergedIndex++] = srcArchetype->mComponentStorages[srcIndex++];
            }

            for (natl::Size i = 0; i < mergedArchetype->mComponentStorages.size(); ++i) {
                const component_id componentId = mergedArchetype->mComponentStorages[i].get()->mComponentId;
                auto archetypeSetOption = mComponentIdToArchetypeMap.find(componentId);
                archetype_hash_set* archetypeSet;

                if (archetypeSetOption.hasValue()) {
                    archetypeSet = archetypeSetOption.value().valueAsPtr();
                } else {
                    archetypeSet =
                        &mComponentIdToArchetypeMap.insert(componentId, archetype_hash_set {}).iter().deref().value();
                }
                archetypeSet->insert(mergedArchetype);
            }

            return mergedArchetype;
        }
        Archetype* mergedArchetypeLookup(
            Archetype* dstArchetype, Archetype* srcArchetype, ComponentSignature mergedSignature) noexcept {
            if (mCachedArchetype != nullptr && mCachedArchetype->mSignature == mergedSignature) {
                return mCachedArchetype;
            }

            auto archetypeOption = mArchetypes.find(mergedSignature);

            if (archetypeOption.hasValue()) {
                Archetype* archetype = archetypeOption.value().valueAsPtr();
                mCachedArchetype = archetype;
                return archetype;
            }

            Archetype* archetype = createMergedArchetype(dstArchetype, srcArchetype, mergedSignature);

            mCachedArchetype = archetype;
            return archetype;
        }
        template<typename... ComponentQueries>
        static natl::Bool processMatch(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Archetype& archetype) noexcept {
            return natl::indexForAll(
                [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                        return true;
                    }
                    if constexpr (IsWithComponentC<ComponentQuery>) {
                        const component_id& componentId = componentInfos[vI].componentId();
                        return archetype.mSignature.has(componentId);
                    } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                        const component_id& componentId = componentInfos[vI].componentId();
                        return !archetype.mSignature.has(componentId);
                    } else {
                        natl::unreachable();
                    }
                },
                natl::TypePack<ComponentQueries...> {});
        }
        template<typename... ComponentQueries, typename Functor>
        static natl::Size applyAllQueryEntities(matching_archetypes_array& matchingArchetypes,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Functor&& func) noexcept {
            natl::Size count = 0;

            auto subIgnoreMask =
                getSubIgnoreMask<ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>, ComponentQueries...>(
                    ignoreMask);
            auto subComponentInfos = getSubComponentInfos<component_info,
                ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>, ComponentQueries...>(componentInfos);

            for (Archetype* archetype : matchingArchetypes) {
                [&]<typename... ComponentQueriesWithArg>(natl::TypePack<ComponentQueriesWithArg...>) {
                    component_storage_array<ComponentQueriesWithArg...> componentStorages =
                        getComponentStorages<ComponentQueriesWithArg...>(archetype, subIgnoreMask, subComponentInfos);
                    count += archetype->mEntities.size();
                    for (natl::Size i = 0; i < archetype->mEntities.size(); i++) {
                        entity_id entity = archetype->mEntities[i];
                        [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                            func(entity, getQueryArg<vIndices, ComponentQueriesWithArg>(componentStorages, i)...);
                        }(natl::MakeIndexSequenceFor<ComponentQueriesWithArg...> {});
                    }
                }(ComponentQueriesThatResultInArgsTypePack<ComponentQueries...> {});
            }

            return count;
        }
        template<natl::Size vIndex, typename ComponentQuery, typename ComponentStorageArray>
        static ComponentQueryArg<ComponentQuery> getQueryArg(
            ComponentStorageArray& componentStorageArray, natl::Size entityIndex) noexcept {
            using component_type = ComponentQuery::component_type;
            component_storage<component_type>* componentStorage =
                static_cast<component_storage<component_type>*>(componentStorageArray[vIndex]);
            if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>) {
                component_type* component = reinterpret_cast<component_type*>(componentStorage->get(entityIndex));
                return *component;
            } else { // OptionComponent
                if (componentStorage == nullptr) {
                    return nullptr;
                } else {
                    component_type* component = reinterpret_cast<component_type*>(componentStorage->get(entityIndex));
                    return component;
                }
            }
        }
        template<typename... ComponentQueries>
        static component_storage_array<ComponentQueries...> getComponentStorages(Archetype* archetype,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            component_storage_array<ComponentQueries...> componentStorages {};

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentQuery>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentQuery>) {
                    if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                  || IsOptionComponentC<ComponentQuery>) {
                        if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                            componentStorages[vI] = nullptr;
                            return;
                        }

                        const component_id& componentId = componentInfos[vI].componentId();
                        auto indexOption = archetype->mSignature.getIndex(componentId);
                        if (indexOption.hasValue()) {
                            componentStorages[vI] = archetype->mComponentStorages[indexOption.value()].get();
                        } else {
                            componentStorages[vI] = nullptr;
                        }
                    }
                };
                return (
                    action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentQueries>()), ...);
            }(natl::MakeIndexSequenceFor<ComponentQueries...> {});

            return componentStorages;
        }
        template<typename... ComponentQueries>
        matching_archetypes_array getMatchingArchetypes(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            if constexpr (hasRequiredQuery<ComponentQueries...>()) {
                auto [smallestRequiredCandidates, smallestComponentId] =
                    getSmallestRequiredCandidates<ComponentQueries...>(ignoreMask, componentInfos);
                if (smallestRequiredCandidates == nullptr) {
                    return {};
                }
                return processCandidates<ComponentQueries...>(
                    *smallestRequiredCandidates, smallestComponentId, ignoreMask, componentInfos);
            } else { // Optional + Without, or Without only
                archetype_hash_set optionalCandidates = getAllArchetypeCandidates();
                return processCandidates<ComponentQueries...>(
                    optionalCandidates, InvalidComponentId<component_id>, ignoreMask, componentInfos);
            }
        }
        template<typename... ComponentQueries>
        static matching_archetypes_array processCandidates(archetype_hash_set& candidates, component_id candidateId,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            matching_archetypes_array matchingArchetypes;

            for (Archetype* candidate : candidates) {
                const natl::Bool passes = natl::indexForAll(
                    [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                        if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                            return true;
                        }

                        const component_id& componentId = componentInfos[vI].componentId();
                        if (componentId == candidateId) {
                            return true;
                        }

                        if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                      || IsWithComponentC<ComponentQuery>) {
                            return candidate->mSignature.has(componentId);
                        } else if constexpr (IsWithoutComponentC<ComponentQuery>) {
                            return !candidate->mSignature.has(componentId);
                        }

                        return true;
                    },
                    natl::TypePack<ComponentQueries...> {});

                if (passes) {
                    matchingArchetypes.pushBack(candidate);
                }
            }

            return matchingArchetypes;
        }
        template<typename... ComponentQueries> constexpr static natl::Bool hasRequiredQuery() noexcept {
            return natl::indexForAny(
                [&]<natl::Size, typename ComponentQuery>() -> natl::Bool {
                    return IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                        || IsWithComponentC<ComponentQuery>;
                },
                natl::TypePack<ComponentQueries...>());
        }
        archetype_hash_set getAllArchetypeCandidates() noexcept {
            archetype_hash_set candidates;
            for (auto&& archetypeEntry : mArchetypes) {
                candidates.insert(archetypeEntry.valueAsPtr());
            }
            return candidates;
        }
        template<typename... ComponentQueries>
        natl::Tuple<archetype_hash_set*, component_id> getSmallestRequiredCandidates(
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept {
            archetype_hash_set* smallestRequiredCandidates = nullptr;
            component_id smallestComponentId = InvalidComponentId<component_id>;
            natl::Bool foundCandidateWithSizeZero = false;

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentQuery>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentQuery>) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentQuery>) {
                        return;
                    }

                    if (foundCandidateWithSizeZero == true) {
                        return;
                    }

                    if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                                  || IsWithComponentC<ComponentQuery>) {
                        const component_id& componentId = componentInfos[vI].componentId();
                        auto componentIdArchetypeOption = mComponentIdToArchetypeMap.find(componentId);
                        if (componentIdArchetypeOption.hasValue()) {
                            archetype_hash_set* archetypeSet = componentIdArchetypeOption.value().valueAsPtr();
                            if (smallestRequiredCandidates != nullptr) {
                                if (archetypeSet->size() < smallestRequiredCandidates->size()) {
                                    smallestRequiredCandidates = archetypeSet;
                                    smallestComponentId = componentId;
                                }
                            } else {
                                smallestRequiredCandidates = archetypeSet;
                                smallestComponentId = componentId;
                            }
                        } else {
                            foundCandidateWithSizeZero = true;
                            smallestRequiredCandidates = nullptr; // smallest candidates of zero
                            smallestComponentId = InvalidComponentId<component_id>;
                        }
                    }
                };
                return (
                    action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentQueries>()), ...);
            }(natl::MakeIndexSequenceFor<ComponentQueries...> {});

            return {smallestRequiredCandidates, smallestComponentId};
        }
        // component operation helpers
        enum class PlannedComponentValueSource : natl::ui8 {
            none,
            transfer,
            defaultValue
        };
        struct EmptyPlannedComponentValue {};
        template<typename ComponentOp> constexpr static natl::Bool isSwapComponentOp() noexcept {
            return IsSwapComponentC<ComponentOp> || IsSwapExistingComponentC<ComponentOp>
                || IsSwapEnsureComponentC<ComponentOp>;
        }
        template<typename ComponentOp> constexpr static natl::Bool isCrossEntityComponentOp() noexcept {
            return isSwapComponentOp<ComponentOp>()
                || IsMoveAddComponentC<ComponentOp> || IsMoveReplaceComponentC<ComponentOp>
                || IsMoveSetComponentC<ComponentOp> || IsMoveOrAddComponentC<ComponentOp>
                || IsMoveOrReplaceComponentC<ComponentOp> || IsMoveOrSetComponentC<ComponentOp>
                || IsCloneAddComponentC<ComponentOp> || IsCloneReplaceComponentC<ComponentOp>
                || IsCloneSetComponentC<ComponentOp> || IsCloneOrAddComponentC<ComponentOp>
                || IsCloneOrReplaceComponentC<ComponentOp> || IsCloneOrSetComponentC<ComponentOp>;
        }
        template<typename... ComponentOps>
        constexpr static natl::Bool HasCrossEntityComponentOps = (isCrossEntityComponentOp<ComponentOps>() || ...);
        template<typename ComponentOp> constexpr static natl::Bool isAddDestinationComponentOp() noexcept {
            return IsMoveAddComponentC<ComponentOp> || IsMoveOrAddComponentC<ComponentOp>
                || IsCloneAddComponentC<ComponentOp> || IsCloneOrAddComponentC<ComponentOp>;
        }
        template<typename ComponentOp> constexpr static natl::Bool isReplaceDestinationComponentOp() noexcept {
            return IsMoveReplaceComponentC<ComponentOp> || IsMoveOrReplaceComponentC<ComponentOp>
                || IsCloneReplaceComponentC<ComponentOp> || IsCloneOrReplaceComponentC<ComponentOp>;
        }
        template<typename ComponentOp> constexpr static natl::Bool hasFallbackComponentValue() noexcept {
            return IsMoveOrAddComponentC<ComponentOp> || IsMoveOrReplaceComponentC<ComponentOp>
                || IsMoveOrSetComponentC<ComponentOp> || IsCloneOrAddComponentC<ComponentOp>
                || IsCloneOrReplaceComponentC<ComponentOp> || IsCloneOrSetComponentC<ComponentOp>;
        }
        template<typename ComponentOp> constexpr static natl::Bool hasDefaultComponentValue() noexcept {
            return IsSwapEnsureComponentC<ComponentOp> || hasFallbackComponentValue<ComponentOp>();
        }
        template<typename ComponentOp> constexpr static natl::Bool canCreateComponentStorage() noexcept {
            return IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp> || IsGetOrAddComponentC<ComponentOp>
                || IsUpdateOrAddComponentC<ComponentOp> || IsUpdateOrSetComponentC<ComponentOp>
                || isCrossEntityComponentOp<ComponentOp>();
        }
        template<typename ComponentOp> struct ComponentOperationPrecomp {
        public:
            using component_type = typename ComponentOp::component_type;
            using transfer_value = natl::Conditional<isCrossEntityComponentOp<ComponentOp>(),
                natl::Option<component_type>, EmptyPlannedComponentValue>;

            natl::Bool mExecute;
            natl::Bool mPrimaryAdd;
            natl::Bool mSecondaryAdd;
            natl::Bool mPrimarySetValue;
            natl::Bool mSecondarySetValue;
            natl::Bool mSwapValues;
            PlannedComponentValueSource mPrimaryValueSource;
            PlannedComponentValueSource mSecondaryValueSource;
            transfer_value mTransferValue;
            natl::Size mExternalPlanIndex;
            component_storage_i* mPrimaryFinalStorage;
            component_storage_i* mSecondaryFinalStorage;
            ComponentOperationPrecomp() noexcept
                : mExecute(false), mPrimaryAdd(false), mSecondaryAdd(false), mPrimarySetValue(false),
                  mSecondarySetValue(false), mSwapValues(false), mPrimaryValueSource(PlannedComponentValueSource::none),
                  mSecondaryValueSource(PlannedComponentValueSource::none), mTransferValue(),
                  mExternalPlanIndex(natl::IndexNotFound::value), mPrimaryFinalStorage(nullptr),
                  mSecondaryFinalStorage(nullptr) {}
        };
        template<typename... ComponentOps>
        using component_operation_precomp = natl::Tuple<ComponentOperationPrecomp<ComponentOps>...>;
        struct ExternalEntityOperationPlan {
        public:
            entity_id mEntityId;
            Archetype* mOldArchetype;
            natl::Size mOldRow;
            ComponentSignature mOldSignature;
            ComponentSignature mNewSignature;
            Archetype* mNewArchetype;
            natl::Size mFinalRow;
            ExternalEntityOperationPlan() noexcept
                : mEntityId(), mOldArchetype(nullptr), mOldRow(0), mOldSignature(), mNewSignature(),
                  mNewArchetype(nullptr), mFinalRow(0) {}
        };
        template<natl::Size vSize>
        using external_entity_operation_plans = natl::Array<ExternalEntityOperationPlan, vSize>;
        template<typename ComponentOp> static entity_id getExternalEntityId(const ComponentOp& componentOp) noexcept {
            if constexpr (IsSwapComponentC<ComponentOp> || IsSwapExistingComponentC<ComponentOp>
                          || IsSwapEnsureComponentC<ComponentOp>) {
                return componentOp.mEntityId;
            } else {
                return componentOp.mSrcEntityId;
            }
        }
        ComponentSignature getEntitySignature(Archetype* archetype) const noexcept {
            if (archetype == nullptr) {
                ComponentSignature signature {};
                signature.commit();
                return signature;
            }
            return archetype->mSignature;
        }
        template<natl::Size vSize>
        natl::Size getOrAddExternalEntityOperationPlan(
            external_entity_operation_plans<vSize>& plans, natl::Size& planCount, const entity_id& entityId) noexcept {
            for (natl::Size i = 0; i < planCount; i++) {
                if (plans[i].mEntityId == entityId) {
                    return i;
                }
            }

            const natl::Size index = planCount++;
            ExternalEntityOperationPlan& plan = plans[index];
            plan.mEntityId = entityId;

            natl::OptionPtr<EntityLocation> locationOption = mEntityToLocation.get(entityId.value());
            if (locationOption.hasValue()) {
                plan.mOldArchetype = locationOption.value().mArchetype;
                plan.mOldRow = locationOption.value().mRow;
            }

            plan.mOldSignature = getEntitySignature(plan.mOldArchetype);
            plan.mNewSignature = plan.mOldSignature;
            plan.mNewArchetype = plan.mOldArchetype;
            return index;
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        static Component* getComponentAt(component_storage_i* componentStorage, natl::Size row) noexcept {
            if (componentStorage == nullptr) {
                return nullptr;
            }
            return reinterpret_cast<Component*>(componentStorage->get(row));
        }
        template<typename Component>
            requires(IsComponentC<Component>)
        static Component* getComponentAt(Archetype* archetype, natl::Size row, component_id componentId) noexcept {
            return getComponentAt<Component>(findComponentStorage(archetype, componentId), row);
        }
        template<typename ComponentOp>
        static typename ComponentOp::component_type* getPlannedComponentValue(
            ComponentOperationPrecomp<ComponentOp>& precomp, ComponentOp& componentOp,
            PlannedComponentValueSource source) noexcept {
            using component_type = typename ComponentOp::component_type;
            if (source == PlannedComponentValueSource::transfer) {
                if constexpr (isCrossEntityComponentOp<ComponentOp>()) {
                    if (precomp.mTransferValue.hasValue()) {
                        return &precomp.mTransferValue.value();
                    }
                }
                return nullptr;
            }
            if (source == PlannedComponentValueSource::defaultValue) {
                if constexpr (hasDefaultComponentValue<ComponentOp>()) {
                    return &componentOp.mDefault;
                }
                return nullptr;
            }
            return nullptr;
        }
        template<typename ComponentOp> static natl::Bool destinationPolicyPasses(natl::Bool hasDestination) noexcept {
            if constexpr (isAddDestinationComponentOp<ComponentOp>()) {
                return !hasDestination;
            } else if constexpr (isReplaceDestinationComponentOp<ComponentOp>()) {
                return hasDestination;
            } else {
                return true;
            }
        }
        template<typename... ComponentOps>
        void populateExternalEntityOperationPlans(external_entity_operation_plans<sizeof...(ComponentOps)>& plans,
            natl::Size& planCount, const entity_id& entity, component_operation_precomp<ComponentOps...>& precomp,
            const ComponentOps&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, const ComponentOp& componentAction) {
                    if constexpr (isCrossEntityComponentOp<ComponentOp>()) {
                        const entity_id otherEntityId = getExternalEntityId(componentAction);
                        if (otherEntityId != entity) {
                            precomp.template get<vI>().mExternalPlanIndex =
                                getOrAddExternalEntityOperationPlan(plans, planCount, otherEntityId);
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, componentOp), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename ComponentOp, natl::Size vSize>
        void precomputeCrossEntityComponentOperation(const component_info& componentInfo, const entity_id& entity,
            Archetype* primaryOldArchetype, natl::Size primaryOldRow, ComponentSignature& primaryNewSignature,
            external_entity_operation_plans<vSize>& externalPlans, ComponentOperationPrecomp<ComponentOp>& precomp,
            ComponentOp& componentOp) noexcept {
            using component_type = typename ComponentOp::component_type;
            const component_id componentId = componentInfo.componentId();

            const natl::Bool primaryHasComponent =
                primaryOldArchetype != nullptr && primaryOldArchetype->mSignature.has(componentId);
            component_storage_i* primaryOldStorage =
                primaryHasComponent ? getComponentStorage(primaryOldArchetype, componentId) : nullptr;
            component_type* primaryComponent = getComponentAt<component_type>(primaryOldStorage, primaryOldRow);

            const entity_id otherEntityId = getExternalEntityId(componentOp);
            const natl::Bool sameEntity = otherEntityId == entity;

            ExternalEntityOperationPlan* externalPlan = nullptr;
            natl::Bool secondaryHasComponent = primaryHasComponent;
            component_storage_i* secondaryOldStorage = primaryOldStorage;
            natl::Size secondaryOldRow = primaryOldRow;

            if (!sameEntity) {
                secondaryHasComponent = false;
                secondaryOldStorage = nullptr;
                secondaryOldRow = 0;

                if (precomp.mExternalPlanIndex != natl::IndexNotFound::value) {
                    externalPlan = &externalPlans[precomp.mExternalPlanIndex];
                    secondaryOldRow = externalPlan->mOldRow;
                    secondaryHasComponent =
                        externalPlan->mOldArchetype != nullptr && externalPlan->mOldSignature.has(componentId);
                    if (secondaryHasComponent) {
                        secondaryOldStorage = getComponentStorage(externalPlan->mOldArchetype, componentId);
                    }
                }
            }

            component_type* secondaryComponent =
                sameEntity ? primaryComponent : getComponentAt<component_type>(secondaryOldStorage, secondaryOldRow);

            if constexpr (IsSwapComponentC<ComponentOp>) {
                precomp.mExecute = true;
                if (sameEntity) {
                    return;
                }

                if (primaryHasComponent && secondaryHasComponent) {
                    precomp.mSwapValues = true;
                } else if (primaryHasComponent) {
                    precomp.mTransferValue = natl::Option<component_type>(natl::move(*primaryComponent));
                    precomp.mSecondaryAdd = true;
                    precomp.mSecondaryValueSource = PlannedComponentValueSource::transfer;
                    primaryNewSignature.remove(componentId);
                    externalPlan->mNewSignature.add(componentId);
                } else if (secondaryHasComponent) {
                    precomp.mTransferValue = natl::Option<component_type>(natl::move(*secondaryComponent));
                    precomp.mPrimaryAdd = true;
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::transfer;
                    primaryNewSignature.add(componentId);
                    externalPlan->mNewSignature.remove(componentId);
                }
            } else if constexpr (IsSwapExistingComponentC<ComponentOp>) {
                precomp.mExecute = true;
                if (!sameEntity && primaryHasComponent && secondaryHasComponent) {
                    precomp.mSwapValues = true;
                }
            } else if constexpr (IsSwapEnsureComponentC<ComponentOp>) {
                precomp.mExecute = true;
                if (sameEntity) {
                    if (!primaryHasComponent) {
                        precomp.mPrimaryAdd = true;
                        precomp.mPrimaryValueSource = PlannedComponentValueSource::defaultValue;
                        primaryNewSignature.add(componentId);
                    }
                    return;
                }

                if (primaryHasComponent && secondaryHasComponent) {
                    precomp.mSwapValues = true;
                } else if (!primaryHasComponent && secondaryHasComponent) {
                    precomp.mTransferValue = natl::Option<component_type>(natl::move(*secondaryComponent));
                    precomp.mPrimaryAdd = true;
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::transfer;
                    precomp.mSecondarySetValue = true;
                    precomp.mSecondaryValueSource = PlannedComponentValueSource::defaultValue;
                    primaryNewSignature.add(componentId);
                } else if (primaryHasComponent && !secondaryHasComponent) {
                    precomp.mTransferValue = natl::Option<component_type>(natl::move(*primaryComponent));
                    precomp.mPrimarySetValue = true;
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::defaultValue;
                    precomp.mSecondaryAdd = true;
                    precomp.mSecondaryValueSource = PlannedComponentValueSource::transfer;
                    externalPlan->mNewSignature.add(componentId);
                } else {
                    precomp.mTransferValue = natl::Option<component_type>(component_type {});
                    precomp.mTransferValue.value() = componentOp.mDefault;
                    precomp.mPrimaryAdd = true;
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::transfer;
                    precomp.mSecondaryAdd = true;
                    precomp.mSecondaryValueSource = PlannedComponentValueSource::defaultValue;
                    primaryNewSignature.add(componentId);
                    externalPlan->mNewSignature.add(componentId);
                }
            } else if constexpr (IsMoveAddComponentC<ComponentOp> || IsMoveReplaceComponentC<ComponentOp>
                                 || IsMoveSetComponentC<ComponentOp> || IsMoveOrAddComponentC<ComponentOp>
                                 || IsMoveOrReplaceComponentC<ComponentOp> || IsMoveOrSetComponentC<ComponentOp>) {
                if (!destinationPolicyPasses<ComponentOp>(primaryHasComponent)) {
                    return;
                }

                if (secondaryHasComponent) {
                    precomp.mExecute = true;
                    if (sameEntity) {
                        return;
                    }

                    precomp.mTransferValue = natl::Option<component_type>(natl::move(*secondaryComponent));
                    if (primaryHasComponent) {
                        precomp.mPrimarySetValue = true;
                    } else {
                        precomp.mPrimaryAdd = true;
                        primaryNewSignature.add(componentId);
                    }
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::transfer;
                    externalPlan->mNewSignature.remove(componentId);
                    return;
                }

                if constexpr (hasFallbackComponentValue<ComponentOp>()) {
                    precomp.mExecute = true;
                    if (primaryHasComponent) {
                        precomp.mPrimarySetValue = true;
                    } else {
                        precomp.mPrimaryAdd = true;
                        primaryNewSignature.add(componentId);
                    }
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::defaultValue;
                }
            } else {
                if (!destinationPolicyPasses<ComponentOp>(primaryHasComponent)) {
                    return;
                }

                if (secondaryHasComponent) {
                    precomp.mExecute = true;
                    if (sameEntity) {
                        return;
                    }

                    precomp.mTransferValue = natl::Option<component_type>(component_type {});
                    precomp.mTransferValue.value() = *secondaryComponent;
                    if (primaryHasComponent) {
                        precomp.mPrimarySetValue = true;
                    } else {
                        precomp.mPrimaryAdd = true;
                        primaryNewSignature.add(componentId);
                    }
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::transfer;
                    return;
                }

                if constexpr (hasFallbackComponentValue<ComponentOp>()) {
                    precomp.mExecute = true;
                    if (primaryHasComponent) {
                        precomp.mPrimarySetValue = true;
                    } else {
                        precomp.mPrimaryAdd = true;
                        primaryNewSignature.add(componentId);
                    }
                    precomp.mPrimaryValueSource = PlannedComponentValueSource::defaultValue;
                }
            }
        }
        template<typename... ComponentOps, typename Result>
        void precomputeComponentOperations(const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, Result& result,
            const entity_id& entity, Archetype* primaryOldArchetype, natl::Size primaryOldRow,
            ComponentSignature& primaryNewSignature,
            external_entity_operation_plans<sizeof...(ComponentOps)>& externalPlans, natl::Size externalPlanCount,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    const component_id& componentId = componentInfos[vI].componentId();
                    if constexpr (isCrossEntityComponentOp<ComponentOp>()) {
                        precomputeCrossEntityComponentOperation(componentInfos[vI], entity, primaryOldArchetype,
                            primaryOldRow, primaryNewSignature, externalPlans, precomp.template get<vI>(),
                            componentAction);
                    } else {
                        const natl::Bool oldHasComponent =
                            primaryOldArchetype != nullptr && primaryOldArchetype->mSignature.has(componentId);

                        if constexpr (IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp>
                                      || IsGetOrAddComponentC<ComponentOp> || IsUpdateOrAddComponentC<ComponentOp>
                                      || IsUpdateOrSetComponentC<ComponentOp>) {
                            primaryNewSignature.add(componentId);
                        } else if constexpr (IsRemoveComponentC<ComponentOp>) {
                            primaryNewSignature.remove(componentId);
                            result.template get<vI>() = oldHasComponent;
                        } else if constexpr (IsTakeComponentC<ComponentOp>) {
                            primaryNewSignature.remove(componentId);
                            if (oldHasComponent) {
                                using component_type = typename ComponentOp::component_type;
                                component_type* component =
                                    getComponentAt<component_type>(primaryOldArchetype, primaryOldRow, componentId);
                                result.template get<vI>() = natl::Option<component_type>(natl::move(*component));
                            }
                        } else if constexpr (IsHasComponentC<ComponentOp>) {
                            result.template get<vI>() = oldHasComponent;
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, componentOp), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});

            primaryNewSignature.commit();
            for (natl::Size i = 0; i < externalPlanCount; i++) {
                externalPlans[i].mNewSignature.commit();
            }
        }
        template<typename... ComponentOps>
        Archetype* plannedArchetypeLookup(Archetype* oldArchetype, const ComponentSignature& oldSignature,
            const ComponentSignature& newSignature, apply_ops_cache<ComponentOps...>& cache,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept {
            if (newSignature.count() == 0) {
                return nullptr;
            }
            if (newSignature == oldSignature) {
                return oldArchetype;
            }

            component_id changedComponentId = InvalidComponentId<component_id>;
            natl::Size changeCount = 0;
            natl::Bool componentWasAdded = false;
            natl::indexFor(
                [&]<natl::Size vI, typename ComponentOp>() {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    const component_id& componentId = componentInfos[vI].componentId();
                    const natl::Bool oldHasComponent = oldSignature.has(componentId);
                    const natl::Bool newHasComponent = newSignature.has(componentId);
                    if (oldHasComponent != newHasComponent) {
                        changeCount++;
                        changedComponentId = componentId;
                        componentWasAdded = newHasComponent;
                    }
                },
                natl::TypePack<ComponentOps...> {});

            if (changeCount == 1 && oldArchetype != nullptr) {
                natl::OptionPtr<Archetype*> transitionOption =
                    componentWasAdded ? oldArchetype->mAddTransitions.find(changedComponentId)
                                      : oldArchetype->mRemoveTransitions.find(changedComponentId);
                if (transitionOption.hasValue()) {
                    Archetype* transitionArchetype = transitionOption.value();
                    if (transitionArchetype != nullptr && transitionArchetype->mSignature == newSignature) {
                        cache.mCachedArchetype = transitionArchetype;
                        mCachedArchetype = transitionArchetype;
                        return transitionArchetype;
                    }
                }
            }

            Archetype* newArchetype =
                archetypeLookup<ComponentOps...>(oldArchetype, newSignature, cache, ignoreMask, componentInfos, false);
            if (changeCount == 1 && oldArchetype != nullptr && newArchetype != nullptr) {
                if (componentWasAdded) {
                    oldArchetype->mAddTransitions.add(changedComponentId, newArchetype);
                } else {
                    oldArchetype->mRemoveTransitions.add(changedComponentId, newArchetype);
                }
            }
            return newArchetype;
        }
        template<typename... ComponentOps>
        void resolvePlannedArchetypes(apply_ops_cache<ComponentOps...>& cache,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, Archetype* primaryOldArchetype,
            const ComponentSignature& primaryOldSignature, const ComponentSignature& primaryNewSignature,
            Archetype*& primaryNewArchetype, external_entity_operation_plans<sizeof...(ComponentOps)>& externalPlans,
            natl::Size externalPlanCount) noexcept {
            if (primaryNewSignature == primaryOldSignature) {
                primaryNewArchetype = primaryOldArchetype;
            } else if (primaryNewSignature.count() == 0) {
                primaryNewArchetype = nullptr;
            } else {
                primaryNewArchetype = plannedArchetypeLookup<ComponentOps...>(
                    primaryOldArchetype, primaryOldSignature, primaryNewSignature, cache, ignoreMask, componentInfos);
            }

            for (natl::Size i = 0; i < externalPlanCount; i++) {
                ExternalEntityOperationPlan& plan = externalPlans[i];
                if (plan.mNewSignature == plan.mOldSignature) {
                    plan.mNewArchetype = plan.mOldArchetype;
                } else if (plan.mNewSignature.count() == 0) {
                    plan.mNewArchetype = nullptr;
                } else {
                    plan.mNewArchetype = plannedArchetypeLookup<ComponentOps...>(
                        plan.mOldArchetype, plan.mOldSignature, plan.mNewSignature, cache, ignoreMask, componentInfos);
                }
            }
        }
        template<typename... ComponentOps>
        void cachePlannedComponentStorages(Archetype* primaryNewArchetype,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            external_entity_operation_plans<sizeof...(ComponentOps)>& externalPlans,
            component_operation_precomp<ComponentOps...>& precomp) noexcept {
            natl::indexFor(
                [&]<natl::Size vI, typename ComponentOp>() {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }
                    if constexpr (IsRemoveComponentC<ComponentOp> || IsTakeComponentC<ComponentOp>
                                  || IsHasComponentC<ComponentOp>) {
                        return;
                    }

                    ComponentOperationPrecomp<ComponentOp>& operationPrecomp = precomp.template get<vI>();
                    if constexpr (isCrossEntityComponentOp<ComponentOp>() && !isSwapComponentOp<ComponentOp>()) {
                        if (!operationPrecomp.mExecute) {
                            return;
                        }
                    }

                    const component_id& componentId = componentInfos[vI].componentId();
                    if (operationPrecomp.mPrimaryFinalStorage == nullptr) {
                        operationPrecomp.mPrimaryFinalStorage = findComponentStorage(primaryNewArchetype, componentId);
                    }

                    if constexpr (isSwapComponentOp<ComponentOp>()) {
                        if (operationPrecomp.mExternalPlanIndex == natl::IndexNotFound::value) {
                            operationPrecomp.mSecondaryFinalStorage = operationPrecomp.mPrimaryFinalStorage;
                        } else if (operationPrecomp.mSecondaryFinalStorage == nullptr) {
                            operationPrecomp.mSecondaryFinalStorage = findComponentStorage(
                                externalPlans[operationPrecomp.mExternalPlanIndex].mNewArchetype, componentId);
                        }
                    }
                },
                natl::TypePack<ComponentOps...> {});
        }
        template<typename... ComponentOps>
        void addPlannedPrimaryComponents(Archetype* newArchetype, natl::Size newEntityRow,
            const ComponentSignature& oldSignature, const ComponentSignature& newSignature,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    const component_id& componentId = componentInfos[vI].componentId();
                    if (oldSignature.has(componentId) || !newSignature.has(componentId)) {
                        return;
                    }

                    ComponentOperationPrecomp<ComponentOp>& operationPrecomp = precomp.template get<vI>();
                    component_storage_i* componentStorage = findComponentStorage(newArchetype, componentId);
                    operationPrecomp.mPrimaryFinalStorage = componentStorage;
                    if constexpr (IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp>
                                  || IsGetOrAddComponentC<ComponentOp>) {
                        componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.data));
                    } else if constexpr (IsUpdateOrAddComponentC<ComponentOp> || IsUpdateOrSetComponentC<ComponentOp>) {
                        componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.mDefault));
                    } else if constexpr (isCrossEntityComponentOp<ComponentOp>()) {
                        if (!operationPrecomp.mPrimaryAdd) {
                            return;
                        }
                        auto* component = getPlannedComponentValue(
                            operationPrecomp, componentAction, operationPrecomp.mPrimaryValueSource);
                        if (component != nullptr) {
                            componentStorage->add(reinterpret_cast<natl::Byte*>(component));
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, componentOp), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentOps>
        void addPlannedSecondaryComponents(const entity_id& secondaryEntity, Archetype* newArchetype,
            natl::Size newEntityRow, const ComponentSignature& oldSignature, const ComponentSignature& newSignature,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }
                    if constexpr (!isCrossEntityComponentOp<ComponentOp>()) {
                        return;
                    } else {
                        if (getExternalEntityId(componentAction) != secondaryEntity) {
                            return;
                        }

                        const component_id& componentId = componentInfos[vI].componentId();
                        if (oldSignature.has(componentId) || !newSignature.has(componentId)) {
                            return;
                        }

                        ComponentOperationPrecomp<ComponentOp>& operationPrecomp = precomp.template get<vI>();
                        if (!operationPrecomp.mSecondaryAdd) {
                            return;
                        }

                        auto* component = getPlannedComponentValue(
                            operationPrecomp, componentAction, operationPrecomp.mSecondaryValueSource);
                        if (component == nullptr) {
                            return;
                        }

                        component_storage_i* componentStorage = findComponentStorage(newArchetype, componentId);
                        operationPrecomp.mSecondaryFinalStorage = componentStorage;
                        componentStorage->add(reinterpret_cast<natl::Byte*>(component));
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, componentOp), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename AddNewComponentsFunc>
        void transitionPlannedEntity(const entity_id& entity, const ComponentSignature& oldSignature,
            const ComponentSignature& newSignature, Archetype* newArchetype,
            AddNewComponentsFunc&& addNewComponents) noexcept {
            if (oldSignature == newSignature) {
                return;
            }

            natl::OptionPtr<EntityLocation> locationOption = mEntityToLocation.get(entity.value());
            Archetype* oldArchetype = nullptr;
            natl::Size oldEntityRow = 0;
            if (locationOption.hasValue()) {
                oldArchetype = locationOption.value().mArchetype;
                oldEntityRow = locationOption.value().mRow;
            }

            if (newSignature.count() == 0) {
                if (oldArchetype != nullptr) {
                    removeEntityFromArchetype(locationOption.value());
                }
                return;
            }

            newArchetype->mEntities.pushBack(entity);
            const natl::Size newEntityRow = newArchetype->mEntities.backIndex();

            if (oldArchetype != nullptr) {
                removeEntityIdFromArchetype(oldArchetype, oldEntityRow);

                natl::Size oldIndex = 0;
                natl::Size newIndex = 0;
                while (oldIndex < oldArchetype->mComponentStorages.size()
                       && newIndex < newArchetype->mComponentStorages.size()) {
                    component_storage_i* oldComponentStorage = oldArchetype->mComponentStorages[oldIndex].get();
                    component_storage_i* newComponentStorage = newArchetype->mComponentStorages[newIndex].get();

                    if (oldComponentStorage->mComponentId == newComponentStorage->mComponentId) {
                        oldComponentStorage->move(oldEntityRow, newComponentStorage);
                        oldIndex++;
                        newIndex++;
                    } else if (oldComponentStorage->mComponentId < newComponentStorage->mComponentId) {
                        oldComponentStorage->remove(oldEntityRow);
                        oldIndex++;
                    } else {
                        newIndex++;
                    }
                }

                while (oldIndex < oldArchetype->mComponentStorages.size()) {
                    oldArchetype->mComponentStorages[oldIndex].get()->remove(oldEntityRow);
                    oldIndex++;
                }
            }

            addNewComponents(newArchetype, newEntityRow);
            setEntityLocation(entity, newArchetype, newEntityRow);
        }
        template<typename... ComponentOps>
        void transitionPlannedPrimaryEntity(const entity_id& entity, const ComponentSignature& oldSignature,
            const ComponentSignature& newSignature, Archetype* newArchetype,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            transitionPlannedEntity(
                entity, oldSignature, newSignature, newArchetype, [&](Archetype* archetype, natl::Size row) {
                    addPlannedPrimaryComponents(archetype, row, oldSignature, newSignature, ignoreMask, componentInfos,
                        precomp, componentOp...);
                });
        }
        template<typename... ComponentOps>
        void transitionPlannedExternalEntities(external_entity_operation_plans<sizeof...(ComponentOps)>& externalPlans,
            natl::Size externalPlanCount, const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            for (natl::Size i = 0; i < externalPlanCount; i++) {
                ExternalEntityOperationPlan& plan = externalPlans[i];
                transitionPlannedEntity(plan.mEntityId, plan.mOldSignature, plan.mNewSignature, plan.mNewArchetype,
                    [&](Archetype* archetype, natl::Size row) {
                        addPlannedSecondaryComponents(plan.mEntityId, archetype, row, plan.mOldSignature,
                            plan.mNewSignature, ignoreMask, componentInfos, precomp, componentOp...);
                    });
            }
        }
        natl::Size refreshPlannedEntityRow(const entity_id& entity, Archetype* expectedArchetype) noexcept {
            if (expectedArchetype == nullptr) {
                return 0;
            }

            natl::OptionPtr<EntityLocation> locationOption = mEntityToLocation.get(entity.value());
            if (locationOption.hasValue() && locationOption.value().mArchetype == expectedArchetype) {
                const natl::Size row = locationOption.value().mRow;
                if (row < expectedArchetype->mEntities.size() && expectedArchetype->mEntities[row] == entity) {
                    return row;
                }
            }

            for (natl::Size i = 0; i < expectedArchetype->mEntities.size(); i++) {
                if (expectedArchetype->mEntities[i] == entity) {
                    setEntityLocation(entity, expectedArchetype, i);
                    return i;
                }
            }

            natl::unreachable();
        }
        template<natl::Size vSize>
        void refreshPlannedEntityRows(const entity_id& entity, Archetype* primaryNewArchetype,
            natl::Size& primaryFinalRow, external_entity_operation_plans<vSize>& externalPlans,
            natl::Size externalPlanCount) noexcept {
            primaryFinalRow = refreshPlannedEntityRow(entity, primaryNewArchetype);

            for (natl::Size i = 0; i < externalPlanCount; i++) {
                ExternalEntityOperationPlan& plan = externalPlans[i];
                plan.mFinalRow = refreshPlannedEntityRow(plan.mEntityId, plan.mNewArchetype);
            }
        }
        template<typename... ComponentOps, typename Result>
        void finalizePlannedOperations(const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, Result& result,
            Archetype* primaryOldArchetype, natl::Size primaryFinalRow,
            external_entity_operation_plans<sizeof...(ComponentOps)>& externalPlans,
            component_operation_precomp<ComponentOps...>& precomp, ComponentOps&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = typename ComponentOp::component_type;
                    ComponentOperationPrecomp<ComponentOp>& operationPrecomp = precomp.template get<vI>();
                    component_type* primaryComponent =
                        getComponentAt<component_type>(operationPrecomp.mPrimaryFinalStorage, primaryFinalRow);

                    if constexpr (isCrossEntityComponentOp<ComponentOp>()) {
                        if (operationPrecomp.mPrimarySetValue) {
                            auto* value = getPlannedComponentValue(
                                operationPrecomp, componentAction, operationPrecomp.mPrimaryValueSource);
                            if (primaryComponent != nullptr && value != nullptr) {
                                *primaryComponent = natl::move(*value);
                            }
                        }

                        if constexpr (isSwapComponentOp<ComponentOp>()) {
                            natl::Size secondaryFinalRow = primaryFinalRow;
                            if (operationPrecomp.mExternalPlanIndex != natl::IndexNotFound::value) {
                                secondaryFinalRow = externalPlans[operationPrecomp.mExternalPlanIndex].mFinalRow;
                            }

                            component_type* secondaryComponent = getComponentAt<component_type>(
                                operationPrecomp.mSecondaryFinalStorage, secondaryFinalRow);

                            if (operationPrecomp.mSecondarySetValue) {
                                auto* value = getPlannedComponentValue(
                                    operationPrecomp, componentAction, operationPrecomp.mSecondaryValueSource);
                                if (secondaryComponent != nullptr && value != nullptr) {
                                    *secondaryComponent = natl::move(*value);
                                }
                            }
                            if (operationPrecomp.mSwapValues && primaryComponent != nullptr
                                && secondaryComponent != nullptr) {
                                natl::swap(*primaryComponent, *secondaryComponent);
                            }

                            result.template get<vI>().template get<0>() = primaryComponent;
                            result.template get<vI>().template get<1>() = secondaryComponent;
                        } else if (operationPrecomp.mExecute) {
                            result.template get<vI>() = primaryComponent;
                        }
                    } else {
                        const component_id& componentId = componentInfos[vI].componentId();
                        const natl::Bool oldHasComponent =
                            primaryOldArchetype != nullptr && primaryOldArchetype->mSignature.has(componentId);

                        if constexpr (IsAddComponentC<ComponentOp>) {
                            if (!oldHasComponent) {
                                result.template get<vI>() = primaryComponent;
                            }
                        } else if constexpr (IsSetComponentC<ComponentOp>) {
                            if (oldHasComponent && primaryComponent != nullptr) {
                                *primaryComponent = natl::move(componentAction.data);
                            }
                            result.template get<vI>() = primaryComponent;
                        } else if constexpr (IsReplaceComponentC<ComponentOp>) {
                            if (oldHasComponent && primaryComponent != nullptr) {
                                *primaryComponent = natl::move(componentAction.data);
                                result.template get<vI>() = primaryComponent;
                            }
                        } else if constexpr (IsGetComponentC<ComponentOp>) {
                            if (oldHasComponent) {
                                result.template get<vI>() = primaryComponent;
                            }
                        } else if constexpr (IsGetOrAddComponentC<ComponentOp>) {
                            result.template get<vI>() = primaryComponent;
                        } else if constexpr (IsUpdateComponentC<ComponentOp>) {
                            if (oldHasComponent && primaryComponent != nullptr) {
                                componentAction.mFunctor(*primaryComponent);
                                result.template get<vI>() = primaryComponent;
                            }
                        } else if constexpr (IsUpdateOrAddComponentC<ComponentOp>
                                             || IsUpdateOrSetComponentC<ComponentOp>) {
                            if (oldHasComponent && primaryComponent != nullptr) {
                                componentAction.mFunctor(*primaryComponent);
                            }
                            result.template get<vI>() = primaryComponent;
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, componentOp), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentOps, typename Result>
        void processBatchedOperationsWithExternalEntities(apply_ops_cache<ComponentOps...>& cache,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, Result& result,
            const entity_id& entity, ComponentOps&&... componentOp) noexcept {
            Archetype* primaryOldArchetype = nullptr;
            natl::Size primaryOldRow = 0;
            natl::OptionPtr<EntityLocation> primaryLocationOption = mEntityToLocation.get(entity.value());
            if (primaryLocationOption.hasValue()) {
                primaryOldArchetype = primaryLocationOption.value().mArchetype;
                primaryOldRow = primaryLocationOption.value().mRow;
            }

            const ComponentSignature primaryOldSignature = getEntitySignature(primaryOldArchetype);
            ComponentSignature primaryNewSignature = primaryOldSignature;
            Archetype* primaryNewArchetype = primaryOldArchetype;

            external_entity_operation_plans<sizeof...(ComponentOps)> externalPlans {};
            natl::Size externalPlanCount = 0;
            component_operation_precomp<ComponentOps...> precomp {};
            populateExternalEntityOperationPlans<ComponentOps...>(
                externalPlans, externalPlanCount, entity, precomp, componentOp...);

            precomputeComponentOperations<ComponentOps...>(ignoreMask, componentInfos, result, entity,
                primaryOldArchetype, primaryOldRow, primaryNewSignature, externalPlans, externalPlanCount, precomp,
                componentOp...);

            natl::Bool requiresStructuralTransition = primaryNewSignature != primaryOldSignature;
            for (natl::Size i = 0; i < externalPlanCount && !requiresStructuralTransition; i++) {
                requiresStructuralTransition = externalPlans[i].mNewSignature != externalPlans[i].mOldSignature;
            }

            if (requiresStructuralTransition) {
                resolvePlannedArchetypes<ComponentOps...>(cache, ignoreMask, componentInfos, primaryOldArchetype,
                    primaryOldSignature, primaryNewSignature, primaryNewArchetype, externalPlans, externalPlanCount);
            }

            natl::Size primaryFinalRow = primaryOldRow;
            if (requiresStructuralTransition) {
                // transition external entities first to keep primary location stable
                transitionPlannedExternalEntities<ComponentOps...>(
                    externalPlans, externalPlanCount, ignoreMask, componentInfos, precomp, componentOp...);
                transitionPlannedPrimaryEntity<ComponentOps...>(entity, primaryOldSignature, primaryNewSignature,
                    primaryNewArchetype, ignoreMask, componentInfos, precomp, componentOp...);

                refreshPlannedEntityRows(
                    entity, primaryNewArchetype, primaryFinalRow, externalPlans, externalPlanCount);
            } else {
                for (natl::Size i = 0; i < externalPlanCount; i++) {
                    externalPlans[i].mFinalRow = externalPlans[i].mOldRow;
                }
            }

            cachePlannedComponentStorages<ComponentOps...>(
                primaryNewArchetype, ignoreMask, componentInfos, externalPlans, precomp);

            finalizePlannedOperations<ComponentOps...>(ignoreMask, componentInfos, result, primaryOldArchetype,
                primaryFinalRow, externalPlans, precomp, componentOp...);

            // commit primary final state
            if (primaryNewArchetype != nullptr) {
                primaryFinalRow = refreshPlannedEntityRow(entity, primaryNewArchetype);
            }
            commitPlannedEntityLocation(entity, primaryNewArchetype, primaryNewSignature, primaryFinalRow);
        }
        // process entity helpers
        template<typename Result, typename... ComponentOps>
            requires(IsComponentOpC<ComponentOps> && ...)
        static ComponentSignature updateSignature(ComponentSignature oldSignature, Result& result,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept {
            ComponentSignature newSignature = oldSignature;
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentOp>) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    const component_id& componentId = componentInfos[vI].componentId();
                    if constexpr (IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp>
                                  || IsGetOrAddComponentC<ComponentOp> || IsUpdateOrAddComponentC<ComponentOp>
                                  || IsUpdateOrSetComponentC<ComponentOp>) {
                        newSignature.add(componentId);
                    } else if constexpr (IsRemoveComponentC<ComponentOp> || IsTakeComponentC<ComponentOp>) {
                        newSignature.remove(componentId);
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentOps>()), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
            newSignature.commit();
            return newSignature;
        }
        template<typename Type, natl::Size> struct CountSignatureChangeComponentV {
            constexpr static natl::Size value =
                IsAddComponentC<Type> || IsSetComponentC<Type> || IsRemoveComponentC<Type> || IsGetOrAddComponentC<Type>
                        || IsTakeComponentC<Type> || IsUpdateOrAddComponentC<Type> || IsUpdateOrSetComponentC<Type>
                    ? 1
                    : 0;
        };
        template<natl::Size vLhs, natl::Size vRhs> struct CountSignatureChangeComponentOp {
            constexpr static natl::Size value = vLhs + vRhs;
        };
        template<typename... ComponentOps>
        constexpr static natl::Size SignatureChangeCount = natl::TypePackOpFoldWithIndex<natl::Size,
            CountSignatureChangeComponentV, CountSignatureChangeComponentOp, natl::TypePack<ComponentOps...>>::value;
        template<typename... ComponentOps>
            requires(IsComponentOpC<ComponentOps> && ...)
        static Archetype* transitionArchetypeLookup(Archetype* oldArchetype,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept {
            if (SignatureChangeCount<ComponentOps...> >= 4) {
                return nullptr;
            }

            if (oldArchetype == nullptr) {
                return nullptr;
            }

            Archetype* archetype = oldArchetype;
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, natl::TypeArg<ComponentOp>) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }
                    if (archetype == nullptr) {
                        return;
                    }
                    const component_id& componentId = componentInfos[vI].componentId();

                    if constexpr (IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp>
                                  || IsGetOrAddComponentC<ComponentOp> || IsUpdateOrAddComponentC<ComponentOp>
                                  || IsUpdateOrSetComponentC<ComponentOp>) {
                        if (!oldArchetype->mSignature.has(componentId)) {
                            natl::OptionPtr<Archetype*> newArchetypeOption =
                                archetype->mAddTransitions.find(componentId);
                            if (newArchetypeOption.hasValue()) {
                                archetype = newArchetypeOption.value();
                            } else {
                                archetype = nullptr;
                            }
                        }
                    } else if constexpr (IsRemoveComponentC<ComponentOp> || IsTakeComponentC<ComponentOp>) {
                        if (oldArchetype->mSignature.has(componentId)) {
                            natl::OptionPtr<Archetype*> newArchetypeOption =
                                archetype->mRemoveTransitions.find(componentId);
                            if (newArchetypeOption.hasValue()) {
                                archetype = newArchetypeOption.value();
                            } else {
                                archetype = nullptr;
                            }
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::TypeArg<ComponentOps>()), ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});

            if (archetype == oldArchetype) {
                return nullptr;
            }

            return archetype;
        }
        template<typename... ComponentOps>
            requires(IsComponentOpC<ComponentOps> && ...)
        Archetype* createArchetype(Archetype* oldArchetype, ComponentSignature newSignature,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            natl::Bool allowTransitionCache = true) noexcept {
            ++mQueryRevision;
            Archetype* newArchetype = &mArchetypes.insert(newSignature, Archetype {}).iter().keyValue().value();
            newArchetype->mSignature = newSignature;
            newArchetype->mComponentStorages.resize(newSignature.count());

            // Copy shared component info
            if (oldArchetype != nullptr) {
                for (natl::Size i = 0; i < oldArchetype->mComponentStorages.size(); ++i) {
                    natl::Size oldIndex = i;

                    const component_id componentId = oldArchetype->mComponentStorages[oldIndex].get()->mComponentId;

                    auto newIndexOption = newSignature.getIndex(componentId);
                    if (!newIndexOption.hasValue()) {
                        continue;
                    }

                    natl::Size newIndex = newIndexOption.value();
                    newArchetype->mComponentStorages[newIndex] = oldArchetype->mComponentStorages[oldIndex];
                }
            }

            // update transition tables and create new component storage info
            natl::indexFor(
                [&]<natl::Size vI, typename ComponentOp>() {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = ComponentOp::component_type;
                    const component_id& componentId = componentInfos[vI].componentId();
                    const natl::Bool oldHasComponent =
                        oldArchetype != nullptr && oldArchetype->mSignature.has(componentId);
                    const natl::Bool newHasComponent = newSignature.has(componentId);

                    if constexpr (canCreateComponentStorage<ComponentOp>()) {
                        if (!oldHasComponent && newHasComponent) {
                            const natl::Size newIndex = newSignature.getIndex(componentId).value();
                            newArchetype->mComponentStorages[newIndex]
                                .template construct<component_storage<component_type>>(componentId);
                        }
                    }

                    if constexpr (SignatureChangeCount<ComponentOps...> == 1) {
                        if (allowTransitionCache && oldArchetype != nullptr) {
                            if (!oldHasComponent && newHasComponent) {
                                oldArchetype->mAddTransitions.add(componentId, newArchetype);
                            } else if (oldHasComponent && !newHasComponent) {
                                oldArchetype->mRemoveTransitions.add(componentId, newArchetype);
                            }
                        }
                    }
                },
                natl::TypePack<ComponentOps...> {});

            // update componentid to archetype map
            for (natl::Size i = 0; i < newArchetype->mComponentStorages.size(); i++) {
                const component_id componentId = newArchetype->mComponentStorages[i].get()->mComponentId;
                auto componentIdArchetypeOption = mComponentIdToArchetypeMap.find(componentId);
                archetype_hash_set* archetypeSet = nullptr;
                if (componentIdArchetypeOption.hasValue()) {
                    archetypeSet = componentIdArchetypeOption.value().valueAsPtr();
                } else {
                    archetypeSet =
                        &mComponentIdToArchetypeMap.insert(componentId, archetype_hash_set {}).iter().deref().value();
                }
                archetypeSet->insert(newArchetype);
            }

            return newArchetype;
        }
        template<typename... ComponentOps>
            requires(IsComponentOpC<ComponentOps> && ...)
        Archetype* archetypeLookup(Archetype* oldArchetype, ComponentSignature newSignature,
            apply_ops_cache<ComponentOps...>& cache, const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos,
            natl::Bool allowTransitionCache = true) noexcept {
            if (newSignature.count() == 0) {
                return nullptr;
            }

            if (cache.mCachedArchetype != nullptr && cache.mCachedArchetype->mSignature == newSignature) {
                return cache.mCachedArchetype;
            }

            if (mCachedArchetype != nullptr && mCachedArchetype->mSignature == newSignature) {
                cache.mCachedArchetype = mCachedArchetype;
                return mCachedArchetype;
            }

            auto archetypeOption = mArchetypes.find(newSignature);
            if (archetypeOption.hasValue()) {
                Archetype* archetype = archetypeOption.value().valueAsPtr();
                cache.mCachedArchetype = archetype;
                mCachedArchetype = archetype;
                return archetype;
            }

            Archetype* archetype = createArchetype<ComponentOps...>(
                oldArchetype, newSignature, ignoreMask, componentInfos, allowTransitionCache);
            cache.mCachedArchetype = archetype;
            mCachedArchetype = archetype;
            return archetype;
        }
        static component_storage_i* findComponentStorage(Archetype* archetype, component_id componentId) noexcept {
            if (archetype == nullptr) {
                return nullptr;
            }

            auto indexOption = archetype->mSignature.getIndex(componentId);
            if (!indexOption.hasValue()) {
                return nullptr;
            }
            return archetype->mComponentStorages[indexOption.value()].get();
        }
        static component_storage_i* getComponentStorage(Archetype* archetype, component_id componentId) noexcept {
            return archetype->mComponentStorages[archetype->mSignature.getIndex(componentId).value()].get();
        }
        template<typename Comopnent>
        static component_storage<Comopnent>* getComponentStorageTyped(
            Archetype* archetype, component_id componentId) noexcept {
            return static_cast<component_storage<Comopnent>*>(
                archetype->mComponentStorages[archetype->mSignature.getIndex(componentId).value()].get());
        }
        void setEntityLocation(const entity_id& entity, Archetype* archetype, natl::Size row) noexcept {
            natl::OptionPtr<EntityLocation> locationOption = mEntityToLocation.get(entity.value());
            if (locationOption.hasValue()) {
                locationOption.value() = EntityLocation(archetype, row);
            } else {
                mEntityToLocation.insert(entity.value(), EntityLocation(archetype, row));
            }
        }
        void commitPlannedEntityLocation(const entity_id& entity, Archetype* archetype,
            const ComponentSignature& signature, natl::Size row) noexcept {
            if (archetype != nullptr) {
                archetype->mSignature = signature;
            }

            mEntityToLocation.erase(entity.value());
            mEntityToLocation.insert(entity.value(), EntityLocation(archetype, archetype != nullptr ? row : 0));
        }
        void removeEntityFromArchetype(EntityLocation& entityLocation) noexcept {
            Archetype& archetype = *entityLocation.mArchetype;
            if (entityLocation.mRow == archetype.mEntities.backIndex()) {
                archetype.mEntities.popBack();
            } else {
                entity_id backEntity = archetype.mEntities.back();
                archetype.mEntities[entityLocation.mRow] = backEntity;
                archetype.mEntities.popBack();

                setEntityLocation(backEntity, &archetype, entityLocation.mRow);
            }

            for (natl::Size i = 0; i < archetype.mComponentStorages.size(); i++) {
                component_storage_i* componentStorage = archetype.mComponentStorages[i].get();
                componentStorage->remove(entityLocation.mRow);
            }

            entityLocation.mArchetype = nullptr;
            entityLocation.mRow = 0;
        }
        void removeEntityIdFromArchetype(Archetype* archetype, natl::Size entityRow) noexcept {
            if (entityRow == archetype->mEntities.backIndex()) {
                archetype->mEntities.popBack();
                return;
            }

            const entity_id backEntity = archetype->mEntities.back();

            archetype->mEntities[entityRow] = backEntity;
            archetype->mEntities.popBack();

            setEntityLocation(backEntity, archetype, entityRow);
        }
        template<typename... ComponentOps, typename Result>
            requires(sizeof...(ComponentOps) > 0 && (IsComponentOpC<ComponentOps> && ...))
        void processEntityThatsEmptied(EntityLocation& entityLocation, Result& result,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, const entity_id& entity,
            ComponentOps&&... componentOp) noexcept {
            Archetype& archetype = *entityLocation.mArchetype;
            const natl::Size entityRow = entityLocation.mRow;

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp&& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = typename ComponentOp::component_type;
                    const component_id& componentId = componentInfos[vI].componentId();

                    if constexpr (IsRemoveComponentC<ComponentOp>) {
                        result.template get<vI>() = archetype.mSignature.has(componentId);
                    } else if constexpr (IsTakeComponentC<ComponentOp>) {
                        if (archetype.mSignature.has(componentId)) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(&archetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(entityRow));
                            result.template get<vI>() = natl::Option<component_type>(natl::move(*component));
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::forward<ComponentOps>(componentOp)),
                    ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});

            removeEntityFromArchetype(entityLocation);
        }
        template<typename... ComponentOps, typename Result>
            requires(sizeof...(ComponentOps) > 0 && (IsComponentOpC<ComponentOps> && ...))
        static void processEntityEmpty(Result& result, const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, const entity_id& entity,
            ComponentOps&&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp&& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    if constexpr (IsRemoveComponentC<ComponentOp> || IsHasComponentC<ComponentOp>) {
                        result.template get<vI>() = false;
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::forward<ComponentOps>(componentOp)),
                    ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentOps, typename Result>
            requires(sizeof...(ComponentOps) > 0 && (IsComponentOpC<ComponentOps> && ...))
        static void processEntityInplace(Archetype* oldArchetype, natl::Size oldEntityRow, Result& result,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, const entity_id& entity,
            ComponentOps&&... componentOp) noexcept {
            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp&& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = typename ComponentOp::component_type;
                    const component_id& componentId = componentInfos[vI].componentId();

                    if constexpr (IsAddComponentC<ComponentOp>) {
                        result.template get<vI>() = nullptr;
                    } else if constexpr (IsSetComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(oldArchetype, componentId);
                        component_type* component =
                            reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                        *component = natl::move(componentAction.data);
                        result.template get<vI>() = component;
                    } else if constexpr (IsReplaceComponentC<ComponentOp>) {
                        if (oldArchetype->mSignature.has(componentId)) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(oldArchetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                            *component = natl::move(componentAction.data);
                            result.template get<vI>() = component;
                        }
                    } else if constexpr (IsRemoveComponentC<ComponentOp>) {
                        result.template get<vI>() = false;
                    } else if constexpr (IsGetComponentC<ComponentOp>) {
                        if (oldArchetype->mSignature.has(componentId)) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(oldArchetype, componentId);
                            result.template get<vI>() =
                                reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                        }
                    } else if constexpr (IsGetOrAddComponentC<ComponentOp>) {
                        if (oldArchetype->mSignature.has(componentId)) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(oldArchetype, componentId);
                            result.template get<vI>() =
                                reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                        } else {
                            natl::unreachable();
                        }
                    } else if constexpr (IsHasComponentC<ComponentOp>) {
                        result.template get<vI>() = oldArchetype->mSignature.has(componentId);
                    } else if constexpr (IsUpdateComponentC<ComponentOp> || IsUpdateOrAddComponentC<ComponentOp>
                                         || IsUpdateOrSetComponentC<ComponentOp>) {
                        if (oldArchetype->mSignature.has(componentId)) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(oldArchetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                            componentAction.mFunctor(*component);
                            result.template get<vI>() = component;
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::forward<ComponentOps>(componentOp)),
                    ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentOps, typename Result>
        void processEntityAtNew(Archetype* newArchetype, Result& result,
            const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, const entity_id& entity,
            ComponentOps&&... componentOp) noexcept {
            newArchetype->mEntities.pushBack(entity);
            const natl::Size newEntityRow = newArchetype->mEntities.backIndex();
            setEntityLocation(entity, newArchetype, newEntityRow);

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp&& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = typename ComponentOp::component_type;
                    const component_id& componentId = componentInfos[vI].componentId();

                    if constexpr (IsAddComponentC<ComponentOp> || IsSetComponentC<ComponentOp>
                                  || IsGetOrAddComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(newArchetype, componentId);
                        natl::Byte* byteComponent =
                            componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.data));
                        result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                    } else if constexpr (IsUpdateOrAddComponentC<ComponentOp> || IsUpdateOrSetComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(newArchetype, componentId);
                        natl::Byte* byteComponent =
                            componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.mDefault));
                        result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                    } else if constexpr (IsRemoveComponentC<ComponentOp> || IsHasComponentC<ComponentOp>) {
                        result.template get<vI>() = false;
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::forward<ComponentOps>(componentOp)),
                    ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
        template<typename... ComponentOps, typename Result>
        void processEntityFromOldToNew(Archetype* oldArchetype, Archetype* newArchetype, natl::Size oldEntityRow,
            Result& result, const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
            const ComponentInfos<component_info, ComponentOps...>& componentInfos, const entity_id& entity,
            ComponentOps&&... componentOp) noexcept {
            newArchetype->mEntities.pushBack(entity);
            const natl::Size newEntityRow = newArchetype->mEntities.backIndex();

            if (oldEntityRow == oldArchetype->mEntities.backIndex()) {
                oldArchetype->mEntities.popBack();
            } else {
                const entity_id backEntity = oldArchetype->mEntities.back();
                oldArchetype->mEntities[oldEntityRow] = backEntity;
                oldArchetype->mEntities.popBack();
                setEntityLocation(backEntity, oldArchetype, oldEntityRow);
            }

            setEntityLocation(entity, newArchetype, newEntityRow);

            natl::Size oldIndex = 0;
            natl::Size newIndex = 0;
            while (oldIndex < oldArchetype->mComponentStorages.size()
                   && newIndex < newArchetype->mComponentStorages.size()) {
                component_storage_i* oldComponentStorage = oldArchetype->mComponentStorages[oldIndex].get();
                component_storage_i* newComponentStorage = newArchetype->mComponentStorages[newIndex].get();

                if (oldComponentStorage->mComponentId == newComponentStorage->mComponentId) {
                    oldComponentStorage->move(oldEntityRow, newComponentStorage);
                    oldIndex++;
                    newIndex++;
                } else if (oldComponentStorage->mComponentId < newComponentStorage->mComponentId) {
                    oldIndex++;
                } else {
                    newIndex++;
                }
            }

            [&]<natl::Size... vIndices>(natl::IndexSequence<vIndices...>) {
                auto action = [&]<natl::Size vI, typename ComponentOp>(
                                  natl::IntegralConstant<natl::Size, vI>, ComponentOp&& componentAction) {
                    if (ignoreMask[vI] || IsIgnoreComponentObjectC<ComponentOp>) {
                        return;
                    }

                    using component_type = typename ComponentOp::component_type;
                    const component_id& componentId = componentInfos[vI].componentId();
                    const natl::Bool oldHasComponent = oldArchetype->mSignature.has(componentId);
                    const natl::Bool newHasComponent = newArchetype->mSignature.has(componentId);

                    if constexpr (IsAddComponentC<ComponentOp>) {
                        if (!oldHasComponent) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(newArchetype, componentId);
                            natl::Byte* byteComponent =
                                componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.data));
                            result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                        }
                    } else if constexpr (IsSetComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(newArchetype, componentId);
                        if (oldHasComponent) {
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                            *component = natl::move(componentAction.data);
                            result.template get<vI>() = component;
                        } else {
                            natl::Byte* byteComponent =
                                componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.data));
                            result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                        }
                    } else if constexpr (IsReplaceComponentC<ComponentOp>) {
                        if (newHasComponent) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(newArchetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                            *component = natl::move(componentAction.data);
                            result.template get<vI>() = component;
                        }
                    } else if constexpr (IsRemoveComponentC<ComponentOp>) {
                        if (oldHasComponent) {
                            getComponentStorageTyped<component_type>(oldArchetype, componentId)->remove(oldEntityRow);
                            result.template get<vI>() = true;
                        }
                    } else if constexpr (IsGetComponentC<ComponentOp>) {
                        if (newHasComponent) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(newArchetype, componentId);
                            result.template get<vI>() =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                        }
                    } else if constexpr (IsGetOrAddComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(newArchetype, componentId);
                        if (oldHasComponent) {
                            result.template get<vI>() =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                        } else {
                            natl::Byte* byteComponent =
                                componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.data));
                            result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                        }
                    } else if constexpr (IsHasComponentC<ComponentOp>) {
                        result.template get<vI>() = newHasComponent;
                    } else if constexpr (IsTakeComponentC<ComponentOp>) {
                        if (oldHasComponent) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(oldArchetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(oldEntityRow));
                            result.template get<vI>() = natl::Option<component_type>(natl::move(*component));
                            componentStorage->remove(oldEntityRow);
                        }
                    } else if constexpr (IsUpdateComponentC<ComponentOp>) {
                        if (newHasComponent) {
                            component_storage<component_type>* componentStorage =
                                getComponentStorageTyped<component_type>(newArchetype, componentId);
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                            componentAction.mFunctor(*component);
                            result.template get<vI>() = component;
                        }
                    } else if constexpr (IsUpdateOrAddComponentC<ComponentOp> || IsUpdateOrSetComponentC<ComponentOp>) {
                        component_storage<component_type>* componentStorage =
                            getComponentStorageTyped<component_type>(newArchetype, componentId);
                        if (oldHasComponent) {
                            component_type* component =
                                reinterpret_cast<component_type*>(componentStorage->get(newEntityRow));
                            componentAction.mFunctor(*component);
                            result.template get<vI>() = component;
                        } else {
                            natl::Byte* byteComponent =
                                componentStorage->add(reinterpret_cast<natl::Byte*>(&componentAction.mDefault));
                            result.template get<vI>() = reinterpret_cast<component_type*>(byteComponent);
                        }
                    }
                };
                (action(natl::IntegralConstant<natl::Size, vIndices> {}, natl::forward<ComponentOps>(componentOp)),
                    ...);
            }(natl::MakeIndexSequenceFor<ComponentOps...> {});
        }
    };
    template<typename ComponentSignature, typename Alloc = natl::DefaultAllocator>
        requires(IsComponentSignatureC<ComponentSignature> && natl::IsAllocatorC<Alloc>)
    struct ArchetypeEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = ArchetypeEcsImpl<EntityRegistry, ComponentRegistry, ComponentSignature, Alloc,
            impl::ArchetypeDynArrayComponentStorageWrapper<Alloc>::template type>;
    };
    template<typename ComponentSignature, typename Alloc = natl::DefaultAllocator>
    using ArchetypeEcsT = ArchetypeEcsUnboundT<ComponentSignature, Alloc>;
    template<typename ComponentSignature, natl::Size vPageSize, typename Alloc = natl::DefaultAllocator>
        requires(IsComponentSignatureC<ComponentSignature> && natl::IsAllocatorC<Alloc>)
    struct PagedArchetypeEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = ArchetypeEcsImpl<EntityRegistry, ComponentRegistry, ComponentSignature, Alloc,
            impl::ArchetypePagedArrayComponentStorageWrapper<vPageSize, Alloc>::template type>;
    };
    template<typename ComponentSignature, natl::Size vPageSize = natl::defaultPagedArrayPageSize,
        typename Alloc = natl::DefaultAllocator>
    using PagedArchetypeEcsT = PagedArchetypeEcsUnboundT<ComponentSignature, vPageSize, Alloc>;
} // namespace euclase
