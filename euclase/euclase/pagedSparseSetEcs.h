#pragma once

// natl
#include <natl/util/optionPtr.h>
#include <natl/util/uninitialized.h>
#include <natl/container/dynArray.h>
#include <natl/container/functional.h>
#include <natl/container/smallDynArray.h>
#include <natl/container/pagedSparseArray.h>
#include <natl/processing/generator.h>
#include <natl/util/allocator.h>
#include <natl/util/limits.h>

// own
#include "component.h"
#include "componentRegistry.h"
#include "ecs.h"
#include "entity.h"
#include "unifiedStorageEcs.h"
//@export
namespace euclase {
    namespace impl {
        template<typename Component, typename EntityId, typename ComponentId, typename Alloc,
            template<typename> typename DenseArray, typename SparseArray>
        struct PagedSparseSetComponentStorage final : public UnifiedStorageComponentStorageI<EntityId, ComponentId> {
        public:
            using entity_id = EntityId;
            using component_id = ComponentId;
            using entity_func = natl::Function<natl::Bool(EntityId)>;

        private:
            struct Storage {
                SparseArray mSparse;
                DenseArray<entity_id> mEntities;
                DenseArray<Component> mComponents;
            };
            using storage_allocator = typename Alloc::template rebind<Storage>;
            constexpr static natl::Size invalidIndex = natl::Limits<natl::Size>::max();
            Storage* mStorage = nullptr;

            Storage& ensureStorage() noexcept {
                if (mStorage == nullptr) {
                    mStorage = storage_allocator::allocate(1);
                    natl::construct(mStorage);
                }
                return *mStorage;
            }
            void releaseStorage() noexcept {
                if (mStorage != nullptr) {
                    mStorage->mComponents.clear();
                    natl::deconstruct(mStorage);
                    storage_allocator::deallocate(mStorage, 1);
                    mStorage = nullptr;
                }
            }
            void copyStorage(const PagedSparseSetComponentStorage& other) noexcept {
                if (other.mStorage == nullptr || other.mStorage->mEntities.isEmpty()) {
                    return;
                }
                const Storage& src = *other.mStorage;
                Storage& dst = ensureStorage();
                dst.mEntities.reserve(src.mEntities.size());
                dst.mComponents.reserve(src.mComponents.size());
                for (natl::Size i = 0; i < src.mEntities.size(); ++i) {
                    const entity_id entityId = src.mEntities[i];
                    dst.mEntities.pushBack(entityId);
                    dst.mComponents.pushBack(src.mComponents[i]);
                    dst.mSparse.insert(entityId.value(), i);
                }
            }
            natl::Size findIndex(entity_id entityId) const noexcept {
                if (mStorage == nullptr) {
                    return invalidIndex;
                }
                const Storage& storage = *mStorage;
                auto index = storage.mSparse.get(entityId.value());
                if (!index.hasValue()) {
                    return invalidIndex;
                }
                return index.value();
            }
            Component* findComponent(entity_id entityId) noexcept {
                const natl::Size index = findIndex(entityId);
                if (index == invalidIndex) {
                    return nullptr;
                }
                return &mStorage->mComponents[index];
            }
            const Component* findComponent(entity_id entityId) const noexcept {
                const natl::Size index = findIndex(entityId);
                if (index == invalidIndex) {
                    return nullptr;
                }
                return &mStorage->mComponents[index];
            }
            static natl::Byte* toBytePtr(Component* component) noexcept {
                return reinterpret_cast<natl::Byte*>(component);
            }
            static const natl::Byte* toBytePtr(const Component* component) noexcept {
                return reinterpret_cast<const natl::Byte*>(component);
            }
            static Component* toComponentPtr(natl::Byte* component) noexcept {
                return reinterpret_cast<Component*>(component);
            }
            static void moveReplaceValue(Component& dst, Component& src) noexcept {
                if (&dst != &src) {
                    natl::deconstruct(&dst);
                    natl::construct(&dst, natl::move(src));
                }
            }
            static void cloneReplaceValue(Component& dst, const Component& src) noexcept {
                if (&dst != &src) {
                    natl::deconstruct(&dst);
                    natl::construct(&dst, src);
                }
            }
            Component* insertComponent(entity_id entityId, Component&& component) noexcept {
                Storage& storage = ensureStorage();
                const natl::Size index = storage.mEntities.size();
                storage.mComponents.pushBack(natl::move(component));
                storage.mEntities.pushBack(entityId);
                storage.mSparse.insert(entityId.value(), index);
                return &storage.mComponents[index];
            }
            void eraseComponent(natl::Size index) noexcept {
                Storage& storage = *mStorage;
                const natl::Size lastIndex = storage.mEntities.size() - 1;
                const entity_id removedEntity = storage.mEntities[index];
                if (index != lastIndex) {
                    const entity_id lastEntity = storage.mEntities[lastIndex];
                    moveReplaceValue(storage.mComponents[index], storage.mComponents[lastIndex]);
                    storage.mEntities[index] = lastEntity;
                    storage.mSparse.get(lastEntity.value()).value() = index;
                }
                storage.mComponents.popBack();
                storage.mEntities.popBack();
                storage.mSparse.erase(removedEntity.value());
            }
            Component* transferComponent(natl::Size index, entity_id dstEntityId) noexcept {
                Storage& storage = *mStorage;
                const entity_id srcEntityId = storage.mEntities[index];
                storage.mSparse.insert(dstEntityId.value(), index);
                storage.mSparse.erase(srcEntityId.value());
                storage.mEntities[index] = dstEntityId;
                return &storage.mComponents[index];
            }
            natl::Byte* moveComponent(entity_id dstEntityId, entity_id srcEntityId, natl::Bool allowAdd,
                natl::Bool allowReplace, natl::Byte* fallback) noexcept {
                const natl::Size dstIndex = findIndex(dstEntityId);
                const natl::Bool dstExists = dstIndex != invalidIndex;
                if ((dstExists && !allowReplace) || (!dstExists && !allowAdd)) {
                    return nullptr;
                }
                if (dstEntityId == srcEntityId) {
                    if (!dstExists && fallback != nullptr) {
                        return add(dstEntityId, fallback);
                    }
                    return nullptr;
                }
                const natl::Size srcIndex = findIndex(srcEntityId);
                if (srcIndex == invalidIndex) {
                    if (fallback == nullptr) {
                        return nullptr;
                    }
                    if (dstExists) {
                        moveReplaceValue(mStorage->mComponents[dstIndex], *toComponentPtr(fallback));
                        return toBytePtr(&mStorage->mComponents[dstIndex]);
                    }
                    return toBytePtr(insertComponent(dstEntityId, natl::move(*toComponentPtr(fallback))));
                }
                if (!dstExists) {
                    return toBytePtr(transferComponent(srcIndex, dstEntityId));
                }
                moveReplaceValue(mStorage->mComponents[dstIndex], mStorage->mComponents[srcIndex]);
                const natl::Size resultIndex = dstIndex == mStorage->mEntities.size() - 1 ? srcIndex : dstIndex;
                eraseComponent(srcIndex);
                return toBytePtr(&mStorage->mComponents[resultIndex]);
            }
            natl::Byte* cloneComponent(entity_id dstEntityId, entity_id srcEntityId, natl::Bool allowAdd,
                natl::Bool allowReplace, natl::Byte* fallback) noexcept {
                const natl::Size dstIndex = findIndex(dstEntityId);
                const natl::Bool dstExists = dstIndex != invalidIndex;
                if ((dstExists && !allowReplace) || (!dstExists && !allowAdd)) {
                    return nullptr;
                }
                if (dstEntityId == srcEntityId && dstExists) {
                    return toBytePtr(&mStorage->mComponents[dstIndex]);
                }
                const natl::Size srcIndex = findIndex(srcEntityId);
                if (srcIndex == invalidIndex) {
                    if (fallback == nullptr) {
                        return nullptr;
                    }
                    if (dstExists) {
                        moveReplaceValue(mStorage->mComponents[dstIndex], *toComponentPtr(fallback));
                        return toBytePtr(&mStorage->mComponents[dstIndex]);
                    }
                    return toBytePtr(insertComponent(dstEntityId, natl::move(*toComponentPtr(fallback))));
                }
                if (dstExists) {
                    cloneReplaceValue(mStorage->mComponents[dstIndex], mStorage->mComponents[srcIndex]);
                    return toBytePtr(&mStorage->mComponents[dstIndex]);
                }
                Component copy(mStorage->mComponents[srcIndex]);
                return toBytePtr(insertComponent(dstEntityId, natl::move(copy)));
            }
            void swapComponents(Component& dst, Component& src) noexcept {
                Component temp(natl::move(dst));
                moveReplaceValue(dst, src);
                moveReplaceValue(src, temp);
            }

        public:
            PagedSparseSetComponentStorage(component_id componentId) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(componentId) {}
            PagedSparseSetComponentStorage(const PagedSparseSetComponentStorage& other) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(other.mComponentId) {
                copyStorage(other);
            }
            PagedSparseSetComponentStorage(PagedSparseSetComponentStorage&& other) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(other.mComponentId),
                  mStorage(other.mStorage) {
                other.mStorage = nullptr;
            }
            ~PagedSparseSetComponentStorage() noexcept override { releaseStorage(); }
            PagedSparseSetComponentStorage& operator=(const PagedSparseSetComponentStorage& other) noexcept {
                if (this != &other) {
                    releaseStorage();
                    this->mComponentId = other.mComponentId;
                    copyStorage(other);
                }
                return *this;
            }
            PagedSparseSetComponentStorage& operator=(PagedSparseSetComponentStorage&& other) noexcept {
                if (this != &other) {
                    releaseStorage();
                    this->mComponentId = other.mComponentId;
                    mStorage = other.mStorage;
                    other.mStorage = nullptr;
                }
                return *this;
            }
            natl::Size size() noexcept override { return mStorage != nullptr ? mStorage->mEntities.size() : 0; }
            void reserve(natl::Size amount) noexcept override {
                if (amount != 0) {
                    Storage& storage = ensureStorage();
                    storage.mEntities.reserve(amount);
                    storage.mComponents.reserve(amount);
                }
            }
            void clear() noexcept override {
                if (mStorage != nullptr) {
                    mStorage->mComponents.clear();
                    mStorage->mEntities.clear();
                    mStorage->mSparse.clear();
                }
            }
            void foreachEntity(entity_func& entityFunc) noexcept override {
                if (mStorage != nullptr) {
                    for (entity_id entityId : mStorage->mEntities) {
                        if (!entityFunc(entityId)) {
                            return;
                        }
                    }
                }
            }
            natl::Generator<entity_id> entityIter() noexcept override {
                if (mStorage != nullptr) {
                    for (entity_id entityId : mStorage->mEntities) {
                        co_yield entityId;
                    }
                }
            }
            natl::Bool contains(entity_id entityId) noexcept override { return findIndex(entityId) != invalidIndex; }
            natl::Byte* add(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr || contains(entityId)) {
                    return nullptr;
                }
                return toBytePtr(insertComponent(entityId, natl::move(*toComponentPtr(component))));
            }
            natl::Byte* set(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr) {
                    return nullptr;
                }
                Component* existing = findComponent(entityId);
                if (existing != nullptr) {
                    moveReplaceValue(*existing, *toComponentPtr(component));
                    return toBytePtr(existing);
                }
                return toBytePtr(insertComponent(entityId, natl::move(*toComponentPtr(component))));
            }
            natl::Byte* replace(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr) {
                    return nullptr;
                }
                Component* existing = findComponent(entityId);
                if (existing == nullptr) {
                    return nullptr;
                }
                moveReplaceValue(*existing, *toComponentPtr(component));
                return toBytePtr(existing);
            }
            natl::Bool remove(entity_id entityId) noexcept override {
                const natl::Size index = findIndex(entityId);
                if (index == invalidIndex) {
                    return false;
                }
                eraseComponent(index);
                return true;
            }
            natl::Byte* get(entity_id entityId) noexcept override { return toBytePtr(findComponent(entityId)); }
            const natl::Byte* get(entity_id entityId) const noexcept { return toBytePtr(findComponent(entityId)); }
            natl::Byte* getOrAdd(entity_id entityId, natl::Byte* component) noexcept override {
                Component* existing = findComponent(entityId);
                if (existing != nullptr) {
                    return toBytePtr(existing);
                }
                if (component == nullptr) {
                    return nullptr;
                }
                return toBytePtr(insertComponent(entityId, natl::move(*toComponentPtr(component))));
            }
            natl::Bool has(entity_id entityId) noexcept override { return contains(entityId); }
            natl::Bool has(entity_id entityId) const noexcept { return findIndex(entityId) != invalidIndex; }
            natl::Bool take(entity_id entityId, natl::Byte* dst) noexcept override {
                if (dst == nullptr) {
                    return false;
                }
                const natl::Size index = findIndex(entityId);
                if (index == invalidIndex) {
                    return false;
                }
                natl::construct(toComponentPtr(dst), natl::move(mStorage->mComponents[index]));
                eraseComponent(index);
                return true;
            }
            natl::Byte* update(entity_id entityId) noexcept override { return get(entityId); }
            natl::Tuple<natl::Byte*, natl::Bool> updateOrAdd(
                entity_id entityId, natl::Byte* component) noexcept override {
                Component* existing = findComponent(entityId);
                if (existing != nullptr) {
                    return {toBytePtr(existing), true};
                }
                if (component == nullptr) {
                    return {nullptr, false};
                }
                return {toBytePtr(insertComponent(entityId, natl::move(*toComponentPtr(component)))), false};
            }
            natl::Tuple<natl::Byte*, natl::Bool> updateOrSet(
                entity_id entityId, natl::Byte* component) noexcept override {
                return updateOrAdd(entityId, component);
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swap(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                const natl::Size dstIndex = findIndex(dstEntityId);
                const natl::Bool dstExists = dstIndex != invalidIndex;
                if (dstEntityId == srcEntityId) {
                    natl::Byte* component = dstExists ? toBytePtr(&mStorage->mComponents[dstIndex]) : nullptr;
                    return {component, component};
                }
                const natl::Size srcIndex = findIndex(srcEntityId);
                const natl::Bool srcExists = srcIndex != invalidIndex;
                if (dstExists && srcExists) {
                    Component& dst = mStorage->mComponents[dstIndex];
                    Component& src = mStorage->mComponents[srcIndex];
                    swapComponents(dst, src);
                    return {toBytePtr(&dst), toBytePtr(&src)};
                }
                if (dstExists) {
                    return {nullptr, toBytePtr(transferComponent(dstIndex, srcEntityId))};
                }
                if (srcExists) {
                    return {toBytePtr(transferComponent(srcIndex, dstEntityId)), nullptr};
                }
                return {nullptr, nullptr};
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swapExisting(
                entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                Component* dst = findComponent(dstEntityId);
                Component* src = findComponent(srcEntityId);
                if (dst != nullptr && src != nullptr && dst != src) {
                    swapComponents(*dst, *src);
                }
                return {toBytePtr(dst), toBytePtr(src)};
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swapEnsure(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    natl::Byte* existing = getOrAdd(dstEntityId, component);
                    return {existing, existing};
                }
                const natl::Bool dstExists = contains(dstEntityId);
                const natl::Bool srcExists = contains(srcEntityId);
                if (dstExists && srcExists) {
                    return swapExisting(dstEntityId, srcEntityId);
                }
                if (component == nullptr) {
                    return {get(dstEntityId), get(srcEntityId)};
                }
                if (!dstExists && !srcExists) {
                    Component fallbackCopy(*toComponentPtr(component));
                    insertComponent(dstEntityId, natl::move(*toComponentPtr(component)));
                    insertComponent(srcEntityId, natl::move(fallbackCopy));
                    return {get(dstEntityId), get(srcEntityId)};
                }
                const entity_id missingEntityId = dstExists ? srcEntityId : dstEntityId;
                insertComponent(missingEntityId, natl::move(*toComponentPtr(component)));
                return swapExisting(dstEntityId, srcEntityId);
            }
            natl::Byte* moveAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, true, false, nullptr);
            }
            natl::Byte* moveReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, false, true, nullptr);
            }
            natl::Byte* moveSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, true, true, nullptr);
            }
            natl::Byte* moveOrAdd(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, true, false, component);
            }
            natl::Byte* moveOrReplace(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, false, true, component);
            }
            natl::Byte* moveOrSet(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return moveComponent(dstEntityId, srcEntityId, true, true, component);
            }
            natl::Byte* cloneAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, true, false, nullptr);
            }
            natl::Byte* cloneReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, false, true, nullptr);
            }
            natl::Byte* cloneSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, true, true, nullptr);
            }
            natl::Byte* cloneOrAdd(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, true, false, component);
            }
            natl::Byte* cloneOrReplace(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, false, true, component);
            }
            natl::Byte* cloneOrSet(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                return cloneComponent(dstEntityId, srcEntityId, true, true, component);
            }
        };
        template<natl::Size vPageSize, typename Alloc> struct PagedSparseSetComponentStorageWrapper {
            template<typename T> using dense_array = natl::DynArray<T, Alloc>;
            using sparse_array = natl::PagedSparseArray<natl::Size, vPageSize, Alloc>;
            template<typename Component, typename EntityId, typename ComponentId>
            using type = PagedSparseSetComponentStorage<Component, EntityId, ComponentId, Alloc, dense_array, sparse_array>;
        };
        template<natl::Size vSmallBuffer, natl::Size vPageSize, typename Alloc>
        struct SmallPagedSparseSetComponentStorageWrapper {
            template<typename T> using dense_array = natl::SmallDynArray<T, vSmallBuffer, Alloc>;
            using sparse_array = natl::SmallPagedSparseArray<natl::Size, 4, vPageSize, Alloc>;
            template<typename Component, typename EntityId, typename ComponentId>
            using type = PagedSparseSetComponentStorage<Component, EntityId, ComponentId, Alloc, dense_array, sparse_array>;
        };
    } // namespace impl
    template<typename EntityRegistry, typename ComponentRegistry, typename Alloc,
        template<typename, typename, typename> typename ComponentStorage>
        requires(
            IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry> && natl::IsAllocatorC<Alloc>)
    struct PagedSparseSetEcsImpl : UnifiedStorageEcsImpl<EntityRegistry, ComponentRegistry, Alloc, ComponentStorage> {};
    template<typename Alloc = natl::DefaultAllocator, natl::Size vPageSize = 1'024>
        requires(natl::IsAllocatorC<Alloc> && vPageSize > 0)
    struct PagedSparseSetEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = PagedSparseSetEcsImpl<EntityRegistry, ComponentRegistry, Alloc,
            impl::PagedSparseSetComponentStorageWrapper<vPageSize, Alloc>::template type>;
    };
    template<typename Alloc = natl::DefaultAllocator, natl::Size vPageSize = 1'024>
        requires(natl::IsAllocatorC<Alloc> && vPageSize > 0)
    using PagedSparseSetEcsT = PagedSparseSetEcsUnboundT<Alloc, vPageSize>;
    template<natl::Size vSmallBuffer, typename Alloc = natl::DefaultAllocator, natl::Size vPageSize = 1'024>
        requires(natl::IsAllocatorC<Alloc> && vSmallBuffer > 0 && vPageSize > 0)
    struct SmallPagedSparseSetEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = PagedSparseSetEcsImpl<EntityRegistry, ComponentRegistry, Alloc,
            impl::SmallPagedSparseSetComponentStorageWrapper<vSmallBuffer, vPageSize, Alloc>::template type>;
    };
    template<natl::Size vSmallBuffer, typename Alloc = natl::DefaultAllocator, natl::Size vPageSize = 1'024>
        requires(natl::IsAllocatorC<Alloc> && vSmallBuffer > 0 && vPageSize > 0)
    using SmallPagedSparseSetEcsT = SmallPagedSparseSetEcsUnboundT<vSmallBuffer, Alloc, vPageSize>;
} // namespace euclase
