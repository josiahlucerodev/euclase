#pragma once

// natl
#include <natl/util/dataMovement.h>
#include <natl/util/option.h>

// own
#include "ecs.h"
//@export
namespace euclase {
    enum struct OperationsCacheFlags : natl::ui32 {
        none = 0,
        add = 1u << 0,
        set = 1u << 1,
        replace = 1u << 2,
        remove = 1u << 3,
        get = 1u << 4,
        getOrAdd = 1u << 5,
        has = 1u << 6,
        take = 1u << 7,
        update = 1u << 8,
        updateOrAdd = 1u << 9,
        updateOrSet = 1u << 10,
        swap = 1u << 11,
        swapExisting = 1u << 12,
        swapEnsure = 1u << 13,
        moveAdd = 1u << 14,
        moveReplace = 1u << 15,
        moveSet = 1u << 16,
        moveOrAdd = 1u << 17,
        moveOrReplace = 1u << 18,
        moveOrSet = 1u << 19,
        cloneAdd = 1u << 20,
        cloneReplace = 1u << 21,
        cloneSet = 1u << 22,
        cloneOrAdd = 1u << 23,
        cloneOrReplace = 1u << 24,
        cloneOrSet = 1u << 25,
        all = (1u << 26) - 1u
    };
    constexpr OperationsCacheFlags operator|(OperationsCacheFlags lhs, OperationsCacheFlags rhs) noexcept {
        return static_cast<OperationsCacheFlags>(static_cast<natl::ui32>(lhs) | static_cast<natl::ui32>(rhs));
    }
    constexpr OperationsCacheFlags operator&(OperationsCacheFlags lhs, OperationsCacheFlags rhs) noexcept {
        return static_cast<OperationsCacheFlags>(static_cast<natl::ui32>(lhs) & static_cast<natl::ui32>(rhs));
    }
    constexpr OperationsCacheFlags operator~(OperationsCacheFlags flags) noexcept {
        return static_cast<OperationsCacheFlags>(
            static_cast<natl::ui32>(OperationsCacheFlags::all) & ~static_cast<natl::ui32>(flags));
    }
    constexpr OperationsCacheFlags& operator|=(OperationsCacheFlags& lhs, OperationsCacheFlags rhs) noexcept {
        lhs = lhs | rhs;
        return lhs;
    }
    constexpr OperationsCacheFlags& operator&=(OperationsCacheFlags& lhs, OperationsCacheFlags rhs) noexcept {
        lhs = lhs & rhs;
        return lhs;
    }
    constexpr natl::Bool hasOperationsCacheFlags(OperationsCacheFlags flags, OperationsCacheFlags required) noexcept {
        return (flags & required) == required;
    }
    namespace impl {
        template<OperationsCacheFlags vFlags, natl::Bool vRuntime> struct OperationsCacheSelection {
            constexpr OperationsCacheSelection(OperationsCacheFlags) noexcept {}
            constexpr OperationsCacheFlags flags() const noexcept { return vFlags; }
        };
        template<OperationsCacheFlags vFlags> struct OperationsCacheSelection<vFlags, true> {
        private:
            OperationsCacheFlags mFlags;

        public:
            constexpr OperationsCacheSelection(OperationsCacheFlags flags) noexcept : mFlags(flags & vFlags) {}
            constexpr OperationsCacheFlags flags() const noexcept { return mFlags; }
        };
        template<typename EcsType, typename ComponentOp, OperationsCacheFlags vFlag, natl::Bool vEnabled,
            natl::Bool vRuntime>
        struct OperationsCacheSlot {
            OperationsCacheSlot(EcsType&, OperationsCacheFlags) noexcept {}
        };
        template<typename EcsType, typename ComponentOp, OperationsCacheFlags vFlag>
        struct OperationsCacheSlot<EcsType, ComponentOp, vFlag, true, false> {
        private:
            using cache_type = typename EcsType::template apply_ops_cache<ComponentOp>;
            cache_type mCache;

        public:
            OperationsCacheSlot(EcsType& ecs, OperationsCacheFlags) noexcept
                : mCache(ecs.template makeApplyOpsCache<ComponentOp>()) {}
            cache_type& value() noexcept { return mCache; }
        };
        template<typename EcsType, typename ComponentOp, OperationsCacheFlags vFlag>
        struct OperationsCacheSlot<EcsType, ComponentOp, vFlag, true, true> {
        private:
            using cache_type = typename EcsType::template apply_ops_cache<ComponentOp>;
            natl::Option<cache_type> mCache;

        public:
            OperationsCacheSlot(EcsType& ecs, OperationsCacheFlags flags) noexcept {
                if (hasOperationsCacheFlags(flags, vFlag)) {
                    mCache.unsafeConstruct(ecs.template makeApplyOpsCache<ComponentOp>());
                }
            }
            cache_type& value() noexcept { return mCache.value(); }
        };
    } // namespace impl
    template<typename Component, typename EcsType, OperationsCacheFlags vFlags = OperationsCacheFlags::all,
        natl::Bool vRuntime = false>
        requires(IsComponentC<Component> && IsEcsC<EcsType>)
    struct OperationsCache {
    public:
        using component_type = Component;
        using ecs_type = EcsType;
        using entity_id = typename ecs_type::entity_id;
        using swap_result = natl::Tuple<natl::OptionPtr<Component>, natl::OptionPtr<Component>>;

    private:
        struct UpdateFunctor {
            void* mContext;
            void (*mInvoke)(void*, Component&) noexcept;
            void operator()(Component& component) const noexcept { mInvoke(mContext, component); }
        };
        using update_functor = UpdateFunctor;

        template<typename ComponentOp, OperationsCacheFlags vFlag>
        using cache_slot =
            impl::OperationsCacheSlot<ecs_type, ComponentOp, vFlag, hasOperationsCacheFlags(vFlags, vFlag), vRuntime>;
        template<typename Functor> static update_functor makeUpdateFunctor(Functor& functor) noexcept {
            return update_functor {natl::addressof(functor),
                [](void* context, Component& component) noexcept { (*static_cast<Functor*>(context))(component); }};
        }
        ecs_type& mEcs;
        [[no_unique_address]] impl::OperationsCacheSelection<vFlags, vRuntime> mSelection;
        [[no_unique_address]] cache_slot<AddComponent<Component>, OperationsCacheFlags::add> mAddCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<SetComponent<Component>, OperationsCacheFlags::set> mSetCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<ReplaceComponent<Component>, OperationsCacheFlags::replace> mReplaceCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<RemoveComponent<Component>, OperationsCacheFlags::remove> mRemoveCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<GetComponent<Component>, OperationsCacheFlags::get> mGetCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<GetOrAddComponent<Component>, OperationsCacheFlags::getOrAdd> mGetOrAddCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<HasComponent<Component>, OperationsCacheFlags::has> mHasCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<TakeComponent<Component>, OperationsCacheFlags::take> mTakeCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<UpdateComponent<Component, update_functor>, OperationsCacheFlags::update>
            mUpdateCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<UpdateOrAddComponent<Component, update_functor>,
            OperationsCacheFlags::updateOrAdd> mUpdateOrAddCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<UpdateOrSetComponent<Component, update_functor>,
            OperationsCacheFlags::updateOrSet> mUpdateOrSetCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<SwapComponent<Component, entity_id>, OperationsCacheFlags::swap> mSwapCache {
            mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<SwapExistingComponent<Component, entity_id>,
            OperationsCacheFlags::swapExisting> mSwapExistingCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<SwapEnsureComponent<Component, entity_id>, OperationsCacheFlags::swapEnsure>
            mSwapEnsureCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveAddComponent<Component, entity_id>, OperationsCacheFlags::moveAdd>
            mMoveAddCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveReplaceComponent<Component, entity_id>, OperationsCacheFlags::moveReplace>
            mMoveReplaceCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveSetComponent<Component, entity_id>, OperationsCacheFlags::moveSet>
            mMoveSetCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveOrAddComponent<Component, entity_id>, OperationsCacheFlags::moveOrAdd>
            mMoveOrAddCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveOrReplaceComponent<Component, entity_id>,
            OperationsCacheFlags::moveOrReplace> mMoveOrReplaceCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<MoveOrSetComponent<Component, entity_id>, OperationsCacheFlags::moveOrSet>
            mMoveOrSetCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneAddComponent<Component, entity_id>, OperationsCacheFlags::cloneAdd>
            mCloneAddCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneReplaceComponent<Component, entity_id>,
            OperationsCacheFlags::cloneReplace> mCloneReplaceCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneSetComponent<Component, entity_id>, OperationsCacheFlags::cloneSet>
            mCloneSetCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneOrAddComponent<Component, entity_id>, OperationsCacheFlags::cloneOrAdd>
            mCloneOrAddCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneOrReplaceComponent<Component, entity_id>,
            OperationsCacheFlags::cloneOrReplace> mCloneOrReplaceCache {mEcs, mSelection.flags()};
        [[no_unique_address]] cache_slot<CloneOrSetComponent<Component, entity_id>, OperationsCacheFlags::cloneOrSet>
            mCloneOrSetCache {mEcs, mSelection.flags()};

    public:
        explicit OperationsCache(ecs_type& ecs) noexcept
            requires(!vRuntime)
            : mEcs(ecs), mSelection(vFlags) {}
        OperationsCache(ecs_type& ecs, OperationsCacheFlags flags) noexcept
            requires(vRuntime)
            : mEcs(ecs), mSelection(flags) {}
        constexpr OperationsCacheFlags cacheFlags() const noexcept { return mSelection.flags(); }
        constexpr natl::Bool isCached(OperationsCacheFlags flags) const noexcept {
            return hasOperationsCacheFlags(cacheFlags(), flags);
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> add(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::add)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::add)) {
                        return mEcs.template addComponent<Component>(
                            entityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheAddComponent<Component>(
                    mAddCache.value(), entityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template addComponent<Component>(entityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> set(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::set)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::set)) {
                        return mEcs.template setComponent<Component>(
                            entityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheSetComponent<Component>(
                    mSetCache.value(), entityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template setComponent<Component>(entityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> replace(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::replace)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::replace)) {
                        return mEcs.template replaceComponent<Component>(
                            entityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheReplaceComponent<Component>(
                    mReplaceCache.value(), entityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template replaceComponent<Component>(
                    entityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        natl::Bool remove(entity_id entityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::remove)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::remove)) {
                        return mEcs.template removeComponent<Component>(entityId);
                    }
                }
                return mEcs.template cacheRemoveComponent<Component>(mRemoveCache.value(), entityId);
            } else {
                return mEcs.template removeComponent<Component>(entityId);
            }
        }
        natl::OptionPtr<Component> get(entity_id entityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::get)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::get)) {
                        return mEcs.template getComponent<Component>(entityId);
                    }
                }
                return mEcs.template cacheGetComponent<Component>(mGetCache.value(), entityId);
            } else {
                return mEcs.template getComponent<Component>(entityId);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> getOrAdd(entity_id entityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::getOrAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::getOrAdd)) {
                        return mEcs.template getOrAddComponent<Component>(
                            entityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheGetOrAddComponent<Component>(
                    mGetOrAddCache.value(), entityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template getOrAddComponent<Component>(
                    entityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        natl::Bool has(entity_id entityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::has)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::has)) {
                        return mEcs.template hasComponent<Component>(entityId);
                    }
                }
                return mEcs.template cacheHasComponent<Component>(mHasCache.value(), entityId);
            } else {
                return mEcs.template hasComponent<Component>(entityId);
            }
        }
        natl::Option<Component> take(entity_id entityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::take)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::take)) {
                        return mEcs.template takeComponent<Component>(entityId);
                    }
                }
                return mEcs.template cacheTakeComponent<Component>(mTakeCache.value(), entityId);
            } else {
                return mEcs.template takeComponent<Component>(entityId);
            }
        }
        template<typename Functor> natl::OptionPtr<Component> update(entity_id entityId, Functor functor) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::update)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::update)) {
                        return mEcs.template updateComponent<Component>(entityId, natl::move(functor));
                    }
                }
                return mEcs.template cacheUpdateComponent<Component>(
                    mUpdateCache.value(), entityId, makeUpdateFunctor(functor));
            } else {
                return mEcs.template updateComponent<Component>(entityId, natl::move(functor));
            }
        }
        template<typename Functor, typename... ConstructArgs>
        natl::OptionPtr<Component> updateOrAdd(
            entity_id entityId, Functor functor, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::updateOrAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::updateOrAdd)) {
                        return mEcs.template updateOrAddComponent<Component>(
                            entityId, natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheUpdateOrAddComponent<Component>(mUpdateOrAddCache.value(), entityId,
                    makeUpdateFunctor(functor), natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template updateOrAddComponent<Component>(
                    entityId, natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename Functor, typename... ConstructArgs>
        natl::OptionPtr<Component> updateOrSet(
            entity_id entityId, Functor functor, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::updateOrSet)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::updateOrSet)) {
                        return mEcs.template updateOrSetComponent<Component>(
                            entityId, natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheUpdateOrSetComponent<Component>(mUpdateOrSetCache.value(), entityId,
                    makeUpdateFunctor(functor), natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template updateOrSetComponent<Component>(
                    entityId, natl::move(functor), natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        swap_result swap(entity_id entityId, entity_id otherEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::swap)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::swap)) {
                        return mEcs.template swapComponent<Component>(entityId, otherEntityId);
                    }
                }
                return mEcs.template cacheSwapComponent<Component>(mSwapCache.value(), entityId, otherEntityId);
            } else {
                return mEcs.template swapComponent<Component>(entityId, otherEntityId);
            }
        }
        swap_result swapExisting(entity_id entityId, entity_id otherEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::swapExisting)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::swapExisting)) {
                        return mEcs.template swapExistingComponent<Component>(entityId, otherEntityId);
                    }
                }
                return mEcs.template cacheSwapExistingComponent<Component>(
                    mSwapExistingCache.value(), entityId, otherEntityId);
            } else {
                return mEcs.template swapExistingComponent<Component>(entityId, otherEntityId);
            }
        }
        template<typename... ConstructArgs>
        swap_result swapEnsure(entity_id entityId, entity_id otherEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::swapEnsure)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::swapEnsure)) {
                        return mEcs.template swapEnsureComponent<Component>(
                            entityId, otherEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheSwapEnsureComponent<Component>(
                    mSwapEnsureCache.value(), entityId, otherEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template swapEnsureComponent<Component>(
                    entityId, otherEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        natl::OptionPtr<Component> moveAdd(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveAdd)) {
                        return mEcs.template moveAddComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheMoveAddComponent<Component>(mMoveAddCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template moveAddComponent<Component>(entityId, srcEntityId);
            }
        }
        natl::OptionPtr<Component> moveReplace(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveReplace)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveReplace)) {
                        return mEcs.template moveReplaceComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheMoveReplaceComponent<Component>(
                    mMoveReplaceCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template moveReplaceComponent<Component>(entityId, srcEntityId);
            }
        }
        natl::OptionPtr<Component> moveSet(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveSet)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveSet)) {
                        return mEcs.template moveSetComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheMoveSetComponent<Component>(mMoveSetCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template moveSetComponent<Component>(entityId, srcEntityId);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> moveOrAdd(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveOrAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveOrAdd)) {
                        return mEcs.template moveOrAddComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheMoveOrAddComponent<Component>(
                    mMoveOrAddCache.value(), entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template moveOrAddComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> moveOrReplace(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveOrReplace)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveOrReplace)) {
                        return mEcs.template moveOrReplaceComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheMoveOrReplaceComponent<Component>(
                    mMoveOrReplaceCache.value(), entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template moveOrReplaceComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> moveOrSet(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::moveOrSet)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::moveOrSet)) {
                        return mEcs.template moveOrSetComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheMoveOrSetComponent<Component>(
                    mMoveOrSetCache.value(), entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template moveOrSetComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        natl::OptionPtr<Component> cloneAdd(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneAdd)) {
                        return mEcs.template cloneAddComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheCloneAddComponent<Component>(mCloneAddCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template cloneAddComponent<Component>(entityId, srcEntityId);
            }
        }
        natl::OptionPtr<Component> cloneReplace(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneReplace)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneReplace)) {
                        return mEcs.template cloneReplaceComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheCloneReplaceComponent<Component>(
                    mCloneReplaceCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template cloneReplaceComponent<Component>(entityId, srcEntityId);
            }
        }
        natl::OptionPtr<Component> cloneSet(entity_id entityId, entity_id srcEntityId) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneSet)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneSet)) {
                        return mEcs.template cloneSetComponent<Component>(entityId, srcEntityId);
                    }
                }
                return mEcs.template cacheCloneSetComponent<Component>(mCloneSetCache.value(), entityId, srcEntityId);
            } else {
                return mEcs.template cloneSetComponent<Component>(entityId, srcEntityId);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> cloneOrAdd(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneOrAdd)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneOrAdd)) {
                        return mEcs.template cloneOrAddComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheCloneOrAddComponent<Component>(
                    mCloneOrAddCache.value(), entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template cloneOrAddComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> cloneOrReplace(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneOrReplace)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneOrReplace)) {
                        return mEcs.template cloneOrReplaceComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheCloneOrReplaceComponent<Component>(mCloneOrReplaceCache.value(), entityId,
                    srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template cloneOrReplaceComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
        template<typename... ConstructArgs>
        natl::OptionPtr<Component> cloneOrSet(
            entity_id entityId, entity_id srcEntityId, ConstructArgs&&... constructArgs) noexcept {
            if constexpr (hasOperationsCacheFlags(vFlags, OperationsCacheFlags::cloneOrSet)) {
                if constexpr (vRuntime) {
                    if (!isCached(OperationsCacheFlags::cloneOrSet)) {
                        return mEcs.template cloneOrSetComponent<Component>(
                            entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
                    }
                }
                return mEcs.template cacheCloneOrSetComponent<Component>(
                    mCloneOrSetCache.value(), entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            } else {
                return mEcs.template cloneOrSetComponent<Component>(
                    entityId, srcEntityId, natl::forward<ConstructArgs>(constructArgs)...);
            }
        }
    };
    template<typename Component, typename EcsType>
        requires(IsComponentC<Component> && IsEcsC<EcsType>)
    using RuntimeOperationsCache = OperationsCache<Component, EcsType, OperationsCacheFlags::all, true>;
    template<typename Component, typename EcsType>
        requires(IsComponentC<Component> && IsEcsC<EcsType>)
    OperationsCache<Component, EcsType> operationsCache(EcsType& ecs) noexcept {
        return OperationsCache<Component, EcsType>(ecs);
    }
    template<typename Component, OperationsCacheFlags vFlags, typename EcsType>
        requires(IsComponentC<Component> && IsEcsC<EcsType>)
    OperationsCache<Component, EcsType, vFlags> operationsCache(EcsType& ecs) noexcept {
        return OperationsCache<Component, EcsType, vFlags>(ecs);
    }
    template<typename Component, typename EcsType>
        requires(IsComponentC<Component> && IsEcsC<EcsType>)
    RuntimeOperationsCache<Component, EcsType> operationsCache(EcsType& ecs, OperationsCacheFlags flags) noexcept {
        return RuntimeOperationsCache<Component, EcsType>(ecs, flags);
    }
} // namespace euclase
