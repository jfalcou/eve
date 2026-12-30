Installation & Quick Start {#setup}
==========================

# Pre-requisites

**EVE** requires a C++20 compliant compiler. Here is the current minimal compiler version supported:

| Compiler       | Minimal Version        | Recommended versions   |
| -------------- | ---------------------- | ---------------------- |
| g++            | 13  or above           | 14  or above           |
| clang++        | 16  or above           | 19  or above           |
| Visual Studio  | 19.44 or above         | 19.44 or above         |

# Supported hardware {#supported_hardware}

A chip usually supports the same instruction sets as the older chips in its family. However, Intel removed AVX-512 from
its consumer chips with Alder Lake, in 2021. AMD processors have supported it since Zen 4, in 2022.

The code for the following instruction sets is optimized and regularly tested:

| Instruction set             | Oldest chips                               | Example machines and platforms              |
| --------------------------- | ------------------------------------------ | ------------------------------------------- |
| **x86** SSE2                | First 64-bit x86 chips (2003)              | Any 64-bit PC                               |
| **x86** SSE3, SSSE3         | Intel Core 2 (2006)                        | Mac Pro 2006                                |
| **x86** SSE4.1, SSE4.2      | Intel Core i7 "Nehalem" (2008)             | Mac Pro 2009                                |
| **x86** AVX                 | Intel Core 2nd gen "Sandy Bridge" (2011)   | MacBook Pro 2011                            |
| **x86** AVX2, FMA3          | Intel Core 4th gen "Haswell" (2013)        | MacBook Air 2013, any AMD Ryzen PC          |
| **x86** AVX-512             | Intel "Skylake-X" (2017), AMD Zen 4 (2022) | Xeon Scalable servers, Ryzen 7000 PCs       |
| **ARM** 32-bit NEON         | Cortex-A7, Cortex-A15                      | Raspberry Pi 2                              |
| **ARM** 64-bit NEON (ASIMD) | Cortex-A53, Apple A7 (2013)                | Raspberry Pi 3, iPhone 5s, any M-series Mac |
| **ARM** SVE, 512 bits       | Fujitsu A64FX                              | Fugaku supercomputer                        |
| **ARM** SVE, 256 bits       | Neoverse V1                                | AWS Graviton3 instances                     |
| **ARM** SVE2, 128 bits      | Cortex-X2, Neoverse N2                     | AWS Graviton4 instances, NVIDIA Grace       |

Support for the following instruction sets is partial or in progress, with fewer tests and optimizations:

| Instruction set              | Oldest chips         | Example machines and platforms        |
| ---------------------------- | -------------------- | ------------------------------------- |
| **PowerPC** VSX, ISA 2.06    | IBM POWER7 (2010)    | IBM Power 750, as used by Watson      |
| **PowerPC** VSX, ISA 2.07    | IBM POWER8 (2014)    | IBM Power S822LC                      |
| **PowerPC** VSX, ISA 3.0     | IBM POWER9 (2017)    | Summit supercomputer, Raptor Talos II |
| **PowerPC** VSX, ISA 3.1     | IBM POWER10 (2021)   | IBM Power E1080                       |
| **RISC-V** RVV 1.0, 128 bits | Kendryte K230 (2023) | CanMV-K230 board                      |
| **RISC-V** RVV 1.0, 256 bits | SpacemiT K1 (2024)   | Banana Pi BPI-F3                      |
| **WebAssembly** SIMD128      | -                    | Chrome 91, Firefox 89, Safari 16.4    |

**EVE** has additional requirements for some instruction sets:

- On AVX-512, **EVE** requires the F, CD, VL, DQ, and BW subsets.
- 32-bit NEON is tested with VFPv4 only, which the Cortex-A8 and the Cortex-A9 do not have.
- On SVE and RVV, **EVE** requires a register size fixed at compile time, with an option such as
  `-msve-vector-bits=256` or `-mrvv-vector-bits=256`.

**EVE** emulates SIMD on PowerPC chips with AltiVec but no VSX, like the G4 and G5. It supports neither ARM SVE with a
dynamic size nor GPGPU.

# Retrieving the source

## Github

**EVE** is available on GitHub and can be retrieved via the following command:
<br/>

```bash
git clone https://github.com/jfalcou/eve.git
```

This retrieves the `main` branch which contains the latest stable version. Development happens
live on `main` so if you need stability, use a tagged versions.

## CPM

You can install **EVE** directly via [CPM](https://github.com/cpm-cmake/CPM.cmake). After
[adding CPM to your CMake setup](https://github.com/cpm-cmake/CPM.cmake#adding-cpm), just
add the following commands:

```cmake
include(CPM)

CPMAddPackage(
        NAME eve
        URL https://github.com/jfalcou/eve/archive/refs/tags/v2022.03.00.zip
        VERSION 2022.03.00
        OPTIONS "EVE_BUILD_TEST OFF"
                "EVE_BUILD_BENCHMARKS OFF"
                "EVE_BUILD_DOCUMENTATION OFF"
)
```

## SPACK

**EVE** is [**available**](https://spack.readthedocs.io/en/latest/package_list.html#eve
) via [**SPACK**](https://spack.readthedocs.io/en/latest/getting_started.html):

```bash
spack install eve
```

Once installed, you can use **EVE** headers directly from your
[**SPACK**](https://spack.readthedocs.io/en/latest/getting_started.html) installation.

## AUR

**EVE** is available on Arch-Linux via an [**AUR package**](https://aur.archlinux.org/packages/eve-git/).

```bash
yay -S eve-git
```

# Installation from Source

If you didn't fetched **EVE** from a package manager, you'll need to install it via your CMake
system.

## Setting up the Library

With **CMake**, generate the build system for **EVE**. We recommend using
[Ninja](https://ninja-build.org/) but any build system is fine.

@verbatim
cmake -B build -G Ninja
@endverbatim

Since **EVE** is header only, once **CMake** completes, you can install **EVE** without building. By
default, the library will be installed globally to your system, in `/usr/local` for Linux, thus
requiring root privileges.

```bash
cmake --install build
```

An alternative installation prefix can be specified with the '--prefix' flag.

```bash
cmake --install build --prefix path/to/install
```

## Building the Documentation

You can rebuild **EVE** documentation if you have the latest version of Doxygen installed
using the `doxygen` target:
<br/>

@code
cmake --build build --target doxygen
@endcode

The resulting HTML files will be available in the `docs` folder inside your build folder.

# Using the library

## Compilation

To compile code using **EVE**, use your C++20 aware favorite compiler, for example g++.

@verbatim
$ g++ test.cpp -std=c++20  -march=native -O3 -DNDEBUG -I/path/to/install/include/eve-<version> -o output
@endverbatim

Don't forget the `--std=c++20` option to be sure to activate C++20 support. If you use a different compiler, check your compiler user's manual to use the proper option.

You can notice we use the `-O3 -DNDEBUG` options. This is required if you want to be sure to get the best performance out of **EVE**.

The `-DNDEBUG` setting can be omitted but then asserts will be inserted into the code to prevent logic errors.

## Instruction Set Selection

The SIMD instruction sets that **EVE** uses is decided at compile time. You can use `-march=native` if you're sure your code won't be executed anywhere else.

You can also select a specific instructions set by using the proper option(s) from your compiler. For example, let's compile for exactly SSE4.1.

@verbatim
$ g++ test.cpp -std=c++20  -msse4.1 -O3 -DNDEBUG -I/path/to/install/include/eve-<version> -o output
@endverbatim


## Execution

Once done, execute the binary. If you compiled for SSE4.1 for example, you'll end up with the
following results:

@godbolt{examples/quick-start/sanity-check.cpp}

That's it, **EVE** is properly installed and ready to use.

## Use with CMake

Once installed, **EVE** may be consumed through its config-file **CMake** package. Simply find and
link against **EVE's** **CMake** target, as you would any other **CMake** library, and then
configure and build your **CMake** project.

```cmake
add_executable(use-eve main.cpp)
find_package(eve CONFIG REQUIRED)
target_link_libraries(use-eve PRIVATE eve::eve)
```

If a custom installation prefix was used, ensure your **EVE** installation is within **CMake's**
search path with the use of the **CMake** variables **eve_ROOT**, **eve_DIR**, or
**CMAKE_PREFIX_PATH**.

# Advanced options

If you want to dig a bit further, you can pass additional options to `cmake` to
activate additional features.

|Option                     |Effect                                                       |Target        |
|---------------------------|:------------------------------------------------------------|:-------------|
| `EVE_BUILD_TEST`          |Enable unit tests for **EVE** (`ON` by default, `OFF` when another project includes **EVE**).| `unit`       |
| `EVE_BUILD_BENCHMARKS`    |Enable benchmark tests for **EVE** (`OFF` by default).       | `benchmarks` |
| `EVE_BUILD_RANDOM`        |Enable random tests for **EVE** (`OFF` by default).          | `random`     |
| `EVE_BUILD_DOCUMENTATION` |Enable the generation of the documentation (`ON` by default).| `doxygen`|

There is currently over 2000 tests, so compiling all unit tests may require a large machine or some
time. We recommend compiling in parallel using `-j`.

All available **CMake** targets may be listed via `cmake --build build --target help`, each of which
may be built individually.

Some options are also available to control some other aspects

| Option                | Effect                                              | Comments                               |
|-----------------------|:----------------------------------------------------|:---------------------------------------|
| `EVE_USE_BMI_ON_AVX2` | Enables using bmi instructions on AVX2              | Beneficial on Intel, disastrous on AMD |
| `EVE_USE_PCH`         | Enable using precompiled headers for **EVE** tests. | This is `ON` by default                |
