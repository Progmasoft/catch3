// Copyright (c) 2026 Progmasoft.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <Progmasoft/Catch3.hpp>

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

using Progmasoft::Catch3::VirtualClock;
using namespace std::chrono_literals;

namespace {

    // Code under test that takes its clock as a parameter: an entry expires
    // `ttl` after it was put.
    template <typename Clock> class ExpiringValue {
    public:
        explicit ExpiringValue( typename Clock::duration ttl ): m_ttl( ttl ) {}

        void Put( int value ) {
            m_value = value;
            m_expires = Clock::now() + m_ttl;
        }

        [[nodiscard]] bool Has() const { return Clock::now() < m_expires; }

    private:
        typename Clock::duration m_ttl;
        typename Clock::time_point m_expires{};
        int m_value = 0;
    };

} // namespace

TEST_CASE( "The virtual clock meets the Clock requirements of chrono",
           "[progmasoft][virtual-clock]" ) {
    STATIC_REQUIRE( VirtualClock::is_steady );
    STATIC_REQUIRE( std::is_same_v<VirtualClock::duration,
                                   std::chrono::nanoseconds> );
    STATIC_REQUIRE(
        std::is_same_v<decltype( VirtualClock::now() ),
                       VirtualClock::time_point> );
    VirtualClock::Scope time;
    CHECK( VirtualClock::now().time_since_epoch() == 0ns );
}

TEST_CASE( "Time moves only when the test advances it",
           "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    ExpiringValue<VirtualClock> value( 30s );
    value.Put( 1 );
    std::this_thread::sleep_for( 5ms );
    CHECK( value.Has() );
    VirtualClock::Advance( 29s );
    CHECK( value.Has() );
    VirtualClock::SleepFor( 1s );
    CHECK_FALSE( value.Has() );
    CHECK( VirtualClock::now().time_since_epoch() == 30s );
}

TEST_CASE( "The clock does not go back", "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    VirtualClock::Advance( 10s );
    CHECK_THROWS_AS( VirtualClock::Advance( -1s ), std::invalid_argument );
    CHECK_THROWS_AS( VirtualClock::AdvanceTo( VirtualClock::time_point{ 5s } ),
                     std::invalid_argument );
    CHECK_THROWS_AS( VirtualClock::After( -1ns, [] {} ),
                     std::invalid_argument );
    CHECK( VirtualClock::now().time_since_epoch() == 10s );
}

TEST_CASE( "Timers run in time order, each at its own time",
           "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    std::vector<std::string> ran;
    auto at = [&]( const char* name ) {
        return [&ran, name] {
            ran.push_back(
                std::string( name ) + "@" +
                std::to_string( std::chrono::duration_cast<std::chrono::seconds>(
                                    VirtualClock::now().time_since_epoch() )
                                    .count() ) );
        };
    };
    VirtualClock::After( 3s, at( "c" ) );
    VirtualClock::After( 1s, at( "a" ) );
    VirtualClock::After( 1s, at( "b" ) ); // same time: in the order set
    VirtualClock::After( 9s, at( "late" ) );
    CHECK( VirtualClock::Pending() == 4 );

    VirtualClock::Advance( 5s );
    CHECK( ran == std::vector<std::string>{ "a@1", "b@1", "c@3" } );
    CHECK( VirtualClock::now().time_since_epoch() == 5s );
    CHECK( VirtualClock::Pending() == 1 );
}

TEST_CASE( "A timer may set another, which runs if it falls within the step",
           "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    int ticks = 0;
    std::function<void()> tick = [&] {
        ++ticks;
        VirtualClock::After( 1s, tick );
    };
    VirtualClock::After( 1s, tick );
    VirtualClock::Advance( 10s );
    CHECK( ticks == 10 );
    CHECK( VirtualClock::Pending() == 1 );
    CHECK_THROWS_WITH( VirtualClock::RunUntilIdle( 50 ),
                       Catch::Matchers::ContainsSubstring( "keeps setting" ) );
}

TEST_CASE( "A zero delay runs at the next advance, even a zero one",
           "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    bool ran = false;
    VirtualClock::After( 0s, [&] { ran = true; } );
    CHECK_FALSE( ran );
    VirtualClock::Advance( 0s );
    CHECK( ran );
}

TEST_CASE( "A cancelled timer does not run", "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    bool ran = false;
    const auto id = VirtualClock::After( 2s, [&] { ran = true; } );
    CHECK( VirtualClock::Cancel( id ) );
    CHECK_FALSE( VirtualClock::Cancel( id ) );
    VirtualClock::Advance( 3s );
    CHECK_FALSE( ran );
}

TEST_CASE( "RunUntilIdle advances from timer to timer",
           "[progmasoft][virtual-clock]" ) {
    VirtualClock::Scope time;
    std::vector<long long> seen;
    for ( auto delay : { 7s, 2s, 4s } ) {
        VirtualClock::After( delay, [&] {
            seen.push_back(
                std::chrono::duration_cast<std::chrono::seconds>(
                    VirtualClock::now().time_since_epoch() )
                    .count() );
        } );
    }
    CHECK( VirtualClock::RunUntilIdle() == 3 );
    CHECK( seen == std::vector<long long>{ 2, 4, 7 } );
    CHECK( VirtualClock::now().time_since_epoch() == 7s );
    CHECK( VirtualClock::RunUntilIdle() == 0 );
}

TEST_CASE( "A scope leaves neither time nor timers to the next test",
           "[progmasoft][virtual-clock]" ) {
    {
        VirtualClock::Scope time;
        VirtualClock::Advance( 1h );
        VirtualClock::After( 1s, [] { FAIL( "a timer of another scope ran" ); } );
    }
    VirtualClock::Scope time;
    CHECK( VirtualClock::now().time_since_epoch() == 0ns );
    CHECK( VirtualClock::Pending() == 0 );
    VirtualClock::Advance( 2s );
}
