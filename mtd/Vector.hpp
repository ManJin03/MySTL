//
// Created by 33550 on 2026/12/8.
//
#pragma once
#include<utility>
#include <cstddef>
#include <cstring>
#include<stdexcept>
#include<assert.h>

namespace mtd
{
    template <typename T , typename Alloc = std::allocator<T>>
    class Vector
    {
        using value_type = T;
        using size_type = std::size_t;
        using iterator = T*;
        using const_iterator = const T*;
        using reference = T&;
        using const_reference = const T&;
        using pointer = T*;
        using const_pointer = const T*;
        /*  m_capacity>=m_size
         *  if m_capacity == 0,m_data=nullptr
         */
        value_type* m_data;
        size_type m_size;
        size_type m_capacity;
        [[no_unique_address]] Alloc m_allocator;

    public:
        Vector() noexcept
            : Vector(Alloc()) {}

        explicit Vector(const Alloc& alloc)
            : m_allocator(alloc)
        {
            m_capacity = m_size = 0;
            m_data = nullptr;
        }

        explicit Vector(const size_type count , const Alloc& alloc = Alloc())
            : m_allocator(alloc)
        {
            m_capacity = m_size = count;
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
                for (size_type i = 0 ; i < count ; ++i) {
                    std::construct_at(&m_data[i]);
                }
            }
        }

        Vector(const size_type count , const value_type& value , const Alloc& alloc = Alloc())
            : m_allocator(alloc)
        {
            m_capacity = m_size = count;
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
                for (size_type i = 0 ; i < count ; ++i) {
                    std::construct_at(&m_data[i] , value);
                }
            }
        }


        template <std::random_access_iterator InputIt>
        Vector(InputIt first , InputIt last , const Alloc& alloc = Alloc())
            : m_allocator(alloc)
        {
            const size_type n = std::distance(first , last);
            m_size = m_capacity = n;
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
                for (size_type i = 0 ; i < n ; ++i) {
                    std::construct_at(&m_data[i] , *first);
                    ++first;
                }
            }
        }

        Vector(const Vector& other)
            : m_allocator(other.get_allocator())
        {
            m_size = m_capacity = other.size();
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
                for (size_type i = 0 ; i < size() ; ++i) {
                    std::construct_at(&m_data[i] , std::as_const(other[i]));
                }
            }
        }

        Vector(const Vector& other , const Alloc& alloc)
            : m_allocator(alloc)
        {
            m_size = m_capacity = other.size();
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
                for (size_type i = 0 ; i < size() ; ++i) {
                    std::construct_at(&m_data[i] , std::as_const(other[i]));
                }
            }
        }

        Vector(Vector&& other) noexcept
            : m_allocator(other.get_allocator())
        {
            m_data = std::exchange(other.m_data , nullptr);
            m_size = std::exchange(other.m_size , 0);
            m_capacity = std::exchange(other.m_capacity , 0);
        }

        Vector(Vector&& other , const Alloc& alloc) noexcept
            : m_allocator(alloc)
        {
            m_data = std::exchange(other.m_data , nullptr);
            m_size = std::exchange(other.m_size , 0);
            m_capacity = std::exchange(other.m_capacity , 0);
        }

        Vector(std::initializer_list<value_type> list , const Alloc& alloc = Alloc())
            : Vector(list.begin() , list.end() , alloc) {}

        Vector& operator=(const Vector& other)
        {
            Vector(other).swap(*this);
            return *this;
        }

        Vector& operator=(Vector&& other) noexcept
        {
            Vector(std::move(other)).swap(*this);
            return *this;
        }

        Vector& operator=(std::initializer_list<value_type> list)
        {
            Vector(list , get_allocator()).swap(*this);
            return *this;
        }


        ~Vector() noexcept
        {
            if (capacity() != 0) {
                m_allocator.deallocate(data() , capacity());
            }
        }

        Vector& assign(const size_type n , const value_type& value)
        {
            Vector(n , value , get_allocator()).swap(*this);
            return *this;
        }

        template <std::random_access_iterator InputIt>
        Vector& assign(InputIt first , InputIt last)
        {
            Vector(first , last , get_allocator()).swap(*this);
            return *this;
        }

        Vector& assign(std::initializer_list<value_type> list)
        {
            return assign(list.begin() , list.end());
        }

        void clear() noexcept
        {
            resize(0);
        }

        void resize(const size_type n)
        {
            if (n < size()) {
                for (int i = n ; i < size() ; ++i) {
                    std::destroy_at(&m_data[i]);
                }
            }
            else if (n > size()) {
                reserve(n);
                for (int i = size() ; i < n ; ++i) {
                    std::construct_at(&m_data[i]);
                }
            }
            m_size = n;
        }

        void resize(const size_type n , const value_type& value)
        {
            if (n < size()) {
                for (int i = n ; i < size() ; ++i) {
                    std::destroy_at(&m_data[i]);
                }
            }
            else if (n > size()) {
                reserve(n);
                for (int i = size() ; i < n ; ++i) {
                    std::construct_at(&m_data[i] , value);
                }
            }
            m_size = n;
        }

        void shrink_to_fit()
        {
            auto old_data = data();
            auto old_cap = capacity();
            m_capacity = size();
            if (m_capacity == 0) {
                m_data = nullptr;
            }
            else {
                m_data = m_allocator.allocate(capacity());
            }
            if (old_data) {
                for (size_type i = 0 ; i < size() ; ++i) {
                    std::construct_at(&m_data[i] , std::move_if_noexcept(old_data[i]));
                    std::destroy_at(&old_data[i]);
                }
                m_allocator.deallocate(old_data , old_cap);
            }
        }

        void reserve(const size_type n)
        {
            if (n <= capacity())[[likely]] { return; }
            auto old_data = data();
            auto old_cap = capacity();
            m_capacity = std::max(n , capacity() * 2);
            m_data = m_allocator.allocate(capacity());
            if (old_data) {
                for (size_type i = 0 ; i < size() ; ++i) {
                    std::construct_at(&m_data[i] , std::move_if_noexcept(old_data[i]));
                    std::destroy_at(&old_data[i]);
                }
                m_allocator.deallocate(old_data , old_cap);
            }
        }

        void swap(Vector& that) noexcept
        {
            std::swap(m_data , that.m_data);
            std::swap(m_size , that.m_size);
            std::swap(m_capacity , that.m_capacity);
            std::swap(m_allocator , that.m_allocator);
        }


        template <typename... Args>
        iterator emplace(const_iterator position , Args&&... args)
        {
            size_type index = position - begin();
            reserve(size() + 1);
            m_size++;
            for (size_type i = size() - 1 ; i > index ; --i) {
                std::construct_at(&m_data[i] , std::move_if_noexcept(m_data[i - 1]));
                std::destroy_at(&m_data[i - 1]);
            }
            std::construct_at(&m_data[index] , std::forward<Args>(args)...);
            return begin() + index;
        }

        template <typename... Args>
        reference emplace_back(Args&&... args)
        {
            reserve(size() + 1);
            std::construct_at(&m_data[m_size] , std::forward<Args>(args)...);
            m_size++;
            return back();
        }

        iterator insert(const_iterator position , const value_type& value)
        {
            size_type index = position - begin();
            reserve(size() + 1);
            m_size++;
            for (size_type i = size() - 1 ; i > index ; --i) {
                std::construct_at(&m_data[i] , std::move_if_noexcept(m_data[i - 1]));
                std::destroy_at(&m_data[i - 1]);
            }
            std::construct_at(&m_data[index] , value);
            return begin() + index;
        }

        iterator insert(const_iterator position , value_type&& value)
        {
            size_type index = position - begin();
            reserve(size() + 1);
            m_size++;
            for (size_type i = size() - 1 ; i > index ; --i) {
                std::construct_at(&m_data[i] , std::move_if_noexcept(m_data[i - 1]));
                std::destroy_at(&m_data[i - 1]);
            }
            std::construct_at(&m_data[index] , std::move(value));
            return begin() + index;
        }

        iterator insert(const_iterator position , const size_type n , const value_type& value)
        {
            const size_type index = position - begin();
            reserve(size() + n);
            m_size += n;
            for (size_type i = size() - 1 ; i >= index + n ; --i) {
                std::construct_at(&m_data[i] , std::move_if_noexcept(m_data[i - n]));
                std::destroy_at(&m_data[i - n]);
            }
            for (size_type i = index ; i < index + n ; ++i) {
                std::construct_at(&m_data[i] , value);
            }
            return begin() + index;
        }

        template <std::random_access_iterator InputIt>
        iterator insert(const_iterator position , InputIt first , InputIt last)
        {
            const size_type index = position - begin();
            const size_type n = std::distance(first , last);
            reserve(size() + n);
            m_size += n;
            for (size_type i = size() - 1 ; i >= index + n ; --i) {
                std::construct_at(&m_data[i] , std::move_if_noexcept(m_data[i - n]));
                std::destroy_at(&m_data[i - n]);
            }
            for (size_type i = index ; i < index + n ; ++i) {
                std::construct_at(&m_data[i] , *first);
                ++first;
            }
            return begin() + index;
        }

        iterator insert(const_iterator position , std::initializer_list<value_type> list)
        {
            return insert(position , list.begin() , list.end());
        }

        iterator erase(const_iterator position) noexcept
        {
            const size_type index = position - begin();
            for (size_type i = index + 1 ; i < size() ; ++i) {
                m_data[i - 1] = std::move(m_data[i]);
            }
            resize(size() - 1);
            return begin() + index;
        }

        iterator erase(const_iterator index_beg , const_iterator index_end) noexcept
        {
            const size_type index = index_beg - begin();
            const size_type diff = index_end - index_beg;
            for (size_type i = index_end - begin() ; i < size() ; ++i) {
                m_data[i - diff] = std::move(m_data[i]);
            }
            resize(size() - diff);
            return begin() + index;
        }

        void push_back(const value_type& value)
        {
            reserve(size() + 1);
            std::construct_at(&m_data[m_size] , value);
            m_size++;
        }

        void push_back(value_type&& value)
        {
            reserve(size() + 1);
            std::construct_at(&m_data[m_size] , std::move(value));
            m_size++;
        }

        void pop_back()
        {
            assert(!empty());
            resize(size() - 1);
        }

        bool empty() const noexcept
        {
            return size() == 0;
        }

        size_type size() const noexcept
        {
            return m_size;
        }

        static constexpr std::size_t max_size() noexcept
        {
            return std::numeric_limits<std::size_t>::max() / sizeof(T);
        }

        size_type capacity() const noexcept
        {
            return m_capacity;
        }

        Alloc get_allocator() const noexcept
        {
            return m_allocator;
        }

        reference operator[](const size_type index)
        {
            return m_data[index];
        }

        const_reference operator[](const size_type index) const
        {
            return m_data[index];
        }

        reference at(const size_type index)
        {
            if (index >= size())[[unlikely]] {
                throw std::out_of_range("index out of range");
            }
            return m_data[index];
        }

        const_reference at(const size_type index) const
        {
            if (index >= size())[[unlikely]] {
                throw std::out_of_range("index out of range");
            }
            return m_data[index];
        }

        pointer data() noexcept
        {
            return m_data;
        }

        const_pointer data() const noexcept
        {
            return m_data;
        }

        reference front() noexcept
        {
            return operator[](0);
        }

        const_reference front() const noexcept
        {
            return operator[](0);
        }

        reference back() noexcept
        {
            return operator[](size() - 1);
        }

        const_reference back() const noexcept
        {
            return operator[](size() - 1);
        }

        iterator begin() noexcept
        {
            return m_data;
        }

        const_iterator begin() const noexcept
        {
            return m_data;
        }

        iterator end() noexcept
        {
            return m_data + m_size;
        }

        const_iterator end() const noexcept
        {
            return m_data + m_size;
        }
    };
}
