<a id="top"></a>
# Catch3 roadmap

Catch3 grows from a Catch2-compatible test framework into a testing toolkit:
unit testing, property testing, mocking, coverage, mutation testing, test
generation and test selection, driven by a runner of its own. Two rules hold
for every step:

- **Catch2's test-writing API stays compatible.** The macros and the `Catch`
  namespace, with its matchers, generators and listeners, keep working
  unchanged. Everything else is Catch3's own: the runner replaced Catch2's
  session, command line and reporters, the headers are under
  `Progmasoft/Catch3/` and the build names are `Catch3`. New capabilities
  live in the `Progmasoft::Catch3` namespace.
- **Nothing is claimed before it is tested.** A feature is listed as done when
  its tests run in CI on Windows, Linux and macOS.

The steps are ordered by what each one builds on.

| Step | Capability | State |
| --- | --- | --- |
| 1 | Native property testing: choice-sequence shrinking, combinators, state machines, statistics, targeted search, example database, differential and metamorphic oracles | done; see [Native property testing](progmasoft-properties.md#top) |
| 2 | The Catch3 runner | done; see [The Catch3 runner](progmasoft-runner.md#top) |
| 3 | Mocking | done; see [Mocking](progmasoft-mocking.md#top) |
| 4 | Per-test code coverage | in progress: Linux and macOS, with Clang and GCC; see [Per-test coverage](progmasoft-runner.md#per-test-coverage). Windows with clang-cl is next |
| 5 | Change-impact test selection and test prioritization | planned |
| 6 | Mutation testing | planned |
| 7 | Coverage-, mutation- and history-guided test generation | planned |
| 8 | Micro-benchmarking | planned, after steps 4 to 7 |
| 9 | Test environment: fixture lifecycle extensions, a virtual clock, isolated filesystems | planned, next after step 4 |
| 10 | Output comparison: structured snapshots, approval testing, golden master testing | planned, after step 9 |
| 11 | Asynchrony and concurrency: async testing, concurrency testing | planned, after steps 5 to 7 |
| 12 | Faults and networks: fault injection, network simulation | planned, after step 11 |
| 13 | Property extensions: combinatorial and pairwise testing, statistical testing, parallel property trials, native fuzzing | planned, after step 12 |
| 14 | Compile-time and contracts: compile-time testing, negative compilation testing, contract testing | planned, after step 13 |
| 15 | Resources and performance: memory leak testing, resource usage testing, performance regression testing | planned, with step 8 |

Steps are numbered in the order they were planned; the order of work is 4,
9, 10, 5, 6, 7, 11, 12, 13, 14, then 8 and 15 together. Steps 9 and 10 are
small and most later steps use them; steps 8 and 15 both measure.

## 2. The Catch3 runner

Catch2's runner executed the tests of one binary in one process. The
features that follow need more: they run each test in isolation, under
coverage or mutation, and decide which tests to run and in which order. The
Catch3 runner replaced Catch2's in every test binary:

- tests run in parallel worker processes that take the next test when they
  are free; a crash or hang ends one test, not the run;
- failures are retried alone, which tells deterministic, flaky and
  order-dependent failures apart, and the test that leaves state behind is
  found by bisection;
- a history of verdicts and durations drives quarantine, adaptive time
  limits, predictive ordering, incremental runs, replay and analytics;
  an incremental run fingerprints the whole binary with the files and
  variables declared as inputs; next is a fingerprint per test, from the
  code and the files that test reaches, so that a change reruns only the
  tests it touches;
- tests are selected by change, by past failure or by prediction, and
  sharded by a stable hash or by duration;
- tags declare dependencies, shared resources, serial tests, time limits and
  retries;
- every failure gets a category, a signature and an analysis;
- reports are console, JUnit XML with flaky and rerun elements, JSON and a
  trace; the discovery listing has a fixed, versioned format;
- reports of other frameworks are imported, so their tests get the same
  history, flaky detection, quarantine and analytics;
- every test gets a temporary directory of its own;
- its command line is parsed by a hand-written, typed parser, like the other
  Progmasoft tools.

## 3. Mocking

Mocks report through Catch2's assertion path: expectations with call counts,
argument matchers built on Catch2's matchers, sequences, and actions, for
virtual interfaces and for free functions behind a seam. Unexpected calls and
unmet expectations fail the test case that owns the mock. See
[Mocking](progmasoft-mocking.md#top).

## 4. Per-test code coverage

The runner runs each test case of an instrumented binary on its own and keeps
one coverage profile per test: LLVM source-based coverage with Clang and GCC's
gcov format with GCC. The result is a map from each test to the lines and
branches it reaches, plus the usual combined report.

## 5. Change-impact selection and prioritization

With the per-test map, the runner selects the tests whose covered lines a
change touches, taking the change from Git, and runs those first. Ordering
uses failure history, duration and coverage of the change, so that a failing
run fails early. A full run remains one option away, and the selection is
reported, never silent.

## 6. Mutation testing

The runner makes small changes to the code under test, such as a flipped
comparison or a removed call, rebuilds, and runs the tests that cover the
changed line. A mutation that no test detects points at a missing assertion.
The per-test coverage map keeps this affordable: only covering tests run for
each mutant.

## 7. Test generation

The property engine already records choice sequences. Test generation feeds
those sequences from three sources:

- **coverage-guided:** choice sequences that reach new coverage are kept and
  mutated further, as a fuzzer keeps inputs, so property tests explore code
  that random inputs miss;
- **mutation-guided:** inputs are searched for that tell a surviving mutant
  from the original program, and become new regression examples;
- **incremental:** examples found in earlier runs, kept in the example
  database, seed the next run, so the search continues where it stopped.

Generated examples are written as ordinary Catch2 test cases or stored replay
tokens, so they run without the generator.

## 8. Micro-benchmarking

Micro-benchmarking is a capability of Catch3 of its own, in the
`Progmasoft::Catch3` namespace and run by the Catch3 runner. It follows the
other steps: its design is written down here when step 7 is done.

## 9. Test environment

What most later steps stand on:

- **fixture lifecycle extensions:** setup and teardown beyond a constructor
  and a destructor, with resources a fixture owns and releases in a defined
  order, also when a test fails or is retried;
- **a virtual clock:** time-dependent code is tested without waiting for real
  time to pass; a test advances the clock itself;
- **isolated filesystems:** each test gets a directory of its own, removed
  after it, so filesystem operations are tested without touching anything
  else.

## 10. Output comparison

Extends the text snapshots of `<Progmasoft/Catch3/Snapshot.hpp>`:

- **structured snapshots:** JSON, XML and binary data are compared by
  structure, so a reordered key or changed whitespace is not a difference
  unless the test says it is;
- **approval testing:** a run writes the output it received beside the
  approved reference, and a runner command approves it;
- **golden master testing:** the current behavior of a system is recorded as
  reference outputs and kept from changing unnoticed.

## 11. Asynchrony and concurrency

- **async testing:** futures, promises and callbacks are awaited with time
  limits on the virtual clock of step 9;
- **concurrency testing:** races and deadlocks are looked for by exploring
  thread interleavings systematically, with deadlock detection and, where the
  compiler has it, ThreadSanitizer.

## 12. Faults and networks

- **fault injection:** allocation, disk, network and system-call failures
  are made to happen under the test's control;
- **network simulation:** latency, lost connections, packet loss and
  timeouts are simulated, without a real network.

## 13. Property extensions

- **combinatorial and pairwise testing:** generators that cover parameter
  combinations systematically, with an optimized set of combinations;
- **statistical testing:** checks of probability distributions, randomness
  and other statistical properties;
- **parallel property trials:** the trials of one property run on the
  runner's workers;
- **native fuzzing:** the property engine's choice sequences are mutated
  under per-test coverage (step 4), as a fuzzer does.

## 14. Compile-time and contracts

- **compile-time testing:** expressions, types and templates are verified at
  compile time, beyond Catch2's `STATIC_REQUIRE`;
- **negative compilation testing:** code that must not compile is shown to
  fail to compile, through the build systems Catch3 supports;
- **contract testing:** preconditions, postconditions and invariants, and the
  contract violations a test expects.

## 15. Resources and performance

- **memory leak testing:** leaks are detected per test;
- **resource usage testing:** the runner measures and limits the CPU time,
  memory, file descriptors and other resources of each test;
- **performance regression testing:** regressions between versions are
  detected automatically from the benchmarks of step 8 and the runner's
  history.
