#pragma once

#include <functional>

#include "DataFlow.hpp"

template<std::input_iterator Iterator, typename Functor>
class TransformIterator {
public:
    using IterTraits = std::iterator_traits<Iterator>;
    using difference_type = IterTraits::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::invoke_result_t<Functor, typename IterTraits::value_type>;
    using reference = value_type;
    using pointer = IterTraits::pointer;

    TransformIterator(Iterator current, Iterator end, Functor functor) 
            : current_(current), end_(end), functor_(functor) {}; 

    TransformIterator& operator++() {
        ++current_;
        return *this;
    }
    TransformIterator operator++(int) {
        TransformIterator temp = *this;
        ++*this;
        return temp;
    }
    reference operator*() const {
        return functor_(*current_);
    }
    bool operator==(const TransformIterator& other) const {
        return current_ == other.current_;
    }
    bool operator!=(const TransformIterator& other) const {
        return current_ != other.current_;
    }

private:
    using FunctorT = std::function<value_type(typename IterTraits::value_type)>;
    Iterator current_;
    Iterator end_;
    FunctorT functor_;
};

template<typename Functor>
struct Transform {
    Functor functor;
    Transform(Functor func) : functor(func) {};
};

template<Flowable PrevFlow, typename Functor>
auto operator|(const PrevFlow& prev_flow, Transform<Functor> transform) {
    return BaseDataFlow<
               PrevFlow, 
               TransformIterator<typename PrevFlow::const_iterator, Functor>, 
               Functor>(prev_flow, transform.functor);
}
