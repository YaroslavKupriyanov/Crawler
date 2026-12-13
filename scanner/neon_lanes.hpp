#pragma once

#include <arm_neon.h>
#include <cstddef>
#include <cstdint>

// One nibble per byte lane: bit 4*lane is set where the NEON comparison matched.
inline uint64_t neon_match_mask(uint8x16_t cmp) {
    return vget_lane_u64(vreinterpret_u64_u8(vshrn_n_u16(vreinterpretq_u16_u8(cmp), 4)), 0);
}

// Returns the lowest matched lane and clears it from the mask.
inline size_t pop_match_lane(uint64_t& mask) {
    size_t lane = static_cast<size_t>(__builtin_ctzll(mask) >> 2);
    mask &= ~(0xFULL << (lane << 2));

    return lane;
}
