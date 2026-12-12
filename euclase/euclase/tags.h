#pragma once

// natl
#include <natl/container/bitArray.h>
#include <natl/util/basicTypes.h>
#include <natl/util/typeTraits.h>

// own
#include "idTags.h"
//@export
namespace euclase {
    template<natl::Size vBitSize = 256,
        typename Registry = GlobalTagRegistry<natl::ui32, struct DefaultBitmapTagKey, vBitSize>>
        requires(IsTagRegistryC<Registry> && vBitSize > 0)
    class BitmapTags {
    public:
        using tag_registry = Registry;
        using tag_id = typename Registry::tag_id;
        using bits_type = natl::BitArrayBase<natl::ui64, vBitSize>;
        constexpr static natl::Size capacity = vBitSize;
        constexpr static natl::Bool supportsQueryMasks = requires(const bits_type& a, const bits_type& b) {
            { (a & b) == b } -> natl::ConvertibleTo<natl::Bool>;
        } || requires(bits_type& a, const bits_type& b) {
            a &= b;
            { a == b } -> natl::ConvertibleTo<natl::Bool>;
        };
        struct QueryMask {
            bits_type required {};
            bits_type excluded {};
            natl::Bool hasRequired = false;
            natl::Bool hasExcluded = false;
            natl::Bool impossible = false;
            void require(tag_id id) noexcept {
                if (!BitmapTags::validId(id)) {
                    impossible = true;
                    return;
                }
                required.set(id - 1, true);
                hasRequired = true;
            }
            void exclude(tag_id id) noexcept {
                if (!BitmapTags::validId(id)) {
                    return;
                }
                excluded.set(id - 1, true);
                hasExcluded = true;
            }
        };
        using query_mask = QueryMask;

    private:
        bits_type mBits {};

    public:
        BitmapTags() noexcept = default;
        BitmapTags(const BitmapTags&) = default;
        BitmapTags& operator=(const BitmapTags&) = default;
        BitmapTags(BitmapTags&& other) noexcept : mBits(other.mBits) { other.mBits = bits_type {}; }
        BitmapTags& operator=(BitmapTags&& other) noexcept {
            if (this != &other) {
                mBits = other.mBits;
                other.mBits = bits_type {};
            }
            return *this;
        }
        constexpr static natl::Bool validId(tag_id id) noexcept { return id != 0 && id <= capacity; }
        template<typename T>
            requires(IsTagC<T>)
        static tag_id findId() noexcept {
            return Registry::template find<typename T::component_type>();
        }
        template<typename T>
            requires(IsTagC<T>)
        static tag_id getOrAddId() noexcept {
            return Registry::template getOrAdd<typename T::component_type>();
        }
        natl::Size size() const noexcept { return mBits.count(); }
        natl::Bool empty() const noexcept { return size() == 0; }
        natl::Bool containsId(tag_id id) const noexcept { return validId(id) && mBits.test(id - 1); }
        natl::Bool addId(tag_id id) noexcept {
            if (!validId(id) || mBits.test(id - 1)) {
                return false;
            }
            mBits.set(id - 1, true);
            return true;
        }
        natl::Bool removeId(tag_id id) noexcept {
            if (!containsId(id)) {
                return false;
            }
            mBits.set(id - 1, false);
            return true;
        }
        template<typename T>
            requires(IsTagC<T>)
        natl::Bool contains() const noexcept {
            return containsId(findId<T>());
        }
        template<typename T>
            requires(IsTagC<T>)
        natl::Bool add() noexcept {
            return addId(getOrAddId<T>());
        }
        template<typename T>
            requires(IsTagC<T>)
        natl::Bool remove() noexcept {
            return removeId(findId<T>());
        }
        natl::Bool matches(const query_mask& mask) const noexcept {
            if (mask.impossible) {
                return false;
            }
            if constexpr (requires(const bits_type& a, const bits_type& b) {
                              { (a & b) == b } -> natl::ConvertibleTo<natl::Bool>;
                          }) {
                return (!mask.hasRequired || (mBits & mask.required) == mask.required)
                    && (!mask.hasExcluded || (mBits & mask.excluded) == bits_type {});
            } else if constexpr (requires(bits_type& a, const bits_type& b) {
                                     a &= b;
                                     { a == b } -> natl::ConvertibleTo<natl::Bool>;
                                 }) {
                if (mask.hasRequired) {
                    auto intersection = mBits;
                    intersection &= mask.required;
                    if (!(intersection == mask.required)) {
                        return false;
                    }
                }
                if (mask.hasExcluded) {
                    auto intersection = mBits;
                    intersection &= mask.excluded;
                    if (!(intersection == bits_type {})) {
                        return false;
                    }
                }
                return true;
            } else {
                for (natl::Size i = 0; i < capacity; ++i) {
                    if (mask.required.test(i) && !mBits.test(i)) {
                        return false;
                    }
                    if (mask.excluded.test(i) && mBits.test(i)) {
                        return false;
                    }
                }
                return true;
            }
        }
        void unite(const BitmapTags& other) noexcept {
            if (this == &other) {
                return;
            }
            if constexpr (requires(bits_type& a, const bits_type& b) { a |= b; }) {
                mBits |= other.mBits;
            } else {
                for (natl::Size i = 0; i < capacity; ++i) {
                    if (other.mBits.test(i)) {
                        mBits.set(i, true);
                    }
                }
            }
        }
    };
} // namespace euclase
