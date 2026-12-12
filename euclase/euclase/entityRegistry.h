#pragma once

//natl
#include <natl/container/dynArray.h>
#include <natl/container/smallDynArray.h>
#include <natl/util/allocator.h>
#include <natl/util/limits.h>

//own
#include "entity.h"
//@export
namespace euclase {
    template<typename EntityRegistry>
    concept IsEntityRegistryC = requires(EntityRegistry& entityRegistry) {
        typename EntityRegistry::entity_id;
        { EntityRegistry() };
        { entityRegistry.create() } -> natl::SameAs<typename EntityRegistry::entity_id>;
        { entityRegistry.destroy(natl::declval<typename EntityRegistry::entity_id>()) };
        { entityRegistry.size() } -> natl::SameAs<natl::Size>;
        { entityRegistry.clear() };
        { entityRegistry.reserve(natl::declval<natl::Size>()) };
    } && IsEntityIdC<typename EntityRegistry::entity_id>;

    template<typename EntityRegistry> constexpr inline natl::Bool IsEntityRegistry = IsEntityRegistryC<EntityRegistry>;
    template<typename EntityRegistry>
    struct IsEntityRegistryV : natl::BoolConstant<IsEntityRegistryC<EntityRegistry>> {};
    template<typename EntityId, natl::Size vSmallBuffer = 64, typename Alloc = natl::DefaultAllocator>
        requires(IsEntityIdC<EntityId> && natl::IsAllocatorC<Alloc>)
    struct SmallRecyclingEntityRegistry {
    public:
        using entity_id = EntityId;
        constexpr static inline natl::Size smallBuffer = vSmallBuffer;
        using alloc = Alloc;

    private:
        entity_id mNextEntityId;
        natl::SmallDynArray<entity_id, smallBuffer, alloc> mRecycledEntities;
        natl::DynArray<natl::ui8, alloc> mAlive {0};

    public:
        SmallRecyclingEntityRegistry() noexcept : mNextEntityId(0) {}
        entity_id create() noexcept {
            if (!mRecycledEntities.isEmpty()) {
                entity_id id = mRecycledEntities.back();
                mRecycledEntities.popBack();
                mAlive[id.value()] = 1;
                return id;
            }
            if (mNextEntityId.value() == natl::Limits<typename entity_id::value_type>::max()) {
                return InvalidEntityId<entity_id>;
            }
            ++mNextEntityId.value();
            mAlive.pushBack(1);
            return mNextEntityId;
        }
        natl::Bool contains(entity_id id) const noexcept {
            return id.value() < mAlive.size() && mAlive[id.value()] != 0;
        }
        natl::Bool destroy(entity_id id) noexcept {
            if (!contains(id)) {
                return false;
            }
            mAlive[id.value()] = 0;
            mRecycledEntities.pushBack(id);
            return true;
        }
        natl::Size size() const noexcept { return mNextEntityId.value() - mRecycledEntities.size(); }
        template<typename F> void forEachLive(F&& f) const noexcept {
            for (natl::Size i = 1; i < mAlive.size(); ++i) {
                if (mAlive[i] && !f(entity_id(static_cast<typename entity_id::value_type>(i)))) {
                    break;
                }
            }
        }
        void clear() noexcept {
            mNextEntityId = entity_id(0);
            mRecycledEntities.clear();
            mAlive.clear();
            mAlive.pushBack(0);
        }
        void reserve(natl::Size n) noexcept { mAlive.reserve(n + 1); }
    };
    static_assert(IsEntityRegistryC<SmallRecyclingEntityRegistry<EntityId16>>);
}
