#pragma once

//natl
#include <natl/container/functional.h>
#include <natl/container/smallDynArray.h>

//own
#include "entity.h"
//@export
namespace euclase {
    namespace impl {
        template<template<typename> typename DynArrayType, typename EntityId, typename Alloc = natl::DefaultAllocator>
            requires(IsEntityIdC<EntityId> && natl::IsAllocatorC<Alloc>)
        struct GroupCommandBase {
        public:
            using alloc = Alloc;
            using entity_id = EntityId;
            using command_func = natl::Function<void(entity_id), 32, alloc>;

        private:
            command_func commandFunc;
            DynArrayType<entity_id> entities;

        public:
            template<typename Functor>
                requires(natl::HasFunctionSignature<Functor, void, entity_id>)
            GroupCommandBase(Functor&& func) noexcept : commandFunc(natl::forward<Functor>(func)) {}
            void add(entity_id entityId) noexcept { entities.pushBack(entityId); }
            void operator()() noexcept { flush(); }
            void flush() noexcept {
                for (entity_id entityId : entities) {
                    commandFunc(entityId);
                }
                entities.clear();
            }
        };
    }
    template<typename EntityId, typename Alloc = natl::DefaultAllocator>
        requires(IsEntityIdC<EntityId> && natl::IsAllocatorC<Alloc>)
    struct GroupCommand : impl::GroupCommandBase<natl::DynArrayUnboundTypeT<Alloc>::template type, EntityId, Alloc> {
        using base_type = impl::GroupCommandBase<natl::DynArrayUnboundTypeT<Alloc>::template type, EntityId, Alloc>;
        using base_type::base_type;
    };
    template<typename EntityId, natl::Size vSmallBufferSize, typename Alloc = natl::DefaultAllocator>
        requires(IsEntityIdC<EntityId> && natl::IsAllocatorC<Alloc>)
    struct SmallGroupCommand
        : impl::GroupCommandBase<natl::SmallDynArrayUnboundTypeT<vSmallBufferSize, Alloc>::template type, EntityId,
              Alloc> {
        constexpr static natl::Size smallBufferSize = vSmallBufferSize;
        using base_type =
            impl::GroupCommandBase<natl::SmallDynArrayUnboundTypeT<vSmallBufferSize, Alloc>::template type, EntityId,
                Alloc>;
        using base_type::base_type;
    };
    template<natl::Size vSmallBufferSize, typename Alloc = natl::DefaultAllocator>
        requires(natl::IsAllocatorC<Alloc>)
    struct CommandBuffer {
    public:
        using alloc = Alloc;
        constexpr static natl::Size smallBufferSize = vSmallBufferSize;
        using command_func = natl::Function<void(), 32, alloc>;

    private:
        natl::SmallDynArray<command_func, vSmallBufferSize, alloc> commands;

    public:
        template<typename Functor>
            requires(natl::HasFunctionSignature<Functor, void>)
        void addCommand(Functor&& func) noexcept {
            commands.pushBack(command_func(natl::forward<Functor>(func)));
        }
        void flush() noexcept {
            for (command_func& command : commands) {
                command.invoke();
            }
            commands.clear();
        }
    };
}
