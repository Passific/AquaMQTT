#pragma once

#include <array>
#include <cstddef>

template<typename T, size_t Capacity> class RingBuf {
 public:
  bool push(const T &value) {
    if (this->isFull()) {
      return false;
    }
    this->data_[this->tail_] = value;
    this->tail_ = (this->tail_ + 1) % Capacity;
    ++this->size_;
    return true;
  }

  bool pushOverwrite(const T &value) {
    if (this->isFull()) {
      T discarded{};
      this->pop(discarded);
    }
    return this->push(value);
  }

  bool pop(T &value) {
    if (this->isEmpty()) {
      return false;
    }
    value = this->data_[this->head_];
    this->head_ = (this->head_ + 1) % Capacity;
    --this->size_;
    return true;
  }

  bool isFull() const { return this->size_ == Capacity; }
  bool isEmpty() const { return this->size_ == 0; }
  size_t size() const { return this->size_; }

  T &operator[](size_t index) { return this->data_[(this->head_ + index) % Capacity]; }
  const T &operator[](size_t index) const { return this->data_[(this->head_ + index) % Capacity]; }

  void clear() {
    this->head_ = 0;
    this->tail_ = 0;
    this->size_ = 0;
  }

 private:
  std::array<T, Capacity> data_{};
  size_t head_{0};
  size_t tail_{0};
  size_t size_{0};
};