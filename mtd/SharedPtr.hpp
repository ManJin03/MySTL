//
// Created by 33550 on 2026/12/3.
//
#pragma once


#include "UniquePtr.hpp"
#include <atomic>

namespace mtd
{
    struct _SpCounterBase
    {
        std::atomic<size_t> m_shared_count;
        explicit _SpCounterBase() noexcept : m_shared_count(1) {}

        _SpCounterBase(_SpCounterBase&&) = delete;

        void incref() noexcept
        {
            m_shared_count.fetch_add(1 , std::memory_order_relaxed);
        }

        void decref() noexcept
        {
            if (m_shared_count.fetch_sub(1 , std::memory_order_relaxed) == 1) {
                delete this;
            }
        }

        size_t cntref() const noexcept { return m_shared_count.load(std::memory_order_relaxed); }

        virtual ~_SpCounterBase() = default;
    };

    template <typename T , typename Deleter>
    struct _SpCounterImpl final : _SpCounterBase
    {
        T* m_data;
        [[no_unique_address]] Deleter m_deleter;
        explicit _SpCounterImpl(T* p) noexcept : m_data(p) {}

        explicit _SpCounterImpl(T* p , Deleter deleter) noexcept
            : m_data(p), m_deleter(std::move(deleter)) {}

        ~_SpCounterImpl() override
        {
            m_deleter(m_data);
        }
    };

    template <typename T>
    class SharedPtr
    {
        T* m_ptr;
        _SpCounterBase* m_refcount;

        template <typename>
        friend class SharedPtr;

    public:
        using element_type = T;
        using pointer = T*;

        SharedPtr (std::nullptr_t =
        nullptr
        )
        noexcept
        :
        m_ptr (



        nullptr
        )
        ,
        m_refcount (



        nullptr
        )
 {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p)
            : m_ptr(p),
              m_refcount(new _SpCounterImpl<Y,_DefaultDeleter<Y>>(p)) {};

        template <typename Y , typename DT>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p , DT deleter)
            : m_ptr(p),
              m_refcount(new _SpCounterImpl<Y,DT>(p , std::move(deleter))) {};

        template <typename Y , typename DT>
        SharedPtr(UniquePtr<Y,DT>&& p)
            : SharedPtr(p.release() , p.get_deleter()) {}

        SharedPtr(const SharedPtr& that) noexcept
            : m_ptr(that.get()),
              m_refcount(that.m_refcount)
        {
            if (m_refcount) { m_refcount->incref(); }
        }

        SharedPtr(SharedPtr&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_refcount(std::exchange(that.m_refcount , nullptr)) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr(SharedPtr<Y>&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_refcount(std::exchange(that.m_refcount , nullptr)) {}

        template <typename U>
        SharedPtr(const SharedPtr<U>& that , T* p) noexcept
            : m_ptr(p),
              m_refcount(that.m_refcount)
        {
            if (m_refcount) { m_refcount->incref(); }
        }

        template <typename U>
        SharedPtr(SharedPtr<U>&& that , T* p)
            : m_ptr(std::exchange(p , nullptr)),
              m_refcount(std::exchange(that.m_refcount , nullptr)) {}

        SharedPtr operator=(const SharedPtr& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->decref(); }
                m_ptr = that.m_ptr;
                m_refcount = that.m_refcount;
                if (m_refcount) { m_refcount->incref(); }
            }
            return *this;
        }


        SharedPtr& operator=(SharedPtr&& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->decref(); }
                m_ptr = std::exchange(that.m_ptr , nullptr);
                m_refcount = std::exchange(that.m_refcount , nullptr);
            }
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr operator=(const SharedPtr<Y>& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->decref(); }
                m_ptr = that.m_ptr;
                m_refcount = that.m_refcount;
                if (m_refcount) { m_refcount->incref(); }
            }
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr& operator=(SharedPtr<Y>&& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->decref(); }
                m_ptr = std::exchange(that.m_ptr , nullptr);
                m_refcount = std::exchange(that.m_refcount , nullptr);
            }
            return *this;
        }

        void reset() noexcept
        {
            if (m_refcount) { m_refcount->decref(); }
            m_refcount = nullptr;
            m_ptr = nullptr;
        }

        template <typename Y>
        void reset(Y* p)
        {
            if (m_refcount) { m_refcount->decref(); }
            m_ptr = p;
            m_refcount = new _SpCounterImpl<Y,_DefaultDeleter<Y>>(p);
        }

        template <typename Y , typename Deleter>
        void reset(Y* p , Deleter deleter)
        {
            if (m_refcount) { m_refcount->decref(); }
            m_ptr = p;
            m_refcount = new _SpCounterImpl<Y,Deleter>(p , std::move(deleter));
        }

        ~SharedPtr()
        {
            if (m_refcount) { m_refcount->decref(); }
        }

        [[nodiscard]] size_t use_count() const noexcept
        {
            return m_refcount ? m_refcount->cntref() : 0;
        }

        [[nodiscard]] bool unique() const noexcept
        {
            return m_refcount ? use_count() == 1 : true;
        }

        template <typename Y>
        bool operator==(const SharedPtr<Y>& that) const noexcept
        {
            return m_ptr == that.m_ptr;
        };

        template <typename Y>
        auto operator<=>(const SharedPtr<Y>& that) const noexcept
        {
            return m_ptr <=> that.m_ptr;
        };

        template <typename Y>
        bool owner_before(const SharedPtr<Y>& that) const noexcept
        {
            return m_refcount < that.m_refcount;
        };

        template <typename Y>
        bool owner_equal(const SharedPtr<Y>& that) const noexcept
        {
            return m_refcount == that.m_refcount;
        };

        void swap(SharedPtr& that) noexcept
        {
            std::swap(m_ptr , that.m_ptr);
            std::swap(m_refcount , that.m_refcount);
        }


        [[nodiscard]] T* get() const noexcept
        {
            return m_ptr;
        }

        T* operator->() const noexcept
        {
            return m_ptr;
        }

        std::add_lvalue_reference_t<T> operator*() const noexcept
        {
            return *m_ptr;
        }

        explicit operator bool() const noexcept
        {
            return m_ptr != nullptr;
        }
    };

    template <typename T>
    class SharedPtr<T[]> : SharedPtr<T>
    {
        using SharedPtr<T>::SharedPtr;

        std::add_lvalue_reference_t<T> operator[](size_t i) const noexcept
        {
            return this->get()[i];
        };
    };

    template <typename T , typename... Args>
    SharedPtr<T> MakeShared(Args&&... args)
    {
        return SharedPtr<T>(new T(std::forward<Args>(args)...));
    }

    template <typename T , typename U>
    SharedPtr<T> staticPointerCast(const SharedPtr<U>& p)
    {
        return SharedPtr<T>(p , static_cast<T*>(p.get()));
    }

    template <typename T , typename U>
    SharedPtr<T> constPointerCast(const SharedPtr<U>& p)
    {
        return SharedPtr<T>(p , const_cast<T*>(p.get()));
    }

    template <typename T , typename U>
    SharedPtr<T> reinterpretPointerCast(const SharedPtr<U>& p)
    {
        return SharedPtr<T>(p , reinterpret_cast<T*>(p.get()));
    }

    template <typename T , typename U>
    SharedPtr<T> dynamicPointerCast(const SharedPtr<U>& p)
    {
        T* t = dynamic_cast<T*>(p.get());
        if (t != nullptr) {
            return SharedPtr<T>(p , t);
        }
        return nullptr;
    }
}
