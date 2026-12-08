# MySTL

这是一个std标准库里的STL容器的个人实现。

在本项目中，我不仅会深入每个容器的底层原理，实现和其相同的功能，同时也不会仅仅局限于STL容器，会加入更多其他的数据结构或功能容器。

本项目的所有容器都会在mtd命名空间内，详细的解释文章在我的个人技术博客[tech-blog](https://tech-manjin.pages.dev)
，参考教程有彭于斌老师的现代C++编程实战。

## 目前实现

| 文件名                                       | 内容                              |
|----------------------------------------------|-----------------------------------|
| [Function](mtd/Function.hpp)                 | std::function的模拟实现           |
| [MoveOnlyFunction](mtd/MoveOnlyFunction.hpp) | std::move_only_function的模拟实现 |
| [magic_enum](tools/magic_enum.hpp)           | 使用编译器反射获取枚举类型名称    |
| [UniquePtr](mtd/UniquePtr.hpp)               | 独占所有权智能指针unique_ptr      |
| [SharedPtr](mtd/SharedPtr.hpp)               | 共享所有权shared_ptr与weak_ptr    |
| [Array](mtd/Array.hpp)                       | 固定大小数组Array                 |
| [Vector](mtd/Vector.hpp)                     | 动态数组vector                    |
|                                              |                                   |
|                                              |                                   |