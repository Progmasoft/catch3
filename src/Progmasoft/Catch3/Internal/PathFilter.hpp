
//              Copyright Catch2 Authors
// Distributed under the Boost Software License, Version 1.0.
//   (See accompanying file LICENSE.txt or copy at
//        https://www.boost.org/LICENSE_1_0.txt)

// SPDX-License-Identifier: BSL-1.0
#pragma once

#include <cstdint>

#include <Progmasoft/Catch3/Internal/MoveAndForward.hpp>

#include <string>

namespace Catch {

    struct PathFilter {
        enum class For : std::uint8_t {
            Section,
            Generator,
        };
        PathFilter( For type_, std::string filter_ ):
            type( type_ ), filter( CATCH_MOVE( filter_ ) ) {}

        For type;
        std::string filter;

        friend bool operator==( PathFilter const& lhs, PathFilter const& rhs );
    };

} // end namespace Catch

