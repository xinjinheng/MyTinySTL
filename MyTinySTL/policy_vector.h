#ifndef MYTINYSTL_POLICY_VECTOR_H_
#define MYTINYSTL_POLICY_VECTOR_H_

#include <cstddef>
#include <stdexcept>
#include <algorithm>
#include "policy_base.h"
#include "util.h"

namespace mystl {

template <typename T, typename PolicyConfig = DefaultPolicyConfig<T>>
class policy_vector {
public:
    // 类型定义
    typedef T value_type;
    typedef T* pointer;
    typedef T& reference;
    typedef const T* const_pointer;
    typedef const T& const_reference;
    typedef size_t size_type;
    typedef ptrdiff_t difference_type;

    // 迭代器类型
    typedef value_type* iterator;
    typedef const value_type* const_iterator;

    // 策略类型
    typedef typename PolicyConfig::alloc_policy alloc_policy;
    typedef typename PolicyConfig::thread_policy thread_policy;
    typedef typename PolicyConfig::bounds_check_policy bounds_check_policy;
    typedef typename PolicyConfig::iterator_policy iterator_policy;

    // 构造函数
    explicit policy_vector(size_type n = 0)
        : start_(nullptr), finish_(nullptr), end_of_storage_(nullptr) {
        if (n > 0) {
            allocate_and_fill(n, value_type());
        }
    }

    explicit policy_vector(size_type n, const T& value)
        : start_(nullptr), finish_(nullptr), end_of_storage_(nullptr) {
        if (n > 0) {
            allocate_and_fill(n, value);
        }
    }

    template <typename InputIterator>
    policy_vector(InputIterator first, InputIterator last)
        : start_(nullptr), finish_(nullptr), end_of_storage_(nullptr) {
        // 简单实现，假设InputIterator是迭代器类型
        size_type n = distance(first, last);
        if (n > 0) {
            allocate_and_fill(n, value_type());
            finish_ = std::copy(first, last, start_);
        }
    }

    // 拷贝构造函数
    policy_vector(const policy_vector& rhs)
        : start_(nullptr), finish_(nullptr), end_of_storage_(nullptr) {
        size_type n = rhs.size();
        if (n > 0) {
            allocate_and_fill(n, value_type());
            finish_ = std::copy(rhs.start_, rhs.finish_, start_);
        }
    }

    // 移动构造函数
    policy_vector(policy_vector&& rhs) noexcept
        : start_(rhs.start_), finish_(rhs.finish_), end_of_storage_(rhs.end_of_storage_) {
        rhs.start_ = nullptr;
        rhs.finish_ = nullptr;
        rhs.end_of_storage_ = nullptr;
    }

    // 赋值操作符
    policy_vector& operator=(const policy_vector& rhs) {
        if (this != &rhs) {
            deallocate_and_destroy();
            size_type n = rhs.size();
            if (n > 0) {
                allocate_and_fill(n, value_type());
                finish_ = std::copy(rhs.start_, rhs.finish_, start_);
            }
        }
        return *this;
    }

    // 移动赋值操作符
    policy_vector& operator=(policy_vector&& rhs) noexcept {
        if (this != &rhs) {
            deallocate_and_destroy();
            start_ = rhs.start_;
            finish_ = rhs.finish_;
            end_of_storage_ = rhs.end_of_storage_;
            rhs.start_ = nullptr;
            rhs.finish_ = nullptr;
            rhs.end_of_storage_ = nullptr;
        }
        return *this;
    }

    // 析构函数
    ~policy_vector() {
        deallocate_and_destroy();
    }

    // 迭代器操作
    iterator begin() noexcept { return start_; }
    const_iterator begin() const noexcept { return start_; }
    const_iterator cbegin() const noexcept { return start_; }

    iterator end() noexcept { return finish_; }
    const_iterator end() const noexcept { return finish_; }
    const_iterator cend() const noexcept { return finish_; }

    // 容量管理
    size_type size() const noexcept { return finish_ - start_; }
    size_type capacity() const noexcept { return end_of_storage_ - start_; }
    bool empty() const noexcept { return start_ == finish_; }

    void reserve(size_type n) {
        if (n > capacity()) {
            reallocate(n);
        }
    }

    void shrink_to_fit() {
        if (size() < capacity()) {
            reallocate(size());
        }
    }

    // 元素访问
    reference operator[](size_type n) {
        return start_[n];
    }

    const_reference operator[](size_type n) const {
        return start_[n];
    }

    reference at(size_type n) {
        if (n >= size()) {
            throw std::out_of_range("policy_vector::at");
        }
        return start_[n];
    }

    const_reference at(size_type n) const {
        if (n >= size()) {
            throw std::out_of_range("policy_vector::at");
        }
        return start_[n];
    }

    reference front() { return *start_; }
    const_reference front() const { return *start_; }

    reference back() { return *(finish_ - 1); }
    const_reference back() const { return *(finish_ - 1); }

    // 元素修改
    void push_back(const T& value) {
        if (finish_ == end_of_storage_) {
            reallocate(capacity() == 0 ? 1 : 2 * capacity());
        }
        *finish_ = value;
        ++finish_;
    }

    void push_back(T&& value) {
        if (finish_ == end_of_storage_) {
            reallocate(capacity() == 0 ? 1 : 2 * capacity());
        }
        *finish_ = std::move(value);
        ++finish_;
    }

    void pop_back() {
        if (finish_ > start_) {
            --finish_;
            alloc_policy::destroy(finish_);
        }
    }

    iterator insert(iterator position, const T& value) {
        difference_type diff = position - start_;
        if (finish_ == end_of_storage_) {
            reallocate(capacity() == 0 ? 1 : 2 * capacity());
        }
        position = start_ + diff;
        std::copy_backward(position, finish_, finish_ + 1);
        *position = value;
        ++finish_;
        return position;
    }

    iterator insert(iterator position, T&& value) {
        difference_type diff = position - start_;
        if (finish_ == end_of_storage_) {
            reallocate(capacity() == 0 ? 1 : 2 * capacity());
        }
        position = start_ + diff;
        std::copy_backward(position, finish_, finish_ + 1);
        *position = std::move(value);
        ++finish_;
        return position;
    }

    iterator erase(iterator position) {
        std::copy(position + 1, finish_, position);
        --finish_;
        alloc_policy::destroy(finish_);
        return position;
    }

    iterator erase(iterator first, iterator last) {
        iterator new_finish = std::copy(last, finish_, first);
        while (finish_ != new_finish) {
            --finish_;
            alloc_policy::destroy(finish_);
        }
        return first;
    }

    void clear() noexcept {
        deallocate_and_destroy();
        start_ = nullptr;
        finish_ = nullptr;
        end_of_storage_ = nullptr;
    }

    // 交换
    void swap(policy_vector& rhs) noexcept {
        std::swap(start_, rhs.start_);
        std::swap(finish_, rhs.finish_);
        std::swap(end_of_storage_, rhs.end_of_storage_);
    }

private:
    // 辅助函数：分配内存并填充
    void allocate_and_fill(size_type n, const T& value) {
        start_ = alloc_policy::template allocate<T>(n);
        finish_ = start_;
        end_of_storage_ = start_ + n;
        try {
            std::uninitialized_fill(start_, end_of_storage_, value);
        } catch (...) {
            alloc_policy::template deallocate<T>(start_, n);
            throw;
        }
    }

    // 辅助函数：重新分配内存
    void reallocate(size_type new_capacity) {
        size_type old_size = size();
        T* new_start = alloc_policy::allocate(new_capacity);
        T* new_finish = new_start;
        T* new_end_of_storage = new_start + new_capacity;
        try {
            new_finish = std::uninitialized_copy(start_, finish_, new_start);
        } catch (...) {
            alloc_policy::deallocate(new_start, new_capacity);
            throw;
        }
        deallocate_and_destroy();
        start_ = new_start;
        finish_ = new_finish;
        end_of_storage_ = new_end_of_storage;
    }

    // 辅助函数：释放内存并销毁元素
    void deallocate_and_destroy() {
        if (start_ != nullptr) {
            for (T* p = finish_; p != start_; ) {
                alloc_policy::destroy(--p);
            }
            alloc_policy::deallocate(start_, capacity());
        }
    }

    // 数据成员
    T* start_;
    T* finish_;
    T* end_of_storage_;
};

}  // namespace mystl

#endif // !MYTINYSTL_POLICY_VECTOR_H_