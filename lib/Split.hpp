#pragma once

#include <iostream>
#include <iterator>
#include <string>
#include <unordered_set>

#include "DataFlow.hpp"
#include "Filter.hpp"

template<std::input_iterator Iterator>
class SplitIterator {
public:
    using IterTraits = std::iterator_traits<Iterator>;
    using difference_type = IterTraits::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::string;
    using reference = const std::string&;
    using pointer = const std::string*;

    SplitIterator(Iterator current, Iterator end, const std::string& delimiters) 
            : current_(current), end_(end), buffer_(), is_first_(true) {
        for (char delimiter : delimiters) {
            delimiters_.insert(delimiter);
        }
        if (current_ != end_) {
            it_ = std::istreambuf_iterator<char>(*current);
            Read();
        } else {
            it_ = std::istreambuf_iterator<char>();
        }
    }
    SplitIterator& operator++() {
        buffer_.clear();
        Read();
        return *this;
    }
    SplitIterator operator++(int) {
        SplitIterator temp = *this;
        ++*this;
        return temp;
    }
    reference operator*() const {
        return buffer_;
    }
    pointer operator->() const {
        return &buffer_;
    }
    bool operator==(const SplitIterator& other) const {
        return current_ == other.current_ && it_ == other.it_;
    }
    bool operator!=(const SplitIterator& other) const {
        return !(*this == other);
    }
private:
    std::unordered_set<char> delimiters_;
    std::string buffer_;
    Iterator current_;
    Iterator end_;
    std::istreambuf_iterator<char> it_;
    bool is_first_;

    bool UpdateState() {
        bool temp = is_first_;
        is_first_ = false;
        return temp;
    }

    void Read() {
        using IbufIter = std::istreambuf_iterator<char>;
        if (it_ == IbufIter()) {
            UpdateState();
            ++current_;
            if (current_ != end_) {
                it_ = IbufIter(*current_);
            } else {
                return;
            }
        } else if (delimiters_.contains(*it_)) {
            if (UpdateState())
                return; 
            ++it_;
        }
        while (it_ != IbufIter() && !delimiters_.contains(*it_)) {
            UpdateState();
            buffer_.push_back(*it_);
            ++it_;
        }
    }
};

template<Flowable PrevFlow>
class SplitDataFlow {
public:
    using iterator = SplitIterator<typename PrevFlow::iterator>;
    using const_iterator = iterator;
    using value_type = iterator::value_type;

    SplitDataFlow(const PrevFlow& prev_flow, std::string&& delimiters) 
            : prev_flow_(prev_flow),
              delimiters_(std::move(delimiters)) {};

    iterator begin() const {
        for (auto it = prev_flow_.begin(); it != prev_flow_.end(); ++it) {
            it->clear();
            it->seekg(0, std::ios::beg);
        }
        return iterator{prev_flow_.begin(), prev_flow_.end(), delimiters_};
    }
    iterator end() const {
        return iterator{prev_flow_.end(), prev_flow_.end(), delimiters_};
    }
private:
    const PrevFlow& prev_flow_;
    std::string delimiters_;
};

struct Split {
    std::string delimiters;
};

template<Flowable PrevFlow>
auto operator|(const PrevFlow& prev_flow, Split&& adapter) {
    return SplitDataFlow<PrevFlow>(prev_flow, std::move(adapter.delimiters));
}
