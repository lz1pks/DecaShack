// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Rate-1/3 parallel concatenated (turbo) code, 8-state RSC (13,15 octal), S-random interleaver,
// circular-buffer rate matching for incremental-redundancy HARQ. See docs/STORK_SPEC.md
#pragma once
#include <cstdint>
#include <vector>
namespace deca {
struct Xorshift32 { uint32_t s; explicit Xorshift32(uint32_t seed):s(seed?seed:1u){}
  uint32_t next(){ s^=s<<13; s^=s>>17; s^=s<<5; return s; } };
uint32_t crc24(const uint8_t* d, size_t n);
uint32_t crc32(const uint8_t* d, size_t n);
class Turbo {
public:
  explicit Turbo(int K);
  int K() const { return K_; }
  int motherLen() const { return 3*K_+12; }
  // bits (0/1) -> E rate-matched bits for redundancy version rv
  void encode(const std::vector<uint8_t>& bits, int rv, int E, std::vector<uint8_t>& out) const;
  // add received LLRs (positive = 1) into the accumulated circular buffer
  void accumulate(std::vector<float>& soft, const std::vector<float>& llr, int rv) const;
  // decode; check(bits) is the CRC test. Returns true if the test passed.
  bool decode(const std::vector<float>& soft, std::vector<uint8_t>& bits, int maxIter,
              bool (*check)(const std::vector<uint8_t>&, void*), void* ctx, int* itersUsed=nullptr) const;
  static const Turbo& get(int K);   // cached, thread-safe
private:
  int K_; std::vector<int> pi_; std::vector<int> cb_; // cb_[i] = mother-code index at circular position i
  int start(int rv) const;
  void siso(const int16_t* Lu, const int16_t* Lp, const int16_t* tail, int16_t* ext, std::vector<int16_t>& mem) const;
};
}
