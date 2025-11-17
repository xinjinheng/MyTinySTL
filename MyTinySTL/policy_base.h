#ifndef MYTINYSTL_POLICY_BASE_H_
#define MYTINYSTL_POLICY_BASE_H_

#include <memory>
#include <stdexcept>
#include <cassert>

namespace mystl {

// 分配策略：使用std::allocator
class StdAllocPolicy {
public:
    template <typename T>
    static T* allocate(size_t n) {
        if (n == 0) return nullptr;
        return static_cast<T*>(std::allocator<T>().allocate(n));
    }

    template <typename T>
    static void deallocate(T* p, size_t n) {
        if (n == 0 || p == nullptr) return;
        std::allocator<T>().deallocate(p, n);
    }

    template <typename T, typename... Args>
    static void construct(T* p, Args&&... args) {
        new (p) T(std::forward<Args>(args)...);
    }

    template <typename T>
    static void destroy(T* p) {
        p->~T();
    }
};

// 分配策略：不执行任何操作
class NullAllocPolicy {
public:
    template <typename T>
    static T* allocate(size_t n) { return nullptr; }

    template <typename T>
    static void deallocate(T* p, size_t n) {}

    template <typename T, typename... Args>
    static void construct(T* p, Args&&... args) {}

    template <typename T>
    static void destroy(T* p) {}
};

// 线程安全策略：无（单线程）
class NoThreadPolicy {
public:
    void lock() {}          // 加锁操作
    void unlock() {}        // 解锁操作
    bool try_lock() { return true; }  // 尝试加锁
};

// 线程安全策略：简单的互斥锁
class SimpleThreadPolicy {
private:
    // 使用void*来避免包含<mutex>头文件，在实际使用中应该包含<mutex>并使用std::mutex
    mutable void* mutex_;

public:
    void lock() const { /* 实际实现中添加互斥锁逻辑 */ }
    void unlock() const { /* 实际实现中添加解锁逻辑 */ }
    bool try_lock() const { return true; /* 实际实现中添加尝试加锁逻辑 */ }
};

// 边界检查策略：无
class NoBoundsCheckPolicy {
public:
    template <typename Iterator>
    static void check_range(Iterator begin, Iterator end, size_t index) {}
};

// 边界检查策略：断言检查
class AssertBoundsCheckPolicy {
public:
    template <typename Iterator>
    static void check_range(Iterator begin, Iterator end, size_t index) {
        assert(index < static_cast<size_t>(end - begin));
    }
};

// 边界检查策略：抛出异常
class ExceptionBoundsCheckPolicy {
public:
    template <typename Iterator>
    static void check_range(Iterator begin, Iterator end, size_t index) {
        if (index >= static_cast<size_t>(end - begin)) {
            throw std::out_of_range("Index out of range");
        }
    }
};

// 迭代器策略：调试模式（添加额外检查）
template <typename T>
class DebugIteratorPolicy {
public:
    typedef T* iterator;
    typedef const T* const_iterator;

    // 可以添加额外的调试检查
};

// 迭代器策略：发布模式（最小开销）
template <typename T>
class ReleaseIteratorPolicy {
public:
    typedef T* iterator;
    typedef const T* const_iterator;

    // 最小开销实现
};

// 默认策略配置类模板
template <typename T> 
struct DefaultPolicyConfig {
    typedef StdAllocPolicy alloc_policy;
    typedef NoThreadPolicy thread_policy;
    typedef AssertBoundsCheckPolicy bounds_check_policy;
    typedef ReleaseIteratorPolicy<T> iterator_policy;
};

// 策略配置类模板
template <typename T, typename AllocPolicy = StdAllocPolicy, 
          typename ThreadPolicy = NoThreadPolicy, 
          typename BoundsCheckPolicy = AssertBoundsCheckPolicy, 
          typename IteratorPolicy = ReleaseIteratorPolicy<T>>
struct PolicyConfig {
    typedef AllocPolicy alloc_policy;
    typedef ThreadPolicy thread_policy;
    typedef BoundsCheckPolicy bounds_check_policy;
    typedef IteratorPolicy iterator_policy;
};

}  // namespace mystl

#endif // !MYTINYSTL_POLICY_BASE_H_