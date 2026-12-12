// Copyright (c) 2026 Progmasoft.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <Progmasoft/Catch3/Mock.hpp>
#include <cstddef>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

// Actions to pass to WillOnce, WillRepeatedly, WillByDefault and Does, and to
// compose: each takes the arguments of the call it answers.
//
//     using namespace Progmasoft::Catch3::Actions;
//     CATCH3_EXPECT_CALL(store.ReadMock)(Any, Any)
//         .WillOnce(DoAll(SetArgReferee<1>(42), Return(true)))
//         .WillOnce(Return(false));

namespace Progmasoft::Catch3::Actions
{
    namespace Detail
    {
        /// The argument `Index` of a call, as the reference it was passed by.
        template<std::size_t Index, typename... Values>
        [[nodiscard]] decltype(auto)
        Argument(Values &&...values)
        {
            static_assert(Index < sizeof...(Values),
                          "The action names an argument the mock does not "
                          "have.");
            return std::get<Index>(
                std::forward_as_tuple(std::forward<Values>(values)...));
        }

        template<typename Value>
        class ReturnAction final
        {
        public:
            explicit ReturnAction(Value value)
                : held(std::make_shared<Value>(std::move(value)))
            {}

            template<typename... Values>
            Value
            operator()(Values &&...) const
            {
                if constexpr (std::is_copy_constructible_v<Value>)
                {
                    return *held;
                }
                else
                {
                    // Moved out on the first call; calls can come from
                    // several threads.
                    const auto lock = Catch3::Detail::LockMocks();
                    return std::move(*held);
                }
            }

        private:
            std::shared_ptr<Value> held;
        };

        template<typename Exception>
        class ThrowAction final
        {
        public:
            using Catch3NeverReturns = void;

            explicit ThrowAction(Exception thrown)
                : exception(std::move(thrown))
            {}

            template<typename... Values>
            [[noreturn]] void
            operator()(Values &&...) const
            {
                Catch::throw_exception(exception);
            }

        private:
            Exception exception;
        };

        template<typename Last, typename = void>
        struct NeverReturnsTag
        {};

        template<typename Last>
        struct NeverReturnsTag<Last, std::void_t<typename Last::Catch3NeverReturns>>
        {
            using Catch3NeverReturns = void;
        };

        template<typename Last, typename... First>
        class DoAllAction final: public NeverReturnsTag<Last>
        {
        public:
            DoAllAction(std::tuple<First...> first, Last last)
                : steps(std::move(first))
                , final(std::move(last))
            {}

            template<typename... Values>
            decltype(auto)
            operator()(Values &&...values)
            {
                // Every step but the last sees the arguments as they are; the
                // last one may take them.
                std::apply(
                    // A step may be a mutable callable, so not const.
                    // cppcheck-suppress constParameterReference
                    [&values...](auto &...step) {
                        (static_cast<void>(step(values...)), ...);
                    },
                    steps);
                return final(std::forward<Values>(values)...);
            }

        private:
            std::tuple<First...> steps;
            Last final;
        };

        template<typename Inner, std::size_t... Indices>
        class WithArgsAction final: public NeverReturnsTag<Inner>
        {
        public:
            explicit WithArgsAction(Inner action)
                : inner(std::move(action))
            {}

            template<typename... Values>
            decltype(auto)
            operator()(Values &&...values)
            {
                return inner(Argument<Indices>(values...)...);
            }

        private:
            Inner inner;
        };

        /// The DoAll of the actions in `all`: every one but the last is a
        /// step, the last one answers.
        template<typename All, std::size_t... Indices>
        [[nodiscard]] auto
        MakeDoAll(All &&all, std::index_sequence<Indices...>)
        {
            constexpr auto count = std::tuple_size_v<std::decay_t<All>>;
            using Last = std::tuple_element_t<count - 1, std::decay_t<All>>;
            return DoAllAction<
                Last,
                std::tuple_element_t<Indices, std::decay_t<All>>...>(
                // Each std::get takes a different element, so none is used
                // after it was moved.
                // NOLINTBEGIN(bugprone-use-after-move)
                std::make_tuple(std::get<Indices>(std::forward<All>(all))...),
                std::get<count - 1>(std::forward<All>(all)));
                // NOLINTEND(bugprone-use-after-move)
        }
    } // namespace Detail

    /// Returns `value`, converted to the mock's result. A value that cannot be
    /// copied is moved out on the first call. For a reference result, use
    /// ReturnRef.
    template<typename Value>
    [[nodiscard]] auto
    Return(Value &&value)
    {
        return Detail::ReturnAction<std::decay_t<Value>>(
            std::forward<Value>(value));
    }

    /// Returns a reference to `object`, which has to outlive the mock.
    template<typename Object>
    [[nodiscard]] auto
    ReturnRef(Object &object)
    {
        return [target = &object](auto &&...) -> Object & {
            return *target;
        };
    }

    template<typename Object>
    void
    ReturnRef(const Object &&) = delete;

    /// Returns the argument `Index` of the call, copied.
    template<std::size_t Index>
    [[nodiscard]] auto
    ReturnArg()
    {
        return [](auto &&...values) {
            return std::decay_t<decltype(Detail::Argument<Index>(values...))>(
                Detail::Argument<Index>(values...));
        };
    }

    /// Returns what `pointer` points to at the time of the call.
    template<typename Object>
    [[nodiscard]] auto
    ReturnPointee(const Object *pointer)
    {
        return [pointer](auto &&...) {
            return *pointer;
        };
    }

    /// Returns `new Object(arguments...)`, a new object for every call.
    template<typename Object, typename... Parameters>
    [[nodiscard]] auto
    ReturnNew(Parameters &&...parameters)
    {
        return [held = std::make_tuple(std::forward<Parameters>(parameters)...)](
                   auto &&...) {
            return std::apply(
                [](const auto &...values) {
                    return new Object(values...);
                },
                held);
        };
    }

    /// Calls `function` with the arguments of the call and returns what it
    /// returns.
    template<typename Function>
    [[nodiscard]] auto
    Invoke(Function function)
    {
        return [function = std::move(function)](auto &&...values) mutable
               -> decltype(auto) {
            return std::invoke(function,
                               std::forward<decltype(values)>(values)...);
        };
    }

    /// Calls the member `method` of `object` with the arguments of the call.
    template<typename Object, typename Method>
    [[nodiscard]] auto
    Invoke(Object *object, Method method)
    {
        return [object, method](auto &&...values) -> decltype(auto) {
            return std::invoke(method,
                               object,
                               std::forward<decltype(values)>(values)...);
        };
    }

    /// Calls `function` with no arguments and returns what it returns.
    template<typename Function>
    [[nodiscard]] auto
    InvokeWithoutArgs(Function function)
    {
        return [function = std::move(function)](auto &&...) mutable
               -> decltype(auto) {
            return std::invoke(function);
        };
    }

    /// Runs `action` with no arguments: InvokeWithoutArgs for any action.
    template<typename Inner>
    [[nodiscard]] auto
    WithoutArgs(Inner action)
    {
        return Detail::WithArgsAction<Inner>(std::move(action));
    }

    /// Throws `exception` from the call.
    template<typename Exception>
    [[nodiscard]] auto
    Throw(Exception exception)
    {
        return Detail::ThrowAction<Exception>(std::move(exception));
    }

    /// Runs every action in order with the arguments of the call, and returns
    /// what the last one returns.
    template<typename... Steps>
    [[nodiscard]] auto
    DoAll(Steps... steps)
    {
        static_assert(sizeof...(Steps) >= 1, "DoAll needs an action.");
        return Detail::MakeDoAll(
            std::make_tuple(std::move(steps)...),
            std::make_index_sequence<sizeof...(Steps) - 1>{});
    }

    /// Sets what the argument `Index`, a pointer, points to.
    template<std::size_t Index, typename Value>
    [[nodiscard]] auto
    SetArgPointee(Value value)
    {
        return [value = std::move(value)](auto &&...values) {
            *Detail::Argument<Index>(values...) = value;
        };
    }

    /// Sets the argument `Index`, a reference.
    template<std::size_t Index, typename Value>
    [[nodiscard]] auto
    SetArgReferee(Value value)
    {
        return [value = std::move(value)](auto &&...values) {
            auto &&target = Detail::Argument<Index>(values...);
            static_assert(std::is_lvalue_reference_v<decltype(target)>
                              && !std::is_const_v<std::remove_reference_t<
                                  decltype(target)>>,
                          "SetArgReferee needs a parameter that is a "
                          "non-const reference.");
            target = value;
        };
    }

    /// Stores the argument `Index` in `*target`.
    template<std::size_t Index, typename Target>
    [[nodiscard]] auto
    SaveArg(Target *target)
    {
        return [target](auto &&...values) {
            *target = Detail::Argument<Index>(values...);
        };
    }

    /// Stores what the argument `Index`, a pointer, points to in `*target`.
    template<std::size_t Index, typename Target>
    [[nodiscard]] auto
    SaveArgPointee(Target *target)
    {
        return [target](auto &&...values) {
            *target = *Detail::Argument<Index>(values...);
        };
    }

    /// Sets `*target` to `value`.
    template<typename Target, typename Value>
    [[nodiscard]] auto
    Assign(Target *target, Value value)
    {
        return [target, value = std::move(value)](auto &&...) {
            *target = value;
        };
    }

    /// Runs `action` and drops what it returns, for a step of DoAll or a
    /// mock of a void function.
    template<typename Inner>
    [[nodiscard]] auto
    IgnoreResult(Inner action)
    {
        return [action = std::move(action)](auto &&...values) mutable {
            static_cast<void>(
                action(std::forward<decltype(values)>(values)...));
        };
    }

    /// Runs `action` with only the argument `Index` of the call.
    template<std::size_t Index, typename Inner>
    [[nodiscard]] auto
    WithArg(Inner action)
    {
        return Detail::WithArgsAction<Inner, Index>(std::move(action));
    }

    /// Runs `action` with the arguments `Indices...` of the call, in that
    /// order.
    template<std::size_t... Indices, typename Inner>
    [[nodiscard]] auto
    WithArgs(Inner action)
    {
        return Detail::WithArgsAction<Inner, Indices...>(std::move(action));
    }
} // namespace Progmasoft::Catch3::Actions
