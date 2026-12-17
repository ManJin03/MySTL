//
// Created by 33550 on 2026/12/17.
//
#pragma once
#include <algorithm>
#include <exception>

#include "Optional.hpp"

namespace mtd
{
    template <typename T>
    class Optional;
    template <typename Y>
    constexpr bool is_Optional_v = false;
    template <typename Y>
    constexpr bool is_Optional_v<Optional<Y>> = true;

    class BadOptionalAccess : public std::exception
    {
    public:
        BadOptionalAccess() = default;

        virtual ~BadOptionalAccess() = default;

        const char* what() const noexcept override
        {
            return "bad optional access";
        }
    };

    struct Nullopt
    {
        explicit Nullopt() = default;
    };

    inline constexpr Nullopt nullopt{};

    struct Inplace
    {
        explicit Inplace() = default;
    };

    inline constexpr Inplace inplace{};

    template <typename T>
    class Optional
    {
        bool m_has_value;

        union
        {
            T m_value;
            Nullopt m_nullopt;
        };

    public:
        Optional() noexcept
            : m_has_value(false),
              m_nullopt(nullopt) {}

        Optional(Nullopt) noexcept
            : m_has_value(false),
              m_nullopt(nullopt) {}

        Optional(const T& value) noexcept
            : m_has_value(true),
              m_value(value) {}

        Optional(T&& value) noexcept
            : m_has_value(true),
              m_value(std::move(value)) {}

        template <typename... Args>
        explicit Optional(Inplace , Args&&... args)
            : m_has_value(true),
              m_value(std::forward<Args>(args)...) {}

        Optional(const Optional& other) noexcept
            : m_has_value(other.m_has_value)
        {
            if (!m_has_value) {
                m_nullopt = nullopt;
            }
            else {
                new(&m_value) T(other.m_value);
            }
        }

        Optional(Optional&& other) noexcept
            : m_has_value(other.m_has_value)
        {
            if (!m_has_value) {
                m_nullopt = nullopt;
            }
            else {
                new(&m_value) T(std::move(other.m_value));
            }
        }

        Optional& operator=(Nullopt)
        {
            reset();
            return *this;
        }

        Optional& operator=(const T& value)
        {
            reset();
            new(&m_value) T(value);
            m_has_value = true;
            return *this;
        }

        Optional& operator=(T&& value) noexcept
        {
            reset();
            new(&m_value) T(std::move(value));
            m_has_value = true;
            return *this;
        }

        Optional& operator=(const Optional& that)
        {
            reset();
            if (that.m_has_value) {
                new(&m_value) T(that.m_value);
            }
            m_has_value = true;
            return *this;
        }

        Optional& operator=(Optional&& that) noexcept
        {
            if (this == &that) { return *this; }
            reset();
            if (that.m_has_value) {
                new(&m_value) T(std::move(that.m_value));
                that.m_value.~T();
            }
            m_has_value = true;
            that.m_has_value = false;
            return *this;
        }

        ~Optional() noexcept
        {
            if (m_has_value) {
                m_value.~T();
            }
        }


        bool has_value() const { return m_has_value; }

        const T& value() const &
        {
            if (!has_value())
                throw BadOptionalAccess();
            return m_value;
        }

        T& value() &
        {
            if (!has_value())
                throw BadOptionalAccess();
            return m_value;
        }

        const T&& value() const &&
        {
            if (!has_value())
                throw BadOptionalAccess();
            return std::move(m_value);
        }

        T&& value() &&
        {
            if (!has_value())
                throw BadOptionalAccess();
            return std::move(m_value);
        }

        T value_or(T value) const &
        {
            if (!has_value()) {
                return value;
            }
            return m_value;
        }

        T value_or(T value) && noexcept
        {
            if (!has_value()) {
                return value;
            }
            return std::move(m_value);
        }

        const T& operator*() const & noexcept
        {
            return m_value;
        }

        T& operator*() & noexcept
        {
            return m_value;
        }

        const T&& operator*() const && noexcept
        {
            return std::move(m_value);
        }

        T&& operator*() && noexcept
        {
            return std::move(m_value);
        }

        const T* operator->() const noexcept
        {
            return &m_value;
        }

        T* operator->() noexcept
        {
            return &m_value;
        }

        template <typename... Args>
        void emplace(Args&&... args)
        {
            reset();
            new(&m_value) T(std::forward<Args>(args)...);
            m_has_value = true;
        }

        void reset() noexcept
        {
            if (m_has_value) {
                m_value.~T();
                m_has_value = false;
            }
        }

        template <typename F>
        auto and_then(F&& f) &
        {
            using Ret = std::remove_cvref_t<decltype(f(m_value))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return std::forward<F>(f)(m_value);
            }
            return Ret{};
        }

        template <typename F>
        auto and_then(F&& f) const &
        {
            using Ret = std::remove_cvref_t<decltype(f(m_value))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return std::forward<F>(f)(m_value);
            }
            return Ret{};
        }

        template <typename F>
        auto and_then(F&& f) &&
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return std::forward<F>(f)(m_value);
            }
            return Ret{};
        }

        template <typename F>
        auto and_then(F&& f) const &&
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return std::forward<F>(f)(std::move(m_value));
            }
            return Ret{};
        }

        template <typename F>
        auto transform(F&& f) &
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            if (m_has_value) {
                return Optional<Ret>(std::forward<F>(f)(m_value));
            }
            return Optional<Ret>{};
        }

        template <typename F>
        auto transform(F&& f) const &
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            if (m_has_value) {
                return Optional<Ret>(std::forward<F>(f)(m_value));
            }
            return Optional<Ret>{};
        }

        template <typename F>
        auto transform(F&& f) &&
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            if (m_has_value) {
                return Optional<Ret>(std::forward<F>(f)(std::move(m_value)));
            }
            return Optional<Ret>{};
        }

        template <typename F>
        auto transform(F&& f) const &&
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            if (m_has_value) {
                return Optional<Ret>(std::forward<F>(f)(std::move(m_value)));
            }
            return Optional<Ret>{};
        }

        template <class F>
            requires std::is_copy_constructible_v<F>
        Optional or_else(F&& f) const &
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return *this;
            }
            return std::forward<F>(f)();
        }

        template <class F>
            requires std::is_move_constructible_v<F>
        Optional or_else(F&& f) &&
        {
            using Ret = std::remove_cvref_t<decltype(f(std::move(m_value)))>;
            static_assert(is_Optional_v<Ret> , "requires optional");
            if (m_has_value) {
                return std::move(*this);
            }
            return std::forward<F>(f)();
        }

        void swap(Optional& that) noexcept
        {
            if (m_has_value && that.m_has_value) {
                using std::swap; // ADL
                swap(m_value , that.m_value);
            }
            else if (!m_has_value && !that.m_has_value) {
                // do nothing
            }
            else if (m_has_value) {
                that.emplace(std::move(m_value));
                reset();
            }
            else {
                emplace(std::move(that.m_value));
                that.reset();
            }
        }

        explicit operator bool() const noexcept
        {
            return m_has_value;
        }


        bool operator==(Nullopt) const noexcept
        {
            return !m_has_value;
        }

        friend bool operator==(Nullopt , Optional const& self) noexcept
        {
            return !self.m_has_value;
        }

        bool operator!=(Nullopt) const noexcept
        {
            return m_has_value;
        }

        friend bool operator!=(Nullopt , Optional const& self) noexcept
        {
            return self.m_has_value;
        }

        bool operator==(Optional const& that) const noexcept
        {
            if (m_has_value != that.m_has_value)
                return false;
            if (m_has_value) {
                return m_value == that.m_value;
            }
            return true;
        }

        bool operator!=(Optional const& that) const noexcept
        {
            if (m_has_value != that.m_has_value)
                return true;
            if (m_has_value) {
                return m_value != that.m_value;
            }
            return false;
        }

        bool operator>(Optional const& that) const noexcept
        {
            if (!m_has_value || !that.m_has_value)
                return false;
            return m_value > that.m_value;
        }

        bool operator<(Optional const& that) const noexcept
        {
            if (!m_has_value || !that.m_has_value)
                return false;
            return m_value < that.m_value;
        }

        bool operator>=(Optional const& that) const noexcept
        {
            if (!m_has_value || !that.m_has_value)
                return true;
            return m_value >= that.m_value;
        }

        bool operator<=(Optional const& that) const noexcept
        {
            if (!m_has_value || !that.m_has_value)
                return true;
            return m_value <= that.m_value;
        }
    };

    template <typename T>
    Optional(T) -> Optional<T>;

    template <typename T>
    Optional<T> MakeOptional(T value)
    {
        return Optional<T>(std::move(value));
    }
}
