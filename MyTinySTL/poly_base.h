#ifndef MYTINYSTL_POLY_BASE_H_
#define MYTINYSTL_POLY_BASE_H_

#include <utility>
#include <type_traits>
#include "type_traits.h"

namespace mystl {

// 类型擦除的基类，定义了多态容器元素的基本接口
class poly_base {
public:
  virtual ~poly_base() = default;
  virtual poly_base* clone() const = 0; // 深拷贝
  virtual poly_base* move_clone() noexcept = 0; // 移动拷贝
  virtual const void* type_ptr() const noexcept = 0; // 获取类型信息
  virtual void* type_ptr() noexcept = 0; // 获取类型信息
};// 模板派生类，实现具体类型的包装template <typename T>class poly_derived : public poly_base{public:static_assert(!std::is_array<T>::value, "Arrays are not supported in poly containers");static_assert(!std::is_same<T, void>::value, "Void type is not supported in poly containers");// 构造函数template <typename... Args, typename = std::enable_if_t<std::is_constructible<T, Args&&...>::value>>explicit poly_derived(Args&&... args) : value_(std::forward<Args>(args)...) {}// 深拷贝poly_base* clone() const override{return new poly_derived(value_);}// 移动拷贝poly_base* move_clone() noexcept override{return new poly_derived(std::move(value_));}// 获取类型信息const void* type_ptr() const noexcept override{return static_cast<const void*>(&type_);}void* type_ptr() noexcept override{return static_cast<void*>(&type_);}// 获取值const T& get() const noexcept{return value_;}T& get() noexcept{return value_;}private:static constexpr std::true_type type_;T value_;};// 辅助函数，创建poly_base指针template <typename T, typename... Args>poly_base* make_poly_base(Args&&... args){return new poly_derived<T>(std::forward<Args>(args)...);}// 类型检查辅助类template <typename Concept, typename T>struct is_model_of : std::is_base_of<Concept, T> {};// 概念检查宏（模拟C++20 Concepts）#define MYSTL_CONCEPT_CHECK(Concept, T) \static_assert(is_model_of<Concept, T>::value, "Type " #T " does not model concept " #Concept)}#endif // !MYTINYSTL_POLY_BASE_H_