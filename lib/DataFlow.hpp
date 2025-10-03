#pragma once

#include <concepts>
#include <iterator>
#include <type_traits>

template<typename Flow>
concept Flowable = requires(Flow flow) {
    {flow.begin()} -> std::input_iterator;
    {flow.end()} -> std::input_iterator;
    typename Flow::iterator;
    typename Flow::const_iterator;
    typename Flow::value_type;
};

template<Flowable PrevFlow, typename Iterator, typename Functor>
class BaseDataFlow {
public:
    using iterator = Iterator;
    using const_iterator = Iterator;
    using value_type = typename std::iterator_traits<iterator>::value_type;

    BaseDataFlow(const PrevFlow& prev_flow, Functor functor)
            : prev_flow_(prev_flow), functor_(functor) {};

    iterator begin() const {
        return iterator(prev_flow_.begin(), prev_flow_.end(), functor_);
    }
    iterator end() const {
        return iterator(prev_flow_.end(), prev_flow_.end(), functor_);
    }
    
private:
    PrevFlow prev_flow_;
    Functor functor_;
};

template <typename Container>
class InitialDataFlow {
public:
    InitialDataFlow(Container& container) 
        : container_(container) {};
    
    using value_type = typename std::remove_reference_t<Container>::value_type;
    using iterator = decltype(std::declval<Container&>().begin());
    using const_iterator = Container::const_iterator;

    iterator begin() const {
        return container_.begin();
    }
    iterator end() const {
        return container_.end();
    }

private:
    Container& container_;
};

template<Flowable Container>
InitialDataFlow<Container> AsDataFlow(Container& container) {
    return InitialDataFlow<Container>(container);
}
