#pragma once

#include <expected>
#include <type_traits>

template<typename T>
struct IsExpected {
    bool static constexpr value = false;
};

template<typename T, typename E>
struct IsExpected<std::expected<T, E>> {
    bool static constexpr value = true;
};

template<Flowable FirstFlow, Flowable SecondFlow>
class DoubleFlow {
public:
    using ValueType = typename FirstFlow::iterator::value_type;
    using ErrorType = typename SecondFlow::iterator::value_type;

    FirstFlow first_flow;
    SecondFlow second_flow;
};

struct SplitExpected {};

template<Flowable ExpectedFlow>
requires IsExpected<typename ExpectedFlow::value_type>::value
auto operator|(const ExpectedFlow& flow, SplitExpected adapter) {
    return DoubleFlow(
            AsDataFlow(flow) 
            | Filter([](const auto& x) { return !x.has_value(); })
            | Transform([](const auto& x) { return x.error(); }),
            AsDataFlow(flow) 
            | Filter([](const auto& x) { return x.has_value(); })
            | Transform([](const auto& x) { return x.value(); }));
}

template<Flowable FirstFlow, Flowable SecondFlow>
DoubleFlow(FirstFlow, SecondFlow) -> DoubleFlow<FirstFlow, SecondFlow>;
