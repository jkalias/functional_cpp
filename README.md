[![CMake Build Matrix](https://github.com/jkalias/functional_cpp/actions/workflows/cmake.yml/badge.svg)](https://github.com/jkalias/functional_cpp/actions/workflows/cmake.yml)
[![GitHub license](https://img.shields.io/github/license/jkalias/functional_cpp)](https://github.com/jkalias/functional_cpp/blob/main/LICENSE)
# Say hello to functional C++
A wrapper for the C++ workhorses std::vector, std::set and std::map geared towards functional programming and fluent APIs. This project is heavily influenced and inspired by C# and Swift.

The primary focus of this library is
* readability at the call site ("make it work, make it right, make it fast")
* surfacing existing algorithms from the standard library, and lowering the barrier for their extended usage
* elimination of vector index operations
* encapsulation of the iterator madness
* removal of manual for-loops

## Contents
* [Compilation (Cmake)](#compilation-cmake)
  * [Dependencies](#dependencies)
  * [CMake options](#cmake-options)
  * [Minimum C++ version](#minimum-c-version)
  * [TBB policy](#tbb-policy)
  * [macOS (Xcode)](#macos-xcode)
  * [macOS (Makefiles/clang)](#macos-makefilesclang)
  * [macOS (Makefiles/g++)](#macos-makefilesg)
  * [Linux (Makefiles)](#linux-makefiles)
  * [Windows (Visual Studio)](#windows-visual-studio)
* [Error handling](#error-handling)
* [Functional vector usage (fcpp::vector)](#functional-vector-usage-fcppvector)
  * [extract unique (distinct) elements in a set](#extract-unique-distinct-elements-in-a-set)
  * [zip, map, filter, sort, reduce](#zip-map-filter-sort-reduce)
  * [lazy operations](#lazy-operations)
  * [index search](#index-search)
  * [remove, insert](#remove-insert)
  * [size, capacity, reserve, resize](#size-capacity-reserve-resize)
  * [all_of, any_of, none_of](#all_of-any_of-none_of)
  * [Parallel algorithms](#parallel-algorithms)
* [Functional set usage (fcpp::set)](#functional-set-usage-fcppset)
  * [difference, union, intersection](#difference-union-intersection-works-with-fcppset-and-stdset)
  * [zip, map, filter, reduce](#zip-map-filter-reduce)
  * [lazy operations](#lazy-operations-1)
  * [all_of, any_of, none_of](#all_of-any_of-none_of-1)
  * [remove, insert, contains, size, clear](#remove-insert-contains-size-clear)
* [Functional map usage (fcpp::map)](#functional-map-usage-fcppmap)
  * [map_to, filter, reduce, for_each](#map_to-filter-reduce-for_each)
  * [lazy operations](#lazy-operations-2)
  * [all_of, any_of, none_of](#all_of-any_of-none_of-2)
  * [keys, values, remove, insert](#keys-values-remove-insert)

## Compilation (Cmake)
### Dependencies
* CMake >= 3.14
* Intel TBB (`libtbb-dev` on Ubuntu/Debian) — **optional**, used by GCC (`libstdc++`) for parallel algorithms under C++17 or newer (see [TBB policy](#tbb-policy) below).
* GoogleTest (v1.12.1) is fetched automatically via CMake `FetchContent` when `FCPP_BUILD_TESTS` is `ON`.

### CMake options
* `FCPP_BUILD_TESTS` (default: `ON` when `functional_cpp` is the top-level project, `OFF` when consumed via `add_subdirectory` / `FetchContent`): fetches GoogleTest and builds `unit_tests`. Pass `-DFCPP_BUILD_TESTS=OFF` to build only the `fcpp` library.
* `FCPP_WARNINGS_AS_ERRORS` (default: `ON` when top-level, `OFF` when consumed as a subproject): enables `-Werror` (GCC/Clang) or `/WX` (MSVC) on project targets so vendored builds are not broken by newer consumer compilers.
* `FCPP_ENABLE_PARALLEL_ALGORITHMS` (default: `ON`): enables C++17 parallel algorithms where supported. Setting `-DFCPP_ENABLE_PARALLEL_ALGORITHMS=OFF` defines `FCPP_NO_PARALLEL_ALGORITHMS` publicly on `fcpp`, preventing `PARALLEL_ALGORITHM_AVAILABLE` from being defined and `<execution>` from being included.

### Minimum C++ version
* C++11 on GCC and Clang (`CMAKE_CXX_STANDARD_REQUIRED=ON`, `CMAKE_CXX_EXTENSIONS=OFF`)
* C++14 (`/std:c++14`) is MSVC's oldest supported language mode; MSVC builds run in C++14, C++17, or C++20.

An out-of-source build strategy is used. All following examples assume an output build folder named ```build```. If no additional argument is passed to CMake, C++11 is used. You can select a newer standard with ```-DCMAKE_CXX_STANDARD=17``` or ```-DCMAKE_CXX_STANDARD=20```, choose a configuration with ```-DCMAKE_BUILD_TYPE=Release``` (or ```--config Release``` for multi-config generators), or skip tests with ```-DFCPP_BUILD_TESTS=OFF```.

When consuming `fcpp` via `add_subdirectory` or `FetchContent`, set your C++ standard through CMake (`CMAKE_CXX_STANDARD`, target `CXX_STANDARD`, or `target_compile_features`) rather than raw `-std=` compiler flags; otherwise CMake cannot detect C++17+ and parallel algorithms are disabled for that target (the target still compiles and links cleanly).

With GCC and a TBB CMake package, the same applies to a target whose `CXX_STANDARD` is 11 or 14 (also when it comes from `CMAKE_CXX_STANDARD`) but which is raised to C++17 only by another dependency's compile features: newer CMake versions (observed with 3.28, not with 3.14) compile it as C++17 without updating `CXX_STANDARD`, so parallel algorithms are disabled. Set the target's `CXX_STANDARD` to 17 or newer to enable them.

### TBB policy
When `FCPP_ENABLE_PARALLEL_ALGORITHMS=ON` and the compiler is neither MSVC nor Clang (GCC on Linux, Homebrew GCC on macOS, MinGW), CMake searches for TBB via `find_package(TBB QUIET)`:
* **TBB CMake package found (`TBB::tbb`):** `TBB::tbb` is linked only for consumers built as C++17 or newer. C++11/C++14 consumers do not link TBB and receive `-DFCPP_NO_PARALLEL_ALGORITHMS`.
* **Not found, and `<tbb/tbb.h>` is not visible:** Nothing is linked; modern `libstdc++` (GCC 10+) falls back to its serial execution backend.
* **Not found, but `<tbb/tbb.h>` is visible:** Configuration fails with a fatal `CMake` error because `libstdc++` selects its TBB parallel backend whenever `<tbb/tbb.h>` is present, yet no `TBB::tbb` CMake target is available to link. This check runs at configure time regardless of `fcpp`'s own `CMAKE_CXX_STANDARD` (including C++11-only builds) because downstream consumer target standards are not yet known when `fcpp` configures; failing fast avoids silently disabling parallelism for C++17+ consumers with only a warning. Install TBB's CMake package (for example, `libtbb-dev`) or configure with `-DFCPP_ENABLE_PARALLEL_ALGORITHMS=OFF` to opt out (e.g., for C++11-only or serial builds).

### macOS (Xcode)
```console
cd functional_cpp
cmake -S . -B build -G Xcode
```
Then open the generated ```functional_cpp.xcodeproj``` in the ```build``` folder.

### macOS (Makefiles/clang)
```console
cd functional_cpp
cmake -S . -B build
cmake --build build
build/tests/unit_tests
```

### macOS (Makefiles/g++)
Assuming you have installed Homebrew, you can then use the gcc and g++ compilers by doing the following (this example uses version gcc 11)
```console
cd functional_cpp
cmake \
    -S . \
    -B build \
    -DCMAKE_C_COMPILER=/opt/homebrew/Cellar/gcc/11.2.0/bin/gcc-11 \
    -DCMAKE_CXX_COMPILER=/opt/homebrew/Cellar/gcc/11.2.0/bin/g++-11
cmake --build build
build/tests/unit_tests
```

### Linux (Makefiles)
```console
cd functional_cpp
cmake -S . -B build
cmake --build build
build/tests/unit_tests
```
To run C++17+ parallel algorithms with the TBB backend on Linux with GCC, install `libtbb-dev` and configure with `-DCMAKE_CXX_STANDARD=17` (or `20`). C++11 builds, Clang builds, and C++17+ builds without `libtbb-dev` (using `libstdc++`'s serial fallback on GCC 10+) do not require TBB.

### Windows (Visual Studio)
```console
cd functional_cpp
cmake -S . -B build -DCMAKE_CXX_STANDARD=14
cmake --build build --config Release
```
MSVC supports `/std:c++14` (minimum), `/std:c++17`, and `/std:c++20`. Then open the generated ```functional_cpp.sln``` in the ```build``` folder, or run `build\bin\Release\unit_tests.exe`.

## Error handling
Operations with a precondition (for example subscripting with ```operator[]```, ```replace_range_at```, or ```zip``` on containers of unequal size) validate that precondition at runtime. If it is violated, the program is terminated immediately via ```std::abort()```.

Unlike the standard library's ```assert```, these checks are **always active and behave identically in debug and release builds** (they are not disabled by ```NDEBUG```), so an out-of-bounds access fails fast in production instead of becoming silent undefined behavior.

If you have a performance-critical section whose inputs are already known to be valid, you can compile the checks out by defining ```FCPP_NO_PRECONDITION_CHECKS```:
```console
cmake -S . -B build -DCMAKE_CXX_FLAGS="-DFCPP_NO_PRECONDITION_CHECKS"
```
With the checks disabled, violating a precondition is undefined behavior, exactly like the underlying ```std::vector```/```std::set```/```std::map```.

## Functional vector usage (fcpp::vector)
### extract unique (distinct) elements in a set
```c++
#include "vector.h" // instead of <vector>

const fcpp::vector<int> numbers({1, 4, 2, 5, 8, 3, 1, 7, 1});

// contains only 1, 2, 3, 4, 5, 7, 8
const fcpp::set<int> unique_numbers = numbers.distinct();
```

### zip, map, filter, sort, reduce
```c++
#include "vector.h" // instead of <vector>

struct person {
    person(int age, std::string name)
    : age(age), name(std::move(name))
    {}
    int age;
    std::string name;
    
    std::size_t hash() const {
        // a clever implementation of hash    
        // ...
    }
    
    bool operator< (const person& other) const {
        return hash() < other.hash();
    }
};

// ...

// the employees' ages
const fcpp::vector<int> ages({32, 45, 37, 23});

// the employees' names
const fcpp::vector<std::string> names({"Jake", "Anna", "Kate", "Bob"});

const auto employees_below_40 = ages
    // zip two vectors for simultaneous processing
    .zip(names)

    // apply the functional map algorithm (transform from one type to another)
    .map<person>([](const std::pair<int, std::string>& pair) {                     
        return person(pair.first, pair.second);
    })
    
    // filter the elements using a local function (lambda)
    .filter([](const person& p) {
        return p.age < 40;
    })
    
    // sort according to custom predicate
    .sort([](const person& person1, const person& person2) {
        return person1.age < person2.age;
    });

/*
 prints the following:
 Bob is 23 years old.
 Jake is 32 years old.
 Kate is 37 years old.
 */
employees_below_40.for_each([](const person& p) {
    std::cout << p.name << " is " << p.age << " years old." << std::endl;
});

// total_age = 92
const auto total_age = employees_below_40.reduce(0, [](const int& partial_sum, const person& p){
    return partial_sum + p.age;
});
```

> **Note on `filter` predicates:** `fcpp::vector::filter` captures and invokes its predicate in place by reference. `mutable` lambdas and stateful lvalue functors are supported, and any state changes to an lvalue predicate remain visible to the caller afterwards.

### lazy operations
Lazy vectors are useful when chaining multiple operations over a large vector. A regular `map().filter().reduce()` style chain creates intermediate vectors and iterates once per algorithm. Calling `.lazy()` stores the following operations and executes them only when a terminal operation is called, such as `get()` or `reduce()`. This can avoid unnecessary intermediate allocations and lets map/filter/reduce-style pipelines process elements in one pass. Sorting is an important exception: it cannot be streamed element by element, so lazy `sort`, `sort_ascending`, and `sort_descending` first collect the current lazy pipeline's values, sort that collected vector, and then continue feeding the rest of the lazy chain.

```c++
#include "vector.h" // instead of <vector>

const fcpp::vector<int> numbers({5, 1, 4, 2, 3});

const auto processed_numbers = numbers
    // start a lazy pipeline from this point on
    .lazy()

    // this predicate is not evaluated yet
    .filter([](const int& number) {
        return number > 2;
    })

    // sorting is also deferred, but it needs to materialize the filtered
    // values internally when the terminal operation is called
    .sort_ascending()

    // this transform is not evaluated yet
    .map<std::string>([](const int& number) {
        return std::to_string(number);
    })

    // terminal operation: all stored operations are executed here
    .get();

// processed_numbers -> fcpp::vector<std::string>({ "3", "4", "5" })
// numbers -> fcpp::vector<int>({ 5, 1, 4, 2, 3 })
```

Here is another example without sorting, thus all operations are materialized in the end.

```c++
const auto total = numbers
    // start a lazy pipeline from this point on
    .lazy()
    
    // this transform is not evaluated yet
    .map<int>([](const int& number) {
        return number * 3;
    })
    
    // this predicate is not evaluated yet
    .filter([](const int& number) {
        return number > 5;
    })
    
    // terminal operation: all stored operations are executed here
    .reduce(0, [](const int& partial_sum, const int& number) {
        return partial_sum + number;
    });

// total -> 42
```

Lazy zip can combine a lazy vector with an `fcpp::vector`, a `std::vector`, or another `fcpp::lazy_vector` and also waits until a terminal operation is called, and only then checks that both sides have equal sizes. When zipping with another lazy vector, the right-hand lazy vector is materialized internally at that point, so its values can be paired by index.

```c++
const fcpp::vector<int> ages({32, 45, 37});
const fcpp::vector<std::string> names({"Jake", "Anna", "Kate"});

const auto employees = ages
    // start a lazy pipeline from this point on
    .lazy()
    
    // zip is not evaluated yet
    .zip(names)
    
    // this transform is not evaluated yet
    .map<person>([](const std::pair<int, std::string>& pair) {
        return person(pair.first, pair.second);
    })
    
    // terminal operation: zip size validation and all stored operations run here
    .get();

// employees -> fcpp::vector<person>({
//                  person(32, "Jake"),
//                  person(45, "Anna"),
//                  person(37, "Kate"),
//              })
```

### index search
```c++
#include "vector.h" // instead of <vector>

const fcpp::vector numbers({1, 4, 2, 5, 8, 3, 1, 7, 1});

const auto first_index_of_one = numbers.find_first_index(1);
// returns 0
first_index_of_one.value();

const auto last_index_of_one = numbers.find_last_index(1);
// returns 8
last_index_of_one.value();

// all_indices_of_one -> { 0, 6, 8 }
const auto all_indices_of_one = numbers.find_all_indices(1);

const auto index_of_nine = numbers.find_first_index(9);
// returns false
index_of_nine.has_value();
```

### remove, insert
```c++
#include "vector.h" // instead of <vector>
#include "index_range.h"

fcpp::vector<int> numbers({1, 4, 2, 5, 8, 3, 1, 7, 1});

// numbers -> fcpp::vector<int>({1, 4, 2, 5, 3, 1, 7, 1});
numbers.remove_at(4);

// numbers -> fcpp::vector<int>({4, 2, 5, 3, 1, 7, 1});
numbers.remove_front();

// numbers -> fcpp::vector<int>({4, 2, 5, 3, 1, 7});
numbers.remove_back();

// numbers -> fcpp::vector<int>({4, 2, 7});
numbers.remove_range(index_range::start_count(2, 3));

// numbers -> fcpp::vector<int>({4, 8, 2, 7});
numbers.insert_at(1, 8);

// numbers -> fcpp::vector<int>({-10, 4, 8, 2, 7});
numbers.insert_front(-10);

// numbers -> fcpp::vector<int>({-10, 4, 8, 2, 7, 9});
numbers.insert_back(9);

// numbers -> fcpp::vector<int>({-10, 4, 8, 3, -2, 5, 2, 7, 9});
numbers.insert_at(3, std::vector({3, -2, 5}));

// numbers -> fcpp::vector<int>({4, -6, 7, -10, 4, 8, 3, -2, 5, 2, 7, 9});
numbers.insert_front(fcpp::vector({4, -6, 7}));

// numbers -> fcpp::vector<int>({4, -6, 7, -10, 4, 8, 3, -2, 5, 2, 7, 9, 7, 3});
numbers.insert_back(std::initializer_list({7, 3}));
```

### size, capacity, reserve, resize
```c++
#include "vector.h" // instead of <vector>

// numbers.capacity() = 9
// numbers.size() = 9
fcpp::vector<int> numbers({1, 4, 2, 5, 8, 3, 1, 7, 1});

// numbers -> fcpp::vector<int>({1, 4, 2, 5, 8});
// numbers.capacity() = 9
// numbers.size() = 5
numbers.resize(5);

// numbers -> fcpp::vector<int>({1, 4, 2, 5, 8, 0, 0});
// numbers.capacity() = 9
// numbers.size() = 7
numbers.resize(7);

// empty_numbers.capacity() = 0
// empty_numbers.size() = 0
fcpp::vector<int> empty_numbers;

// empty_numbers.capacity() = 5
// empty_numbers.size() = 0
empty_numbers.reserve(5);
```

### all_of, any_of, none_of
```c++
#include "vector.h" // instead of <vector>

fcpp::vector<int> numbers({1, 4, 2, 5, 8, 3, 1, 7, 1});

// returns true
numbers.all_of([](const int& number) {
    return number < 10;
});

// returns false
numbers.all_of([](const int& number) {
    return number > 2;
});

// returns true
numbers.any_of([](const int& number) {
    return number < 5;
});

// returns false
numbers.any_of([](const int& number) {
    return number > 9;
});

// returns true
numbers.none_of([](const int& number) {
    return number < -2;
});

// returns false
numbers.none_of([](const int& number) {
    return number > 7;
});
```

### Parallel algorithms
Since C++17 several STL algorithms can be executed in parallel.

fcpp disables its parallel algorithms when compiled with Clang (on any platform, regardless of the standard library). When `FCPP_ENABLE_PARALLEL_ALGORITHMS` is `ON` (default) with MSVC or GCC, an `fcpp::vector` supports the following parallel algorithms (with GCC, CMake uses TBB via `find_package(TBB QUIET)` if installed, or `libstdc++`'s serial fallback on GCC 10+ when TBB is absent; see [TBB policy](#tbb-policy) and pass `-DFCPP_ENABLE_PARALLEL_ALGORITHMS=OFF` to disable `<execution>`):
```c++
for_each_parallel
map_parallel
filter_parallel
sort_parallel
sort_ascending_parallel
sort_descending_parallel
all_of_parallel
any_of_parallel
none_of_parallel
```

Unlike sequential `filter`, `filter_parallel` copies (or moves) its predicate and always invokes it as `const`, so a predicate without a `const` call operator (e.g. a `mutable` lambda) does not compile. A `const` predicate can still mutate shared state, for example through a reference capture; under `std::execution::par` that is a data race, and nothing in fcpp prevents it. Making the predicate thread-safe is the caller's responsibility.

## Functional set usage (fcpp::set)
### difference, union, intersection (works with fcpp::set and std::set)
```c++
#include "set.h" // instead of <set>

// struct person as defined previously
struct person_comparator {
    bool operator() (const person& a, const person& b) const {
        return a < b;
    }
};

// ...

// a set containing all colleagues
const fcpp::set<person, person_comparator> colleagues({
    person(51, "George"),
    person(15, "Jake"),
    person(18, "Jannet"),
    person(41, "Jackie"),
    person(25, "Kate")
});

// a set containing all friends
const fcpp::set<person, person_comparator> friends({
    person(51, "George"),
    person(41, "Jackie"),
    person(42, "Crystal"),
});

// find which colleagues are not friends
// contains person(15, "Jake"), person(18, "Jannet") and person(25, "Kate")
const auto colleagues_but_not_friends = colleagues.difference_with(friends);

// find which friends are colleagues
// same as colleagues.intersect_with(friends)
// contains person(51, "George"), person(41, "Jackie")
const auto good_colleagues = friends.intersect_with(colleagues);

// a set of close family members
const fcpp::set<person, person_comparator> family({
    person(51, "Paul"),
    person(81, "Barbara"),
});

// all of our friends and family for the next party invitation
// contains person(51, "George"), person(41, "Jackie"), person(42, "Crystal"), person(51, "Paul"), person(81, "Barbara") 
const auto friends_and_family = friends.union_with(family);

// all set keys in a vector
const auto people = friends_and_family.keys();
```

### zip, map, filter, reduce
```c++
#include "set.h" // instead of <set>

// the employees' ages
const fcpp::set<int> ages({ 25, 45, 30, 63 });

// the employees' names
const fcpp::set<std::string> names({ "Jake", "Bob", "Michael", "Philipp" });

const auto employees_below_40 = ages
    // zip two sets for simultaneous processing
    .zip(names)

    // apply the functional map algorithm (transform from one type to another)
    .map<person>([](const std::pair<int, std::string>& pair) {                     
        return person(pair.first, pair.second);
    })
    
    // filter the elements using a local function (lambda)
    .filter([](const person& p) {
        return p.age < 40;
    });
    
/*
 prints the following:
 Jake is 30 years old.
 Bob is 25 years old.
 */
employees_below_40.for_each([](const person& p) {
    std::cout << p.name << " is " << p.age << " years old." << std::endl;
});

// total_age = 55
const auto total_age = employees_below_40.reduce(0, [](const int& partial_sum, const person& p){
    return partial_sum + p.age;
});
```

### lazy operations
Lazy sets are useful when chaining operations over a large set and only needing the final materialized set or a reduced value. A regular `map().filter().reduce()` chain creates intermediate sets and iterates once per algorithm. Calling `.lazy()` stores the following operations and executes them only when a terminal operation is called, such as `get()` or `reduce()`. This can avoid unnecessary intermediate allocations and lets map/filter/reduce-style pipelines process keys in one pass. Unlike vectors, sets are already ordered by their comparator, so lazy sets focus on the operations that make sense for set data: `map`, `filter`, `difference_with`, `union_with`, `intersect_with`, `zip`, and `reduce`.

```c++
#include "set.h" // instead of <set>

const fcpp::set<int> numbers({1, 2, 3, 4, 5});

const auto total = numbers
    // start a lazy pipeline from this point on
    .lazy()

    // this transform is not evaluated yet
    .map<int>([](const int& number) {
        return number * 3;
    })

    // this predicate is not evaluated yet
    .filter([](const int& number) {
        return number > 5;
    })

    // terminal operation: all stored operations are executed here
    .reduce(0, [](const int& partial_sum, const int& number) {
        return partial_sum + number;
    });

// total -> 42
```

Lazy set algebra can combine a lazy set with an `fcpp::set`, a `std::set`, or another `fcpp::lazy_set`. The operation is still deferred, but set algebra needs set membership and sorted set semantics, so the current lazy pipeline is materialized internally when the terminal operation is called. When the right-hand side is also lazy, it is materialized internally at the same point.

```c++
const fcpp::set<int> colleague_ages({15, 18, 25, 41, 51});
const fcpp::set<int> friend_ages({41, 42, 51});
const fcpp::set<int> family_ages({51, 81});

const auto guests = colleague_ages
    // start a lazy pipeline from this point on
    .lazy()

    // this predicate is not evaluated yet
    .filter([](const int& age) {
        return age >= 18;
    })

    // set difference is not evaluated yet
    .difference_with(friend_ages)

    // set union is not evaluated yet
    .union_with(family_ages)

    // terminal operation: the lazy filter and set algebra run here
    .get();

// guests -> fcpp::set<int>({18, 25, 51, 81})
```

Lazy set zip can combine a lazy set with an `fcpp::set`, a `std::set`, an `fcpp::vector`, a `std::vector`, an `fcpp::lazy_vector`, or another `fcpp::lazy_set`. Size validation is deferred until a terminal operation is called. When zipping with a vector, duplicate vector values are removed before zipping, just like the eager set zip operation. When zipping with a lazy vector, the right-hand lazy vector is materialized internally at that point and then deduplicated. When zipping with another lazy set, the right-hand lazy set is materialized internally at that point, so its keys can be paired in set order.

```c++
const fcpp::set<int> ages({25, 45, 30, 63});
const fcpp::set<std::string> names({"Jake", "Bob", "Michael", "Philipp"});

const auto employees = ages
    // start a lazy pipeline from this point on
    .lazy()

    // zip is not evaluated yet
    .zip(names)

    // this transform is not evaluated yet
    .map<person>([](const std::pair<int, std::string>& pair) {
        return person(pair.first, pair.second);
    })

    // terminal operation: zip size validation and all stored operations run here
    .get();

// employees -> fcpp::set<person>({
//                  person(25, "Bob"),
//                  person(30, "Jake"),
//                  person(45, "Michael"),
//                  person(63, "Philipp"),
//              })
```

### all_of, any_of, none_of
```c++
#include "set.h" // instead of <set>

fcpp::set<int> numbers({1, 4, 2, 5, 8, 3, 7});

// returns true
numbers.all_of([](const int& number) {
    return number < 10;
});

// returns false
numbers.all_of([](const int& number) {
    return number > 2;
});

// returns true
numbers.any_of([](const int& number) {
    return number < 5;
});

// returns false
numbers.any_of([](const int& number) {
    return number > 9;
});

// returns true
numbers.none_of([](const int& number) {
    return number < -2;
});

// returns false
numbers.none_of([](const int& number) {
    return number > 7;
});
```

### remove, insert, contains, size, clear
```c++
#include "set.h" // instead of <set>

fcpp::set<int> numbers({1, 2, 3, 4, 5, 7, 8});

// numbers -> fcpp::set<int>({1, 2, 3, 5, 7, 8});
numbers.remove(4);

// numbers -> fcpp::set<int>({1, 2, 3, 5, 7, 8, 10});
numbers.insert(10);

// returns true
numbers.contains(10);

// returns false
numbers.contains(25);

// returns 7
numbers.size();

// removes all keys
numbers.clear();
```

## Functional map usage (fcpp::map)
### map_to, filter, reduce, for_each
```c++
#include "map.h" // instead of <map>

const fcpp::map<std::string, int> ages({
    {"jake", 32},
    {"mary", 16},
    {"david", 40}
});

// keep only persons above 18 years old
const auto adults = ages
    .filtered([](const std::pair<const std::string, int>& element) {
        return element.second >= 18;
    });

// ages_by_initial -> fcpp::map<char, std::string>({{'d', "40 years"}, {'j', "32 years"}})
const auto ages_by_initial = adults.map_to<char, std::string>([](const std::pair<const std::string, int>& element) {
    return std::make_pair(element.first[0], std::to_string(element.second) + " years");
});

// total_age = 72
const auto total_age = adults.reduce(0, [](const int& partial_sum, const std::pair<const std::string, int>& element) {
    return partial_sum + element.second;
});

/*
 prints the following:
 jake is 32 years old.
 david is 40 years old.
 */
adults.for_each([](const std::pair<const std::string, int>& element) {
    std::cout << element.first << " is " << element.second << " years old." << std::endl;
});
```

### lazy operations
Lazy maps are useful when chaining `map_to`, `filter`, and `reduce` over a large map. A regular `filtered().map_to().reduce()` style chain creates intermediate maps and iterates once per algorithm. Calling `.lazy()` stores the following operations and executes them only when a terminal operation is called, such as `get()` or `reduce()`. This can avoid unnecessary intermediate allocations and lets map_to/filter/reduce-style pipelines process key/value pairs in one pass. When a lazy `map_to` creates equivalent output keys, the first key/value pair encountered in sorted map order is kept, following `std::map::insert` semantics.

```c++
#include "map.h" // instead of <map>

const fcpp::map<std::string, int> ages({
    {"jake", 32},
    {"mary", 16},
    {"david", 40}
});

const auto ages_by_initial = ages
    // start a lazy pipeline from this point on
    .lazy()

    // this predicate is not evaluated yet
    .filter([](const std::pair<const std::string, int>& element) {
        return element.second >= 18;
    })

    // this transform is not evaluated yet
    .map_to<char, std::string>([](const std::pair<const std::string, int>& element) {
        return std::make_pair(element.first[0], std::to_string(element.second) + " years");
    })

    // terminal operation: all stored operations are executed here
    .get();

// ages_by_initial -> fcpp::map<char, std::string>({{'d', "40 years"}, {'j', "32 years"}})
// ages -> fcpp::map<std::string, int>({{"david", 40}, {"jake", 32}, {"mary", 16}})
```

```c++
const auto total_age = ages
    // start a lazy pipeline from this point on
    .lazy()

    // this predicate is not evaluated yet
    .filter([](const std::pair<const std::string, int>& element) {
        return element.second >= 18;
    })

    // terminal operation: all stored operations are executed here
    .reduce(0, [](const int& partial_sum, const std::pair<const std::string, int>& element) {
        return partial_sum + element.second;
    });

// total_age -> 72
```

### all_of, any_of, none_of
```c++
#include "map.h" // instead of <map>

const fcpp::map<std::string, int> ages({
    {"jake", 32},
    {"mary", 26},
    {"david", 40}
});

// returns true
ages.all_of([](const std::pair<const std::string, int>& element) {
    return element.second > 20;
});

// returns false
ages.all_of([](const std::pair<const std::string, int>& element) {
    return element.second < 35;
});

// returns true
ages.any_of([](const std::pair<const std::string, int>& element) {
    return element.second == 40;
});

// returns false
ages.any_of([](const std::pair<const std::string, int>& element) {
    return element.second > 50;
});

// returns true
ages.none_of([](const std::pair<const std::string, int>& element) {
    return element.second < 18;
});

// returns false
ages.none_of([](const std::pair<const std::string, int>& element) {
    return element.second == 26;
});
```

### keys, values, remove, insert
```c++
#include "map.h" // instead of <map>

fcpp::map<std::string, int> ages({
    {"jake", 32},
    {"mary", 26},
    {"david", 40}
});

// names -> fcpp::vector<std::string>({"david", "jake", "mary"})
const auto names = ages.keys();

// years -> fcpp::vector<int>({40, 32, 26})
const auto years = ages.values();

// ages -> fcpp::map<std::string, int>({{"david", 40}, {"jake", 32}})
ages.remove("mary");

// ages -> fcpp::map<std::string, int>({{"anna", 28}, {"david", 40}, {"jake", 32}}), mary has already been removed
ages.insert("anna", 28);

// without_jake -> fcpp::map<std::string, int>({{"anna", 28}, {"david", 40}})
const auto without_jake = ages.removing("jake");

// with_paul -> fcpp::map<std::string, int>({{"anna", 28}, {"david", 40}, {"jake", 32}, {"paul", 51}})
const auto with_paul = ages.inserting("paul", 51);
```
