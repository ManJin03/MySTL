#pragma once

#include <functional>
#include <memory>

namespace mtd
{
    template <typename FnSig>
    class MoveOnlyFunction
    {
        static_assert(!std::is_same_v<FnSig,FnSig> , "invalid function signature");
    };

    template <typename Ret , typename... Args>
    class MoveOnlyFunction<Ret(Args...)>
    {
        struct _FuncBase
        {
            virtual Ret call(Args...) = 0;

            virtual ~_FuncBase() = default;
        };

        template <typename Func>
        struct _FuncImpl : _FuncBase
        {
            Func m_func;

            template <typename... CArgs>
            explicit _FuncImpl(std::in_place_t , CArgs&&... args) : m_func(std::forward<CArgs>(args)...) {}

            Ret call(Args... args) override
            {
                return std::invoke(m_func , std::forward<Args>(args)...);
            }
        };

        std::unique_ptr<_FuncBase> m_base;

    public:
        MoveOnlyFunction() noexcept = default;

        MoveOnlyFunction(std::nullptr_t) noexcept : MoveOnlyFunction() {}

        template <typename Func>
            requires (std::is_invocable_r_v<Ret,Func&,Args...>)
        MoveOnlyFunction(Func func)
            : m_base(std::make_unique<_FuncImpl<Func>>(std::in_place , std::move(func))) {}

        template <typename Func , typename... CArgs>
            requires(std::constructible_from<Func,CArgs...> && std::is_invocable_r_v<Ret,Func&,Args...>)
        MoveOnlyFunction(std::in_place_type_t<Func> , CArgs&&... args)
            : m_base(std::make_unique<_FuncImpl<std::decay_t<Func>>>(std::in_place , std::forward<CArgs>(args)...)) {}

        MoveOnlyFunction(const MoveOnlyFunction& other) = delete;

        MoveOnlyFunction& operator=(std::nullptr_t) noexcept
        {
            m_base.reset();
            return *this;
        }

        MoveOnlyFunction& operator=(const MoveOnlyFunction& other) = delete;

        MoveOnlyFunction(MoveOnlyFunction&&) noexcept = default;

        MoveOnlyFunction& operator=(MoveOnlyFunction&&) noexcept = default;

        explicit operator bool() const noexcept
        {
            return m_base != nullptr;
        }

        bool operator==(std::nullptr_t) const noexcept
        {
            return m_base == nullptr;
        }

        bool operator!=(std::nullptr_t) const noexcept
        {
            return m_base != nullptr;
        }

        Ret operator()(Args... args) const
        {
            if (!m_base)[[unlikely]]
                    throw std::bad_function_call();
            return m_base->call(std::forward<Args>(args)...);
        }

        void swap(MoveOnlyFunction& other) noexcept
        {
            m_base.swap(other.m_base);
        }
    };
}
