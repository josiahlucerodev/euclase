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
#include "unifiedStorageEcs.h"
//@export
namespace euclase {
    namespace impl {
        template<typename Component, typename EntityId, typename ComponentId,
            template<typename, typename> typename MapType>
        struct HashComponentStorage final : public UnifiedStorageComponentStorageI<EntityId, ComponentId> {
        public:
            using entity_id = EntityId;
            using component_id = ComponentId;
            using storage_type = MapType<entity_id, Component>;
            using iterator = typename storage_type::iterator;
            using const_iterator = typename storage_type::const_iterator;
            using entity_func = natl::Function<natl::Bool(EntityId)>;

        private:
            storage_type mStorage;
            static natl::Byte* toBytePtr(Component* component) noexcept {
                return reinterpret_cast<natl::Byte*>(component);
            }
            static const natl::Byte* toBytePtr(const Component* component) noexcept {
                return reinterpret_cast<const natl::Byte*>(component);
            }
            static Component* toComponentPtr(natl::Byte* component) noexcept {
                return reinterpret_cast<Component*>(component);
            }
            static const Component* toComponentPtr(const natl::Byte* component) noexcept {
                return reinterpret_cast<const Component*>(component);
            }
            Component* findComponent(entity_id entityId) noexcept {
                auto iter = mStorage.findIter(entityId);
                if (iter == mStorage.end()) {
                    return nullptr;
                }
                return &iter->value();
            }
            const Component* findComponent(entity_id entityId) const noexcept {
                auto iter = mStorage.findIter(entityId);
                if (iter == mStorage.end()) {
                    return nullptr;
                }
                return &iter->value();
            }
            natl::Byte* iterToBytePtr(iterator iter) noexcept {
                if (iter == mStorage.end()) {
                    return nullptr;
                }
                return toBytePtr(&iter->value());
            }
            const natl::Byte* iterToBytePtr(const_iterator iter) const noexcept {
                if (iter == mStorage.end()) {
                    return nullptr;
                }
                return toBytePtr(&iter->value());
            }
            static void moveReplaceValue(Component& dst, Component& src) noexcept {
                if (&dst == &src) {
                    return;
                }
                natl::deconstruct(&dst);
                natl::construct(&dst, natl::move(src));
            }
            static void cloneReplaceValue(Component& dst, const Component& src) noexcept {
                if (&dst == &src) {
                    return;
                }
                natl::deconstruct(&dst);
                natl::construct(&dst, src);
            }

        public:
            HashComponentStorage(component_id componentId) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(componentId) {}
            HashComponentStorage(const HashComponentStorage& other) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(other.mComponentId), mStorage(other.mStorage) {
            }
            HashComponentStorage(HashComponentStorage&& other) noexcept
                : UnifiedStorageComponentStorageI<EntityId, ComponentId>(other.mComponentId),
                  mStorage(natl::move(other.mStorage)) {}
            ~HashComponentStorage() noexcept override = default;
            HashComponentStorage& operator=(const HashComponentStorage& other) noexcept {
                if (this == &other) {
                    return *this;
                }

                this->mComponentId = other.mComponentId;
                mStorage = other.mStorage;
                return *this;
            }
            HashComponentStorage& operator=(HashComponentStorage&& other) noexcept {
                if (this == &other) {
                    return *this;
                }

                this->mComponentId = other.mComponentId;
                mStorage = natl::move(other.mStorage);
                return *this;
            }
            natl::Size size() noexcept override { return mStorage.size(); }
            void reserve(natl::Size amount) noexcept override { mStorage.reserve(amount); }
            void clear() noexcept override { mStorage.clear(); };
            void foreachEntity(entity_func& entityFunc) noexcept override {
                for (auto& idAndComponent : mStorage) {
                    if (!entityFunc(idAndComponent.key())) {
                        return;
                    }
                }
            }
            natl::Generator<entity_id> entityIter() noexcept override {
                for (auto& idAndComponent : mStorage) {
                    co_yield idAndComponent.key();
                }
            }
            natl::Bool contains(entity_id entityId) noexcept override { return mStorage.contains(entityId); }
            natl::Byte* add(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr) {
                    return nullptr;
                }

                auto result = mStorage.insert(entityId, natl::move(*toComponentPtr(component)));
                if (result.insertFailed()) {
                    return nullptr;
                }
                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* set(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr) {
                    return nullptr;
                }

                auto iter = mStorage.findIter(entityId);
                if (iter != mStorage.end()) {
                    moveReplaceValue(iter->value(), *toComponentPtr(component));
                    return toBytePtr(&iter->value());
                }

                auto result = mStorage.insert(entityId, natl::move(*toComponentPtr(component)));
                if (result.insertFailed()) {
                    return nullptr;
                }
                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* replace(entity_id entityId, natl::Byte* component) noexcept override {
                if (component == nullptr) {
                    return nullptr;
                }

                auto iter = mStorage.findIter(entityId);
                if (iter == mStorage.end()) {
                    return nullptr;
                }

                moveReplaceValue(iter->value(), *toComponentPtr(component));
                return toBytePtr(&iter->value());
            }
            natl::Bool remove(entity_id entityId) noexcept override { return mStorage.erase(entityId); }
            natl::Byte* get(entity_id entityId) noexcept override { return toBytePtr(findComponent(entityId)); }
            const natl::Byte* get(entity_id entityId) const noexcept { return toBytePtr(findComponent(entityId)); }
            natl::Byte* getOrAdd(entity_id entityId, natl::Byte* component) noexcept override {
                auto iter = mStorage.findIter(entityId);
                if (iter != mStorage.end()) {
                    return toBytePtr(&iter->value());
                }

                return add(entityId, component);
            }
            natl::Bool has(entity_id entityId) noexcept override { return mStorage.contains(entityId); }
            natl::Bool has(entity_id entityId) const noexcept { return mStorage.contains(entityId); }
            natl::Bool take(entity_id entityId, natl::Byte* dst) noexcept override {
                if (dst == nullptr) {
                    return false;
                }

                auto iter = mStorage.findIter(entityId);
                if (iter == mStorage.end()) {
                    return false;
                }

                natl::construct(toComponentPtr(dst), natl::move(iter->value()));
                mStorage.erase(iter);
                return true;
            }
            natl::Byte* update(entity_id entityId) noexcept override { return get(entityId); }
            natl::Tuple<natl::Byte*, natl::Bool> updateOrAdd(
                entity_id entityId, natl::Byte* component) noexcept override {
                auto iter = mStorage.findIter(entityId);
                if (iter != mStorage.end()) {
                    return {toBytePtr(&iter->value()), true};
                }

                return {add(entityId, component), false};
            }
            natl::Tuple<natl::Byte*, natl::Bool> updateOrSet(
                entity_id entityId, natl::Byte* component) noexcept override {
                auto iter = mStorage.findIter(entityId);
                if (iter != mStorage.end()) {
                    return {toBytePtr(&iter->value()), true};
                }

                return {set(entityId, component), false};
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swap(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                if (dstEntityId == srcEntityId) {
                    natl::Byte* component = get(dstEntityId);
                    return {component, component};
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                auto srcIter = mStorage.findIter(srcEntityId);
                natl::Bool dstExists = dstIter != mStorage.end();
                natl::Bool srcExists = srcIter != mStorage.end();

                if (dstExists && srcExists) {
                    Component temp(natl::move(dstIter->value()));
                    moveReplaceValue(dstIter->value(), srcIter->value());
                    moveReplaceValue(srcIter->value(), temp);
                    return {toBytePtr(&dstIter->value()), toBytePtr(&srcIter->value())};
                }

                if (dstExists) {
                    Component temp(natl::move(dstIter->value()));
                    mStorage.erase(dstIter);

                    auto result = mStorage.insert(srcEntityId, natl::move(temp));
                    if (result.insertFailed()) {
                        return {nullptr, nullptr};
                    }

                    return {nullptr, toBytePtr(&result.iter()->value())};
                }

                if (srcExists) {
                    Component temp(natl::move(srcIter->value()));
                    mStorage.erase(srcIter);

                    auto result = mStorage.insert(dstEntityId, natl::move(temp));
                    if (result.insertFailed()) {
                        return {nullptr, nullptr};
                    }

                    return {toBytePtr(&result.iter()->value()), nullptr};
                }

                return {nullptr, nullptr};
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swapExisting(
                entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                if (dstEntityId == srcEntityId) {
                    natl::Byte* component = get(dstEntityId);
                    return {component, component};
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                auto srcIter = mStorage.findIter(srcEntityId);

                if (dstIter == mStorage.end() || srcIter == mStorage.end()) {
                    return {iterToBytePtr(dstIter), iterToBytePtr(srcIter)};
                }

                Component temp(natl::move(dstIter->value()));
                moveReplaceValue(dstIter->value(), srcIter->value());
                moveReplaceValue(srcIter->value(), temp);

                return {toBytePtr(&dstIter->value()), toBytePtr(&srcIter->value())};
            }
            natl::Tuple<natl::Byte*, natl::Byte*> swapEnsure(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    natl::Byte* existing = get(dstEntityId);
                    if (existing != nullptr || component == nullptr) {
                        return {existing, existing};
                    }

                    natl::Byte* added = add(dstEntityId, component);
                    return {added, added};
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                auto srcIter = mStorage.findIter(srcEntityId);
                const natl::Bool dstExists = dstIter != mStorage.end();
                const natl::Bool srcExists = srcIter != mStorage.end();

                if (dstExists && srcExists) {
                    return swap(dstEntityId, srcEntityId);
                }

                if (component == nullptr) {
                    return {iterToBytePtr(dstIter), iterToBytePtr(srcIter)};
                }

                if (dstExists) {
                    auto result = mStorage.insert(srcEntityId, natl::move(*toComponentPtr(component)));
                    if (result.insertFailed()) {
                        return {toBytePtr(&dstIter->value()), nullptr};
                    }
                    return swap(dstEntityId, srcEntityId);
                }

                if (srcExists) {
                    auto result = mStorage.insert(dstEntityId, natl::move(*toComponentPtr(component)));
                    if (result.insertFailed()) {
                        return {nullptr, toBytePtr(&srcIter->value())};
                    }
                    return swap(dstEntityId, srcEntityId);
                }

                Component fallbackCopy(*toComponentPtr(component));
                auto dstResult = mStorage.insert(dstEntityId, natl::move(*toComponentPtr(component)));
                if (dstResult.insertFailed()) {
                    return {nullptr, nullptr};
                }

                auto srcResult = mStorage.insert(srcEntityId, natl::move(fallbackCopy));
                if (srcResult.insertFailed()) {
                    mStorage.erase(dstEntityId);
                    return {nullptr, nullptr};
                }

                return {get(dstEntityId), get(srcEntityId)};
            }
            natl::Byte* moveAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                if (dstEntityId == srcEntityId) {
                    return nullptr;
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                Component temp(natl::move(srcIter->value()));
                mStorage.erase(srcIter);

                auto result = mStorage.insert(dstEntityId, natl::move(temp));
                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* moveReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                if (dstEntityId == srcEntityId) {
                    return nullptr;
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter == mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                moveReplaceValue(dstIter->value(), srcIter->value());
                mStorage.erase(srcIter);

                return toBytePtr(&dstIter->value());
            }
            natl::Byte* moveSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                if (dstEntityId == srcEntityId) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    moveReplaceValue(dstIter->value(), srcIter->value());
                    mStorage.erase(srcIter);
                    return toBytePtr(&dstIter->value());
                }

                Component temp(natl::move(srcIter->value()));
                mStorage.erase(srcIter);

                auto result = mStorage.insert(dstEntityId, natl::move(temp));
                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* moveOrAdd(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    if (mStorage.contains(dstEntityId)) {
                        return nullptr;
                    }
                    return add(dstEntityId, component);
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return add(dstEntityId, component);
                }

                Component temp(natl::move(srcIter->value()));
                mStorage.erase(srcIter);

                auto result = mStorage.insert(dstEntityId, natl::move(temp));
                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* moveOrReplace(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    return nullptr;
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter == mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return replace(dstEntityId, component);
                }

                moveReplaceValue(dstIter->value(), srcIter->value());
                mStorage.erase(srcIter);

                return toBytePtr(&dstIter->value());
            }
            natl::Byte* moveOrSet(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    if (mStorage.contains(dstEntityId)) {
                        return nullptr;
                    }
                    return set(dstEntityId, component);
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return set(dstEntityId, component);
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    moveReplaceValue(dstIter->value(), srcIter->value());
                    mStorage.erase(srcIter);
                    return toBytePtr(&dstIter->value());
                }

                Component temp(natl::move(srcIter->value()));
                mStorage.erase(srcIter);

                auto result = mStorage.insert(dstEntityId, natl::move(temp));
                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* cloneAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                Component temp(srcIter->value());
                auto result = mStorage.insert(dstEntityId, natl::move(temp));

                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* cloneReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter == mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                if (dstEntityId == srcEntityId) {
                    return toBytePtr(&dstIter->value());
                }

                cloneReplaceValue(dstIter->value(), srcIter->value());
                return toBytePtr(&dstIter->value());
            }
            natl::Byte* cloneSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override {
                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return nullptr;
                }

                if (dstEntityId == srcEntityId) {
                    return toBytePtr(&srcIter->value());
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    cloneReplaceValue(dstIter->value(), srcIter->value());
                    return toBytePtr(&dstIter->value());
                }

                Component temp(srcIter->value());
                auto result = mStorage.insert(dstEntityId, natl::move(temp));

                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* cloneOrAdd(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    return nullptr;
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return add(dstEntityId, component);
                }

                Component temp(srcIter->value());
                auto result = mStorage.insert(dstEntityId, natl::move(temp));

                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
            natl::Byte* cloneOrReplace(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter == mStorage.end()) {
                    return nullptr;
                }

                if (dstEntityId == srcEntityId) {
                    return toBytePtr(&dstIter->value());
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return replace(dstEntityId, component);
                }

                cloneReplaceValue(dstIter->value(), srcIter->value());
                return toBytePtr(&dstIter->value());
            }
            natl::Byte* cloneOrSet(
                entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override {
                if (dstEntityId == srcEntityId) {
                    auto iter = mStorage.findIter(dstEntityId);

                    if (iter != mStorage.end()) {
                        return toBytePtr(&iter->value());
                    }

                    return set(dstEntityId, component);
                }

                auto srcIter = mStorage.findIter(srcEntityId);
                if (srcIter == mStorage.end()) {
                    return set(dstEntityId, component);
                }

                auto dstIter = mStorage.findIter(dstEntityId);
                if (dstIter != mStorage.end()) {
                    cloneReplaceValue(dstIter->value(), srcIter->value());
                    return toBytePtr(&dstIter->value());
                }

                Component temp(srcIter->value());
                auto result = mStorage.insert(dstEntityId, natl::move(temp));

                if (result.insertFailed()) {
                    return nullptr;
                }

                return toBytePtr(&result.iter()->value());
            }
        };
        template<typename Alloc> struct HashFlatMapComponentStorageWrapper {
            template<typename Key, typename Value> using map_type = natl::FlatHashMapAlloc<Key, Value, Alloc>;
            template<typename Component, typename EntityId, typename ComponentId>
            using type = HashComponentStorage<Component, EntityId, ComponentId, map_type>;
        };
        template<natl::Size vSmallBuffer, typename Alloc> struct HashSmallFlatMapComponentStorageWrapper {
            template<typename Key, typename Value>
            using map_type = natl::SmallFlatHashMapAlloc<Key, Value, vSmallBuffer, Alloc>;
            template<typename Component, typename EntityId, typename ComponentId>
            using type = HashComponentStorage<Component, EntityId, ComponentId, map_type>;
        };
    } // namespace impl
    template<typename EntityRegistry, typename ComponentRegistry, typename Alloc,
        template<typename, typename, typename> typename ComponentStorage>
        requires(
            IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry> && natl::IsAllocatorC<Alloc>)
    struct HashEcsImpl : UnifiedStorageEcsImpl<EntityRegistry, ComponentRegistry, Alloc, ComponentStorage> {};
    // FlatHashEcs
    template<typename Alloc = natl::DefaultAllocator>
        requires(natl::IsAllocatorC<Alloc>)
    struct FlatHashEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = HashEcsImpl<EntityRegistry, ComponentRegistry, Alloc,
            impl::HashFlatMapComponentStorageWrapper<Alloc>::template type>;
    };
    template<typename Alloc = natl::DefaultAllocator> using FlatHashEcsT = FlatHashEcsUnboundT<Alloc>;
    // SmallFlatHashEcs
    template<natl::Size vSmallBuffer, typename Alloc = natl::DefaultAllocator>
        requires(natl::IsAllocatorC<Alloc>)
    struct SmallFlatHashEcsUnboundT {
        template<typename EntityRegistry, typename ComponentRegistry>
        using type = HashEcsImpl<EntityRegistry, ComponentRegistry, Alloc,
            impl::HashSmallFlatMapComponentStorageWrapper<vSmallBuffer, Alloc>::template type>;
    };
    template<natl::Size vSmallBuffer, typename Alloc = natl::DefaultAllocator>
    using SmallFlatHashEcsT = SmallFlatHashEcsUnboundT<vSmallBuffer, Alloc>;

} // namespace euclase
