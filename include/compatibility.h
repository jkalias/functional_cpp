// MIT License
//
// Copyright (c) 2026 Ioannis Kaliakatsos
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include <cstdlib>

#if __cplusplus >= 201703L
#define CPP17_AVAILABLE
#endif

#if defined(CPP17_AVAILABLE) && !defined(__clang__) && !defined(FCPP_NO_PARALLEL_ALGORITHMS)
#define PARALLEL_ALGORITHM_AVAILABLE
#endif

#ifdef CPP17_AVAILABLE
#define FCPP_NODISCARD [[nodiscard]]
#else
#define FCPP_NODISCARD
#endif

// Runtime precondition check that behaves identically in debug and release builds.
// Unlike assert (which is disabled when NDEBUG is defined), this always evaluates
// the condition and calls std::abort() on failure, keeping the library's fatal
// error model consistent across build types.
//
// Define FCPP_NO_PRECONDITION_CHECKS to compile the checks out (e.g. for hot paths
// whose inputs have already been validated).
#ifdef FCPP_NO_PRECONDITION_CHECKS
#define FCPP_PRECONDITION(condition) static_cast<void>(false && (condition))
#else
#define FCPP_PRECONDITION(condition) \
    do {                             \
        if (!(condition)) {          \
            std::abort();            \
        }                            \
    } while (false)
#endif
