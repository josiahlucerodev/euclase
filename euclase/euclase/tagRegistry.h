#pragma once

// natl
#include <natl/util/basicTypes.h>
#include <natl/util/limits.h>
#include <natl/util/typeTraits.h>
//@export
namespace euclase {
    template<typename T> struct Tag {
        using component_type = T;
    };
    template<typename T> struct IsTagV : natl::FalseType {};
    template<typename T> struct IsTagV<Tag<T>> : natl::TrueType {};
    template<typename T>
    concept IsTagC = IsTagV<T>::value;
    template<typename T> inline constexpr natl::Bool IsTag = IsTagC<T>;
    template<typename Id = natl::ui16, typename KeyTag = struct DefaultTagKey, Id vMaxId = natl::Limits<Id>::max()>
        requires(natl::IsBuiltInUnsignedIntegerC<Id> && !natl::SameAs<Id, natl::Bool> && vMaxId > 0)
    struct GlobalTagRegistry {
        using tag_id = Id;
        using key_tag = KeyTag;
        static constexpr tag_id maxId = vMaxId;

    private:
        inline static tag_id mLastId = 0;
        template<typename Key> inline static tag_id mId = 0;
        static tag_id allocate() noexcept {
            if (mLastId == maxId) {
                return 0;
            }
            return ++mLastId;
        }

    public:
        template<typename Key> static tag_id find() noexcept {
            return mId<Key>;
        }
        template<typename Key> static tag_id getOrAdd() noexcept {
            if (mId<Key> == 0) {
                mId<Key> = allocate();
            }
            return mId<Key>;
        }
        static tag_id size() noexcept {
            return mLastId;
        }
    };
    template<typename Registry, typename KeyTag = struct ComponentTagKey> struct ComponentTagRegistry {
        using tag_id = typename Registry::component_id::value_type;
        using key_tag = KeyTag;

    private:
        template<typename Key> struct RegistryKey {};
        inline static Registry mRegistry {};
        template<typename Key> inline static tag_id mId = 0;

    public:
        template<typename Key> static tag_id find() noexcept {
            return mId<Key>;
        }
        template<typename Key> static tag_id getOrAdd() noexcept {
            if (mId<Key> != 0) {
                return mId<Key>;
            }
            auto found = mRegistry.template get<RegistryKey<Key>>();
            if (!found.hasValue() && mRegistry.size() >= natl::Limits<tag_id>::max()) {
                return 0;
            }
            mId<Key> = found.hasValue() ? found.value().componentId().value()
                                        : mRegistry.template add<RegistryKey<Key>>().componentId().value();
            return mId<Key>;
        }
    };
    template<typename Registry>
    concept IsTagRegistryC = requires {
        typename Registry::tag_id;
        requires(natl::IsBuiltInUnsignedIntegerC<typename Registry::tag_id>);
        requires(!natl::SameAs<typename Registry::tag_id, natl::Bool>);
        { Registry::template find<int>() } noexcept -> natl::SameAs<typename Registry::tag_id>;
        { Registry::template getOrAdd<int>() } noexcept -> natl::SameAs<typename Registry::tag_id>;
    };
}
