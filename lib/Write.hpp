#pragma once

#include <cstddef>
#include <iostream>

#include "DataFlow.hpp"

struct WriteAdapter {
    std::ostream& out;
    std::string delimiter;
    WriteAdapter(std::ostream& out, char delim) 
            : out(out), delimiter(1, delim) {};
    WriteAdapter(std::ostream& out, const std::string& delim) 
            : out(out), delimiter(delim) {};
};

inline WriteAdapter Write(std::ostream& out, char delimiter) {
    return WriteAdapter(out, delimiter);
}
inline WriteAdapter Write(std::ostream& out, std::string delimiter) {
    return WriteAdapter(out, delimiter);
}

template<Flowable PrevFlow>
std::nullptr_t operator|(const PrevFlow& flow, WriteAdapter adapter) {
    PrevFlow flow_copy = flow;
    for (const auto& element : flow_copy) {
        adapter.out << element << adapter.delimiter;
    }
    return nullptr;
}

struct Out {
    std::ostream& out;
    Out(std::ostream& o = std::cout) : out(o) {};
};

template<Flowable PrevFlow>
std::nullptr_t operator|(const PrevFlow& prev_flow, Out stream) {
    return prev_flow | Write(stream.out, ' ');
}
