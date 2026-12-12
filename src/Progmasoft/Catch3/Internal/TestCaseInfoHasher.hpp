
//              Copyright Catch2 Authors
// Distributed under the Boost Software License, Version 1.0.
//   (See accompanying file LICENSE.txt or copy at
//        https://www.boost.org/LICENSE_1_0.txt)

// SPDX-License-Identifier: BSL-1.0
#pragma once

#include <cstdint>

namespace Catch {

    struct TestCaseInfo;

    // It declares a constructor; Cppcheck reports the class without one.
    // cppcheck-suppress noConstructor
    class TestCaseInfoHasher {
    public:
        using hash_t = std::uint64_t;
        explicit TestCaseInfoHasher( hash_t seed );
        uint32_t operator()( TestCaseInfo const& t ) const;

    private:
        hash_t m_seed;
    };

} // namespace Catch
