//
// Created by 33550 on 2026/12/7.
//
#pragma once
#include <stdexcept>
#include <type_traits>

namespace mtd
{
    template <typename T , std::size_t N>
    struct Array
    {
        using size_type = std::size_t;
        using value_type = T;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = value_type*;
        using const_pointer = const value_type*;

        T m_data[N];

        bool operator==(const Array& array) noexcept
        {
            return std::equal(begin() , end() , array.begin());
        }

        reference at(size_type index)
        {
            if (index >= N) [[unlikely]] {
                throw std::out_of_range("index out of range");
            }
            return m_data[index];
        }

        const_reference at(size_type index) const
        {
            if (index >= N) [[unlikely]] {
                throw std::out_of_range("index out of range");
            }
            return m_data[index];
        }

        reference operator[](size_type index)
        {
            return m_data[index];
        }

        const_reference operator[](size_type index) const
        {
            return m_data[index];
        }

        reference front()
        {
            return m_data[0];
        }

        const_reference front() const
        {
            return m_data[0];
        }

        reference back()
        {
            return m_data[N - 1];
        }

        const_reference back() const
        {
            return m_data[N - 1];
        }

        pointer data() noexcept
        {
            return m_data;
        }

        const_pointer data() const noexcept
        {
            return m_data;
        }

        static constexpr size_type size() noexcept
        {
            return N;
        }

        static constexpr bool empty() noexcept
        {
            return false;
        }

        pointer begin()
        {
            return m_data;
        }

        const_pointer begin() const
        {
            return m_data;
        }

        const_pointer cbegin() const
        {
            return m_data;
        }

        pointer end()
        {
            return m_data + N;
        }

        const_pointer end() const
        {
            return m_data + N;
        }

        const_pointer cend() const
        {
            return m_data + N;
        }

        void fill(const_reference value) noexcept(std::is_nothrow_copy_assignable_v<T>)
        {
            for (auto& it : m_data) {
                it = value;
            }
        }

        void swap(Array& array) noexcept(std::is_nothrow_swappable_v<T>)
        {
            for (size_type i = 0 ; i < N ; ++i) {
                std::swap(m_data[i] , array[i]);
            }
        }
    };

    template <typename T>
    struct Array<T,0>
    {
        using size_type = std::size_t;
        using value_type = std::remove_reference_t<T>;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = value_type*;
        using const_pointer = const value_type*;

    public:
        reference at(size_type index)
        {
            throw std::out_of_range("index out of range");
        }

        const_reference at(size_type index) const
        {
            throw std::out_of_range("index out of range");
        }

        reference operator[](size_type index)
        {
            throw std::out_of_range("index out of range");
        }

        const_reference operator[](size_type index) const
        {
            throw std::out_of_range("index out of range");
        }

        reference front()
        {
            throw std::out_of_range("index out of range");
        }

        const_reference front() const
        {
            throw std::out_of_range("index out of range");
        }

        reference back()
        {
            throw std::out_of_range("index out of range");
        }

        const_reference back() const
        {
            throw std::out_of_range("index out of range");
        }

        pointer data() noexcept
        {
            throw std::out_of_range("index out of range");
        }

        const_pointer data() const noexcept
        {
            throw std::out_of_range("index out of range");
        }

        static constexpr size_type size() noexcept
        {
            return 0;
        }

        static constexpr bool empty() noexcept
        {
            return true;
        }

        pointer begin()
        {
            throw std::out_of_range("index out of range");
        }

        const_pointer begin() const
        {
            throw std::out_of_range("index out of range");
        }

        const_pointer cbegin() const
        {
            throw std::out_of_range("index out of range");
        }

        pointer end()
        {
            throw std::out_of_range("index out of range");
        }

        const_pointer end() const
        {
            throw std::out_of_range("index out of range");
        }

        const_pointer cend() const
        {
            throw std::out_of_range("index out of range");
        }

        void fill(const_reference value) noexcept(std::is_nothrow_copy_assignable_v<T>)
        {
            throw std::out_of_range("index out of range");
        }

        void swap(Array& array) noexcept(std::is_nothrow_swappable_v<T>)
        {
            throw std::out_of_range("index out of range");
        }
    };

    template <typename T , typename... Y>
    Array(T , Y...) -> Array<std::enable_if_t < (std::is_same_v<T,Y> && ...),T> ,



    1
    +
    sizeof
    ...
    (Y)
    >;
}
