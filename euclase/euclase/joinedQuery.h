#pragma once

// natl
#include <natl/container/dynArray.h>
#include <natl/util/tuple.h>
#include <natl/util/typePack.h>
#include <natl/util/typeTraits.h>

// own
#include "component.h"
//@export
namespace euclase::impl {
    template<typename Q> using queried_component = typename Q::component_type;
    template<typename Q>
    constexpr natl::Bool requiredQuery = IsWithComponentC<Q> || IsReadComponentC<Q> || IsWriteComponentC<Q>;
    template<typename Q> using query_get = GetComponent<queried_component<Q>>;

    template<typename... Q, typename Id, typename Values, typename Result, natl::Size... I>
    natl::Bool fillJoined(Id id, Values& values, Result& result, natl::IndexSequence<I...>) noexcept {
        const natl::Bool match = ((IsIgnoreComponentObjectC<Q>
                                      || (requiredQuery<Q>         ? values.template get<I>().hasValue()
                                          : IsWithoutComponentC<Q> ? !values.template get<I>().hasValue()
                                                                   : true))
                                  && ...);
        if (!match) {
            return false;
        }
        result.template get<0>() = id;
        [&]<typename... A>(natl::TypePack<A...>) {
            [&]<natl::Size... J>(natl::IndexSequence<J...>) {
                auto assign = [&]<natl::Size K, typename X>() {
                    constexpr natl::Size index =
                        natl::TypePackFindIndexOfTypeCompareValue<natl::IsSameV, X, natl::TypePack<Q...>>;
                    auto& p = values.template get<index>();
                    if constexpr (IsOptionComponentC<X>) {
                        result.template get<K + 1>() = p;
                    } else {
                        result.template get<K + 1>() = &p.value();
                    }
                };
                (assign.template operator()<J, A>(), ...);
            }(natl::MakeIndexSequenceFor<A...> {});
        }(ComponentQueriesThatResultInArgsTypePack<Q...> {});
        return true;
    }
    template<typename... Q, typename Id, typename Values, typename Result>
    natl::Bool fillJoined(Id id, Values& values, Result& result) noexcept {
        return fillJoined<Q...>(id, values, result, natl::MakeIndexSequenceFor<Q...> {});
    }
    template<typename... Q, typename Result, typename F> void invokeJoined(Result& result, F& f) noexcept {
        [&]<typename... A>(natl::TypePack<A...>) {
            [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                auto arg = [&]<natl::Size J, typename X>() -> decltype(auto) {
                    if constexpr (IsOptionComponentC<X>) {
                        return result.template get<J + 1>();
                    } else {
                        return *result.template get<J + 1>();
                    }
                };
                f(result.template get<0>(), arg.template operator()<I, A>()...);
            }(natl::MakeIndexSequenceFor<A...> {});
        }(ComponentQueriesThatResultInArgsTypePack<Q...> {});
    }

    template<typename Id, typename Result, typename Access, typename... Q> struct JoinedIterator {
        using query_result = Result;
        using value_type = Result;
        using reference = Result&;
        using pointer = Result*;
        using difference_type = natl::PtrDiff;
        using iterator_category = natl::ForwardIteratorTag;
        using size_type = natl::Size;
        natl::DynArray<Id> candidates;
        natl::Size index = 0;
        Access access {};
        Result result {};
        JoinedIterator() = default;
        JoinedIterator(natl::DynArray<Id> ids, Access a, Result r = {}) noexcept
            : candidates(natl::move(ids)), access(natl::move(a)), result(natl::move(r)) {
            seek();
        }
        void seek() noexcept {
            while (index < candidates.size()) {
                if (access.match(candidates[index], result)) {
                    return;
                }
                ++index;
            }
        }
        JoinedIterator& operator++() noexcept {
            if (index < candidates.size()) {
                ++index;
                seek();
            }
            return *this;
        }
        reference operator*() noexcept { return result; }
        pointer operator->() noexcept { return &result; }
        Id entityId() const noexcept { return result.template get<0>(); }
        natl::Bool operator==(EndQueryIterator) const noexcept { return index >= candidates.size(); }
        natl::Bool operator!=(EndQueryIterator e) const noexcept { return !(*this == e); }
    };
}
