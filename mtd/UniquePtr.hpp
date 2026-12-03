//
// Created by 33550 on 2026/12/2.
//
#pragma once

#include <utility>

namespace mtd
{
    template <typename T>
    struct _DefaultDeleter
    {
        void operator ()(T* p) const
        {
            delete p;
        }
    };

    template <typename T>
    struct _DefaultDeleter<T[]>
    {
        void operator ()(T* p) const
        {
            delete[] p;
        }
    };

    template <typename T , typename DT=_DefaultDeleter<T>>
    class UniquePtr
    {
        T* m_p;
        [[no_unique_address]] DT m_deleter;

    public:
        using element_type = T;
        using pointer = T*;
        using deleter_type = DT;

        UniquePtr (std::nullptr_t =
        nullptr
        )
        noexcept
        :
        m_p (



        nullptr
        )
 {};

        explicit UniquePtr(T* p) noexcept : m_p(p) {}

        template <typename U , typename DU>
            requires(std::convertible_to<U*,T*>)
        UniquePtr(UniquePtr<U,DU> that) : m_p(that.release()) {}

        UniquePtr(const UniquePtr&) = delete;

        UniquePtr& operator=(const UniquePtr&) = delete;

        UniquePtr(UniquePtr&& that) noexcept : m_p(that.m_p)
        {
            that.m_p = nullptr;
        };

        UniquePtr& operator=(UniquePtr&& that) noexcept
        {
            if (this != &that) {
                if (m_p) { m_deleter(m_p); }
                m_p = std::exchange(that.m_p , nullptr);
            }
            return *this;
        }

        ~UniquePtr()
        {
            if (m_p) { m_deleter(m_p); }
        }


        T* operator->() const noexcept { return m_p; }

        std::add_lvalue_reference_t<T> operator*() const noexcept { return *m_p; }

        T* release() noexcept { return std::exchange(m_p , nullptr); }

        void reset(T* p = nullptr) noexcept
        {
            if (m_p) { m_deleter(m_p); }
            m_p = p;
        }

        void swap(UniquePtr& that) noexcept { std::swap(m_p , that.m_p); }
        T* get() const noexcept { return m_p; }
        DT get_deleter() const noexcept { return m_deleter; }
        operator bool() const noexcept { return m_p != nullptr; }
    };

    template <typename T , typename DT>
    class UniquePtr<T[],DT> : UniquePtr<T,DT>
    {
    public:
        using UniquePtr<T,DT>::UniquePtr;

        std::add_lvalue_reference_t<T> operator[](std::size_t i) const
        {
            return this->get()[i];
        }
    };

    template <typename T , typename... Args>
        requires(!std::is_array_v<T>)
    UniquePtr<T> MakeUnique(Args&&... args)
    {
        return UniquePtr<T>(new T(std::forward<Args>(args)...));
    }

    template <typename T>
        requires(std::is_unbounded_array_v<T>)
    UniquePtr<T> MakeUnique(const std::size_t num)
    {
        return UniquePtr<T>(new std::remove_extent_t<T>[num]);
    }

    template <typename T>
        requires(!std::is_array_v<T>)
    UniquePtr<T> MakeUniqueForOverwrite()
    {
        return UniquePtr<T>(new T);
    }

    template <typename T>
        requires(std::is_unbounded_array_v<T>)
    UniquePtr<T> MakeUniqueForOverwrite(const std::size_t num)
    {
        return UniquePtr<T>(new std::remove_extent_t<T>[num]);
    }
}
