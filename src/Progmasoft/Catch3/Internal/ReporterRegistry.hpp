
//              Copyright Catch2 Authors
// Distributed under the Boost Software License, Version 1.0.
//   (See accompanying file LICENSE.txt or copy at
//        https://www.boost.org/LICENSE_1_0.txt)

// SPDX-License-Identifier: BSL-1.0
#pragma once

#include <memory>

#include <string>
#include <vector>

namespace Catch {

    class IEventListener;
    using IEventListenerPtr = std::unique_ptr<IEventListener>;
    class EventListenerFactory;

    class ReporterRegistry {
        struct ReporterRegistryImpl;
        // Used in the .cpp file; Cppcheck reading this header alone cannot see it.
        // cppcheck-suppress [unusedStructMember, unmatchedSuppression]
        std::unique_ptr<ReporterRegistryImpl> m_impl;

    public:
        ReporterRegistry();
        ~ReporterRegistry(); // = default;


        void
        registerListener( std::unique_ptr<EventListenerFactory> factory );


        std::vector<std::unique_ptr<EventListenerFactory>> const&
        getListeners() const;
    };

} // end namespace Catch

