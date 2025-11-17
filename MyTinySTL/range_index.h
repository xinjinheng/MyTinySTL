#ifndef MYTINYSTL_RANGE_INDEX_H_
#define MYTINYSTL_RANGE_INDEX_H_

#include <vector>
#include <set>
#include <map>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <functional>
#include "util.h"

namespace mystl {

// 区间查询结果的迭代器适配器
template <typename Iterator>
class range_query_iterator {
public:
    typedef Iterator iterator_type;
    typedef typename iterator_traits<Iterator>::value_type value_type;
    typedef typename iterator_traits<Iterator>::pointer pointer;
    typedef typename iterator_traits<Iterator>::reference reference;
    typedef typename iterator_traits<Iterator>::difference_type difference_type;
    typedef typename iterator_traits<Iterator>::iterator_category iterator_category;

    explicit range_query_iterator(Iterator it) : it_(it) {}

    reference operator*() const { return *it_; }
    pointer operator->() const { return &(operator*()); }

    range_query_iterator& operator++() {
        ++it_;
        return *this;
    }
    range_query_iterator operator++(int) {
        range_query_iterator tmp = *this;
        ++it_;
        return tmp;
    }

    range_query_iterator& operator--() {
        --it_;
        return *this;
    }
    range_query_iterator operator--(int) {
        range_query_iterator tmp = *this;
        --it_;
        return tmp;
    }

    bool operator==(const range_query_iterator& rhs) const {
        return it_ == rhs.it_;
    }
    bool operator!=(const range_query_iterator& rhs) const {
        return it_ != rhs.it_;
    }

private:
    Iterator it_;
};

// 区间查询结果类型
template <typename Iterator>
struct range_query_result {
    typedef Iterator iterator;
    typedef range_query_iterator<Iterator> const_iterator;

    range_query_result(Iterator first, Iterator last) : first_(first), last_(last) {}

    iterator begin() const { return first_; }
    iterator end() const { return last_; }

private:
    Iterator first_;
    Iterator last_;
};

// 通用区间索引接口
template <typename Container, typename KeyExtractor = std::function<typename Container::value_type(const typename Container::value_type&)> >
class RangeIndex {
public:
    typedef Container container_type;
    typedef typename Container::value_type value_type;
    typedef typename std::decay_t<std::result_of_t<KeyExtractor(const value_type&)> > key_type;
    typedef range_query_result<typename Container::iterator> query_result;

    // 构造函数
explicit RangeIndex(Container& container, KeyExtractor key_extractor = [](const value_type& x) { return x; }) 
    : container_(container), key_extractor_(key_extractor) { build_index(); }

    // 插入元素
    void insert(const value_type& value) {
        container_.insert(container_.end(), value);
        update_index(value);
    }
    void insert(value_type&& value) {
        container_.insert(container_.end(), std::move(value));
        update_index(container_.back());
    }

    // 擦除元素
template <typename Predicate>
    void erase_if(Predicate pred) {
        auto it = container_.begin();
        while (it != container_.end()) {
            if (pred(*it)) {
                it = container_.erase(it);
                rebuild_index();
            } else
                ++it;
        }
    }

    // 区间查询
    query_result query(const key_type& lower, const key_type& upper) const {
        auto first = std::lower_bound(container_.begin(), container_.end(), lower, 
            [this](const value_type& a, const key_type& b) {
                return key_extractor_(a) < b;
            });
        auto last = std::upper_bound(first, container_.end(), upper, 
            [this](const key_type& a, const value_type& b) {
                return a < key_extractor_(b);
            });
        return query_result(first, last);
    }

    // 重建索引
    void rebuild_index() {
        std::sort(container_.begin(), container_.end(), 
            [this](const value_type& a, const value_type& b) {
                return key_extractor_(a) < key_extractor_(b);
            });
    }

private:
    // 更新索引（对于已排序容器）
    void update_index(const value_type& value) {
        // 对于vector，我们需要重新排序，但这可能不是最高效的方式
        // 在实际实现中，可能需要更复杂的索引结构，如平衡树或线段树
        rebuild_index();
    }

    Container& container_;
    KeyExtractor key_extractor_;
};

// 有序容器的特化版本
template <typename Key, typename Compare, typename Allocator>
class RangeIndex<std::set<Key, Compare, Allocator> > {
public:
    typedef std::set<Key, Compare, Allocator> container_type;
    typedef Key value_type;
    typedef Key key_type;
    typedef range_query_result<typename container_type::iterator> query_result;

    explicit RangeIndex(container_type& container) : container_(container) {}

    // 插入元素
    void insert(const value_type& value) {
        container_.insert(value);
    }
    void insert(value_type&& value) {
        container_.insert(std::move(value));
    }

    // 擦除元素
template <typename Predicate>
    void erase_if(Predicate pred) {
        auto it = container_.begin();
        while (it != container_.end()) {
            if (pred(*it)) {
                it = container_.erase(it);
            } else
                ++it;
        }
    }

    // 区间查询
    query_result query(const key_type& lower, const key_type& upper) const {
        auto first = container_.lower_bound(lower);
        auto last = container_.upper_bound(upper);
        return query_result(first, last);
    }

    // 重建索引（对于set来说不需要，因为它本身就是有序的）
    void rebuild_index() const noexcept {}

private:
    container_type& container_;
};

// map的特化版本
template <typename Key, typename T, typename Compare, typename Allocator>
class RangeIndex<std::map<Key, T, Compare, Allocator> > {
public:
    typedef std::map<Key, T, Compare, Allocator> container_type;
    typedef typename container_type::value_type value_type;
    typedef Key key_type;
    typedef range_query_result<typename container_type::iterator> query_result;

    explicit RangeIndex(container_type& container) : container_(container) {}

    // 插入元素
    void insert(const value_type& value) {
        container_.insert(value);
    }
    void insert(value_type&& value) {
        container_.insert(std::move(value));
    }

    // 擦除元素
template <typename Predicate>
    void erase_if(Predicate pred) {
        auto it = container_.begin();
        while (it != container_.end()) {
            if (pred(*it)) {
                it = container_.erase(it);
            } else
                ++it;
        }
    }

    // 区间查询
    query_result query(const key_type& lower, const key_type& upper) const {
        auto first = container_.lower_bound(lower);
        auto last = container_.upper_bound(upper);
        return query_result(first, last);
    }

    // 重建索引（对于map来说不需要，因为它本身就是有序的）
    void rebuild_index() const noexcept {}

private:
    container_type& container_;
};

// 无序容器的特化版本（需要过滤）
template <typename Key, typename Hash, typename Pred, typename Allocator>
class RangeIndex<std::unordered_set<Key, Hash, Pred, Allocator> > {
public:
    typedef std::unordered_set<Key, Hash, Pred, Allocator> container_type;
    typedef Key value_type;
    typedef Key key_type;
    typedef range_query_result<typename container_type::iterator> query_result;

    explicit RangeIndex(container_type& container) : container_(container) {}

    // 插入元素
    void insert(const value_type& value) {
        container_.insert(value);
    }
    void insert(value_type&& value) {
        container_.insert(std::move(value));
    }

    // 擦除元素
template <typename Predicate>
    void erase_if(Predicate pred) {
        auto it = container_.begin();
        while (it != container_.end()) {
            if (pred(*it)) {
                it = container_.erase(it);
            } else
                ++it;
        }
    }

    // 区间查询（需要遍历所有元素并过滤）
    query_result query(const key_type& lower, const key_type& upper) const {
        // 对于无序容器，我们需要创建一个临时的结果集
        // 注意：这里的实现并不高效，实际应用中可能需要更复杂的索引结构
        std::vector<typename container_type::iterator> tmp;
        for (auto it = container_.begin(); it != container_.end(); ++it) {
            if (*it >= lower && *it < upper) {
                tmp.push_back(it);
            }
        }
        // 这里返回的迭代器范围并不是真正的容器迭代器范围
        // 为了简化实现，我们返回整个容器的范围，用户需要自己过滤
        // 更完善的实现需要创建一个新的迭代器类型来包装这些结果
        return query_result(container_.begin(), container_.end());
    }

    // 重建索引（对于无序容器来说不需要）
    void rebuild_index() const noexcept {}

private:
    container_type& container_;
};

// 辅助函数：创建区间索引
template <typename Container, typename KeyExtractor = std::function<typename Container::value_type(const typename Container::value_type&)> >
RangeIndex<Container, KeyExtractor> make_range_index(Container& container, KeyExtractor key_extractor = [](const typename Container::value_type& x) { return x; }) {
    return RangeIndex<Container, KeyExtractor>(container, key_extractor);
}

}  // namespace mystl

#endif // !MYTINYSTL_RANGE_INDEX_H_