#pragma once

#include <cstdint>
#include <type_traits>

namespace QuickCheck
{
    enum class AutoRetKind
    {
        Void,
        Bool,
        Float,
        Int,
    };

    template <typename T>
    struct RetClassifier
    {
        static constexpr AutoRetKind value =
            std::is_void_v<T> ? AutoRetKind::Void :
            std::is_same_v<std::remove_cv_t<T>, bool> ? AutoRetKind::Bool :
            (std::is_floating_point_v<T>) ? AutoRetKind::Float :
            AutoRetKind::Int;
    };

    template <typename T>
    struct ArgStackInfo
    {
        static constexpr size_t dwords =
            (std::is_reference_v<T> || std::is_pointer_v<T>)
            ? 1u
            : ((sizeof(std::conditional_t<std::is_void_v<T>, uint32_t, T>) + 3u) / 4u);
        static constexpr bool isPtr = (std::is_reference_v<T> || std::is_pointer_v<T>);
    };

    template <typename... Args>
    constexpr uint32_t ComputeArgPtrMask()
    {
        uint32_t mask = 0;
        size_t off = 0;
        (([&]() {
            if (ArgStackInfo<Args>::isPtr && off < 16)
                mask |= (1u << off);
            off += ArgStackInfo<Args>::dwords;
        }()), ...);
        return mask;
    }

    template <typename Fn>
    struct QcFnTraits
    {
        static constexpr bool IsThiscallMember = false;
        static constexpr bool CanAutoSynthesize = false;
        static constexpr size_t ArgCount = 0;
        static constexpr size_t ArgStackDwords = 0;
        static constexpr uint32_t ArgPtrMask = 0;
        static constexpr AutoRetKind RetKind = AutoRetKind::Void;
    };

    template <typename Ret, typename Class, typename... Args>
    struct QcFnTraits<Ret (__thiscall Class::*)(Args...)>
    {
        using ReturnType = Ret;
        using ClassType  = Class;
        static constexpr bool IsThiscallMember = true;
        static constexpr size_t ArgCount = sizeof...(Args);
        static constexpr size_t ArgStackDwords = (0u + ... + ArgStackInfo<Args>::dwords);
        static constexpr uint32_t ArgPtrMask = ComputeArgPtrMask<Args...>();
        static constexpr AutoRetKind RetKind = RetClassifier<Ret>::value;
        static constexpr bool CanAutoSynthesize =
            ((std::is_arithmetic_v<Args> || std::is_enum_v<Args>) && ...);
    };

    template <typename Ret, typename Class, typename... Args>
    struct QcFnTraits<Ret (__thiscall Class::*)(Args...) const>
    {
        using ReturnType = Ret;
        using ClassType  = Class;
        static constexpr bool IsThiscallMember = true;
        static constexpr size_t ArgCount = sizeof...(Args);
        static constexpr size_t ArgStackDwords = (0u + ... + ArgStackInfo<Args>::dwords);
        static constexpr uint32_t ArgPtrMask = ComputeArgPtrMask<Args...>();
        static constexpr AutoRetKind RetKind = RetClassifier<Ret>::value;
        static constexpr bool CanAutoSynthesize =
            ((std::is_arithmetic_v<Args> || std::is_enum_v<Args>) && ...);
    };
}
