#pragma once

#include <filesystem>
#include <iostream>
#include <fstream>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>

#include "DataFlow.hpp"
#include "Split.hpp"

class DirIterator {
public:
    using DefaultIterator = std::filesystem::directory_iterator;
    using RecIterator = std::filesystem::recursive_directory_iterator;
    
    using difference_type = DefaultIterator::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::filesystem::path;
    using reference = const value_type&;
    using pointer = const value_type*;

    DirIterator(DefaultIterator current) 
            : current_(current) {}

    DirIterator(RecIterator current) 
            : current_(current) {}
    
    DirIterator& operator++() {
        std::visit([](auto& it) { ++it; }, current_);   
        return *this;
    }

    DirIterator operator++(int) {
        DirIterator temp = *this;
        ++*this;
        return temp;
    }

    reference operator*() const {
        return std::visit(
            [](auto& it) -> decltype(auto) { return it->path(); }, 
            current_); 
    }

    pointer operator->() const {
        return std::visit(
            [](auto& it) -> decltype(auto) { return &(it->path()); }, 
            current_); 
    }

    bool operator==(const DirIterator& other) const {
        return current_ == other.current_;
    }

    bool operator!=(const DirIterator& other) const {
        return current_ != other.current_;
    }

private:
    std::variant<DefaultIterator, RecIterator> current_;
};

class DirFlow {
public:
    using DefaultIterator = std::filesystem::directory_iterator;
    using RecIterator = std::filesystem::recursive_directory_iterator;
    using iterator = DirIterator;
    using const_iterator = iterator;
    using value_type = typename std::iterator_traits<iterator>::value_type;

    DirFlow(const std::string& path, bool is_recursive) 
            : is_recursive_(is_recursive), path_(path) {};

    DirIterator begin() const {
        if (is_recursive_) {
            return DirIterator(RecIterator(path_));
        }
        return DirIterator(DefaultIterator(path_));
    };

    DirIterator end() const {
        if (is_recursive_) {
            return DirIterator(RecIterator());
        }
        return DirIterator(DefaultIterator());
    };

private:
    std::string path_;
    bool is_recursive_;
};
 
inline auto Dir(const std::string& path, bool is_recursive) {
    return DirFlow(path, is_recursive);
}

template<std::input_iterator Iterator>
class OpenFilesIterator {
public:
    using difference_type = DirIterator::difference_type;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::ifstream;
    using reference = std::ifstream&;
    using pointer = std::ifstream*;

    OpenFilesIterator(Iterator current, Iterator end)
            : current_(current),
              end_(end) {
        if (current != end_)
            in_ = std::make_shared<std::ifstream>(*current_);        
    };

    reference operator*() const {
        return *in_;
    }
    pointer operator->() const {
        return in_.get();
    }
    OpenFilesIterator& operator++() {
        ++current_;
        if (current_ != end_)
            in_ = std::make_shared<std::ifstream>(*current_);
        return *this;
    }
    OpenFilesIterator operator++(int) {
        OpenFilesIterator temp(current_, end_);
        ++*this;
        return temp;
    }
    bool operator==(const OpenFilesIterator& other) const {
        return current_ == other.current_ && end_ == other.end_;
    }
    bool operator!=(const OpenFilesIterator& other) const {
        return current_ != other.current_ || end_ != other.end_;
    }

private:
    Iterator current_;
    Iterator end_;
    std::shared_ptr<std::ifstream> in_;
};

template<Flowable PrevFlow>
class OpenFilesFlow {
public:
    using iterator = OpenFilesIterator<typename PrevFlow::iterator>;
    using const_iterator = iterator;
    using value_type = typename std::iterator_traits<iterator>::value_type;

    OpenFilesFlow(const PrevFlow& prev_flow) : prev_flow_(prev_flow) {};

    iterator begin() const {
        return iterator(prev_flow_.begin(), prev_flow_.end());
    }
    iterator end() const {
        return iterator(prev_flow_.end(), prev_flow_.end());
    }
private: 
    const PrevFlow& prev_flow_;
};

struct OpenFiles {};

template<Flowable PrevFlow>
OpenFilesFlow<PrevFlow> operator|(const PrevFlow& flow, OpenFiles) {
    return OpenFilesFlow<PrevFlow>(flow);
}
