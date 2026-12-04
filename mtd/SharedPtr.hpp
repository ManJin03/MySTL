//
// Created by 33550 on 2026/12/3.
//
#pragma once


#include "UniquePtr.hpp"
#include <atomic>
#include <algorithm>
#include <memory>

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

    template <typename T , typename DT>
    struct _SpCounterImpl final : _SpCounterBase
    {
        T* m_data;
        [[no_unique_address]] DT m_deleter;
        explicit _SpCounterImpl(T* p) noexcept : m_data(p) {}

        explicit _SpCounterImpl(T* p , DT deleter) noexcept
            : m_data(p), m_deleter(std::move(deleter)) {}

        ~_SpCounterImpl() override
        {
            m_deleter(m_data);
        }
    };

    template <typename T , typename DT>
    struct _SpCounterFused final : _SpCounterBase
    {
        T* m_data;
        void* m_mem;
        [[no_unique_address]] DT m_deleter;

        explicit _SpCounterFused(T* p , void* mem , DT deleter) noexcept
            : m_data(p),
              m_mem(mem),
              m_deleter(std::move(deleter)) {}

        ~_SpCounterFused() override
        {
            m_deleter(m_data);
        }

        void operator delete(void* mem) noexcept
        {
            ::operator delete(mem , std::align_val_t(std::max(alignof(T) , alignof(_SpCounterFused))));
        }
    };

    template <typename T>
    class SharedPtr
    {
        T* m_ptr;
        _SpCounterBase* m_refcount;

        template <typename>
        friend class SharedPtr;

        SharedPtr(T* p , _SpCounterBase* refcount) noexcept
            : m_ptr(p),
              m_refcount(refcount) {}

    public:
        using element_type = T;
        using pointer = T*;

        SharedPtr(std::nullptr_t = nullptr) noexcept
            : m_ptr(nullptr)
              , m_refcount(nullptr) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p)
            : m_ptr(p),
              m_refcount(new _SpCounterImpl<Y,_DefaultDeleter<Y>>(p))
        {
            _S_setEnableSharedFromThis(m_ptr , m_refcount);
        };

        template <typename Y , typename DT>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p , DT deleter)
            : m_ptr(p),
              m_refcount(new _SpCounterImpl<Y,DT>(p , std::move(deleter)))
        {
            _S_setEnableSharedFromThis(m_ptr , m_refcount);
        };

        template <typename Y , typename DT>
        SharedPtr(UniquePtr<Y,DT>&& p)
            : SharedPtr(p.release() , p.get_deleter())
        {
            _S_setEnableSharedFromThis(m_ptr , m_refcount);
        }

        template <typename Y>
        friend SharedPtr<Y> _S_makeShared(Y* p , _SpCounterBase* refcount) noexcept;

        SharedPtr(const SharedPtr& that) noexcept
            : m_ptr(that.get()),
              m_refcount(that.m_refcount)
        {
            if (m_refcount) { m_refcount->incref(); }
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr(const SharedPtr<Y>& that) noexcept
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

        template <typename Y>
        SharedPtr(const SharedPtr<Y>& that , T* p) noexcept
            : m_ptr(p),
              m_refcount(that.m_refcount)
        {
            if (m_refcount) { m_refcount->incref(); }
        }

        template <typename Y>
        SharedPtr(SharedPtr<Y>&& that , T* p)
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

    template <typename T>
    SharedPtr<T> _S_makeShared(T* p , _SpCounterBase* refcount) noexcept
    {
        return SharedPtr<T>(p , refcount);
    }

    template <typename T>
    class EnableSharedFromThis
    {
        _SpCounterBase* m_refcount;

    public:
        EnableSharedFromThis() noexcept = default;

        SharedPtr<T> shared_from_this() noexcept
        {
            if (!m_refcount) { throw std::bad_weak_ptr(); }
            m_refcount->incref();
            return _S_makeShared(static_cast<T*>(this) , m_refcount);
        }

        const SharedPtr<T> shared_from_this() const noexcept
        {
            if (!m_refcount) { throw std::bad_weak_ptr(); }
            m_refcount->incref();
            return _S_makeShared(static_cast<const T*>(this) , m_refcount);
        }

        template <typename Y>
        friend void _S_setEnableSharedFromThisCounter(EnableSharedFromThis<Y>* p , _SpCounterBase* refcount) noexcept;
    };

    template <typename T>
    void _S_setEnableSharedFromThisCounter(EnableSharedFromThis<T>* p , _SpCounterBase* refcount) noexcept
    {
        p->m_refcount = refcount;
    };

    template <typename T>
    void _S_setEnableSharedFromThis(T* p , _SpCounterBase* refcount) noexcept
    {
        if constexpr (std::convertible_to<T*,EnableSharedFromThis<T>*>) {
            _S_setEnableSharedFromThisCounter(static_cast<EnableSharedFromThis<T>*>(p) , refcount);
        }
    }

    template <typename T>
    constexpr T round_up(T value , T align) noexcept
    {
        return (value + align - 1) & ~(align - 1);
    }

    template <typename T , typename... Args>
        requires(!std::is_array_v<T>)
    SharedPtr<T> MakeShared(Args&&... args)
    {
        auto deleter = [] (T* p)
        {
            p->~T();
        };
        using Counter = _SpCounterFused<T,decltype(deleter)>;
        constexpr size_t offset = round_up(sizeof(Counter) , alignof(T));
        constexpr size_t align = std::max(alignof(Counter) , alignof(T));
        constexpr size_t size = offset + sizeof(T);
        void* mem = ::operator new(size , std::align_val_t(align));
        Counter* counter = reinterpret_cast<Counter*>(mem);
        T* object = reinterpret_cast<T*>(reinterpret_cast<char*>(counter) + offset);
        try {
            new(object) T(std::forward<Args>(args)...);
        } catch (...) {
            ::operator delete(object , std::align_val_t(align));
            throw;
        }
        new(counter) Counter(object , mem , deleter);
        _S_setEnableSharedFromThis(object , counter);
        return _S_makeShared(object , counter);
    }

    template <typename T>
        requires(!std::is_array_v<T>)
    SharedPtr<T> MakeSharedForOverwrite()
    {
        auto deleter = [] (T* p)
        {
            p->~T();
        };
        using Counter = _SpCounterFused<T,decltype(deleter)>;
        constexpr size_t offset = round_up(sizeof(Counter) , alignof(T));
        constexpr size_t align = std::max(alignof(Counter) , alignof(T));
        constexpr size_t size = offset + sizeof(T);
        void* mem = ::operator new(size , std::align_val_t(align));
        Counter* counter = reinterpret_cast<Counter*>(mem);
        T* object = reinterpret_cast<T*>(reinterpret_cast<char*>(counter) + offset);
        try {
            new(object) T;
        } catch (...) {
            ::operator delete(object , std::align_val_t(align));
            throw;
        }
        new(counter) Counter(object , mem , deleter);
        _S_setEnableSharedFromThis(object , counter);
        return _S_makeShared(object , counter);
    }

    template <typename T>
        requires(std::is_unbounded_array_v<T>)
    SharedPtr<T> MakeShared(size_t len)
    {
        std::remove_extent_t<T>* p = new std::remove_extent_t<T>[len];
        try {
            return SharedPtr<T>(p);
        } catch (...) {
            delete[] p;
            throw;
        }
    }

    template <typename T>
        requires(!std::is_unbounded_array_v<T>)
    SharedPtr<T> MakeSharedForOverwrite(size_t len)
    {
        std::remove_extent_t<T>* p = new std::remove_extent_t<T>[len];
        try {
            return SharedPtr<T>(p);
        } catch (...) {
            delete[] p;
            throw;
        }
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
