#pragma once

// natl
#include <natl/container/bitArray.h>
#include <natl/container/variant.h>
#include <natl/util/option.h>
#include <natl/util/typeTraits.h>

// own
#include "entity.h"
//@export
namespace euclase {
    // Components //
    using ComponentId8 = impl::IdBase<natl::ui8, struct ComponentId8Tag>;
    using ComponentId16 = impl::IdBase<natl::ui16, struct ComponentId16Tag>;
    using ComponentId32 = impl::IdBase<natl::ui32, struct ComponentId32Tag>;
    using ComponentId64 = impl::IdBase<natl::ui64, struct ComponentId64Tag>;

    // IsComponentId
    template<typename ComponentId>
    concept IsComponentIdC = natl::SameAs<ComponentId, ComponentId8> || natl::SameAs<ComponentId, ComponentId16>
                          || natl::SameAs<ComponentId, ComponentId32> || natl::SameAs<ComponentId, ComponentId64>;
    template<typename ComponentId> constexpr inline natl::Bool IsComponentId = IsComponentIdC<ComponentId>;
    template<typename ComponentId> struct IsComponentIdV : natl::BoolConstant<IsComponentIdC<ComponentId>> {};
    template<typename ComponentId>
        requires(IsComponentIdC<ComponentId>)
    constexpr inline ComponentId InvalidComponentId = ComponentId::invalid();
    // IdComponentInfo
    template<typename ComponentId>
        requires(IsComponentIdC<ComponentId>)
    struct IdComponentInfo {
    public:
        using component_id = ComponentId;

    public:
        ComponentId mComponentId;

    public:
        IdComponentInfo() noexcept = default;
        IdComponentInfo(const ComponentId& componentId) noexcept : mComponentId(componentId) {}
        ComponentId& componentId() noexcept { return mComponentId; }
        const ComponentId& componentId() const noexcept { return mComponentId; }
    };
    using IdComponentInfo8 = IdComponentInfo<ComponentId8>;
    using IdComponentInfo16 = IdComponentInfo<ComponentId16>;
    using IdComponentInfo32 = IdComponentInfo<ComponentId32>;
    using IdComponentInfo64 = IdComponentInfo<ComponentId64>;

    // IsIdComponentInfo
    template<typename CI>
    concept IsIdComponentInfoC = natl::SameAs<CI, IdComponentInfo8> || natl::SameAs<CI, IdComponentInfo16>
                              || natl::SameAs<CI, IdComponentInfo32> || natl::SameAs<CI, IdComponentInfo64>;

    template<typename CI> constexpr inline natl::Bool IsIdComponentInfo = IsIdComponentInfoC<CI>;
    template<typename CI> struct IsIdComponentInfoV : natl::BoolConstant<IsIdComponentInfoC<CI>> {};
    // IdAndEcsComponentInfo
    using EcsIndex = natl::ui8;
    template<typename ComponentId>
        requires(IsComponentIdC<ComponentId>)
    struct IdAndEcsComponentInfo {
    public:
        using component_id = ComponentId;

    public:
        ComponentId mComponentId;
        EcsIndex mEcsIndex;
        ComponentId& componentId() noexcept { return mComponentId; }
        const ComponentId& componentId() const noexcept { return mComponentId; }
    };
    using IdAndEcsComponentInfo8 = IdAndEcsComponentInfo<ComponentId8>;
    using IdAndEcsComponentInfo16 = IdAndEcsComponentInfo<ComponentId16>;
    using IdAndEcsComponentInfo32 = IdAndEcsComponentInfo<ComponentId32>;
    using IdAndEcsComponentInfo64 = IdAndEcsComponentInfo<ComponentId64>;

    // IsIdAndEcsComponentInfo
    template<typename CI>
    concept IsIdAndEcsComponentInfoC =
        natl::SameAs<CI, IdAndEcsComponentInfo8> || natl::SameAs<CI, IdAndEcsComponentInfo16>
        || natl::SameAs<CI, IdAndEcsComponentInfo32> || natl::SameAs<CI, IdAndEcsComponentInfo64>;

    template<typename CI> constexpr inline natl::Bool IsIdAndEcsComponentInfo = IsIdAndEcsComponentInfoC<CI>;
    template<typename CI> struct IsIdAndEcsComponentInfoV : natl::BoolConstant<IsIdAndEcsComponentInfoC<CI>> {};
    // IsComponentInfo
    template<typename CI>
    concept IsComponentInfoC = IsIdAndEcsComponentInfoC<CI> || IsIdComponentInfoC<CI>;

    // component infos structures
    template<typename ComponentId, typename... ComponentQueries>
        requires(IsComponentIdC<ComponentId>)
    using ComponentIds = natl::Array<ComponentId, sizeof...(ComponentQueries)>;

    template<typename ComponentInfo, typename... ComponentQueries>
        requires(IsComponentInfoC<ComponentInfo>)
    using ComponentInfos = natl::Array<ComponentInfo, sizeof...(ComponentQueries)>;

    template<typename... ComponentQueries>
    using ComponentsIgnoreMask = natl::Array<natl::Bool, sizeof...(ComponentQueries)>;
    // ignore component object
    template<typename CO> struct IgnoreComponentObject {
    public:
        using component_object = CO;
        using component_type = CO::component_type;
        constexpr IgnoreComponentObject() noexcept = default;
        template<typename T> constexpr IgnoreComponentObject(T&&) noexcept {};
    };
    template<typename CO>
    concept IsIgnoreComponentObjectC = natl::IsSameC<CO, IgnoreComponentObject<typename CO::component_object>>;
    template<typename CO> constexpr inline natl::Bool IsIgnoreComponentObject = IsIgnoreComponentObjectC<CO>;
    template<typename CO> struct IsIgnoreComponentObjectV : natl::BoolConstant<IsIgnoreComponentObjectC<CO>> {};
    template<typename CO> constexpr IgnoreComponentObject<CO> ignore() noexcept {
        return {};
    }
    template<typename CO> constexpr IgnoreComponentObject<natl::Decay<CO>> ignore(CO&&) noexcept {
        return {};
    }
    // Component Operations //
    template<typename C>
    concept IsComponentC = natl::IsConstructibleC<C> && natl::IsMoveConstructibleC<C> && natl::IsMoveAssignableC<C>;
    template<typename C> constexpr inline natl::Bool IsComponent = IsComponentC<C>;
    template<typename C> struct IsComponentV : natl::BoolConstant<IsComponentC<C>> {};
    // add component
    template<typename C>
        requires(IsComponentC<C>)
    struct AddComponent {
    public:
        using component_type = C;
        C data;
        AddComponent(const C& data) noexcept : data(data) {}
        AddComponent(C&& data) noexcept : data(natl::forward<C>(data)) {}
        template<typename... ConstructArgs>
        AddComponent(ConstructArgs&&... constructArgs) noexcept
            : data(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsAddComponentC = natl::IsSameC<CO, AddComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsAddComponent = IsAddComponentC<CO>;
    template<typename CO> struct IsAddComponentV : natl::BoolConstant<IsAddComponentC<CO>> {};
    template<typename C, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr AddComponent<C> add(ConstructArgs&&... constructArgs) noexcept {
        return AddComponent<C>(natl::forward<ConstructArgs>(constructArgs)...);
    }
    // set component
    template<typename C>
        requires(IsComponentC<C>)
    struct SetComponent {
    public:
        using component_type = C;
        C data;
        SetComponent(const C& data) noexcept : data(data) {}
        SetComponent(C&& data) noexcept : data(natl::forward<C>(data)) {}
        template<typename... ConstructArgs>
        SetComponent(ConstructArgs&&... constructArgs) noexcept
            : data(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsSetComponentC = natl::IsSameC<CO, SetComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsSetComponent = IsSetComponentC<CO>;
    template<typename CO> struct IsSetComponentV : natl::BoolConstant<IsSetComponentC<CO>> {};
    template<typename C, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr SetComponent<C> set(ConstructArgs&&... constructArgs) noexcept {
        return SetComponent<C>(natl::forward<ConstructArgs>(constructArgs)...);
    }
    // replace component
    template<typename C>
        requires(IsComponentC<C>)
    struct ReplaceComponent {
    public:
        using component_type = C;
        C data;
        ReplaceComponent(const C& data) noexcept : data(data) {}
        ReplaceComponent(C&& data) noexcept : data(natl::forward<C>(data)) {}
        template<typename... ConstructArgs>
        ReplaceComponent(ConstructArgs&&... constructArgs) noexcept
            : data(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsReplaceComponentC = natl::IsSameC<CO, ReplaceComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsReplaceComponent = IsReplaceComponentC<CO>;
    template<typename CO> struct IsReplaceComponentV : natl::BoolConstant<IsReplaceComponentC<CO>> {};
    template<typename C, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr ReplaceComponent<C> replace(ConstructArgs&&... constructArgs) noexcept {
        return ReplaceComponent<C>(natl::forward<ConstructArgs>(constructArgs)...);
    }
    // remove component
    template<typename C>
        requires(IsComponentC<C>)
    struct RemoveComponent {
    public:
        using component_type = C;
    };
    template<typename CO>
    concept IsRemoveComponentC = natl::IsSameC<CO, RemoveComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsRemoveComponent = IsRemoveComponentC<CO>;
    template<typename CO> struct IsRemoveComponentV : natl::BoolConstant<IsRemoveComponentC<CO>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr RemoveComponent<C> remove() noexcept {
        return RemoveComponent<C>();
    }
    // get component
    template<typename C>
        requires(IsComponentC<C>)
    struct GetComponent {
    public:
        using component_type = C;
    };
    template<typename CO>
    concept IsGetComponentC = natl::IsSameC<CO, GetComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsGetComponent = IsGetComponentC<CO>;
    template<typename CO> struct IsGetComponentV : natl::BoolConstant<IsGetComponentC<CO>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr GetComponent<C> get() noexcept {
        return GetComponent<C>();
    }
    // get or add component
    template<typename C>
        requires(IsComponentC<C>)
    struct GetOrAddComponent {
    public:
        using component_type = C;
        C data;
        GetOrAddComponent(const C& data) noexcept : data(data) {}
        GetOrAddComponent(C&& data) noexcept : data(natl::forward<C>(data)) {}
        template<typename... ConstructArgs>
        GetOrAddComponent(ConstructArgs&&... constructArgs) noexcept
            : data(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsGetOrAddComponentC = natl::IsSameC<CO, GetOrAddComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsGetOrAddComponent = IsGetOrAddComponentC<CO>;
    template<typename CO> struct IsGetOrAddComponentV : natl::BoolConstant<IsGetOrAddComponentC<CO>> {};
    template<typename C, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr GetOrAddComponent<C> getOrAdd(ConstructArgs&&... constructArgs) noexcept {
        return GetOrAddComponent<C>(natl::forward<ConstructArgs>(constructArgs)...);
    }
    // has component
    template<typename C>
        requires(IsComponentC<C>)
    struct HasComponent {
    public:
        using component_type = C;
    };
    template<typename CO>
    concept IsHasComponentC = natl::IsSameC<CO, HasComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsHasComponent = IsHasComponentC<CO>;
    template<typename CO> struct IsHasComponentV : natl::BoolConstant<IsHasComponentC<CO>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr HasComponent<C> has() noexcept {
        return HasComponent<C>();
    }
    // take component
    template<typename C>
        requires(IsComponentC<C>)
    struct TakeComponent {
    public:
        using component_type = C;
    };
    template<typename CO>
    concept IsTakeComponentC = natl::IsSameC<CO, TakeComponent<typename CO::component_type>>;
    template<typename CO> constexpr inline natl::Bool IsTakeComponent = IsTakeComponentC<CO>;
    template<typename CO> struct IsTakeComponentV : natl::BoolConstant<IsTakeComponentC<CO>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr TakeComponent<C> take() noexcept {
        return TakeComponent<C>();
    }
    // update component
    template<typename C, typename Functor>
        requires(IsComponentC<C>)
    struct UpdateComponent {
    public:
        using component_type = C;
        using functor_type = Functor;

        Functor mFunctor;
        UpdateComponent(const Functor& functor) noexcept : mFunctor(functor) {}
        UpdateComponent(Functor&& functor) noexcept : mFunctor(natl::forward<Functor>(functor)) {}
    };
    template<typename CO>
    concept IsUpdateComponentC =
        natl::IsSameC<CO, UpdateComponent<typename CO::component_type, typename CO::functor_type>>;
    template<typename CO> constexpr inline natl::Bool IsUpdateComponent = IsUpdateComponentC<CO>;
    template<typename CO> struct IsUpdateComponentV : natl::BoolConstant<IsUpdateComponentC<CO>> {};
    template<typename C, typename Functor>
        requires(IsComponentC<C>)
    constexpr UpdateComponent<C, Functor> update(Functor functor) noexcept {
        return UpdateComponent<C, Functor>(natl::move(functor));
    }
    // update or add component
    template<typename C, typename Functor>
        requires(IsComponentC<C>)
    struct UpdateOrAddComponent {
    public:
        using component_type = C;
        using functor_type = Functor;

        Functor mFunctor;
        C mDefault;
        template<typename... ConstructArgs>
        UpdateOrAddComponent(Functor&& functor, ConstructArgs&&... constructArgs) noexcept
            : mFunctor(natl::forward<Functor>(functor)), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsUpdateOrAddComponentC =
        natl::IsSameC<CO, UpdateOrAddComponent<typename CO::component_type, typename CO::functor_type>>;
    template<typename CO> constexpr inline natl::Bool IsUpdateOrAddComponent = IsUpdateOrAddComponentC<CO>;
    template<typename CO> struct IsUpdateOrAddComponentV : natl::BoolConstant<IsUpdateOrAddComponentC<CO>> {};
    template<typename C, typename Functor, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr UpdateOrAddComponent<C, Functor> updateOrAdd(Functor functor, ConstructArgs&&... constructArgs) noexcept {
        return UpdateOrAddComponent<C, Functor>(natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
    }
    // update or set component
    template<typename C, typename Functor>
        requires(IsComponentC<C>)
    struct UpdateOrSetComponent {
    public:
        using component_type = C;
        using functor_type = Functor;

        Functor mFunctor;
        C mDefault;
        template<typename... ConstructArgs>
        UpdateOrSetComponent(Functor&& functor, ConstructArgs&&... constructArgs) noexcept
            : mFunctor(natl::forward<Functor>(functor)), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsUpdateOrSetComponentC =
        natl::IsSameC<CO, UpdateOrSetComponent<typename CO::component_type, typename CO::functor_type>>;
    template<typename CO> constexpr inline natl::Bool IsUpdateOrSetComponent = IsUpdateOrSetComponentC<CO>;
    template<typename CO> struct IsUpdateOrSetComponentV : natl::BoolConstant<IsUpdateOrSetComponentC<CO>> {};
    template<typename C, typename Functor, typename... ConstructArgs>
        requires(IsComponentC<C>)
    constexpr UpdateOrSetComponent<C, Functor> updateOrSet(Functor functor, ConstructArgs&&... constructArgs) noexcept {
        return UpdateOrSetComponent<C, Functor>(natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
    }
    // swap component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct SwapComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;

        EntityId mEntityId;
        constexpr SwapComponent(EntityId entityId) noexcept : mEntityId(entityId) {}
    };
    template<typename CO>
    concept IsSwapComponentC = natl::IsSameC<CO, SwapComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsSwapComponent = IsSwapComponentC<CO>;
    template<typename CO> struct IsSwapComponentV : natl::BoolConstant<IsSwapComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr SwapComponent<C, EntityId> swap(EntityId entityId) noexcept {
        return SwapComponent<C, EntityId>(entityId);
    }
    // swap existing component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct SwapExistingComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;

        EntityId mEntityId;
        constexpr SwapExistingComponent(EntityId entityId) noexcept : mEntityId(entityId) {}
    };
    template<typename CO>
    concept IsSwapExistingComponentC =
        natl::IsSameC<CO, SwapExistingComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsSwapExistingComponent = IsSwapExistingComponentC<CO>;
    template<typename CO> struct IsSwapExistingComponentV : natl::BoolConstant<IsSwapExistingComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr SwapExistingComponent<C, EntityId> swapExisting(EntityId entityId) noexcept {
        return SwapExistingComponent<C, EntityId>(entityId);
    }
    // swap ensure component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct SwapEnsureComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;

        EntityId mEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        SwapEnsureComponent(EntityId entityId, ConstructArgs&&... constructArgs) noexcept
            : mEntityId(entityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsSwapEnsureComponentC =
        natl::IsSameC<CO, SwapEnsureComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsSwapEnsureComponent = IsSwapEnsureComponentC<CO>;
    template<typename CO> struct IsSwapEnsureComponentV : natl::BoolConstant<IsSwapEnsureComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr SwapEnsureComponent<C, EntityId> swapEnsure(
        EntityId entityId, ConstructArgs&&... constructArgs) noexcept {
        return SwapEnsureComponent<C, EntityId>(entityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // move add component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveAddComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr MoveAddComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsMoveAddComponentC =
        natl::IsSameC<CO, MoveAddComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveAddComponent = IsMoveAddComponentC<CO>;
    template<typename CO> struct IsMoveAddComponentV : natl::BoolConstant<IsMoveAddComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveAddComponent<C, EntityId> moveAdd(EntityId srcEntityId) noexcept {
        return MoveAddComponent<C, EntityId>(srcEntityId);
    }
    // move replace component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveReplaceComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr MoveReplaceComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsMoveReplaceComponentC =
        natl::IsSameC<CO, MoveReplaceComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveReplaceComponent = IsMoveReplaceComponentC<CO>;
    template<typename CO> struct IsMoveReplaceComponentV : natl::BoolConstant<IsMoveReplaceComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveReplaceComponent<C, EntityId> moveReplace(EntityId srcEntityId) noexcept {
        return MoveReplaceComponent<C, EntityId>(srcEntityId);
    }
    // move set component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveSetComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr MoveSetComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsMoveSetComponentC =
        natl::IsSameC<CO, MoveSetComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveSetComponent = IsMoveSetComponentC<CO>;
    template<typename CO> struct IsMoveSetComponentV : natl::BoolConstant<IsMoveSetComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveSetComponent<C, EntityId> moveSet(EntityId srcEntityId) noexcept {
        return MoveSetComponent<C, EntityId>(srcEntityId);
    }
    // move or add component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveOrAddComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        MoveOrAddComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsMoveOrAddComponentC =
        natl::IsSameC<CO, MoveOrAddComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveOrAddComponent = IsMoveOrAddComponentC<CO>;
    template<typename CO> struct IsMoveOrAddComponentV : natl::BoolConstant<IsMoveOrAddComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveOrAddComponent<C, EntityId> moveOrAdd(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return MoveOrAddComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // move or replace component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveOrReplaceComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        MoveOrReplaceComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsMoveOrReplaceComponentC =
        natl::IsSameC<CO, MoveOrReplaceComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveOrReplaceComponent = IsMoveOrReplaceComponentC<CO>;
    template<typename CO> struct IsMoveOrReplaceComponentV : natl::BoolConstant<IsMoveOrReplaceComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveOrReplaceComponent<C, EntityId> moveOrReplace(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return MoveOrReplaceComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // move or set component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct MoveOrSetComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        MoveOrSetComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsMoveOrSetComponentC =
        natl::IsSameC<CO, MoveOrSetComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsMoveOrSetComponent = IsMoveOrSetComponentC<CO>;
    template<typename CO> struct IsMoveOrSetComponentV : natl::BoolConstant<IsMoveOrSetComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr MoveOrSetComponent<C, EntityId> moveOrSet(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return MoveOrSetComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // clone add component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneAddComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr CloneAddComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsCloneAddComponentC =
        natl::IsSameC<CO, CloneAddComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneAddComponent = IsCloneAddComponentC<CO>;
    template<typename CO> struct IsCloneAddComponentV : natl::BoolConstant<IsCloneAddComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneAddComponent<C, EntityId> cloneAdd(EntityId srcEntityId) noexcept {
        return CloneAddComponent<C, EntityId>(srcEntityId);
    }
    // clone replace component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneReplaceComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr CloneReplaceComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsCloneReplaceComponentC =
        natl::IsSameC<CO, CloneReplaceComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneReplaceComponent = IsCloneReplaceComponentC<CO>;
    template<typename CO> struct IsCloneReplaceComponentV : natl::BoolConstant<IsCloneReplaceComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneReplaceComponent<C, EntityId> cloneReplace(EntityId srcEntityId) noexcept {
        return CloneReplaceComponent<C, EntityId>(srcEntityId);
    }
    // clone set component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneSetComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        constexpr CloneSetComponent(EntityId srcEntityId) noexcept : mSrcEntityId(srcEntityId) {}
    };
    template<typename CO>
    concept IsCloneSetComponentC =
        natl::IsSameC<CO, CloneSetComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneSetComponent = IsCloneSetComponentC<CO>;
    template<typename CO> struct IsCloneSetComponentV : natl::BoolConstant<IsCloneSetComponentC<CO>> {};
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneSetComponent<C, EntityId> cloneSet(EntityId srcEntityId) noexcept {
        return CloneSetComponent<C, EntityId>(srcEntityId);
    }
    // clone or add component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneOrAddComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        CloneOrAddComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsCloneOrAddComponentC =
        natl::IsSameC<CO, CloneOrAddComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneOrAddComponent = IsCloneOrAddComponentC<CO>;
    template<typename CO> struct IsCloneOrAddComponentV : natl::BoolConstant<IsCloneOrAddComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneOrAddComponent<C, EntityId> cloneOrAdd(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return CloneOrAddComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // clone or replace component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneOrReplaceComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        CloneOrReplaceComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsCloneOrReplaceComponentC =
        natl::IsSameC<CO, CloneOrReplaceComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneOrReplaceComponent = IsCloneOrReplaceComponentC<CO>;
    template<typename CO> struct IsCloneOrReplaceComponentV : natl::BoolConstant<IsCloneOrReplaceComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneOrReplaceComponent<C, EntityId> cloneOrReplace(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return CloneOrReplaceComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // clone or set component
    template<typename C, typename EntityId>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    struct CloneOrSetComponent {
    public:
        using component_type = C;
        using entity_id = EntityId;
        EntityId mSrcEntityId;
        C mDefault;
        template<typename... ConstructArgs>
        CloneOrSetComponent(EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept
            : mSrcEntityId(srcEntityId), mDefault(natl::forward<ConstructArgs>(constructArgs)...) {}
    };
    template<typename CO>
    concept IsCloneOrSetComponentC =
        natl::IsSameC<CO, CloneOrSetComponent<typename CO::component_type, typename CO::entity_id>>;
    template<typename CO> constexpr inline natl::Bool IsCloneOrSetComponent = IsCloneOrSetComponentC<CO>;
    template<typename CO> struct IsCloneOrSetComponentV : natl::BoolConstant<IsCloneOrSetComponentC<CO>> {};
    template<typename C, typename EntityId, typename... ConstructArgs>
        requires(IsComponentC<C> && IsEntityIdC<EntityId>)
    constexpr CloneOrSetComponent<C, EntityId> cloneOrSet(
        EntityId srcEntityId, ConstructArgs&&... constructArgs) noexcept {
        return CloneOrSetComponent<C, EntityId>(srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
    }
    // IsComponentOp
    template<typename CO>
    concept IsComponentOpC =
        IsAddComponentC<CO> || IsSetComponentC<CO> || IsReplaceComponentC<CO> || IsRemoveComponentC<CO>
        || IsGetComponentC<CO> || IsGetOrAddComponentC<CO> || IsHasComponentC<CO> || IsTakeComponentC<CO>
        || IsUpdateComponentC<CO> || IsUpdateOrAddComponentC<CO> || IsUpdateOrSetComponentC<CO> || IsSwapComponentC<CO>
        || IsSwapExistingComponentC<CO> || IsSwapEnsureComponentC<CO> || IsMoveAddComponentC<CO>
        || IsMoveReplaceComponentC<CO> || IsMoveSetComponentC<CO> || IsMoveOrAddComponentC<CO>
        || IsMoveOrReplaceComponentC<CO> || IsMoveOrSetComponentC<CO> || IsCloneAddComponentC<CO>
        || IsCloneReplaceComponentC<CO> || IsCloneSetComponentC<CO> || IsCloneOrAddComponentC<CO>
        || IsCloneOrReplaceComponentC<CO> || IsCloneOrSetComponentC<CO> || IsIgnoreComponentObjectC<CO>;

    template<typename CO> constexpr inline natl::Bool IsComponentOp = IsComponentOpC<CO>;
    template<typename CO> struct IsComponentOpV : natl::BoolConstant<IsComponentOpC<CO>> {};
    // OperationsResultElementResult
    template<typename CO>
        requires(IsComponentOpC<CO>)
    struct OperationsResultElementResultT {
        constexpr static auto getType() noexcept {
            using component_type = typename CO::component_type;

            using bool_ta = natl::TypeArg<natl::Bool>;
            using option_ptr_ta = natl::TypeArg<natl::OptionPtr<component_type>>;
            using option_ta = natl::TypeArg<natl::Option<component_type>>;
            using swap_ta =
                natl::TypeArg<natl::Tuple<natl::OptionPtr<component_type>, natl::OptionPtr<component_type>>>;

            if constexpr (IsIgnoreComponentObjectC<CO>) {
                return bool_ta {};
            } else if constexpr (IsAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsSetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsReplaceComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsRemoveComponentC<CO>) {
                return bool_ta {};
            } else if constexpr (IsGetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsGetOrAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsHasComponentC<CO>) {
                return bool_ta {};
            } else if constexpr (IsTakeComponentC<CO>) {
                return option_ta {};
            } else if constexpr (IsUpdateComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsUpdateOrAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsUpdateOrSetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsSwapComponentC<CO>) {
                return swap_ta {};
            } else if constexpr (IsSwapExistingComponentC<CO>) {
                return swap_ta {};
            } else if constexpr (IsSwapEnsureComponentC<CO>) {
                return swap_ta {};
            } else if constexpr (IsMoveAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsMoveReplaceComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsMoveSetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsMoveOrAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsMoveOrReplaceComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsMoveOrSetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneReplaceComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneSetComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneOrAddComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneOrReplaceComponentC<CO>) {
                return option_ptr_ta {};
            } else if constexpr (IsCloneOrSetComponentC<CO>) {
                return option_ptr_ta {};
            } else {
                natl::constantEvaluatedError();
            }
        }
        using type = typename decltype(getType())::type;
    };
    template<typename CO> using OperationsResultElementResult = OperationsResultElementResultT<CO>::type;

    template<typename... ComponentOps>
        requires(IsComponentOpC<ComponentOps> && ...)
    using OperationsResult = natl::Tuple<typename OperationsResultElementResultT<ComponentOps>::type...>;

    // IsValidComponentOperations
    template<typename... ComponentOperations>
    concept IsValidComponentOperationsC =
        sizeof...(ComponentOperations) > 0 && (IsComponentOpC<ComponentOperations> && ...)
        && natl::TemplatePackDistinctTypesC<natl::IsSameV, typename ComponentOperations::component_type...>;
    template<typename... ComponentOperations>
    constexpr inline natl::Bool IsValidComponentOperations = IsValidComponentOperationsC<ComponentOperations...>;
    template<typename... ComponentOperations>
    struct IsValidComponentOperationsV : natl::BoolConstant<IsValidComponentOperationsC<ComponentOperations...>> {};
    // Component Query //
    // read component
    template<typename C>
        requires(IsComponentC<C>)
    struct ReadComponent {
    public:
        using component_type = C;
    };
    template<typename CQ>
    concept IsReadComponentC = natl::IsSameC<CQ, ReadComponent<typename CQ::component_type>>;
    template<typename CQ> constexpr inline natl::Bool IsReadComponent = IsReadComponentC<CQ>;
    template<typename CQ> struct IsReadComponentV : natl::BoolConstant<IsReadComponentC<CQ>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr ReadComponent<C> read() noexcept {
        return ReadComponent<C>();
    }
    // write component
    template<typename C>
        requires(IsComponentC<C>)
    struct WriteComponent {
    public:
        using component_type = C;
    };
    template<typename CQ>
    concept IsWriteComponentC = natl::IsSameC<CQ, WriteComponent<typename CQ::component_type>>;
    template<typename CQ> constexpr inline natl::Bool IsWriteComponent = IsWriteComponentC<CQ>;
    template<typename CQ> struct IsWriteComponentV : natl::BoolConstant<IsWriteComponentC<CQ>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr WriteComponent<C> write() noexcept {
        return WriteComponent<C>();
    }
    // option component
    template<typename C>
        requires(IsComponentC<C>)
    struct OptionComponent {
    public:
        using component_type = C;
    };
    template<typename CQ>
    concept IsOptionComponentC = natl::IsSameC<CQ, OptionComponent<typename CQ::component_type>>;
    template<typename CQ> constexpr inline natl::Bool IsOptionComponent = IsOptionComponentC<CQ>;
    template<typename CQ> struct IsOptionComponentV : natl::BoolConstant<IsOptionComponentC<CQ>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr OptionComponent<C> option() noexcept {
        return OptionComponent<C>();
    }
    // with component
    template<typename C>
        requires(IsComponentC<C>)
    struct WithComponent {
    public:
        using component_type = C;
    };
    template<typename CQ>
    concept IsWithComponentC = natl::IsSameC<CQ, WithComponent<typename CQ::component_type>>;
    template<typename CQ> constexpr inline natl::Bool IsWithComponent = IsWithComponentC<CQ>;
    template<typename CQ> struct IsWithComponentV : natl::BoolConstant<IsWithComponentC<CQ>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr WithComponent<C> with() noexcept {
        return WithComponent<C>();
    }
    // without component
    template<typename C>
        requires(IsComponentC<C>)
    struct WithoutComponent {
    public:
        using component_type = C;
    };
    template<typename CQ>
    concept IsWithoutComponentC = natl::IsSameC<CQ, WithoutComponent<typename CQ::component_type>>;
    template<typename CQ> constexpr inline natl::Bool IsWithoutComponent = IsWithoutComponentC<CQ>;
    template<typename CQ> struct IsWithoutComponentV : natl::BoolConstant<IsWithoutComponentC<CQ>> {};
    template<typename C>
        requires(IsComponentC<C>)
    constexpr WithoutComponent<C> without() noexcept {
        return WithoutComponent<C>();
    }
    template<typename CQ>
    concept IsComponentQueryC = IsReadComponentC<CQ> || IsWriteComponentC<CQ> || IsOptionComponentC<CQ>
                             || IsWithComponentC<CQ> || IsWithoutComponentC<CQ> || IsIgnoreComponentObjectC<CQ>;

    template<typename CQ> constexpr inline natl::Bool IsComponentQuery = IsComponentQueryC<CQ>;
    template<typename CQ> struct IsComponentQueryV : natl::BoolConstant<IsComponentQueryC<CQ>> {};
    template<typename ComponentQuery>
    concept IsWithOrWithoutComponentC = IsWithComponentC<ComponentQuery> || IsWithoutComponentC<ComponentQuery>;
    template<typename CQ> constexpr inline natl::Bool IsWithOrWithoutComponent = IsWithOrWithoutComponentC<CQ>;
    template<typename CQ> struct IsWithOrWithoutComponentV : natl::BoolConstant<IsWithOrWithoutComponentC<CQ>> {};
    template<typename CQ>
    struct IsWithoutOrIgnoreComponentV : natl::BoolConstant<IsWithoutComponentC<CQ> || IsIgnoreComponentObjectC<CQ>> {};
    template<typename ComponentQuery>
    concept IsComponentQueryThatResultInArgC =
        IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery> || IsOptionComponentC<ComponentQuery>;
    template<typename CQ>
    constexpr inline natl::Bool IsComponentQueryThatResultInArg = IsComponentQueryThatResultInArgC<CQ>;
    template<typename CQ>
    struct IsComponentQueryThatResultInArgV : natl::BoolConstant<IsComponentQueryThatResultInArgC<CQ>> {};
    // ComponentQueryArg
    template<typename ComponentQuery>
        requires(IsComponentQueryThatResultInArgC<ComponentQuery>)
    struct ComponentQueryArgT {
        using component_type = ComponentQuery::component_type;
        constexpr static auto getType() noexcept {
            if constexpr (IsReadComponentC<ComponentQuery>) {
                return natl::TypeArg<const component_type&>();
            } else if constexpr (IsWriteComponentC<ComponentQuery>) {
                return natl::TypeArg<component_type&>();
            } else { // OptionComponent
                return natl::TypeArg<natl::OptionPtr<component_type>>();
            }
        }
        using type = typename decltype(getType())::type;
    };
    template<typename ComponentQuery> using ComponentQueryArg = ComponentQueryArgT<ComponentQuery>::type;
    template<typename CQ>
    struct IsComponentQueryWithoutArgV : natl::BoolConstant<!IsComponentQueryThatResultInArgC<CQ>> {};
    // ComponentQueriesThatResultInArgsTypePack
    template<typename... ComponentQueries>
        requires(IsComponentQueryC<ComponentQueries> && ...)
    struct ComponentQueriesThatResultInArgsTypePackT {
        using type = natl::TypePackRemoveElementsIf<IsComponentQueryWithoutArgV, natl::TypePack<ComponentQueries...>>;
    };
    template<typename... ComponentQueries>
    using ComponentQueriesThatResultInArgsTypePack =
        ComponentQueriesThatResultInArgsTypePackT<ComponentQueries...>::type;
    // ComponentQueryArgsTypePack
    template<typename... ComponentQueries>
        requires(IsComponentQueryC<ComponentQueries> && ...)
    struct ComponentQueryArgsTypePackT {
        template<typename Pack> struct ArgsPack;
        template<typename... Q> struct ArgsPack<natl::TypePack<Q...>> {
            using type = natl::TypePack<ComponentQueryArg<Q>...>;
        };
        using type = typename ArgsPack<ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>>::type;
    };
    template<typename... ComponentQueries>
    using ComponentQueryArgsTypePack = ComponentQueryArgsTypePackT<ComponentQueries...>::type;
    // ComponentQueryArgsWithEntityTypePack
    template<typename EntityId, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && (IsComponentQueryC<ComponentQueries> && ...))
    struct ComponentQueryArgsWithEntityTypePackT {
        using type = ComponentQueryArgsTypePack<ComponentQueries...>::template add_front<EntityId>;
    };
    template<typename EntityId, typename... ComponentQueries>
    using ComponentQueryArgsWithEntityTypePack =
        ComponentQueryArgsWithEntityTypePackT<EntityId, ComponentQueries...>::type;

    // IsTypeQueryFunction
    template<typename Functor, typename EntityId, typename... ComponentQueries>
    concept IsTypeQueryFunctionC =
        IsEntityIdC<EntityId> && (IsComponentQueryC<ComponentQueries> && ...)
        && natl::TemplatePackDistinctTypesC<natl::IsSameV, typename ComponentQueries::component_type...>
        && natl::TypeInvocableWithTypePackC<ComponentQueryArgsWithEntityTypePack<EntityId, ComponentQueries...>,
            Functor>;
    template<typename Functor, typename EntityId, typename... ComponentQueries>
    constexpr inline natl::Bool IsTypeQueryFunction = IsTypeQueryFunctionC<Functor, EntityId, ComponentQueries...>;
    template<typename Functor, typename EntityId, typename... ComponentQueries>
    struct IsTypeQueryFunctionV : natl::BoolConstant<IsTypeQueryFunctionC<Functor, EntityId, ComponentQueries...>> {};
    // IsValueQueryFunctionC
    template<auto vFunctor, typename EntityId, typename... ComponentQueries>
    concept IsValueQueryFunctionC =
        IsEntityIdC<EntityId> && (IsComponentQueryC<ComponentQueries> && ...)
        && natl::TemplatePackDistinctTypesC<natl::IsSameV, typename ComponentQueries::component_type...>
        && natl::ValueInvocableWithTypePackC<ComponentQueryArgsWithEntityTypePack<EntityId, ComponentQueries...>,
            vFunctor>;
    template<auto vFunctor, typename EntityId, typename... ComponentQueries>
    constexpr inline natl::Bool IsValueQueryFunction = IsValueQueryFunctionC<vFunctor, EntityId, ComponentQueries...>;
    template<auto vFunctor, typename EntityId, typename... ComponentQueries>
    struct IsValueQueryFunctionV : natl::BoolConstant<IsValueQueryFunctionC<vFunctor, EntityId, ComponentQueries...>> {
    };
    // IsValidComponentQueries
    template<typename... ComponentQueries>
    concept IsValidComponentQueriesC =
        sizeof...(ComponentQueries) > 0 && (IsComponentQueryC<ComponentQueries> && ...)
        && natl::TemplatePackDistinctTypesC<natl::IsSameV, typename ComponentQueries::component_type...>;
    template<typename... ComponentQueries>
    constexpr inline natl::Bool IsValidComponentQueries = IsValidComponentQueriesC<ComponentQueries...>;
    template<typename... ComponentQueries>
    struct IsValidComponentQueriesV : natl::BoolConstant<IsValidComponentQueriesC<ComponentQueries...>> {};
    // IsValidComponentQueriesForQueriedOp
    template<typename... ComponentQueries>
    concept IsValidComponentQueriesForQueriedOpC =
        sizeof...(ComponentQueries) > 0
        && ((IsWithOrWithoutComponentC<ComponentQueries> || IsIgnoreComponentObjectC<ComponentQueries>) && ...)
        && natl::TemplatePackDistinctTypesC<natl::IsSameV, typename ComponentQueries::component_type...>
        && (IsWithComponentC<ComponentQueries> || ...);
    template<typename... ComponentQueries>
    constexpr inline natl::Bool IsValidComponentQueriesForQueriedOp =
        IsValidComponentQueriesForQueriedOpC<ComponentQueries...>;
    template<typename... ComponentQueries>
    struct IsValidComponentQueriesForQueriedOp
        : natl::BoolConstant<IsValidComponentQueriesForQueriedOpC<ComponentQueries...>> {};
    // QueryResult
    template<typename EntityId, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && IsValidComponentQueriesC<ComponentQueries...>)
    struct QueryResultT {
        template<typename ComponentQuery> struct ComponentQueryToResultT {
            constexpr inline static auto getType() noexcept {
                using component_type = ComponentQuery::component_type;
                if constexpr (IsReadComponentC<ComponentQuery>) {
                    return natl::TypeArg<const component_type*>();
                } else if constexpr (IsWriteComponentC<ComponentQuery>) {
                    return natl::TypeArg<component_type*>();
                } else { // OptionComponent
                    return natl::TypeArg<natl::OptionPtr<component_type>>();
                }
            }
            using type = typename decltype(getType())::type;
        };
        using filtered_component_queries_tp = ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>;
        template<typename Pack> struct ResultPack;
        template<typename... Q> struct ResultPack<natl::TypePack<Q...>> {
            using type = natl::Tuple<EntityId, typename ComponentQueryToResultT<Q>::type...>;
        };
        using type = typename ResultPack<filtered_component_queries_tp>::type;
    };
    template<typename EntityId, typename... ComponentQueries>
    using QueryResult = QueryResultT<EntityId, ComponentQueries...>::type;
    struct EndQueryIterator {};
    template<typename C>
        requires(IsComponentC<C>)
    consteval inline natl::ui64 getComponentTypeHash() noexcept {
        return natl::getHashCodeOfType<C>();
    }
    template<typename EntityId, typename ComponentInfo, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && IsComponentInfoC<ComponentInfo>)
    struct QueryTraits {
    public:
        using traits = QueryTraits<EntityId, ComponentInfo, ComponentQueries...>;

        using entity_id = EntityId;
        using component_id = ComponentInfo::component_id;
        using component_info = ComponentInfo;
        using query_result = QueryResult<EntityId, ComponentQueries...>;

        using filterd_component_queries_tp = ComponentQueriesThatResultInArgsTypePack<ComponentQueries...>;
        using filterd_component_queries_with_cid_tp = filterd_component_queries_tp::template add_front<component_id>;
        using filterd_component_queries_with_cinfo_tp =
            filterd_component_queries_tp::template add_front<component_info>;
        using sub_ignore_mask = natl::InstantiateWithTypePack<ComponentsIgnoreMask, filterd_component_queries_tp>;
        using sub_component_ids = natl::InstantiateWithTypePack<ComponentIds, filterd_component_queries_with_cid_tp>;
        using sub_component_infos =
            natl::InstantiateWithTypePack<ComponentInfos, filterd_component_queries_with_cinfo_tp>;
    };
    template<typename EntityId, typename ComponentInfo, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && IsComponentInfoC<ComponentInfo>)
    struct QueryIteratorTraits : public QueryTraits<EntityId, ComponentInfo, ComponentQueries...> {
    public:
        using traits = QueryTraits<EntityId, ComponentInfo, ComponentQueries...>;

        using difference_type = natl::PtrDiff;
        using value_type = traits::query_result;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = value_type*;
        using const_pointer = const value_type*;
        using iterator_category = natl::ForwardIteratorTag;
        using size_type = natl::Size;
    };
    template<typename EntityId, typename ComponentInfo, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && IsComponentInfoC<ComponentInfo>)
    struct QueryIteratorBase : public QueryIteratorTraits<EntityId, ComponentInfo, ComponentQueries...> {
    public:
        using traits = QueryIteratorTraits<EntityId, ComponentInfo, ComponentQueries...>;
        typename traits::query_result mQueryResult;
        constexpr typename traits::reference operator*() noexcept { return mQueryResult; }
        constexpr typename traits::pointer operator->() noexcept { return &mQueryResult; }
        constexpr typename traits::entity_id entityId() const noexcept { return mQueryResult.template get<0>(); };

    protected:
        template<typename Functor>
        void populateQueryResult(typename traits::entity_id entityId, Functor&& getArg) noexcept {
            mQueryResult.template get<0>() = entityId;
            natl::indexFor(
                [&]<natl::Size vI, typename ComponentQueryWithArg>() {
                    if constexpr (IsReadComponentC<ComponentQueryWithArg>) {
                        mQueryResult.template get<vI + 1>() = &getArg.template operator()<vI, ComponentQueryWithArg>();
                    } else if constexpr (IsWriteComponentC<ComponentQueryWithArg>) {
                        mQueryResult.template get<vI + 1>() = &getArg.template operator()<vI, ComponentQueryWithArg>();
                    } else { // OptionComponent
                        mQueryResult.template get<vI + 1>() = getArg.template operator()<vI, ComponentQueryWithArg>();
                    }
                },
                typename traits::filterd_component_queries_tp {});
        }
    };
    template<typename QueryIterator, typename EntityId, typename... ComponentQueries>
    concept IsQueryIteratorC = requires(QueryIterator& queryIterator) {
        typename QueryIterator::query_result;
        { *queryIterator } -> natl::IsConvertibleC<typename QueryIterator::query_result>;
        { ++queryIterator };
        { queryIterator == EndQueryIterator {} } -> natl::IsConvertibleC<natl::Bool>;
        { queryIterator != EndQueryIterator {} } -> natl::IsConvertibleC<natl::Bool>;
        { queryIterator.entityId() } -> natl::IsConvertibleC<EntityId>;
    };
    template<typename QueryIterator, typename EntityId, typename... ComponentQueries>
    constexpr inline natl::Bool IsQueryIterator = IsQueryIteratorC<QueryIterator, EntityId, ComponentQueries...>;
    template<typename QueryIterator, typename EntityId, typename... ComponentQueries>
    struct IsQueryIteratorV : natl::BoolConstant<IsQueryIteratorC<QueryIterator, EntityId, ComponentQueries...>> {};
    template<typename QueryIterator, typename EntityId, typename... ComponentQueries>
        requires(IsEntityIdC<EntityId> && (IsComponentQueryC<ComponentQueries> && ...)
                 && IsQueryIteratorC<QueryIterator, EntityId, ComponentQueries...>)
    struct QueryRange {
    public:
        using iterator = QueryIterator;
        using end_iterator = EndQueryIterator;
        using entity_id = EntityId;
        using component_queries = natl::TypePack<ComponentQueries...>;

    private:
        QueryIterator mQueryIterator;

    public:
        constexpr QueryRange(QueryIterator&& queryIterator) noexcept { mQueryIterator = natl::move(queryIterator); }
        constexpr ~QueryRange() noexcept = default;
        iterator& begin() noexcept { return mQueryIterator; }
        end_iterator end() noexcept { return end_iterator {}; }
    };
    // IsComponentObject
    template<typename CO>
    concept IsComponentObjectC = IsComponentOpC<CO> || IsComponentQueryC<CO>;
    template<typename CO> constexpr inline natl::Bool IsComponentObject = IsComponentObjectC<CO>;
    template<typename CO> struct IsComponentObjectV : natl::BoolConstant<IsComponentObjectC<CO>> {};
    // ComponentObjectToComponentComponent
    template<typename FromComponentObject, template<typename> typename ToComponentObject>
        requires(IsComponentObjectC<FromComponentObject>)
    struct ComponentObjectTransformT {
        using type = ToComponentObject<typename FromComponentObject::component_type>;
    };
    template<typename FromComponentObject, template<typename> typename ToComponentObject>
        requires(IsComponentObjectC<FromComponentObject>)
    using ComponentObjectTransform = ComponentObjectTransformT<FromComponentObject, ToComponentObject>::type;
    template<typename ComponentId, natl::Size vBitSize>
        requires(IsComponentIdC<ComponentId>)
    struct BitArrayComponentSignature {
    public:
        using component_id = ComponentId;
        using component_id_value_type = typename component_id::value_type;
        constexpr inline static natl::Size bitSize = vBitSize;
        constexpr inline static natl::Size maxComponents = bitSize;

    public:
        natl::BitArrayBase<natl::ui64, maxComponents> bits;

    public:
        BitArrayComponentSignature() noexcept : bits() {}
        ~BitArrayComponentSignature() noexcept = default;
        constexpr natl::Size hash() const noexcept { return natl::hashValue(bits); }
        friend constexpr natl::Bool operator==(
            const BitArrayComponentSignature& lhs, const BitArrayComponentSignature& rhs) noexcept {
            return lhs.bits == rhs.bits;
        }
        constexpr natl::Size count() const noexcept { return bits.count(); }
        constexpr natl::Bool add(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }

            if (bits.test(componentIdToIndex(componentId))) {
                return false;
            }
            bits.set(componentIdToIndex(componentId), true);
            return true;
        }
        constexpr natl::Bool remove(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            if (componentIdToIndex(componentId) >= maxComponents) {
                return false;
            }
            natl::Size index = componentIdToIndex(componentId);
            natl::Bool successful = bits.test(index);
            bits.set(index, false);
            return successful;
        }
        constexpr natl::Bool has(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            if (componentIdToIndex(componentId) >= maxComponents) {
                return false;
            }
            return bits.test(componentIdToIndex(componentId));
        }
        constexpr natl::Option<natl::Size> getIndex(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return natl::OptionEmpty {};
            }
            return bits.rank(componentIdToIndex(componentId));
        }
        constexpr void commit() noexcept {}

    private:
        constexpr component_id_value_type componentIdToIndex(component_id componentId) const noexcept {
            return componentId.value() - 1;
        }
        constexpr ComponentId indexToComponentId(natl::Size index) const noexcept { return ComponentId(index + 1); }
    };
    template<typename ComponentId, natl::Size vBitSize, typename Alloc = natl::DefaultAllocator>
        requires(IsComponentIdC<ComponentId> && natl::IsAllocatorC<Alloc>)
    struct SmallDynArrayComponentSignature {
    public:
        using component_id = ComponentId;
        using component_id_value_type = typename component_id::value_type;
        constexpr inline static natl::Size bitSize = vBitSize;
        constexpr inline static natl::Size smallBufferComponents =
            (bitSize - (3 * 8 * 8)) / natl::getTypeBitSize<ComponentId>();
        using alloc = Alloc;

    public:
        using component_id_array = natl::SmallDynArray<component_id_value_type, smallBufferComponents, alloc>;
        component_id_array componentIds;

    private:
        template<typename Hasher>
            requires(natl::IsHasherC<Hasher>)
        constexpr void hashAppend(Hasher& hasher) const noexcept {
            for (natl::Size i = 0; i < componentIds.size(); i++) {
                hasher.hashAppend(componentIds[i]);
            }
        }

    public:
        SmallDynArrayComponentSignature() noexcept : componentIds() {}
        ~SmallDynArrayComponentSignature() noexcept = default;
        constexpr natl::Size hash() const noexcept { return natl::hashValues<natl::StandardHasher>(*this); }
        friend constexpr natl::Bool operator==(
            const SmallDynArrayComponentSignature& lhs, const SmallDynArrayComponentSignature& rhs) noexcept {
            if (lhs.componentIds.size() != rhs.componentIds.size()) {
                return false;
            }

            for (natl::Size i = 0; i < lhs.componentIds.size(); i++) {
                if (lhs.componentIds[i] != rhs.componentIds[i]) {
                    return false;
                }
            }
            return true;
        }
        constexpr natl::Size count() const noexcept { return componentIds.size(); }
        constexpr natl::Bool add(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            natl::Size i = 0;
            natl::Size index = componentIdToIndex(componentId);
            for (; i < componentIds.size() - 1; i++) {
                if (index == componentIds[i]) {
                    return false;
                }
                if (index < componentIds[i]) {
                    break;
                }
            }
            component_id_value_type prevComponentId = index;
            for (; i < componentIds.size(); i++) {
                natl::swap(prevComponentId, componentIds[i]);
            }

            return true;
        }
        constexpr natl::Bool remove(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }

            natl::Option<natl::Size> index = getIndex(componentId);
            if (!index.hasValue()) {
                return false;
            }
            for (natl::Size i = index.value(); i < componentIds.size() - 1; i++) {
                natl::swap(componentIds[i], componentIds[i + 1]);
            }
            componentIds.popBack();
            return true;
        }
        constexpr natl::Bool has(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            natl::Size i = 0;
            component_id_value_type index = componentIdToIndex(componentId);
            for (; i < componentIds.size(); i++) {
                if (index == componentIds[i]) {
                    break;
                }
            }
            if (i == componentIds.size()) {
                return false;
            } else {
                return true;
            }
        }
        constexpr natl::Option<natl::Size> getIndex(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return natl::OptionEmpty {};
            }

            component_id_value_type index =
                natl::lowerBoundIndex(componentIds.begin(), componentIds.end(), componentId.value());
            return index;
        }
        constexpr void commit() noexcept {}

    private:
        constexpr component_id_value_type componentIdToIndex(component_id componentId) const noexcept {
            return componentId.value() - 1;
        }
        constexpr component_id indexToComponentId(natl::Size index) const noexcept { return component_id(index + 1); }
    };
    // up to 64 bytes used for varaint index, and remaining for sub signatures
    template<typename ComponentId, natl::Size vBitSize, typename Alloc = natl::DefaultAllocator>
        requires(IsComponentIdC<ComponentId> && vBitSize >= (64 * 2), natl::IsAllocatorC<Alloc>)
    struct HybridComponentSignature {
    public:
        using component_id = ComponentId;
        using component_id_value_type = ComponentId::value_type;
        using alloc = Alloc;
        constexpr inline static natl::Size bitSize = vBitSize;

    private:
        constexpr inline static natl::Size subBitSize = bitSize - 64;
        using bit_array = BitArrayComponentSignature<component_id, subBitSize>;
        using dyn_array = SmallDynArrayComponentSignature<component_id, subBitSize, alloc>;

    private:
        natl::Variant<bit_array, dyn_array> signature;

    public:
        constexpr HybridComponentSignature() noexcept : signature() { signature.assign(bit_array {}); }
        constexpr natl::Size hash() const noexcept {
            if (signature.isValue<bit_array>()) {
                return signature.get<bit_array>().hash();
            } else {
                return signature.get<dyn_array>().hash();
            }
        }
        friend constexpr natl::Bool operator==(
            const HybridComponentSignature& lhs, const HybridComponentSignature& rhs) noexcept {
            if (lhs.signature.isValue<bit_array>() != rhs.signature.isValue<bit_array>()) {
                return false;
            }

            if (lhs.signature.isValue<bit_array>()) {
                return lhs.signature.get<bit_array>() == rhs.signature.get<bit_array>();
            } else {
                return lhs.signature.get<dyn_array>() == rhs.signature.get<dyn_array>();
            }
        }
        constexpr natl::Size count() const noexcept {
            if (signature.isValue<bit_array>()) {
                return signature.get<bit_array>().count();
            } else {
                return signature.get<dyn_array>().count();
            }
        }
        constexpr natl::Bool add(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            if (signature.isValue<bit_array>()) {
                if (componentIdToIndex(componentId) < bit_array::maxComponents) {
                    return signature.get<bit_array>().add(componentId);
                } else {
                    convertToDynArray();
                    return signature.get<dyn_array>().add(componentId);
                }
            } else {
                return signature.get<dyn_array>().add(componentId);
            }
        }
        constexpr natl::Bool remove(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            if (signature.isValue<bit_array>()) {
                if (componentIdToIndex(componentId) < bit_array::maxComponents) {
                    return signature.get<bit_array>().remove(componentId);
                    ;
                } else {
                    return false;
                }
            } else {
                dyn_array& arraySignature = signature.get<dyn_array>();
                natl::Bool successful = arraySignature.remove(componentId);
                if (successful && !arraySignature.componentIds.isEmpty()
                    && arraySignature.componentIds.back() < bit_array::maxComponents) {
                    convertToBitArray();
                }
                return successful;
            }
        }
        constexpr natl::Bool has(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            if (signature.isValue<bit_array>()) {
                return signature.get<bit_array>().has(componentId);
            } else {
                return signature.get<dyn_array>().has(componentId);
            }
        }
        constexpr natl::Option<natl::Size> getIndex(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return natl::OptionEmpty {};
            }

            if (signature.isValue<bit_array>()) {
                return signature.get<bit_array>().getIndex(componentId);
            } else {
                return signature.get<dyn_array>().getIndex(componentId);
            }
        }
        constexpr void commit() noexcept {}

    private:
        constexpr component_id_value_type componentIdToIndex(component_id componentId) const noexcept {
            return componentId.value() - 1;
        }
        constexpr component_id indexToComponentId(natl::Size index) const noexcept { return component_id(index + 1); }
        constexpr void convertToBitArray() noexcept {
            dyn_array& arraySignature = signature.get<dyn_array>();
            bit_array bitdyn_array;
            for (component_id_value_type id : arraySignature.componentIds) {
                bitdyn_array.bits.set(id, true);
            }
            signature = bitdyn_array;
        }
        constexpr void convertToDynArray() noexcept {
            bit_array& bitdyn_array = signature.get<bit_array>();
            dyn_array arraySignature;
            for (natl::Size i = 0; i < bit_array::maxComponents; i++) {
                if (bitdyn_array.bits.test(i)) {
                    arraySignature.componentIds.pushBack(i);
                }
            }
            signature = arraySignature;
        }
    };
    template<typename ComponentSignature> struct PreHashedComponentSignature {
    public:
        using component_signature = ComponentSignature;
        using component_id = component_signature::component_id;
        using component_id_value_type = component_signature::component_id_value_type;
        constexpr inline static natl::Size bitSize = component_signature::bitSize + 64;

    private:
        component_signature mComponentSignature;
        natl::Size mHash;

    public:
        constexpr natl::Size hash() const noexcept { return mHash; }
        friend constexpr natl::Bool operator==(
            const PreHashedComponentSignature& lhs, const PreHashedComponentSignature& rhs) noexcept {
            if (lhs.mHash != rhs.mHash) {
                return false;
            }
            return lhs.mComponentSignature == rhs.mComponentSignature;
        }
        constexpr natl::Size count() const noexcept { return mComponentSignature.count(); }
        constexpr natl::Bool add(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            return mComponentSignature.add(componentId);
        }
        constexpr natl::Bool remove(component_id componentId) noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            return mComponentSignature.remove(componentId);
        }
        constexpr natl::Bool has(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return false;
            }
            return mComponentSignature.has(componentId);
        }
        constexpr natl::Option<natl::Size> getIndex(component_id componentId) const noexcept {
            if (componentId == InvalidComponentId<component_id>) {
                return natl::OptionEmpty {};
            }
            return mComponentSignature.getIndex(componentId);
        }
        constexpr void commit() noexcept { mHash = mComponentSignature.hash(); }
    };
    // IsComponentSignature
    template<typename ComponentSignature>
    concept IsComponentSignatureC = requires(ComponentSignature componentSignature, ComponentSignature other) {
        typename ComponentSignature::component_id;
        typename ComponentSignature::component_id_value_type;
        { ComponentSignature::bitSize } -> natl::IsConvertibleC<natl::Size>;
        { componentSignature.hash() } -> natl::IsSameC<natl::Size>;
        { componentSignature == other } -> natl::IsSameC<natl::Bool>;
        { componentSignature.count() } -> natl::IsSameC<natl::Size>;
        {
            componentSignature.add(natl::declval<typename ComponentSignature::component_id>())
        } -> natl::IsSameC<natl::Bool>;
        {
            componentSignature.remove(natl::declval<typename ComponentSignature::component_id>())
        } -> natl::IsSameC<natl::Bool>;
        {
            componentSignature.has(natl::declval<typename ComponentSignature::component_id>())
        } -> natl::IsSameC<natl::Bool>;
        {
            componentSignature.getIndex(natl::declval<typename ComponentSignature::component_id>())
        } -> natl::IsSameC<natl::Option<natl::Size>>;
        { componentSignature.commit() };
    };
    template<typename ComponentSignature>
    constexpr inline natl::Bool IsComponentSignature = IsComponentSignatureC<ComponentSignature>;
    template<typename ComponentSignature>
    struct IsComponentSignatureV : natl::BoolConstant<IsComponentSignatureC<ComponentSignature>> {};
    // StandardQueryCategory
    enum struct StandardQueryCategory {
        noRestriction, // all entities
        hasWhitelist,  // has at least one read, write, or with
        blacklist,     // has at least one without, and only option(s) and/or without(s)
    };
    template<typename... ComponentQueries>
    StandardQueryCategory getStandardQueryCategory(
        const ComponentsIgnoreMask<ComponentQueries...>& ignoreMask) noexcept {
        if constexpr (sizeof...(ComponentQueries) == 0) {
            return StandardQueryCategory::noRestriction;
        }

        natl::Bool result;
        result = natl::indexForAll(
            [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                              || IsWithComponentC<ComponentQuery> || IsWithoutComponentC<ComponentQuery>) {
                    return ignoreMask[vI];
                } else { // OptionComponent
                    return true;
                }
            },
            natl::TypePack<ComponentQueries...>());
        if (result) {
            return StandardQueryCategory::noRestriction;
        }

        result = natl::indexForAny(
            [&]<natl::Size vI, typename ComponentQuery>() -> natl::Bool {
                if constexpr (IsReadComponentC<ComponentQuery> || IsWriteComponentC<ComponentQuery>
                              || IsWithComponentC<ComponentQuery>) {
                    return !ignoreMask[vI];
                } else {
                    return false;
                }
            },
            natl::TypePack<ComponentQueries...>());
        if (result) {
            return StandardQueryCategory::hasWhitelist;
        }

        return StandardQueryCategory::blacklist;
    }
} // namespace euclase
