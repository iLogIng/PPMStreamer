#pragma once

#include <cstdint>
namespace pnmstream
{

class Rng
{
public:
    explicit Rng(uint64_t seed) noexcept
        : state_(seed) {}

    uint64_t next_u64() noexcept {
        state_ += 0x9e3779b97f4a7c15ULL;
        uint64_t z = state_;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    double uniform() noexcept {
        return (next_u64() >> 11) * 0x1.0p-53;  // [0, 1)
    }

    double uniform(double lo, double hi) noexcept {
        return lo + (hi - lo) * uniform();
    }

private:
    uint64_t state_;

}; // class Rng

inline uint64_t splitmix64(uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline uint64_t pixel_seed(uint64_t base_seed,
                           uint32_t x,
                           uint32_t y) noexcept {
    uint64_t h = base_seed
               ^ (uint64_t(x) << 32)
               ^ uint64_t(y);
    return splitmix64(h);
}

}; // namespace pnmstream
