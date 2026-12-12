#pragma once

// natl
#include <natl/container/bitArray.h>
#include <natl/container/flatHashMap.h>
#include <natl/container/persistentHashMap.h>
#include <natl/container/smallDynArray.h>
#include <natl/util/assert.h>
#include <natl/util/limits.h>
#include <natl/util/strongType.h>
#include <natl/util/typeInfo.h>
#include <natl/util/typeTraits.h>

// own
#include "component.h"
#include "entity.h"
//@export
namespace euclase {
    // Component Registry //

    // IsComponentRegistry
    template<typename ComponentRegistry>
    concept IsComponentRegistryC =
        requires(ComponentRegistry& componentRegistry) {
            typename ComponentRegistry::component_id;
            typename ComponentRegistry::component_info;
            { ComponentRegistry() };
            {
                componentRegistry.template add<natl::i64>()
            } -> natl::SameAs<typename ComponentRegistry::component_info&>;
            {
                componentRegistry.template get<natl::i64>()
            } -> natl::SameAs<natl::OptionPtr<typename ComponentRegistry::component_info>>;
            { componentRegistry.template has<natl::i64>() } -> natl::SameAs<natl::Bool>;
            { componentRegistry.size() } -> natl::SameAs<natl::Size>;
        } && IsComponentIdC<typename ComponentRegistry::component_id>
        && IsComponentInfoC<typename ComponentRegistry::component_info>;

    template<typename ComponentRegistry>
    constexpr inline natl::Bool IsComponentRegistry = IsComponentRegistryC<ComponentRegistry>;
    template<typename ComponentRegistry>
    struct IsComponentRegistryV : natl::BoolConstant<IsComponentRegistryC<ComponentRegistry>> {};
    // IsMultiEcsComponentRegistry
    template<typename ComponentRegistry>
    concept IsMultiEcsComponentRegistryC =
        IsComponentRegistryC<ComponentRegistry> && IsIdAndEcsComponentInfoC<typename ComponentRegistry::component_info>;

    template<typename ComponentRegistry>
    constexpr inline natl::Bool IsMultiEcsComponentRegistry = IsMultiEcsComponentRegistryC<ComponentRegistry>;
    template<typename ComponentRegistry>
    struct IsMultiEcsComponentRegistryV : natl::BoolConstant<IsMultiEcsComponentRegistryC<ComponentRegistry>> {};
    template<typename... ComponentObjects>
    consteval ComponentsIgnoreMask<ComponentObjects...> getEmptyIgnoreMask() noexcept {
        ComponentsIgnoreMask<ComponentObjects...> ignoreMask;
        ignoreMask.fill(false);
        return ignoreMask;
    }
    template<typename ComponentInfo, typename ComponentId, typename... ComponentObjects>
    constexpr ComponentIds<ComponentId, ComponentObjects...> componentInfosToIds(
        ComponentInfos<ComponentInfo, ComponentObjects...>& componentInfos) noexcept {
        ComponentIds<ComponentId, ComponentObjects...> componentIds;
        for (natl::Size i = 0; i < componentInfos.size(); i++) {
            componentIds[i] = componentInfos[i].mComponentId;
        }
        return componentIds;
    }
#define EUCLASE_UNQIUE_TAG decltype([]{}())
    // Global type identities are retained, but registration and routing are instance-local.
    // A type registered in one world must still be registered in every other world.
    template<typename ComponentId, typename Tag, natl::Bool Multi>
        requires(IsComponentIdC<ComponentId>)
    struct GlobalRegistryBase {
        using tag_type = Tag;
        using component_id = ComponentId;
        using component_info =
            natl::Conditional<Multi, IdAndEcsComponentInfo<ComponentId>, IdComponentInfo<ComponentId>>;

    private:
        using value_type = typename component_id::value_type;
        natl::PersistentHashMap<value_type, component_info> mRegistered;
        static component_id nextId() noexcept {
            static value_type next = 0;
            if (next == natl::Limits<value_type>::max()) {
                natl::terminate();
            }
            return component_id(++next);
        }
        template<typename C> static component_id& slot() noexcept {
            static component_id id = InvalidComponentId<component_id>;
            return id;
        }

    public:
        template<typename C> component_info& add() noexcept {
            auto& id = slot<C>();
            if (id == InvalidComponentId<component_id>) {
                id = nextId();
            }
            component_info info {};
            info.componentId() = id;
            if constexpr (Multi) {
                info.mEcsIndex = 0;
            }
            return mRegistered.insert(id.value(), info).iter().deref().value();
        }
        template<typename C> natl::OptionPtr<component_info> get() noexcept {
            auto it = mRegistered.find(slot<C>().value());
            if (!it.hasValue()) {
                return nullptr;
            }
            return &it.value().value();
        }
        template<typename C> natl::Bool has() noexcept { return get<C>().hasValue(); }
        natl::Size size() noexcept { return mRegistered.size(); }
    };
    template<typename ComponentId, typename Tag = EUCLASE_UNQIUE_TAG>
    struct GlobalComponentRegistry : GlobalRegistryBase<ComponentId, Tag, false> {};
    static_assert(IsComponentRegistryC<GlobalComponentRegistry<ComponentId16>>);
    template<typename ComponentId, typename Tag = EUCLASE_UNQIUE_TAG>
    struct GlobalMultiEcsComponentRegistry : GlobalRegistryBase<ComponentId, Tag, true> {};
    static_assert(IsMultiEcsComponentRegistryC<GlobalMultiEcsComponentRegistry<ComponentId16>>);
    template<typename ComponentId>
        requires(IsComponentIdC<ComponentId>)
    struct HashMapInstanceComponentRegistry {
    public:
        using component_id = ComponentId;
        using component_info = IdComponentInfo<ComponentId>;

    private:
        struct NoopUi64Hash {
            constexpr static natl::ui64 hash(const natl::ui64 value) { return value; }
        };

    private:
        component_id nextComponentId;
        natl::FlatHashMap<natl::ui64, component_info, NoopUi64Hash> componentIdMap;

    public:
        HashMapInstanceComponentRegistry() noexcept : nextComponentId(1), componentIdMap() {}
        template<typename C>
            requires(IsComponentC<C>)
        component_info& add() noexcept {
            component_id componentId = nextComponentId;
            component_info& componentInfo =
                componentIdMap.insert(getComponentTypeHash<natl::Decay<C>>(), component_info(componentId))
                    .iter()
                    ->value();
            nextComponentId.value()++;
            return componentInfo;
        }
        template<typename C>
            requires(IsComponentC<C>)
        natl::OptionPtr<component_info> get() noexcept {
            auto keyValueOption = componentIdMap.find(getComponentTypeHash<natl::Decay<C>>());
            if (!keyValueOption.hasValue()) {
                return natl::OptionEmpty {};
            }
            return &keyValueOption.value().value();
        }
        template<typename C>
            requires(IsComponentC<C>)
        natl::Bool has() noexcept {
            return get<C>().hasValue();
        }
        natl::Size size() noexcept { return componentIdMap.size(); }
    };
    static_assert(IsComponentRegistryC<HashMapInstanceComponentRegistry<ComponentId16>>);
    template<natl::Size bufferSize, typename ComponentId>
        requires(IsComponentIdC<ComponentId>)
    struct ArrayInstanceComponentRegistry {
    public:
        using component_id = ComponentId;
        using component_info = IdComponentInfo<ComponentId>;

    private:
        struct ComponentEntry {
            natl::ui64 mTypeHash;
            component_info mComponentInfo;
        };

    private:
        component_id nextComponentId;
        natl::SmallDynArray<ComponentEntry, bufferSize> components;

    public:
        constexpr ArrayInstanceComponentRegistry() noexcept : nextComponentId(1), components() {}
        template<typename C>
            requires(IsComponentC<C>)
        constexpr component_info& add() noexcept {
            const component_id componentId = nextComponentId;
            components.resize(nextComponentId.value());
            ComponentEntry& entry = components[nextComponentId.value() - 1];
            entry = ComponentEntry {getComponentTypeHash<natl::Decay<C>>(), component_info {componentId}};
            nextComponentId.value()++;
            return entry.mComponentInfo;
        }
        template<typename C>
            requires(IsComponentC<C>)
        constexpr natl::OptionPtr<component_info> get() noexcept {
            const natl::ui64 typeHash = getComponentTypeHash<natl::Decay<C>>();
            const natl::Size numberOfComponents = nextComponentId.value() - 1;

            for (natl::Size i = 0; i < numberOfComponents; ++i) {
                if (components[i].mTypeHash == typeHash) {
                    return &components[i].mComponentInfo;
                }
            }

            return natl::OptionEmpty {};
        }
        template<typename C>
            requires(IsComponentC<C>)
        constexpr natl::Bool has() noexcept {
            return get<C>().hasValue();
        }
        natl::Size size() noexcept { return components.size(); }
    };
    static_assert(IsComponentRegistryC<ArrayInstanceComponentRegistry<64, ComponentId16>>);
} // namespace euclase
