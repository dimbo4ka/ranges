#pragma once

#include <concepts>
#include <unordered_map>
#include <utility>
#include <type_traits>

#include "DataFlow.hpp"

template<typename F, typename = void>
struct FunctionArg {
    using type = void;
};

template<typename T, typename Arg>
struct FunctionArg<T(*)(Arg)> {
    using type = Arg;
};

template<typename F>
struct FunctionArg<F, std::void_t<decltype(&F::operator())>>
        : FunctionArg<decltype(&F::operator())> {};

template<typename T, typename C, typename Arg>
struct FunctionArg<T(C::*)(Arg) const> {
    using type = Arg;
};

template<typename T, typename C, typename Arg>
struct FunctionArg<T(C::*)(Arg)> {
    using type = Arg;
};

template<typename F>
using FunctionArgT = typename FunctionArg<F>::type;

template<typename F>
using FunctionReturnT = std::invoke_result_t<F, FunctionArgT<F>>;

template<typename Accumulated, typename AccFunctor, typename GetFunctor>
requires requires(const FunctionReturnT<GetFunctor>& value) {
    { std::hash<FunctionReturnT<GetFunctor>>{}(value) } -> std::convertible_to<std::size_t>;
} && std::invocable<AccFunctor, FunctionArgT<GetFunctor>, Accumulated&>
class AggregateByKey {
public:
    using value_type = FunctionArgT<GetFunctor>;
    using KeyType = std::invoke_result_t<GetFunctor, value_type>;
    
    AggregateByKey(Accumulated accumulated, 
                   AccFunctor accumulate, GetFunctor get_key)
            : accumulated_(accumulated),
              accumulate_(accumulate), get_key_(get_key) {};

    void Add(const value_type& value) {
        KeyType key = get_key_(value);
        if (!items_.contains(key)) {
            auto it = items_.insert({key, accumulated_});
            accumulate_(value, it.first->second);
            return;
        }
        accumulate_(value, items_[key]);
    }

    Accumulated accumulated() {
        return accumulated_;
    }
    AccFunctor accumulate() {
        return accumulate_;
    }
    GetFunctor get_key() {
        return get_key_;
    }
    
    std::unordered_map<KeyType, Accumulated>& items() {
        return items_;
    } 

private:
    Accumulated accumulated_;
    AccFunctor accumulate_;
    GetFunctor get_key_;
    std::unordered_map<KeyType, Accumulated> items_;
};

template<Flowable PrevFlow, typename Accumulated, 
         typename AccFunctor, typename GetFunctor>
auto operator|(
        const PrevFlow& prev_flow, 
        AggregateByKey<Accumulated, AccFunctor, GetFunctor> aggregated) {
    for (const auto& x : prev_flow) {
        aggregated.Add(x);
    }
    using Aggregate = AggregateByKey<Accumulated, AccFunctor, GetFunctor>;
    std::vector<std::pair<typename Aggregate::KeyType, Accumulated>> result;
    std::unordered_map<typename Aggregate::KeyType, bool> used;

    for (const auto& x : prev_flow) {
        auto key = aggregated.get_key()(x);
        if (!used.contains(key)) {
            result.emplace_back(key, std::move(aggregated.items()[key]));
            used[key] = true;
        }
    }

    return result;
}
