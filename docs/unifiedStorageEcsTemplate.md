```cpp
namespace impl {
    template<typename Component, typename EntityId, typename ComponentId,
        template<typename, typename> typename MapType>
    struct CustomComponentStorage final : public UnifiedStorageComponentStorageI<EntityId, ComponentId> {
    public:
        using entity_id = EntityId;
        using component_id = ComponentId;
        using storage_type = MapType<entity_id, Component>;
        using iterator = typename storage_type::iterator;
        using const_iterator = typename storage_type::const_iterator;
        using entity_func = natl::Function<natl::Bool(EntityId)>;

        CustomComponentStorage(component_id componentId) noexcept;
        CustomComponentStorage(const CustomComponentStorage& other) noexcept;
        CustomComponentStorage(CustomComponentStorage&& other) noexcept;
        ~CustomComponentStorage() noexcept override;

        CustomComponentStorage& operator=(const CustomComponentStorage& other) noexcept;
        CustomComponentStorage& operator=(CustomComponentStorage&& other) noexcept;

        natl::Size size() noexcept override;
        void reserve(natl::Size amount) noexcept override;
        void clear() noexcept override;
        void foreachEntity(entity_func& entityFunc) noexcept override;
        natl::Generator<entity_id> entityIter() noexcept override;
        natl::Bool contains(entity_id entityId) noexcept override;
        natl::Byte* add(entity_id entityId, natl::Byte* component) noexcept override;
        natl::Byte* set(entity_id entityId, natl::Byte* component) noexcept override;
        natl::Byte* replace(entity_id entityId, natl::Byte* component) noexcept override;
        natl::Bool remove(entity_id entityId) noexcept override;
        natl::Byte* get(entity_id entityId) noexcept override;
        const natl::Byte* get(entity_id entityId) const noexcept;
        natl::Byte* getOrAdd(entity_id entityId, natl::Byte* component) noexcept override;
        natl::Bool has(entity_id entityId) noexcept override;
        natl::Bool has(entity_id entityId) const noexcept;
        natl::Bool take(entity_id entityId, natl::Byte* dst) noexcept override;
        natl::Byte* update(entity_id entityId) noexcept override;
        natl::Tuple<natl::Byte*, natl::Bool> updateOrAdd(
            entity_id entityId, natl::Byte* component) noexcept override;
        natl::Tuple<natl::Byte*, natl::Bool> updateOrSet(
            entity_id entityId, natl::Byte* component) noexcept override;
        natl::Tuple<natl::Byte*, natl::Byte*> swap(
            entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Tuple<natl::Byte*, natl::Byte*> swapExisting(
            entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Tuple<natl::Byte*, natl::Byte*> swapEnsure(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* moveAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* moveReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* moveSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* moveOrAdd(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* moveOrReplace(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* moveOrSet(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* cloneAdd(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* cloneReplace(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* cloneSet(entity_id dstEntityId, entity_id srcEntityId) noexcept override;
        natl::Byte* cloneOrAdd(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* cloneOrReplace(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
        natl::Byte* cloneOrSet(
            entity_id dstEntityId, entity_id srcEntityId, natl::Byte* component) noexcept override;
    };

    template<typename Alloc>
    struct CustomComponentStorageWrapper {
        template<typename Key, typename Value>
        using map_type = natl::MapAlloc<Key, Value, Alloc>;
        template<typename Component, typename EntityId, typename ComponentId>
        using type = CustomComponentStorage<Component, EntityId, ComponentId, map_type>;
    };
} // namespace impl

template<typename EntityRegistry, typename ComponentRegistry, typename Alloc,
    template<typename, typename, typename> typename ComponentStorage>
    requires(
        IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry> && natl::IsAllocatorC<Alloc>)
struct CustomEcsImpl : UnifiedStorageEcsImpl<EntityRegistry, ComponentRegistry, Alloc, ComponentStorage> {};

// Ecs
template<typename Alloc = natl::DefaultAllocator>
    requires(natl::IsAllocatorC<Alloc>)
struct CustomEcsUnboundT {
    template<typename EntityRegistry, typename ComponentRegistry>
    using type = CustomEcsImpl<EntityRegistry, ComponentRegistry, Alloc,
        impl::CustomComponentStorageWrapper<Alloc>::template type>;
};
template<typename Alloc = natl::DefaultAllocator>
using CustomEcsT = CustomEcsUnboundT<Alloc>;

```