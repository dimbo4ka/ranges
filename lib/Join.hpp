#pragma once

#include <concepts>
#include <optional>

#include "DataFlow.hpp"

template <typename Key, typename Value>
struct KV {
	Key key;
	Value value;
    using KeyType = Key;
    using ValueType = Value;
};

template<typename Flow>
concept KVFlow = requires {
    typename Flow::value_type::KeyType;
    typename Flow::value_type::ValueType;
} && std::is_same_v<typename Flow::value_type, 
                    KV<typename Flow::value_type::KeyType, 
                       typename Flow::value_type::ValueType>>
  && Flowable<Flow>;

namespace {
template<typename Key, typename Value>
using KVFPtr = Key(*)(const KV<Key, Value>&);

template<Flowable Flow>
using KVFuncPtr = KVFPtr<typename Flow::value_type::KeyType, 
                         typename Flow::value_type::ValueType>;
}

template <typename Base, typename Joined>
struct JoinResult {
	Base base;
	std::optional<Joined> joined;

    bool operator==(const JoinResult&) const = default;
};

template<Flowable Flow, typename LeftFunctor, typename RightFunctor>
requires std::invocable<RightFunctor, typename Flow::value_type>
class Join {
public:
    Join(const Flow& prev, LeftFunctor lfunctor, RightFunctor rfunctor) 
            : prev_flow(prev), 
              left_functor(lfunctor), right_functor(rfunctor) {};
    LeftFunctor left_functor;
    RightFunctor right_functor;

    template<typename T>
    std::optional<typename Flow::value_type> Find(const T& value) const {
        auto key = left_functor(value);
        for (const auto& elem: prev_flow) {
            if (key == right_functor(elem)) {
                return elem;
            }
        }
        return std::nullopt;
    }

private:
    const Flow& prev_flow;
};

template<Flowable LeftFlow, Flowable RightFlow, typename LeftFunctor, typename RightFunctor>
std::vector<JoinResult<typename LeftFlow::value_type, 
                       typename RightFlow::value_type>> operator|(
        const LeftFlow& left_flow, 
        const Join<RightFlow, LeftFunctor, RightFunctor>& right_flow) {
    std::vector<JoinResult<typename LeftFlow::value_type, 
                           typename RightFlow::value_type>> result;
    for (const auto& value : left_flow) {
        result.emplace_back(value, right_flow.Find(value));
    }
    return result;
}

template<KVFlow Flow, typename Key, typename Value>
class Join<Flow, KVFPtr<Key, Value>, KVFPtr<Key, Value>> {
public:
    Join(const Flow& prev) : flow(prev) {}

    std::optional<Value> Find(const KV<Key, Value>& kv) const {
        for (const KV<Key, Value>& elem : flow) {
            if (kv.key == elem.key) {
                return elem.value;
            }
        }
        return std::nullopt;
    }

private:
    const Flow& flow;
};

template<KVFlow LeftFlow, KVFlow RightFlow, typename Key, typename Value>
std::vector<JoinResult<Value, Value>> operator|(
        const LeftFlow& left_flow,
        const Join<RightFlow, 
                   KVFPtr<Key, Value>, 
                   KVFPtr<Key, Value>>& right_flow) {
    std::vector<JoinResult<Value, Value>> result;
    for (const KV<Key, Value>& kv : left_flow) {
        result.emplace_back(kv.value, right_flow.Find(kv));
    }
    
    return result;
}

template<KVFlow Flow>
Join(const Flow&) -> Join<Flow, KVFuncPtr<Flow>, KVFuncPtr<Flow>>;
