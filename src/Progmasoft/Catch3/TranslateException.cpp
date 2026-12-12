
//              Copyright Catch2 Authors
// Distributed under the Boost Software License, Version 1.0.
//   (See accompanying file LICENSE.txt or copy at
//        https://www.boost.org/LICENSE_1_0.txt)

// SPDX-License-Identifier: BSL-1.0

#include <Progmasoft/Catch3/TranslateException.hpp>
#include <Progmasoft/Catch3/Interfaces/IRegistryHub.hpp>
#include <utility>

namespace Catch {
    namespace Detail {
        void registerTranslatorImpl(
            std::unique_ptr<IExceptionTranslator>&& translator ) {
            getMutableRegistryHub().registerTranslator(
                std::move( translator ) );
        }
    } // namespace Detail
} // namespace Catch
