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
#include <cstddef>
#include <functional>
#include <string>
#include <utility>

struct child
{
    child()
    : age(0)
    {
    }
    
    child(int initial_age)
    : age(initial_age)
    {
    }
    
    int age;
    
    bool operator< (const child& other) const {
        return age < other.age;
    }
};

struct person
{
    person()
    : age(0), name("")
    {
    }
    
    person(int initial_age, std::string initial_name)
    : age(initial_age), name(std::move(initial_name))
    {
    }
    
    int age;
    std::string name;
    
    std::size_t hash() const {
        std::size_t h1 = std::hash<std::string>{}(name);
        std::size_t h2 = std::hash<int>{}(age);
        return h1 ^ (h2 << 1);
    }
    
    bool operator == (const person& other) const {
        return age == other.age && name == other.name;
    }
    
    bool operator< (const person& other) const {
        return hash() < other.hash();
    }
};

struct person_comparator {
    bool operator() (const person& a, const person& b) const {
        return a < b;
    }
};

// A type that counts how many times it is copy- vs move-constructed, used to verify
// that non-mutating operations move their internal containers instead of copying them.
// The counters are function-local statics so the type stays header-only across all
// test translation units (no separate .cc and no C++17 inline-variable requirement).
struct counted
{
    static int& copy_count() { static int count = 0; return count; }
    static int& move_count() { static int count = 0; return count; }
    static void reset() { copy_count() = 0; move_count() = 0; }

    counted() : value(0) {}
    counted(int initial_value) : value(initial_value) {}

    counted(const counted& other) : value(other.value) { ++copy_count(); }
    counted(counted&& other) noexcept : value(other.value) { ++move_count(); }

    counted& operator=(const counted& other) { value = other.value; return *this; }
    counted& operator=(counted&& other) noexcept { value = other.value; return *this; }

    int value;

    bool operator==(const counted& other) const { return value == other.value; }
    bool operator<(const counted& other) const { return value < other.value; }
};
