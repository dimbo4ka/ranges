#pragma once

#include <cstddef>
#include <optional>
#include <unordered_set>
#include <utility>

#include "DataFlow.hpp"
#include "Filter.hpp"
#include "Split.hpp"
#include "Transform.hpp"

struct Take {
    std::size_t n;
};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, Take take) {
    auto counter = std::make_shared<size_t>(0);
    return prev_flow | Filter([n = take.n, counter](const auto&) mutable {
         if (*counter < n) {
             ++(*counter);
             return true;
         }
         return false;
    });
}

struct Skip {
    std::size_t n;
};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, Skip skip) {
    auto counter = std::make_shared<size_t>(0);
    return prev_flow | Filter([n = skip.n, counter](const auto&) mutable {
         if (*counter < n) {
             ++(*counter);
             return false;
         }
         return true;
    });
}

struct NonEmptySplit {
    std::string delimiters;
};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, NonEmptySplit&& adapter) {
    return prev_flow 
           | Split(std::move(adapter.delimiters)) 
           | Filter([](const std::string& str) {return !str.empty();});
}

struct Enumerate {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, Enumerate) {
    auto counter = std::make_shared<size_t>(0);
    return prev_flow 
           | Transform([counter](const auto& element) mutable {
                return std::make_pair((*counter)++, element);
           });
}

struct AsSet {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, AsSet) {
    auto used 
        = std::make_shared<std::unordered_set<typename PrevFlow::value_type>>();
    return prev_flow 
           | Filter([used](const auto& element) mutable {
                if (!used->contains(element)) {
                    used->insert(element);
                    return true;
                }
                return false;
           });
}

template<typename Predicate>
struct CountIf {
    Predicate predicate;
    CountIf(Predicate pred) : predicate(pred) {};
};

template<Flowable PrevFlow, typename Predicate>
std::size_t operator|(const PrevFlow& prev_flow, CountIf<Predicate> adapter) {
    auto flow = prev_flow | Filter(adapter.predicate);
    std::size_t counter = 0;
    for (const auto& element : flow) {
        ++counter;
    }

    return counter;
}

struct DropExpected {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, DropExpected) {
    return prev_flow 
           | Filter([](const auto& x) {return !x.has_value();})
           | Transform([](const auto& x) {return x.error();});
}

struct DropErrors {};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, DropErrors) {
    return prev_flow 
           | Filter([](const auto& x) {return x.has_value();})
           | Transform([](const auto& x) {return x.value();});
}

template<std::input_iterator Iterator>
class ChunkIterator {
public:
    using IterTraits = std::iterator_traits<Iterator>;
    using difference_type = IterTraits::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::vector<typename IterTraits::value_type>;
    using reference = value_type;
    using pointer = value_type*;

    ChunkIterator(Iterator current, Iterator end, std::size_t chunk_size) 
            : current_(current), end_(end), chunk_size_(chunk_size) {
        ReadChunk();
    }; 

    ChunkIterator& operator++() {
        buffer_.clear();
        ReadChunk();
        return *this;
    }
    ChunkIterator operator++(int) {
        ChunkIterator temp = *this;
        ++*this;
        return temp;
    }
    reference operator*() const {
        return buffer_;
    }
    bool operator==(const ChunkIterator& other) const {
        return current_ == other.current_ && buffer_ == other.buffer_;
    }
    bool operator!=(const ChunkIterator& other) const {
        return !(*this == other);
    }

private:
    void ReadChunk() {
        while (current_ != end_ && buffer_.size() < chunk_size_) {
            buffer_.push_back(*current_);
            ++current_;
        }
    }
    Iterator current_;
    Iterator end_;
    value_type buffer_;
    std::size_t chunk_size_;
};

template<Flowable PrevFlow>
class ChunkFlow {
public:
    using value_type = std::vector<typename PrevFlow::value_type>;
    using iterator = ChunkIterator<typename PrevFlow::iterator>;
    using const_iterator = ChunkIterator<typename PrevFlow::const_iterator>;
    ChunkFlow(const PrevFlow& prev_flow, std::size_t chunk_size)
            : prev_flow_(prev_flow), chunk_size_(chunk_size) {}

    iterator begin() const {
        return iterator(prev_flow_.begin(), prev_flow_.end(), chunk_size_);
    }
    iterator end() const {
        return iterator(prev_flow_.end(), prev_flow_.end(), chunk_size_);
    }
private:
    const PrevFlow& prev_flow_;
    std::size_t chunk_size_;
};

struct Chunk {
    std::size_t size;
};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, Chunk adapter) {
    return ChunkFlow(prev_flow, adapter.size);
}

template<typename L, typename R>
struct Zipped {
    using LeftType = L;
    using RightType = R;
    std::optional<L> first;
    std::optional<R> second;
    Zipped(const std::optional<L>& l, const std::optional<R>& r)
            : first(l), second(r) {};
    Zipped(const L& l, const R& r)
            : first(l), second(r) {};
    bool operator==(const Zipped& other) const = default;
};

template<Flowable Flow>
struct Zip {
    const Flow& flow;
    Zip(const Flow& prev_flow) : flow(prev_flow) {};
};

template<typename LeftIterator, typename RightIterator>
class ZipIterator {
public:
    using difference_type = LeftIterator::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = Zipped<typename LeftIterator::value_type, 
                              typename RightIterator::value_type>;
    using reference = value_type;
    using pointer = value_type*;

    ZipIterator(LeftIterator left_current, LeftIterator left_end,
                RightIterator right_current, RightIterator right_end) 
                : left_current_(left_current), left_end_(left_end),
                  right_current_(right_current), right_end_(right_end) {}

    ZipIterator& operator++() {
        if (left_current_ != left_end_)
            ++left_current_;
        if (right_current_ != right_end_)
            ++right_current_;
        return *this;
    }
    ZipIterator operator++(int) {
        ZipIterator temp = *this;
        ++*this;
        return temp;
    }
    reference operator*() const {
        if (left_current_ == left_end_) {
            return value_type(std::nullopt, *right_current_);
        }
        if (right_current_ == right_end_) {
            return value_type(*left_current_, std::nullopt);
        }
        return value_type(*left_current_, *right_current_);
    }
    bool operator==(const ZipIterator& other) const {
        return left_current_ == other.left_current_
                && left_end_ == other.left_end_
                && right_current_ == other.right_current_
                && right_end_ == other.right_end_;
    }
    bool operator!=(const ZipIterator& other) const {
        return !(*this == other);
    }
private:
    LeftIterator left_current_;
    LeftIterator left_end_;
    RightIterator right_current_;
    RightIterator right_end_;
};

template<Flowable LeftFlow, Flowable RightFlow>
class ZipFlow {
public:
    using iterator = ZipIterator<typename LeftFlow::iterator,
                                 typename RightFlow::iterator>;
    using const_iterator = iterator;
    using value_type = Zipped<typename LeftFlow::value_type,
                              typename RightFlow::value_type>;
    ZipFlow(const LeftFlow& left_flow, const RightFlow& right_flow)
            : left_flow_(left_flow), right_flow_(right_flow) {}

    iterator begin() const {
        return iterator(left_flow_.begin(), left_flow_.end(), 
                        right_flow_.begin(), right_flow_.end());
    }
    iterator end() const {
        return iterator(left_flow_.end(), left_flow_.end(), 
                        right_flow_.end(), right_flow_.end());
    }
private:
    const LeftFlow& left_flow_;
    const RightFlow& right_flow_;
};

template<Flowable LeftFlow, Flowable RightFlow>
auto operator|(const LeftFlow& prev_flow, Zip<RightFlow> adapter) {
    return ZipFlow(prev_flow, adapter.flow);
}
