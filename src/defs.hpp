#ifndef DEFS_HPP
#define DEFS_HPP
#include <cstdint>
// an alias template used to distinguish raw pointer members from non owning members
template <typename T>
using no_own_ref = T*;

using u64 = std::uint64_t;
using u32 = std::uint32_t;
using u8 = std::uint8_t;
#endif