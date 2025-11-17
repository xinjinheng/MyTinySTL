#ifndef MYTINYSTL_TEST_POLY_POLICY_RANGE_H_
#define MYTINYSTL_TEST_POLY_POLICY_RANGE_H_

#include "test.h"
#include "poly_vector.h"
#include "policy_vector.h"
#include "range_index.h"
#include <iostream>
#include <string>
#include <vector>

namespace mystl {
namespace test {

// 测试类型擦除的多态容器
// 定义一个图形概念（接口）
class ShapeConcept {
public:
    virtual ~ShapeConcept() = default;
    virtual double area() const = 0;
    virtual void draw() const = 0;
};

// 实现具体的图形类型
class Circle : public ShapeConcept {
public:
    Circle(double r) : radius_(r) {}
    double area() const override { return 3.14159 * radius_ * radius_; }
    void draw() const override {
        std::cout << "Drawing a circle with radius " << radius_ << std::endl;
    }
private:
    double radius_;
};

class Rectangle : public ShapeConcept {
public:
    Rectangle(double w, double h) : width_(w), height_(h) {}
    double area() const override { return width_ * height_; }
    void draw() const override {
        std::cout << "Drawing a rectangle with width " << width_ << " and height " << height_ << std::endl;
    }
private:
    double width_;
    double height_;
};

void test_poly_vector() {
    std::cout << "=== Testing Poly Vector ===" << std::endl;
    // 定义概念检查
    MYSTL_CONCEPT_CHECK(ShapeConcept, Circle);
    MYSTL_CONCEPT_CHECK(ShapeConcept, Rectangle);

    // 创建多态容器
    mystl::poly_vector<ShapeConcept> shapes;
    // 添加不同类型的图形
    shapes.emplace_back<Circle>(5.0);
    shapes.emplace_back<Rectangle>(3.0, 4.0);
    shapes.emplace_back<Circle>(2.5);

    // 使用多态接口
    double total_area = 0.0;
    for (auto shape_ptr : shapes) {
        auto shape = dynamic_cast<ShapeConcept*>(shape_ptr);
        if (shape)
            total_area += shape->area();
    }
    std::cout << "Total area of all shapes: " << total_area << std::endl;

    // 遍历并绘制所有图形
    std::cout << "Drawing all shapes:" << std::endl;
    for (auto shape_ptr : shapes) {
        auto shape = dynamic_cast<ShapeConcept*>(shape_ptr);
        if (shape)
            shape->draw();
    }

    // 测试拷贝和移动构造
    mystl::poly_vector<ShapeConcept> shapes_copy(shapes);
    std::cout << "Copied vector size: " << shapes_copy.size() << std::endl;
    
    mystl::poly_vector<ShapeConcept> shapes_move(std::move(shapes_copy));
    std::cout << "Moved vector size: " << shapes_move.size() << std::endl;
    std::cout << "Original copied vector size after move: " << shapes_copy.size() << std::endl;
}

// 测试基于策略的容器
void test_policy_vector() {
    std::cout << "\n=== Testing Policy Vector ===" << std::endl;

    // 使用默认策略
    mystl::policy_vector<int> vec1;
    vec1.push_back(1);
    vec1.push_back(2);
    vec1.push_back(3);
    EXPECT_EQ(vec1.size(), 3);
    std::cout << "Default policy vector size: " << vec1.size() << std::endl;

    // 使用自定义策略
    struct MyAllocPolicy {
        static int* allocate(size_t n) {
            return static_cast<int*>(malloc(n * sizeof(int)));
        }
        static void deallocate(int* p, size_t n) {
            free(p);
        }
    };

    struct MyBoundsCheckPolicy {
        template <typename Iterator, typename Size>
        static void check_range(Iterator begin, Iterator end, Size n) {
            if (n >= static_cast<Size>(end - begin)) {
                std::cerr << "Custom bounds check: Index out of range!" << std::endl;
                throw std::out_of_range("Index out of range");
            }
        }
    };

    struct MyPolicyConfig {
        typedef MyAllocPolicy alloc_policy;
        typedef mystl::NoThreadPolicy thread_policy;
        typedef MyBoundsCheckPolicy bounds_check_policy;
        typedef mystl::ReleaseIteratorPolicy iterator_policy;
    };

    mystl::policy_vector<int, MyPolicyConfig> vec2;
    vec2.push_back(4);
    vec2.push_back(5);
    vec2.push_back(6);
    EXPECT_EQ(vec2.size(), 3);
    std::cout << "Custom policy vector size: " << vec2.size() << std::endl;

    try {
        vec2.at(10); // 这会触发边界检查
        EXPECT_TRUE(false); // 不应该到达这里
    } catch (const std::out_of_range& e) {
        std::cout << "Caught expected out_of_range exception" << std::endl;
        EXPECT_TRUE(true);
    }
}

// 测试自适应区间查询与索引算法
void test_range_index() {
    std::cout << "\n=== Testing Range Index ===" << std::endl;

    // 测试vector的区间索引
    mystl::vector<int> vec = {1, 3, 5, 7, 9, 2, 4, 6, 8, 10};
    auto vec_index = mystl::make_range_index(vec);
    vec_index.rebuild_index();

    std::cout << "Vector after sorting: ";
    for (int x : vec)
        std::cout << x << " ";
    std::cout << std::endl;

    auto vec_result = vec_index.query(3, 7);
    std::cout << "Range [3,7) in vector: ";
    int count = 0;
    for (auto it = vec_result.begin(); it != vec_result.end(); ++it) {
        if (*it >= 3 && *it < 7) {
            std::cout << *it << " ";
            count++;
        }
    }
    std::cout << std::endl;
    EXPECT_GT(count, 0);

    // 测试set的区间索引
    mystl::set<int> s = {2, 4, 6, 8, 10, 1, 3, 5, 7, 9};
    auto set_index = mystl::make_range_index(s);
    auto set_result = set_index.query(3, 7);
    std::cout << "Range [3,7) in set: ";
    count = 0;
    for (auto it = set_result.begin(); it != set_result.end(); ++it) {
        std::cout << *it << " ";
        count++;
    }
    std::cout << std::endl;
    EXPECT_EQ(count, 4); // 3,4,5,6

    // 测试map的区间索引
    mystl::map<int, std::string> m = {{1, "a"}, {2, "b"}, {3, "c"}, {4, "d"}, {5, "e"}};
    auto map_index = mystl::make_range_index(m);
    auto map_result = map_index.query(2, 5);
    std::cout << "Range [2,5) in map: ";
    count = 0;
    for (auto it = map_result.begin(); it != map_result.end(); ++it) {
        std::cout << "(" << it->first << ", " << it->second << ") ";
        count++;
    }
    std::cout << std::endl;
    EXPECT_EQ(count, 3); // (2,b), (3,c), (4,d)
}

void run_poly_policy_range_tests() {
    test_poly_vector();
    test_policy_vector();
    test_range_index();
}

} // namespace test
} // namespace mystl

#endif // !MYTINYSTL_TEST_POLY_POLICY_RANGE_H_