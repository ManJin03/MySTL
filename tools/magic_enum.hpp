//
// Created by 33550 on 2026/11/12.
//
#pragma once
#include <string>

namespace magic_enum
{
    namespace details
    {
        template <typename T , T N>
        std::string get_name_static()
        {
            return __PRETTY_FUNCTION__;
        }

        template <int Beg , int End , typename F>
        void static_for(const F& func)
        {
            struct int_constant
            {
                enum { value = Beg };
            };
            if constexpr (Beg < End) {
                func(int_constant{});
                static_for<Beg + 1,End>(func);
            }
        }
    }

    /**
     *  @brief Get the name of an enum.
     *  @param _n The enum variable to get name.
     *  @tparam T The enum type.
     *  @tparam Beg Index of the start (default 0).
     *  @tparam End Index of the end (default 255).
     *  @return The name string.
     *
     *  Get string of the name of an T enum _n
     *  from Beg to End in the enum list.
    */
    template <typename T , int Beg = 0 , int End = 255>
    std::string get_enum_name(T _n)
    {
        std::string s;
        details::static_for<Beg,End>([&] (auto ic)
        {
            if (_n == static_cast<T>(ic.value)) {
                s = details::get_name_static<T,static_cast<T>(ic.value)>();
            }
        });
        if (s.empty()) {
            return std::to_string(static_cast<int>(_n));
        }
        auto pos = s.find("N = ");
        pos += 4;
        const auto pos2 = s.find_first_of(";]" , pos);
        s = s.substr(pos , pos2 - pos);
        if (const auto pos3 = s.find_last_of("::") ; pos3 != std::string::npos) {
            s = s.substr(pos3 + 1);
        }
        return s;
    }

    /**
     *  @brief Get the enum from a string.
     *  @param _s The string to get enum.
     *  @tparam T The enum type.
     *  @tparam Beg Index of the start (default 0).
     *  @tparam End Index of the end (default 255).
     *  @return The enum.
     *  @throw std::runtime_error if not find
     *
     *  Get enum from the string _s
     *  from Beg to End in the enum list.
    */
    template <typename T , int Beg = 0 , int End = 255>
    T enum_from_string(const std::string& _s)
    {
        for (int i = Beg ; i < End ; ++i) {
            if (_s == get_enum_name(static_cast<T>(i))) {
                return static_cast<T>(i);
            }
        }
        throw std::runtime_error("Not find");
    }
}
