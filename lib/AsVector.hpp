#pragma once

#include "DataFlow.hpp"

struct AsVector {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, AsVector) {
    std::vector<typename PrevFlow::value_type> result;
    for (auto it = prev_flow.begin(); it != prev_flow.end(); ++it) {
        result.push_back(*it);
    }
    
    return result;
}
