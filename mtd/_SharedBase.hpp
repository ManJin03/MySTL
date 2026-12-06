//
// Created by 33550 on 2026/12/5.
//
#pragma once
#include "UniquePtr.hpp"
#include <algorithm>
#include <atomic>

namespace mtd
{
    struct _SpCounterBase
    {
    private:
        std::atomic<int> m_shared_count;

        static void check(const int num) noexcept
        {
            if (constexpr int MAX = static_cast<unsigned int>(-1) / 2 ; num == MAX)[[unlikely]] {
                exit(-1);
            }
        }

    public:
        explicit _SpCounterBase() noexcept
            : m_shared_count(1) {}

        _SpCounterBase(_SpCounterBase&&) = delete;

        void add_ref_copy() noexcept
        {
            check(m_shared_count.fetch_add(1 , std::memory_order_relaxed));
        }

        void release() noexcept
        {
            if (m_shared_count.fetch_sub(1 , std::memory_order_relaxed) == 1) {
                dispose();
                distory();
            }
        }

        virtual void dispose() noexcept =0;

        virtual void distory() noexcept { delete this; };
        size_t cnt_ref() const noexcept { return m_shared_count.load(std::memory_order_relaxed); }

        virtual ~_SpCounterBase() = default;
    };

    template <typename T , typename DT>
    struct _SpCounterImpl final : _SpCounterBase
    {
    private:
        T* m_data;
        [[no_unique_address]] DT m_deleter;

    public:
        explicit _SpCounterImpl(T* p) noexcept : m_data(p) {}

        explicit _SpCounterImpl(T* p , DT deleter) noexcept
            : m_data(p), m_deleter(std::move(deleter)) {}

        void dispose() noexcept override
        {
            m_deleter(m_data);
        }
    };

    template <typename T , typename DT>
    struct _SpCounterFused final : _SpCounterBase
    {
    private:
        T* m_data;
        [[no_unique_address]] DT m_deleter;

    public:
        explicit _SpCounterFused(T* p , DT deleter) noexcept
            : m_data(p),
              m_deleter(std::move(deleter)) {}

        void dispose() noexcept override
        {
            m_deleter(m_data);
        }

        void operator delete(void* mem) noexcept
        {
            ::operator delete(mem , std::align_val_t(std::max(alignof(T) , alignof(_SpCounterFused))));
        }
    };

    class _SharedCount
    {
        _SpCounterBase* m_refcount;

    public:
        _SharedCount() noexcept : m_refcount(nullptr) {}

        template <typename T>
        explicit _SharedCount(T* p)
            : m_refcount(new _SpCounterImpl<T,_DefaultDeleter<T>>(p)) {};

        template <typename T , typename DT>
        explicit _SharedCount(T* p , DT deleter)
            : m_refcount(new _SpCounterImpl<T,DT>(p , std::move(deleter))) {};

        _SharedCount(const _SharedCount& that) noexcept
            : m_refcount(that.m_refcount)
        {
            if (m_refcount) { m_refcount->add_ref_copy(); }
        }

        _SharedCount(_SharedCount&& that) noexcept
            : m_refcount(std::exchange(that.m_refcount , nullptr)) {}

        _SharedCount operator=(const _SharedCount& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->release(); }
                m_refcount = that.m_refcount;
                if (m_refcount) { m_refcount->add_ref_copy(); }
            }
            return *this;
        }

        _SharedCount& operator=(_SharedCount&& that) noexcept
        {
            if (this != &that) {
                if (m_refcount) { m_refcount->release(); }
                m_refcount = std::exchange(that.m_refcount , nullptr);
            }
            return *this;
        }

        operator bool() const noexcept
        {
            return m_refcount != nullptr;
        }

        [[nodiscard]] size_t use_count() const noexcept
        {
            return m_refcount ? m_refcount->cnt_ref() : 0;
        }

        [[nodiscard]] bool unique() const noexcept
        {
            return m_refcount ? use_count() == 1 : true;
        }

        bool owner_before(const _SharedCount& that) const noexcept
        {
            return m_refcount < that.m_refcount;
        };

        bool owner_equal(const _SharedCount& that) const noexcept
        {
            return m_refcount == that.m_refcount;
        };

        void swap(_SharedCount& that) noexcept
        {
            std::swap(m_refcount , that.m_refcount);
        }

        void set(_SpCounterBase* ptr) noexcept
        {
            if (m_refcount) { m_refcount->release(); }
            m_refcount = ptr;
        }

        ~_SharedCount()
        {
            if (m_refcount) { m_refcount->release(); }
        }
    };
}
