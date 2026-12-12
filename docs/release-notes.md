<a id="top"></a>

# Release notes

These are the releases of Progmasoft Catch3. Its compatibility engine is
based on Catch2 3.16.1; Catch2's own history is in
[its release notes](https://github.com/catchorg/Catch2/blob/devel/docs/release-notes.md).

**Contents**<br>
[Unreleased](#unreleased)<br>
[0.5.0](#050)<br>
[0.4.0](#040)<br>
[0.3.0.2](#0302)<br>
[0.3.0.1](#0301)<br>
[0.3.0](#030)<br>
[0.2.0](#020)<br>
[0.1.0](#010)<br>


## Unreleased

### Breaking changes

* `Catch::Detail::unique_ptr` and `Catch::Detail::make_unique` are gone; Catch3
  uses `std::unique_ptr` and `std::make_unique`. Code that names them, such as a
  custom generator returning `GeneratorWrapper<T>( Catch::Detail::make_unique<
  MyGenerator>( ... ) )`, writes `std::make_unique` instead. They were Catch2's
  copy of the standard type, kept only to avoid including `<memory>`.
* `Catch::Optional` is gone; Catch3 uses `std::optional`. So are the
  `CATCH_MOVE` and `CATCH_FORWARD` macros: write `std::move` and
  `std::forward`. Like `Catch::Detail::unique_ptr`, they were Catch2's copies
  of standard facilities.

### Fixes

* Registering a test never throws before `main`. `TEST_CASE_METHOD`,
  `TEST_CASE_PERSISTENT_FIXTURE`, `METHOD_AS_TEST_CASE`, the template test
  macros, exception translators and listeners now report a failure to register,
  such as an allocation failure, as a startup exception, the way `TEST_CASE`
  already did, instead of ending the program.
* The 64-bit multiplication helper behind random integers no longer overflows
  `int` for 16-bit types.
* The hash that orders tests randomly reads names as bytes, so names with
  characters outside ASCII get the hash FNV-1a defines; their random order
  changes once.
* `Optional` and the benchmark's object storage move without throwing when
  their type does.
* `GeneratorException`, `ExceptionTranslator`, `ExceptionTranslatorRegistrar`
  and `ListenerRegistrar` constructors are `explicit`; Catch3's macros
  construct them directly, as code that uses them should.
* Benchmark results, `AssertionInfo`, `TestCaseStats` and `SectionEndInfo`
  initialise every member, so a default-constructed one holds zeros instead of
  indeterminate values.

### Builds

* clang-tidy 23 checks every file the build compiles, with every finding an
  error, on every pull request.
* Cppcheck 2.22 runs every check over the same files, with every finding an
  error; what is off, and why, is in `tools/cppcheck/suppressions.txt`.
* The whole test suite runs under AddressSanitizer with UBSan, and under
  ThreadSanitizer with UBSan, on every pull request; any report fails the run.
  ThreadSanitizer used to run only the thread-safety tests.
* The amalgamated header carries each standard include once: 34 instead of 191.

## 0.5.0

Released 2026-11-29.

### License

* The files Progmasoft wrote are under the LGPL-3.0-or-later from this release
  on; the files that come from Catch2 stay under the BSL-1.0. Catch3 as a whole
  cannot set the LGPL aside. Earlier releases keep the license they were
  published with. See `LICENSES/README.md`.

### New

* Death tests: `CATCH3_CHECK_DEATH` and `CATCH3_REQUIRE_DEATH` pass when the
  statement ends the process, `CATCH3_CHECK_DEATH_THAT` matches what it wrote
  to standard error, and `CATCH3_CHECK_EXIT` with `ExitedWith{ code }` checks
  how it ended. The statement runs in a child process, so the test goes on.
  They work with and without exceptions, and on Windows.
* Comparison assertions: `CHECK_EQ`, `CHECK_NE`, `CHECK_LT`, `CHECK_LE`,
  `CHECK_GT`, `CHECK_GE` and the same six `REQUIRE_` forms. Each shows both
  values when it fails, evaluates each argument once, and follows
  `CATCH_CONFIG_PREFIX_ALL` and `CATCH_CONFIG_DISABLE`. See
  [Comparison macros](assertions.md#comparison-macros).
* Incremental runs take declared inputs: `--incremental-input=PATH` and
  `--incremental-env=NAME` (and the same keys in the project file) make the
  files, directories and variables a test reads part of its fingerprint, so a
  passing result is kept only while they are unchanged. Without them a result
  is kept as before.
* The Bazel Central Registry module is `progmasoft_catch3`, for Bazel 8 and
  later, from this release on.
* An installed Catch3 links with `-lCatch3` and `-lCatch3Main`.

### Fixes

* The runner asks `read()` for at most `SSIZE_MAX` bytes, and three string and
  XML reads are bounded.
* `Catch::toLower(char)` no longer fails `-Wsign-conversion`.
* Backported from Catch2 after 3.16.1: bootstrap confidence intervals stay in
  range, placement new has its `<new>` include, and splitting strings keeps
  empty and one-character fields; with ten self-test fixes.

### Builds

* The Premake build is deprecated: it is not tested, it warns when it runs, and
  APIs added from this release on are not added to it. Bazel, CMake, Meson and
  Xmake are the maintained builds.
* The fuzz targets run on every pull request and every night.
* The project's site is [catch3.uk](https://catch3.uk).


## 0.4.0

Released 2026-11-15.

Versions of Catch3 have three numbers again from this release on:
`MAJOR.MINOR.PATCH`, as Semantic Versioning writes them.

### The Catch3 runner

* `--coverage=DIR` runs every test in a process of its own and keeps what each
  one reached: `DIR/coverage.json` maps every test to the lines it ran, and
  `DIR/coverage.lcov` is the run combined. It reads LLVM source-based coverage
  (Clang) and gcov (GCC). See [Per-test coverage](progmasoft-runner.md#per-test-coverage).
* Workers and the processes the runner starts no longer inherit the variables
  whose names look like secrets (`TOKEN`, `SECRET`, `PASSWORD` and the like).
  `--pass-env=NAME`, which can be repeated, or `"pass-env"` in the project
  configuration hands one to the tests that need it.
  See [Environment variables](progmasoft-runner.md#environment-variables).

### Tools

* The repository tools are C++17 and run through Bazel:
  `//tools:check`, `//tools:amalgamate`, `//tools:version`,
  `//tools:release_notes`, `//tools:repo_info` and `//tools:third_party`.
  They replace the Python scripts of earlier releases.


## 0.3.0.2

Released 2026-11-01.

### Mocks

* `<Progmasoft/Catch3/Mock.hpp>` adds mocks of virtual interfaces and of free
  functions behind a seam: `CATCH3_MOCK_METHOD`, `CATCH3_EXPECT_CALL`,
  `Sequence` and `ScopedSeam`. Expectations check call counts, arguments and
  order, and failures go through the same assertions as the rest of a test.
  See [Mocking](progmasoft-mocking.md#top).


## 0.3.0.1

Released 2026-11-01.

Versions of Catch3 have four numbers from this release on.

### The Catch3 runner

* `--import=FILE` reads the reports of other test frameworks instead of running
  tests: JUnit, xUnit, TRX, TAP, CTRF, Catch3's own, and a small JSON Lines
  format for anything else. Their tests get the history, flaky detection,
  quarantine, analytics and reports of a run.


## 0.3.0

Released 2026-11-01.

Tags of Catch3 are `catch3-<version>` from this release on.

### Language and license

Catch3 is C++17, and its headers work in C++17 and later. Progmasoft-authored
files move to the Progmasoft Linking Exception, Version 2.0; Catch2-derived code
keeps the Boost Software License.

### The Catch3 runner

Catch3 keeps Catch2's API for writing tests and replaces its session, command
line and reporters with [a runner of its own](progmasoft-runner.md#top):

* Tests run in parallel worker processes; a crash, an exit or a hang ends one
  test, not the run.
* Failures are retried alone to tell deterministic, flaky and order-dependent
  failures apart; the test that leaves state behind is found by bisection.
* A history of verdicts and durations drives quarantine, learned time limits,
  predictive ordering, incremental runs, replay and analytics.
* Tests are selected by change, by past failure or by prediction, and sharded
  by a stable hash or by recorded duration.
* Tags declare serial and isolated tests, shared resources, dependencies,
  time limits and retries.
* Every failure gets a category, a signature, an analysis and a replay command.
* Reports are console, JUnit XML, JSON and a Chrome trace; `--list=json` is a
  versioned discovery format.
* Every test gets a temporary directory of its own.
* A project keeps its options in a
  [`catch3.json`](progmasoft-runner.md#project-configuration), found up to
  the root of the repository; the command line wins over it, and
  `--config=FILE` and `--no-config` choose another file or none.
* JSON is read and written with [yyjson](https://github.com/ibireme/yyjson)
  and JUnit XML is written with [pugixml](https://github.com/zeux/pugixml),
  both MIT and vendored in `third_party/`. They are compiled into Catch3's
  own translation units with internal linkage or a renamed namespace, so a
  project that links its own copy of either library is not affected. The
  amalgamated sources include them from a third file,
  `extras/catch_amalgamated_third_party.hpp`.

### Breaking changes

* Catch3 has its own build and header names, so that it is never mistaken
  for Catch2 and both can be used in one project:
  * CMake: `find_package(Catch3)` with `Catch3::Catch3` and
    `Catch3::Catch3WithMain`, options `CATCH3_*`, and the scripts
    `Catch3.cmake` (`catch3_discover_tests`) and `Catch3ShardTests.cmake`
    (`catch3_add_sharded_tests`). The `Progmasoft::Catch3` target is gone:
    its code is part of `Catch3::Catch3`.
  * Bazel `//:catch3` and `//:catch3_main`, Meson `catch3` and
    `catch3-with-main`, pkg-config `catch3.pc` and `catch3-with-main.pc`.
  * Headers moved from `catch2/` to `Progmasoft/Catch3/` with Progmasoft
    names: `<catch2/catch_test_macros.hpp>` is
    `<Progmasoft/Catch3/TestMacros.hpp>`, `<catch2/matchers/catch_matchers_string.hpp>`
    is `<Progmasoft/Catch3/Matchers/String.hpp>`, and so on. Test bodies do
    not change: the macros and the `Catch::` namespace keep their names.
  * `ParseAndAddCatchTests.cmake`, deprecated upstream, was removed.
* Catch2's command line, reporters, `CATCH_REGISTER_REPORTER` and listing
  were removed; see [the command line](command-line.md#top) and
  [reports](reporters.md#top). Listeners keep working.
* C++17 is the minimum, for the library and for the code that uses it.
* The results model in `Progmasoft/Catch3/Results.hpp` was rewritten around
  tests and attempts.
* Conan packaging was dropped.

### Fixes

* The property engine's example database can be written by several
  processes at once.


## 0.2.0

Released 2026-09-24.

* Snapshot comparison and update APIs.
* Framework-neutral test result summaries and deterministic JUnit XML.
* The Progmasoft additions are a static library in every supported build
  system.


## 0.1.0

Released 2026-09-24.

* The first release: a deterministic property-testing API next to the
  Catch2-compatible engine.
* Bazel module metadata, and CMake, Meson, Xmake and Premake builds.

---

[Home](Readme.md#top)
