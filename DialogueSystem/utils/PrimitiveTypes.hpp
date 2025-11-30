#pragma once

#include <cstdint>
#include <cstddef>
#include <stdfloat> // <-- msvc decided not to implement this :(

// unsigned integers
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// signed integers
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

// floating point
//using f16 = std::float16_t;
//using f32 = std::float32_t;
//using f64 = std::float64_t;
//using f128 = std::float128_t;
using f32 = float;
using f64 = double;

// size
using size_t = std::size_t;

