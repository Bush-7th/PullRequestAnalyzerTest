#pragma once

#include <bit>
#include <cstdint>
#include <cstring>
#include <istream>
include <ostream>
#include <stdexcept>

/// Packs an unsigned integer into a variable-length byte sequence (7 data bits
/// per byte) with the MSB (bit 7) acting as a continuation flag.
class ShortenUInt {
  // Current number of bytes used in the packed representation.
  uint8_t size_;

  // Packed representation: for each byte, bit 7 is the continuation flag and
  // the lower 7 bits carry payload bits.
  uint8_t data_[(8 * sizeof(uint64_t) + 6) / 7];

public:
  /// Number of bytes in the packed representation.
  uint8_t size() const noexcept { return size_; }

  /// Pointer to the first packed byte.
  uint8_t const *data() const noexcept { return &data_[0]; }

  /// Resets the object memory to zero (clears size_ and payload bytes).
  void reset() noexcept { std::memset(this, 0, sizeof(*this)); }

  /// Encodes `val` into the packed representation.
  ///
  /// Uses 7 payload bits per byte and sets the MSB in each byte except the
  /// last.
  void set(uint64_t val) noexcept {
    reset();
    size_ = (std::bit_width(val) + 6) / 7;
    if (!size_) [[unlikely]] {
      size_ = 1;
      return;
    }
    for (size_t i = size_ - 1; ~i; --i) {
      data_[i] = uint8_t{0b1000'0000} | static_cast<uint8_t>(val);
      val >>= 7;
    }
    data_[size_ - 1] &= 0b0111'1111;
  }

  /// Decodes and returns the stored unsigned integer value.
  uint64_t get() const noexcept {
    uint64_t res = 0;
    for (size_t i = 0; i < size_; ++i)
      res = (res << 7) | static_cast<uint64_t>(data_[i] & 0b0111'1111);
    return res;
  }

  /// Equality comparison based on the full object representation.
  bool operator==(ShortenUInt const &n) const noexcept {
    return !std::memcmp(this, &n, sizeof(*this));
  }

  /// Constructs a ShortenUInt initialized to zero.
  ShortenUInt() { set(0); }

  /// Constructs a ShortenUInt initialized to `val`.
  ShortenUInt(uint64_t val) { set(val); }

  /// Writes the packed representation to the stream (raw bytes).
  friend std::ostream &operator<<(std::ostream &o, ShortenUInt const &n) {
    o.write((char const *)n.data_, n.size_);
    return o;
  }

  /// Reads a packed representation from the stream (raw bytes) and updates the
  /// object.
  ///
  /// Stops after reading the first byte with the continuation bit (MSB)
  /// cleared. Throws on EOF or if more bytes are read than fit the internal
  /// buffer.
  friend std::istream &operator>>(std::istream &in, ShortenUInt &n) {
    uint8_t t;
    size_t i = 0;
    do {
      t = in.get();

      if (in.eof()) [[unlikely]]
        throw std::runtime_error{"Incorrect input"};
      if (i >= sizeof(n.data_)) [[unlikely]]
        throw std::range_error{"Incorrect input: out of range"};

      n.data_[i++] = t;
    } while (t & 0b1000'0000);
    n.size_ = static_cast<uint8_t>(i);
    return in;
  }
};

class ShortenInt {
  ShortenUInt sh_{};

public:
  uint8_t size() const noexcept { return sh_.size(); }
  uint8_t const *data() const noexcept { return sh_.data(); }

  void reset() noexcept { sh_.reset(); }
  void set(int64_t val) {
    static_assert(std::bit_cast<uint64_t>(-1ll) == UINT64_MAX);
    static_assert(std::bit_cast<uint64_t>(INT64_MIN) == (1ull << 63));
    static_assert(std::bit_cast<uint64_t>(1ll) == 1ull);
    static_assert(std::bit_cast<uint64_t>(INT64_MAX) == (1ull << 63) - 1);

    uint64_t uval = std::bit_cast<uint64_t>(val);
    uval = ((val < 0 ? ~uval : uval) << 1) | (uval >> 63);
    sh_.set(uval);
  }
  int64_t get() const noexcept {
    uint64_t uval = sh_.get();
    uval = (uval & 1ull) ? ~(uval >> 1) : (uval >> 1);
    return std::bit_cast<int64_t>(uval);
  }

  bool operator==(ShortenInt const &n) const noexcept { return sh_ == n.sh_; }
  ShortenInt() = default;
  ShortenInt(int64_t val) { set(val); }

  friend std::ostream &operator<<(std::ostream &out, ShortenInt const &si) {
    return out << si.sh_;
  }
  friend std::istream &operator>>(std::istream &in, ShortenInt &si) {
    return in >> si.sh_;
  }
};