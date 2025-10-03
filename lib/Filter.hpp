#pragma once

#include <functional>
#include <iterator>
#include <type_traits>

#include "DataFlow.hpp"
#include "Transform.hpp"

template<std::input_iterator Iterator>
class FilterIterator {
public:
    using IterTraits = std::iterator_traits<Iterator>;
    using difference_type = IterTraits::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = IterTraits::value_type;
    using reference = IterTraits::reference;
    using pointer = IterTraits::pointer;
    using Predicate = std::function<bool(const reference)>;

    FilterIterator(Iterator current, Iterator end, Predicate predicate) 
            : current_(current), end_(end), predicate_(predicate) {
        while (current_ != end_ && !predicate_(*current_)) {
            ++current_;
        }
    }; 

    FilterIterator& operator++() {
        do {
            ++current_;
        } while (current_ != end_ && !predicate_(*current_));
        return *this;
    }
    FilterIterator operator++(int) {
        FilterIterator temp = *this;
        ++*this;
        return temp;
    }
    reference operator*() const {
        return *current_;
    }
    bool operator==(const FilterIterator& other) const {
        return current_ == other.current_;
    }
    bool operator!=(const FilterIterator& other) const {
        return current_ != other.current_;
    }

private:
    Iterator current_;
    Iterator end_;
    Predicate predicate_;
};

template<typename Predicate>
struct Filter {
    Predicate predicate;
    Filter(Predicate func) : predicate(func) {};
};

template<Flowable PrevFlow, typename Predicate>
auto operator|(const PrevFlow& prev_flow, Filter<Predicate> filter) {
    return BaseDataFlow<
               PrevFlow, 
               FilterIterator<typename PrevFlow::const_iterator>, 
               Predicate>(prev_flow, filter.predicate);
}

struct DropNullopt {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, DropNullopt) {
    return prev_flow 
           | Filter([](const auto& x) {return x.has_value();})
           | Transform([](const auto& x) {return x.value();});
}
