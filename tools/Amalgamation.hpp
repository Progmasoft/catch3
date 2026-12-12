// Copyright (c) 2026 Progmasoft.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>

#include "tools/Repository.hpp"

namespace Progmasoft::Catch3::Tools
{
    /// The single-file distribution in extras/.
    struct Amalgamation final
    {
        std::string Header;
        std::string Source;
        std::string ThirdParty;
    };

    /// A file `#include` names at the start of a line.
    struct IncludedFile final
    {
        std::string Name;
        bool Angled = false;
    };

    /// Reads `#include <name>` or `#include "name"`, written exactly so.
    [[nodiscard]] std::optional<IncludedFile>
    ParseInclude(std::string_view line);

    /// Decides which lines of an output file to keep: a standard include
    /// the output already has outside every condition is left out. The first
    /// one comes earlier and always applies, so the repeat changes nothing.
    class IncludeFilter final
    {
    public:
        /// Whether to keep `line`, the next line of the output.
        [[nodiscard]] bool
        Keep(std::string_view line);

    private:
        /// Follows `#if`, `#ifdef`, `#ifndef` and `#endif`.
        void
        TrackCondition(std::string_view directive);

        int conditionDepth_ = 0;
        // Used in Amalgamation.cpp; Cppcheck reads the header alone.
        // cppcheck-suppress unusedStructMember
        std::set<std::string, std::less<>> unconditionalIncludes_;
    };

    /// "3.16.1", or "3.17.0-preview.1", from the source of EngineVersion.cpp.
    [[nodiscard]] std::optional<std::string>
    ParseEngineVersion(std::string_view source);

    /// Builds the distribution from the sources; deterministic, so that it
    /// can be compared with what is in extras/.
    [[nodiscard]] Amalgamation
    GenerateAmalgamation(const std::filesystem::path &root, Problems &problems);

    /// Adds a line to `problems` for each file of extras/ that `expected`
    /// does not match.
    void
    CheckAmalgamation(const std::filesystem::path &root,
                      const Amalgamation &expected,
                      Problems &problems);

    /// Writes `amalgamation` to extras/.
    void
    WriteAmalgamation(const std::filesystem::path &root,
                      const Amalgamation &amalgamation,
                      Problems &problems);
} // namespace Progmasoft::Catch3::Tools
