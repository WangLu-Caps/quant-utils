#pragma once

#include <cstddef>
#include <vector>

namespace quant {

/// \brief Fixed-capacity circular buffer.
///
/// It allocates once in the constructor and never reallocates afterwards,
/// so \c push is O(1), cache-friendly and allocation-free on the hot path
/// (this matters for the "low-latency" requirement of the project).
///
/// Indexing: \c operator[](0) is the oldest element, \c operator[](size()-1)
/// is the newest one.
template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t capacity)
        : buf_(capacity), head_(0), size_(0) {}

    /// \brief Append a value; when full, overwrites the oldest value.
    void push(const T& value) {
        if (buf_.empty()) {
            return;
        }
        if (size_ == buf_.size()) {
            buf_[head_] = value;                 // overwrite oldest
            head_ = (head_ + 1) % buf_.size();   // advance oldest pointer
        } else {
            buf_[size_] = value;                 // still filling up
            ++size_;
        }
    }

    /// \brief Element by age: 0 = oldest, size()-1 = newest.
    const T& operator[](std::size_t i) const {
        const std::size_t idx = (head_ + i) % buf_.size();
        return buf_[idx];
    }

    /// \brief The most recently pushed value.
    const T& back() const { return (*this)[size_ - 1]; }

    /// \brief The oldest value still in the buffer.
    const T& front() const { return (*this)[0]; }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return buf_.size(); }
    bool full() const { return size_ == buf_.size(); }
    bool empty() const { return size_ == 0; }

private:
    std::vector<T> buf_;        ///< Underlying storage (fixed size).
    std::size_t head_;          ///< Index of the oldest element.
    std::size_t size_;          ///< Number of valid elements.
};

} // namespace quant
