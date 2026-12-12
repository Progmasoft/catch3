
//              Copyright Catch2 Authors
// Distributed under the Boost Software License, Version 1.0.
//   (See accompanying file LICENSE.txt or copy at
//        https://www.boost.org/LICENSE_1_0.txt)

// SPDX-License-Identifier: BSL-1.0

#include <Progmasoft/Catch3/TestMacros.hpp>

#include <Progmasoft/Catch3/Internal/ParseNumbers.hpp>
#include <optional>

TEST_CASE("Parse uints", "[parse-numbers]") {
	using Catch::parseUInt;

	SECTION("proper inputs") {
        REQUIRE( parseUInt( "0" ) == std::optional<unsigned int>{ 0u } );
        REQUIRE( parseUInt( "100" ) == std::optional<unsigned int>{ 100u } );
        REQUIRE( parseUInt( "4294967295" ) ==
                 std::optional<unsigned int>{ 4294967295u } );
        REQUIRE( parseUInt( "0xFF", 16 ) == std::optional<unsigned int>{ 255u } );
    }
    SECTION( "Bad inputs" ) {
        // empty
        REQUIRE_FALSE( parseUInt( "" ) );
        // random noise
        REQUIRE_FALSE( parseUInt( "!!KJHF*#" ) );
        // negative
        REQUIRE_FALSE( parseUInt( "-1" ) );
        // too large
        REQUIRE_FALSE( parseUInt( "4294967296" ) );
        REQUIRE_FALSE( parseUInt( "42949672964294967296429496729642949672964294967296" ) );
        REQUIRE_FALSE( parseUInt( "2 4" ) );
        // hex with base 10
        REQUIRE_FALSE( parseUInt( "0xFF", 10 ) );
    }
}
