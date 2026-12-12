#pragma once

// natl
#include <natl/util/strongType.h>
#include <natl/util/hash.h>
//@export
namespace euclase {
    namespace impl {
        template<typename DataType, typename IdTag> struct IdBase {
        public:
            using self_type = IdBase;
            using tag_type = IdTag;
            using value_type = DataType;
            value_type mData;
            constexpr static self_type invalid() noexcept { return self_type(0); }

        public:
            // constructor
            constexpr IdBase() noexcept = default;
            explicit constexpr IdBase(const value_type& valueIn) noexcept : mData(valueIn) {};

            // destructor
            constexpr ~IdBase() noexcept = default;
            // element access
            constexpr value_type& value() & noexcept { return mData; }
            constexpr const value_type& value() const& noexcept { return mData; }
            constexpr value_type&& value() && noexcept { return natl::move(mData); }
            constexpr const value_type&& value() const&& noexcept { return natl::move(mData); }
            // convert
            explicit constexpr operator value_type&() & noexcept { return mData; }
            explicit constexpr operator const value_type&() const& noexcept { return mData; }
            explicit constexpr operator value_type&&() && noexcept { return natl::move(mData); }
            explicit constexpr operator const value_type&&() const&& noexcept { return natl::move(mData); }
            // modifiers
            constexpr void setValue(const value_type& valueIn) noexcept { mData = valueIn; }
            constexpr void setValue(value_type&& valueIn) noexcept { mData = natl::move(valueIn); }
            // compare
            constexpr natl::Bool operator==(const self_type& rhs) const noexcept { return value() == rhs.value(); }
            constexpr natl::Bool operator!=(const self_type& rhs) const noexcept { return value() != rhs.value(); }
            constexpr natl::Bool operator<(const self_type& rhs) const noexcept { return value() < rhs.value(); }
            constexpr natl::Bool operator<=(const self_type& rhs) const noexcept { return value() <= rhs.value(); }
            constexpr natl::Bool operator>(const self_type& rhs) const noexcept { return value() > rhs.value(); }
            constexpr natl::Bool operator>=(const self_type& rhs) const noexcept { return value() >= rhs.value(); }
            constexpr natl::CompareThreeWayResult<value_type> operator<=>(const self_type& rhs) const noexcept {
                return value() <=> rhs.value();
            }
            template<typename Hasher>
                requires(natl::IsHasherC<Hasher>)
            constexpr void hashAppend(Hasher& hasher) const noexcept {
                hasher.hashAppend(value());
            }
        };
    } // namespace impl

    using EntityId8 = impl::IdBase<natl::ui8, struct EntityId8Tag>;
    using EntityId16 = impl::IdBase<natl::ui16, struct EntityId16Tag>;
    using EntityId32 = impl::IdBase<natl::ui32, struct EntityId32Tag>;
    using EntityId64 = impl::IdBase<natl::ui64, struct EntityId64Tag>;

    template<typename EntityId>
    concept IsEntityIdC = natl::SameAs<EntityId, EntityId8> || natl::SameAs<EntityId, EntityId16>
                       || natl::SameAs<EntityId, EntityId32> || natl::SameAs<EntityId, EntityId64>;
    template<typename EntityId> constexpr inline natl::Bool IsEntityId = IsEntityIdC<EntityId>;
    template<typename EntityId> struct IsEntityId : natl::BoolConstant<IsEntityIdC<EntityId>> {};
    template<typename EntityId>
        requires(IsEntityIdC<EntityId>)
    constexpr inline static EntityId InvalidEntityId = EntityId::invalid();
} // namespace euclase
