# AGENTS.md

EVE is a header-only C++20 SIMD library (the EVE "Expressive Vector Engine", reimplementation of the former Boost.SIMD). It is a research project: API is not frozen until the 0.1 release.

## Build & test loop (the thing you'll do most)

Configure once from an out-of-source build dir, then build and run a single test target. `cmake/` enforces out-of-source builds (in-source is a fatal error).

```bash
cmake -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/gcc.x86.cmake
cmake --build build --target unit.core.average.exe
./build/unit/unit.core.average.exe
```

- **One target per test file.** `test/unit/module/core/average.cpp` builds as `unit.core.average.exe` (an `EVE_`-prefix-free path like `api/...` or `arch/...` builds as `unit.api...`/`unit.arch...`). This single-file loop is what you want while editing a function; `unit.exe` (or `doc.exe`, `exhaustive.exe`, `random.exe`) builds an entire suite and needs a beefy machine and a long timeout.
- **CMake globs the test tree.** A new `.cpp` under `test/unit/**` or `test/doc/**` needs no CMake edit — it is picked up automatically.
- **Toolchain files set the compiler and flags.** See `cmake/toolchain/<compiler>.<arch>.cmake`; the x86 ones pick specific compiler versions (e.g. `gcc-14`, clang via `clang.x86.cmake`). Pass extra ISA flags through `-DEVE_OPTIONS="-mavx2 -mf16c"` (the toolchain appends them), not raw `CMAKE_CXX_FLAGS`. CI uses the same pattern, so matching it locally reproduces CI behavior.
- **Run with ctest** for the aggregated/masked behaviour: `ctest --output-on-failure -j4 -R '^unit\.core\.'`. Tests are named after the target (`unit.core.average.exe`).

### PCH and build-time gotchas

- **PCH is ON by default** (`EVE_USE_PCH`, default ON). First build is slow; if you hit stale/weird PCH issues, reconfigure with `-DEVE_USE_PCH=0`. CI regularly runs a no-PCH mode.
- Executable/source builds default to `-DEVE_NO_FORCEINLINE` in the toolchains and CI's Windows/MSVC job; don't be surprised by it.

## Library architecture (what lives where)

- `include/eve/` is the library. Per-callable layout:
  - Public header `include/eve/module/<module>/<group>/<name>.hpp` declares a `name_t` callable (e.g. `average_t : tuple_callable<average_t, Options, raw_option, ...>`), the doxygen doc block, and `inline constexpr auto name = functor<name_t>;`. It then includes the generic impl and pulls in arch impls behind guards:
    ```cpp
    #include <eve/module/core/regular/impl/average.hpp>          // generic (cpu/emulated)
    #if defined(EVE_INCLUDE_X86_HEADER)
    #  include <eve/module/core/regular/impl/simd/x86/average.hpp>
    #endif
    #if defined(EVE_INCLUDE_ARM_NEON_HEADER) ... `EVE_INCLUDE_POWERPC_HEADER`, `EVE_INCLUDE_RISCV_HEADER`
    ```
  - Generic implementation lives in `impl/average.hpp` (namespace `eve::_`, dispatched with `EVE_DISPATCH_CALL`).
  - Per-ISA overloads live in `impl/simd/<arch>/<name>.hpp` (x86 subdivides further, e.g. `impl/simd/x86/avx2/`, `.../avx512/`).
- Modules under `include/eve/module/`: `core`, `math`, `algo`, plus `special`, `polynomial`, `combinatorial`, `bessel`, `elliptic`. Arch/ABI plumbing is under `include/eve/arch/` and `include/eve/detail/`.
- `test/unit/` holds runtime tests sorted by module (`module/core`, `module/math`, ...) plus `api/`, `arch/`, `internals/`, `memory/`, `meta/`, `regression/`. `test/exhaustive/` and `test/random/` are separate heavier suites.

### Pattern for an arch-specific overload (from CONTRIBUTING — read it before adding callables)

- Constrain with `EVE_REQUIRES(<tag>)` plus a `requires` clause naming the ABI **and** every option you actually implement (e.g. `requires x86_abi<abi_t<T, N>>`).
- If an option isn't honoured, hand it back explicitly with `callable.behavior(cpu_{}, opts, ...)` (or `[opts][cx].retarget(cpu_{}, ...)` for masked/conditional cases). **An overload that silently swallows an option it does not implement is the cardinal bug here** and will not show up on your local machine.
- The doc block in the public header does not change when you add an arch impl — it says what the callable computes, not where it runs.
- **Adding a new option to a callable means three edits that travel together:** the flag in the callable's option list, a signature line + numbered *Return value* entry in the doc block, and a case in the test file.

## Tests & the TTS framework

- Test files `#include "test.hpp"` and use the TTS framework macros: `TTS_CASE_TPL`, `TTS_CASE_WITH`, `TTS_CASE`, plus assertions like `TTS_ULP_EQUAL`, `TTS_IEEE_EQUAL`, `TTS_EXPECT`, `TTS_EXPR_IS`.
- Type lists come from `eve::test::simd::*` / `eve::test::scalar::*` (e.g. `all_types_wf16`, `ieee_reals`, `integers`); wide types are auto-generated across ABI cardinals. Data generators: `tts::generate(tts::randoms(...), tts::logicals(...), ...)`. Use `tts::map(...)` to run a scalar reference over a wide.
- `test/doc/` files are **compiled by CI like any other test** (the `doc` target / `doc.exe`), so examples that feed `@godbolt{doc/<module>/<name>.cpp}` in the doxygen blocks must compile on every supported ISA. A docs-only change is still code.
- Default floating-point tolerances are in `tts::prec()` (`test/test.hpp`): ~1e-1 for 16-bit, 1e-3 for 32-bit, 1e-6 for 64-bit elements.

## Documentation

- Doxygen blocks live inline in the public headers (see `average.hpp`); groups and `@var`/`@groupheader` markers drive the site structure. The `doxygen` target must stay warning-free (`ninja doxygen`; `-DEVE_BUILD_DOCUMENTATION=ON`, default ON). Doxygen warnings don't block merge but must be silent on anything you touched.
- `@godbolt{doc/...}` in a doc block points at a `test/doc/` example file — keep the path in sync with the real file.

## Conventions & gotchas (from CONTRIBUTING.md)

- Branches: `issue-<n>/<short-description>` for a tracked issue, else a short explicit name. Commit titles are one short imperative line; for a tracked fix, `Fix #<n> - short description`.
- Everything committed is English, comments and doxygen included.
- Bug fix = fix **and** its regression test in the same commit; write the failing case first and watch it red before making it pass. Append new cases to the existing test file for that entity.
- The repo requires C++20; min compilers g++13 / clang16 / MSVC 19.44.
- `repro.o` in the repo root and `ClangBuildAnalyzer.ini` are stray committed/untracked artifacts — don't build on or rely on them.

## When in doubt

- CONTRIBUTING.md is authoritative for contribution workflow and is worth a full read (there is a genuinely opinionated section on reviewing AI-generated patches).
- `cmake/config/options.cmake` documents the CMake options; the published docs (setup / dev_cmake / dev_environment) cover every CI toolchain line.
