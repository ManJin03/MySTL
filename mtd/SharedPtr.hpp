//
// Created by 33550 on 2026/12/3.
//
#pragma once

#include "_SharedBase.hpp"

#include <memory>

namespace mtd
{
    template <typename>
    class WeakPtr;

    template <typename T>
    class SharedPtr
    {
        T* m_ptr;
        _SharedCount m_count;

        template <typename>
        friend class SharedPtr;
        template <typename>
        friend class WeakPtr;

        SharedPtr(T* p , const _SharedCount& refcount) noexcept
            : m_ptr(p),
              m_count(refcount) {}

    public:
        using element_type = T;
        using pointer = T*;

        SharedPtr(std::nullptr_t = nullptr) noexcept
            : m_ptr(nullptr) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p)
            : m_ptr(p),
              m_count(p)
        {
            _S_setEnableSharedFromThis(m_ptr , m_count);
        };

        template <typename Y , typename DT>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p , DT deleter)
            : m_ptr(p),
              m_count(p , std::move(deleter))
        {
            _S_setEnableSharedFromThis(m_ptr , m_count);
        };

        template <typename Y , typename DT>
        SharedPtr(UniquePtr<Y,DT>&& p)
            : SharedPtr(p.release() , p.get_deleter()) {}

        template <typename Y>
        friend SharedPtr<Y> _S_makeShared(Y* p , const _SharedCount& refcount) noexcept;

        SharedPtr(const SharedPtr& that) noexcept
            : m_ptr(that.get()),
              m_count(that.m_count) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr(const SharedPtr<Y>& that) noexcept
            : m_ptr(that.get()),
              m_count(that.m_count)
        {
            _S_setEnableSharedFromThis(m_ptr , m_count);
        }

        SharedPtr(SharedPtr&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_count(std::move(that.m_count)) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr(SharedPtr<Y>&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_count(std::move(that.m_count)) {}

        template <typename Y>
        SharedPtr(const SharedPtr<Y>& that , T* p) noexcept
            : m_ptr(p),
              m_count(that.m_count) {}

        template <typename Y>
        SharedPtr(SharedPtr<Y>&& that , T* p)
            : m_ptr(p),
              m_count(std::move(that.m_count)) {}

        SharedPtr& operator=(const SharedPtr& that) noexcept
        {
            if (this != &that) {
                m_ptr = that.m_ptr;
                m_count = that.m_count;
            }
            return *this;
        }

        SharedPtr& operator=(SharedPtr&& that) noexcept
        {
            if (this != &that) {
                m_ptr = std::exchange(that.m_ptr , nullptr);
                m_count = std::move(that.m_count);
            }
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr& operator=(const SharedPtr<Y>& that) noexcept
        {
            if (!this->owner_equal(that)) {
                m_ptr = that.m_ptr;
                m_count = that.m_count;
            }
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr& operator=(SharedPtr<Y>&& that) noexcept
        {
            if (!this->owner_equal(that)) {
                m_ptr = std::exchange(that.m_ptr , nullptr);
                m_count = std::move(that.m_count);
            }
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr(const WeakPtr<Y>& that);

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        SharedPtr& operator=(const WeakPtr<Y>& that);

        void reset() noexcept
        {
            SharedPtr{}.swap(*this);
        }

        template <typename Y>
        void reset(Y* p)
        {
            SharedPtr{p}.swap(*this);
        }

        template <typename Y , typename Deleter>
        void reset(Y* p , Deleter deleter)
        {
            SharedPtr{p , std::move(deleter)}.swap(*this);
        }

        ~SharedPtr() {}

        [[nodiscard]] size_t use_count() const noexcept
        {
            return m_count.use_count();
        }

        [[nodiscard]] bool unique() const noexcept
        {
            return m_count.unique();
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
            return m_count.owner_before(that.m_count);
        };

        template <typename Y>
        bool owner_equal(const SharedPtr<Y>& that) const noexcept
        {
            return m_count.owner_equal(that.m_count);
        };

        void swap(SharedPtr& that) noexcept
        {
            std::swap(m_ptr , that.m_ptr);
            m_count.swap(that.m_count);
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
    class SharedPtr<T[]> : public SharedPtr<T>
    {
        using SharedPtr<T>::SharedPtr;

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        explicit SharedPtr(Y* p) : SharedPtr<T>(p , _DefaultDeleter<T[]>{}) {}


        std::add_lvalue_reference_t<T> operator[](size_t i) const noexcept
        {
            return this->get()[i];
        };
    };

    template <typename T>
    SharedPtr<T> _S_makeShared(T* p , const _SharedCount& refcount) noexcept
    {
        return SharedPtr<T>(p , refcount);
    }

    template <typename T>
    class WeakPtr
    {
        T* m_ptr;
        _WeakCount m_count;

        template <typename>
        friend class WeakPtr;
        template <typename>
        friend class SharedPtr;

        WeakPtr(T* p , const _SharedCount& count) noexcept
            : m_ptr(p),
              m_count(count) {}

    public:
        using element_type = T;
        using pointer = T*;

        WeakPtr(std::nullptr_t = nullptr) noexcept
            : m_ptr(nullptr) {}

        WeakPtr(const WeakPtr& that) noexcept
            : m_ptr(that.m_ptr),
              m_count(that.m_count) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr(const WeakPtr<Y>& that) noexcept
            : m_ptr(that.m_ptr),
              m_count(that.m_count) {}

        WeakPtr(WeakPtr&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_count(std::move(that.m_count)) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr(WeakPtr<Y>&& that) noexcept
            : m_ptr(std::exchange(that.m_ptr , nullptr)),
              m_count(std::move(that.m_count)) {}

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr(const SharedPtr<Y>& that) noexcept
            : m_ptr(that.m_ptr),
              m_count(that.m_count) {}

        template <typename Y>
        friend WeakPtr<Y> _S_makeWeak(Y* p , const _SharedCount& refcount) noexcept;

        WeakPtr& operator=(const WeakPtr& that) noexcept
        {
            m_ptr = that.m_ptr;
            m_count = that.m_count;
            return *this;
        }

        WeakPtr& operator=(WeakPtr&& that) noexcept
        {
            m_ptr = std::exchange(that.m_ptr , nullptr);
            m_count = std::move(that.m_count);
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr& operator=(const WeakPtr<Y>& that) noexcept
        {
            m_ptr = that.m_ptr;
            m_count = that.m_count;
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr& operator=(const SharedPtr<Y>& that) noexcept
        {
            m_ptr = that.m_ptr;
            m_count = that.m_count;
            return *this;
        }

        template <typename Y>
            requires(std::convertible_to<Y*,T*>)
        WeakPtr& operator=(WeakPtr<Y>&& that) noexcept
        {
            if (this != &that) {
                m_ptr = std::exchange(that.m_ptr , nullptr);
                m_count = std::move(that.m_count);
            }
            return *this;
        }

        void reset() noexcept
        {
            _WeakCount{}.swap(m_count);
        }

        ~WeakPtr() {}

        void swap(WeakPtr& that) noexcept
        {
            std::swap(m_ptr , that.m_ptr);
            m_count.swap(that.m_count);
        }

        explicit operator bool() const noexcept
        {
            return !m_count.is_bad_weak();
        }

        SharedPtr<T> lock() const noexcept
        {
            if (m_count.is_bad_weak()) {
                return SharedPtr<T>();
            }
            return _S_makeShared(m_ptr , m_count);
        }
    };

    template <typename T>
    template <typename Y>
        requires(std::convertible_to<Y*,T*>)
    SharedPtr<T>::SharedPtr(const WeakPtr<Y>& that)
        : m_ptr(that.m_ptr),
          m_count(that.m_count) {}

    template <typename T>
    template <typename Y>
        requires(std::convertible_to<Y*,T*>)
    SharedPtr<T>& SharedPtr<T>::operator=(const WeakPtr<Y>& that)
    {
        m_ptr = that.m_ptr;
        m_count = that.m_count;
        return *this;
    }

    template <typename T>
    WeakPtr<T> _S_makeWeak(T* p , const _SharedCount& refcount) noexcept
    {
        return WeakPtr<T>(p , refcount);
    }

    template <typename T>
    class EnableSharedFromThis
    {
        WeakPtr<T> m_weak;

    public:
        EnableSharedFromThis() noexcept = default;

        SharedPtr<T> shared_from_this()
        {
            if (!m_weak) {
                throw std::bad_weak_ptr();
            }
            return m_weak.lock();
        }

        const SharedPtr<T> shared_from_this() const
        {
            if (!m_weak) {
                throw std::bad_weak_ptr();
            }
            return m_weak.lock();
        }

        WeakPtr<T> weak_from_this() const
        {
            return m_weak;
        }

        template <typename Y>
        friend void _S_setEnableSharedFromThis(Y* p , const _SharedCount& refcount) noexcept;
    };

    template <typename T>
    void _S_setEnableSharedFromThis(T* p , const _SharedCount& refcount) noexcept
    {
        if constexpr (std::convertible_to<T*,EnableSharedFromThis<T>*>) {
            static_cast<EnableSharedFromThis<T>*>(p)->m_weak = _S_makeWeak(p , refcount);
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
        void* mem = operator new(size , static_cast<std::align_val_t>(align));
        // ReSharper disable once CppReinterpretCastFromVoidPtr
        Counter* counterbase = reinterpret_cast<Counter*>(mem);
        T* object = reinterpret_cast<T*>(reinterpret_cast<char*>(counterbase) + offset);
        try {
            new(object) T(std::forward<Args>(args)...);
        } catch (...) {
            ::operator delete(mem , static_cast<std::align_val_t>(align));
            throw;
        }
        new(counterbase) Counter(object , deleter);
        _SharedCount counter;
        counter.set(counterbase);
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
        void* mem = ::operator new(size , static_cast<std::align_val_t>(align));
        // ReSharper disable once CppReinterpretCastFromVoidPtr
        Counter* counterbase = reinterpret_cast<Counter*>(mem);
        T* object = reinterpret_cast<T*>(reinterpret_cast<char*>(counterbase) + offset);
        try {
            new(object) T;
        } catch (...) {
            ::operator delete(mem , static_cast<std::align_val_t>(align));
            throw;
        }
        new(counterbase) Counter(object , mem , deleter);
        _SharedCount counter;
        counter.set(counterbase);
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
        requires(std::is_unbounded_array_v<T>)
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
