#pragma once

// natl
#include <natl/container/smallDynArray.h>
#include <natl/util/basicTypes.h>
#include <natl/util/utility.h>

// own
#include "tagRegistry.h"
//@export
namespace euclase {
    template<typename Registry = GlobalTagRegistry<>, natl::Size vInlineCount = 4>
        requires(IsTagRegistryC<Registry> && vInlineCount > 0)
    class IdTags {
    public:
        using tag_registry = Registry;
        using tag_id = typename Registry::tag_id;

    private:
        natl::SmallDynArray<tag_id, vInlineCount> mIds;
        natl::Size lower(tag_id id) const noexcept {
            natl::Size first = 0, last = mIds.size();
            while (first < last) {
                const auto mid = first + (last - first) / 2;
                if (mIds[mid] < id) {
                    first = mid + 1;
                } else {
                    last = mid;
                }
            }
            return first;
        }

    public:
        IdTags() noexcept = default;
        IdTags(const IdTags&) = default;
        IdTags& operator=(const IdTags&) = default;
        IdTags(IdTags&& other) noexcept : mIds(natl::move(other.mIds)) { other.mIds.clear(); }
        IdTags& operator=(IdTags&& other) noexcept {
            if (this != &other) {
                mIds = natl::move(other.mIds);
                other.mIds.clear();
            }
            return *this;
        }
        static constexpr natl::Bool validId(tag_id id) noexcept { return id != 0; }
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
        natl::Size size() const noexcept { return mIds.size(); }
        natl::Bool empty() const noexcept { return mIds.size() == 0; }
        natl::Bool containsId(tag_id id) const noexcept {
            if (!validId(id)) {
                return false;
            }
            const auto pos = lower(id);
            return pos < size() && mIds[pos] == id;
        }
        natl::Bool addId(tag_id id) noexcept {
            if (!validId(id)) {
                return false;
            }
            const auto pos = lower(id);
            const auto count = size();
            if (pos < count && mIds[pos] == id) {
                return false;
            }
            mIds.pushBack(id);
            for (auto i = count; i > pos; --i) {
                mIds[i] = mIds[i - 1];
            }
            mIds[pos] = id;
            return true;
        }
        natl::Bool removeId(tag_id id) noexcept {
            if (!validId(id)) {
                return false;
            }
            const auto pos = lower(id);
            const auto count = size();
            if (pos == count || mIds[pos] != id) {
                return false;
            }
            for (auto i = pos + 1; i < count; ++i) {
                mIds[i - 1] = mIds[i];
            }
            mIds.popBack();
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
        void unite(const IdTags& other) noexcept {
            if (this == &other) {
                return;
            }
            if (other.empty()) {
                return;
            }
            if (empty()) {
                for (natl::Size i = 0; i < other.size(); ++i) {
                    mIds.pushBack(other.mIds[i]);
                }
                return;
            }
            natl::Size a = 0, b = 0, extra = 0;
            const auto count = size(), otherCount = other.size();
            while (a < count && b < otherCount) {
                if (mIds[a] < other.mIds[b]) {
                    ++a;
                } else if (other.mIds[b] < mIds[a]) {
                    ++b;
                    ++extra;
                } else {
                    ++a;
                    ++b;
                }
            }
            extra += otherCount - b;
            if (extra == 0) {
                return;
            }
            mIds.resize(count + extra);
            a = count;
            b = otherCount;
            auto out = count + extra;
            while (b != 0) {
                if (a != 0 && other.mIds[b - 1] < mIds[a - 1]) {
                    mIds[--out] = mIds[--a];
                } else if (a != 0 && mIds[a - 1] == other.mIds[b - 1]) {
                    mIds[--out] = mIds[--a];
                    --b;
                } else {
                    mIds[--out] = other.mIds[--b];
                }
            }
        }
    };
    using Tags = IdTags<>;
}
