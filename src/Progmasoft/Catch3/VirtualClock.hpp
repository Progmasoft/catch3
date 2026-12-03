// Copyright (c) 2026 Progmasoft.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>

// A clock whose time moves only when the test moves it. Code under test takes
// the clock as a template parameter, or a std::function returning its now(),
// and the test advances it instead of waiting:
//
//     VirtualClock::Scope time;               // starts at zero, clears timers
//     Cache<VirtualClock> cache(std::chrono::seconds(30));
//     cache.Put("key", 1);
//     VirtualClock::Advance(std::chrono::seconds(31));
//     CHECK_FALSE(cache.Get("key"));
//
// VirtualClock meets the Clock requirements of <chrono>, with a steady
// nanosecond time. Timers set with After() run when an Advance passes their
// time, in time order, each seeing now() at its own time; a timer may set
// others, which run in the same Advance if they fall within it. One thread
// advances the clock; any thread may read it.

namespace Progmasoft::Catch3
{

    class VirtualClock
    {
    public:
        using rep = std::int64_t;
        using period = std::nano;
        using duration = std::chrono::duration<rep, period>;
        using time_point = std::chrono::time_point<VirtualClock>;
        static constexpr bool is_steady = true;

        /// Names a timer, for Cancel().
        using TimerId = std::uint64_t;

        /// The current virtual time.
        [[nodiscard]] static time_point now() noexcept
        {
            std::scoped_lock<std::mutex> lock(State().Mutex);
            return State().Now;
        }

        /// Moves the clock forward by `step`, running the timers it passes.
        /// A negative step is refused: the clock is steady.
        static void Advance(duration step)
        {
            if (step < duration::zero())
            {
                throw std::invalid_argument("VirtualClock::Advance: the clock does not go back");
            }

            AdvanceTo(now() + step);
        }

        /// Moves the clock forward to `target`, running the timers due by
        /// then. A target in the past is refused.
        static void AdvanceTo(time_point target)
        {
            for (;;)
            {
                std::function<void()> due;
                {
                    std::scoped_lock<std::mutex> lock(State().Mutex);
                    auto &state = State();
                    if (target < state.Now)
                    {
                        throw std::invalid_argument("VirtualClock::AdvanceTo: the target is in the past");
                    }

                    const auto first = state.Timers.begin();
                    if (first == state.Timers.end() || first->first.first > target)
                    {
                        state.Now = target;
                        return;
                    }

                    state.Now = first->first.first;
                    due = std::move(first->second);
                    state.Timers.erase(first);
                }

                // Outside the lock: the timer may read the clock or set timers.
                due();
            }
        }

        /// Runs `action` once the clock has advanced by `delay` from now; a
        /// zero delay runs it at the next Advance, even Advance(0).
        static TimerId After(duration delay, std::function<void()> action)
        {
            if (delay < duration::zero())
            {
                throw std::invalid_argument("VirtualClock::After: the delay is negative");
            }

            std::scoped_lock<std::mutex> lock(State().Mutex);
            auto &state = State();
            const auto id = ++state.LastId;
            state.Timers.emplace(std::make_pair(state.Now + delay, id), std::move(action));
            return id;
        }

        /// Cancels a timer that has not run; false when it has run, was
        /// cancelled or never existed.
        static bool Cancel(TimerId id)
        {
            std::scoped_lock<std::mutex> lock(State().Mutex);
            auto &timers = State().Timers;
            for (auto timer = timers.begin(); timer != timers.end(); ++timer)
            {
                if (timer->first.second == id)
                {
                    timers.erase(timer);
                    return true;
                }
            }

            return false;
        }

        /// How many timers wait to run.
        [[nodiscard]] static std::size_t Pending()
        {
            std::scoped_lock<std::mutex> lock(State().Mutex);
            return State().Timers.size();
        }

        /// Advances from timer to timer until none is left, and returns how
        /// many ran. Timers that keep setting new ones would never end, so
        /// more than `limit` of them is an error.
        static std::size_t RunUntilIdle(std::size_t limit = 100000)
        {
            std::size_t ran = 0;
            for (;;)
            {
                time_point next;
                {
                    std::scoped_lock<std::mutex> lock(State().Mutex);
                    const auto &timers = State().Timers;
                    if (timers.empty())
                    {
                        return ran;
                    }

                    next = timers.begin()->first.first;
                }

                if (++ran > limit)
                {
                    throw std::runtime_error("VirtualClock::RunUntilIdle: more than " +
                                             std::to_string(limit) + " timers ran; one keeps setting another");
                }

                AdvanceToOne(next);
            }
        }

        /// A stand-in for std::this_thread::sleep_for in code under test: it
        /// advances the clock instead of waiting.
        static void SleepFor(duration span) { Advance(span); }

        /// Sets the clock back to zero and drops every timer.
        static void Reset()
        {
            std::scoped_lock<std::mutex> lock(State().Mutex);
            State().Now = time_point{};
            State().Timers.clear();
        }

        /// Resets the clock when it is made and when it is destroyed, so that a
        /// test neither sees nor leaves time or timers of another.
        class Scope
        {
        public:
            Scope() { Reset(); }
            ~Scope() { Reset(); }
            Scope(const Scope &) = delete;
            Scope &operator=(const Scope &) = delete;
        };

    private:
        struct Shared
        {
            std::mutex Mutex;
            time_point Now;
            TimerId LastId = 0;
            // Ordered by time, then by the order they were set.
            std::map<std::pair<time_point, TimerId>, std::function<void()>> Timers;
        };

        // Never destroyed: a timer may still read the clock while static
        // objects of the program are destroyed.
        static Shared &State()
        {
            static Shared *const state = new Shared();
            return *state;
        }

        // Runs the first timer, due at `next`, and nothing after it.
        static void AdvanceToOne(time_point next)
        {
            std::function<void()> due;
            {
                std::scoped_lock<std::mutex> lock(State().Mutex);
                auto &state = State();
                const auto first = state.Timers.begin();
                if (first == state.Timers.end())
                {
                    return;
                }

                state.Now = next;
                due = std::move(first->second);
                state.Timers.erase(first);
            }

            due();
        }
    };

} // namespace Progmasoft::Catch3
