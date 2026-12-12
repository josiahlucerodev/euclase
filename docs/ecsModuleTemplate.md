```cpp 
template<typename EntityRegistry, typename ComponentRegistry, typename Alloc>
    requires(
        IsEntityRegistryC<EntityRegistry> && IsComponentRegistryC<ComponentRegistry> && natl::IsAllocatorC<Alloc>)
struct CustomEcsImpl
    : public EcsModuleCacheEnhancer<CustomEcsImpl<EntityRegistry, ComponentRegistry, Alloc>> {
public:
    template<typename OtherEntityRegistry, typename OtherComponentRegistry>
    using rebind = CustomEcsImpl<OtherEntityRegistry, OtherComponentRegistry, Alloc>;

    using entity_registry = EntityRegistry;
    using entity_id = entity_registry::entity_id;
    using component_registry = ComponentRegistry;
    using component_id = component_registry::component_id;
    using component_info = component_registry::component_info;
    using alloc = Alloc;
    using size_type = typename entity_id::value_type;
    using self_type = CustomEcsImpl;

public:
    template<typename... ComponentOps> struct ApplyOpsCache {
            
    };
    template<typename... ComponentOps> using apply_ops_cache = ApplyOpsCache<ComponentOps...>;
    template<typename... ComponentQueries> struct QueryCache {
            
    };
    template<typename... ComponentQueries> using query_cache = QueryCache<ComponentQueries...>;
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

        QueryIterator() noexcept;
        QueryIterator(CustomEcsImpl* ecs, query_cache<ComponentQueries...>&& localCache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
            query_result result = {}) noexcept;
        QueryIterator(CustomEcsImpl* ecs, query_cache<ComponentQueries...>* externalCache,
            const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
            const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
            query_result result = {}) noexcept;
        QueryIterator(const QueryIterator& other) noexcept;
        QueryIterator(QueryIterator&& other) noexcept = default;
        QueryIterator& operator=(const QueryIterator& other) noexcept;
        QueryIterator& operator=(QueryIterator&& other) noexcept = default;

        iterator& operator++() noexcept;
        constexpr reference operator*() noexcept;
        constexpr pointer operator->() noexcept;
        natl::Bool operator==(EndQueryIterator) const noexcept;
        natl::Bool operator!=(EndQueryIterator) const noexcept;
        constexpr entity_id entityId() const noexcept;
    };
    template<typename... ComponentQueries>
    using query_iterator = QueryIterator<QueryResult<entity_id, ComponentQueries...>, ComponentQueries...>;

    template<typename... ComponentQueries>
    using query_range = QueryRange<query_iterator<ComponentQueries...>, entity_id, ComponentQueries...>;

    CustomEcsImpl() noexcept = default;
    CustomEcsImpl(const CustomEcsImpl& other) noexcept = delete;
    CustomEcsImpl(CustomEcsImpl&& other) noexcept;
    ~CustomEcsImpl() noexcept = default;

    CustomEcsImpl& operator=(const CustomEcsImpl& other) noexcept = delete;
    CustomEcsImpl& operator=(CustomEcsImpl&& other) noexcept;
    CustomEcsImpl& assign(CustomEcsImpl&& other) noexcept;

    constexpr self_type& self() noexcept;
    constexpr const self_type& self() const noexcept;

    template<typename C>
        requires(IsComponentC<C>)
    void registerComponent(component_info& componentInfo) noexcept;

    template<typename Component>
        requires(IsComponentC<Component>)
    void reserveComponent(component_info& componentInfo, natl::Size amount) noexcept;

    void clear() noexcept;

    natl::Bool createEntity(entity_id entityId) noexcept;
    natl::Bool destroyEntity(entity_id entityId) noexcept;
    natl::Bool clearEntity(entity_id entityId) noexcept;
    natl::Bool swapEntity(entity_id aEntityId, entity_id bEntityId) noexcept;
    natl::Bool moveEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept;
    natl::Bool cloneEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept;
    natl::Bool mergeEntity(entity_id dstEntityId, entity_id srcEntityId) noexcept;

    template<typename... ComponentOps>
        requires(IsValidComponentOperationsC<ComponentOps...>)
    apply_ops_cache<ComponentOps...> makeApplyOpsCache(const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
        const ComponentInfos<component_info, ComponentOps...>& componentInfos) noexcept;

    template<typename... ComponentOps, typename Result>
        requires(IsValidComponentOperationsC<ComponentOps...>)
    void cacheApplyOperations(apply_ops_cache<ComponentOps...>& cache,
        const ComponentsIgnoreMask<ComponentOps...>& ignoreMask,
        const ComponentInfos<component_info, ComponentOps...>& componentInfos, Result& result,
        const entity_id& entity, ComponentOps&&... componentOps) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    query_cache<ComponentQueries...> makeQueryCache(const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Bool cacheQueryAny(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Bool cacheQueryNone(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Size cacheQueryCount(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries, typename Functor>
        requires(IsValidComponentQueriesC<ComponentQueries...>
                    && IsTypeQueryFunctionC<Functor, entity_id, ComponentQueries...>)
    natl::Size cacheQueryForEach(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Functor&& func) noexcept;

    template<typename... ComponentQueries, typename Result = QueryResult<entity_id, ComponentQueries...>>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    QueryIterator<Result, ComponentQueries...> queryIter(
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Result result = {}) noexcept;

    template<typename... ComponentQueries, typename Result = QueryResult<entity_id, ComponentQueries...>>
        requires(IsValidComponentQueriesC<ComponentQueries...>)
    QueryIterator<Result, ComponentQueries...> cacheQueryIter(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos, Result result = {}) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Bool cacheQueryMatch(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos, entity_id entityId) noexcept;

    template<typename ComponentQuery>
    using ToRemoveComponentT = ComponentObjectTransformT<ComponentQuery, RemoveComponent>;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Size cacheQueryRemoveAll(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Size cacheQueryClearAll(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos) noexcept;

    template<typename... ComponentQueries>
        requires(IsValidComponentQueriesForQueriedOpC<ComponentQueries...>)
    natl::Size cacheQueryDestroyAll(query_cache<ComponentQueries...>& cache,
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask,
        const ComponentInfos<component_info, ComponentQueries...>& componentInfos,
        auto&& destroyEntityFunc) noexcept;
};

 template<typename ComponentSignature, typename Alloc = natl::DefaultAllocator>
     requires(IsComponentSignatureC<ComponentSignature> && natl::IsAllocatorC<Alloc>)
 struct CustomEcsUnboundT {
     template<typename EntityRegistry, typename ComponentRegistry>
     using type = CustomEcsImpl<EntityRegistry, ComponentRegistry, ComponentSignature, Alloc>;
 };
 template<typename ComponentSignature, typename Alloc = natl::DefaultAllocator>
 using CustomEcsT = CustomEcsUnboundT<ComponentSignature, Alloc>;

```