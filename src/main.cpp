#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "sis/shorten_int_serialization.hpp"

#include <initializer_list>
#include <sstream>
bool is(uint8_t const *data, std::initializer_list<uint8_t> correct) {
  return !std::memcmp(data, correct.begin(), correct.size());
}

TEST_SUITE("shorten uint") {
  TEST_CASE("zero") {
    ShortenUInt n{0};
    CHECK(n.get() == 0);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 0);
  }
  TEST_CASE("1 byte") {
    ShortenUInt n{1};
    CHECK(n.get() == 1);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 1);
    n.set(7);
    CHECK(n.get() == 7);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 7);
    n.set(127);
    CHECK(n.get() == 127);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 127);
  }
  TEST_CASE("short") {
    ShortenUInt n{128};
    CHECK(n.get() == 128);
    CHECK(n.size() == 2);
    CHECK(is(n.data(), {0b1000'0001, 0}));
    n.set(129);
    CHECK(n.get() == 129);
    CHECK(n.size() == 2);
    CHECK(is(n.data(), {0b1000'0001, 1}));
    n.set(0b1111111'1111111);
    CHECK(n.get() == 0b1111111'1111111);
    CHECK(n.size() == 2);
    CHECK(is(n.data(), {0b1111'1111, 0b0111'1111}));
    n.set(0b1'1111111'1111111);
    CHECK(n.get() == 0b1'1111111'1111111);
    CHECK(n.size() == 3);
    CHECK(is(n.data(), {0b1000'0001, 0b1111'1111, 0b0111'1111}));
    n.set(0b1111111'1111111'1111111);
    CHECK(n.get() == 0b1111111'1111111'1111111);
    CHECK(n.size() == 3);
    CHECK(is(n.data(), {0b1111'1111, 0b1111'1111, 0b0111'1111}));
  }
  TEST_CASE("long") {
    ShortenUInt n{UINT64_MAX};
    CHECK(n.get() == UINT64_MAX);
    CHECK(n.size() == 10);
    CHECK(is(n.data(), {0b1000'0001, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                        0xFF, 0b0111'1111}));
  }
  TEST_CASE("io") {
    std::stringstream ss;
    ss << ShortenUInt{0};
    ss << ShortenUInt{1};
    ss << ShortenUInt{128};
    ss << ShortenUInt{UINT64_MAX};

    ShortenUInt n;
    CHECK_NOTHROW(ss >> n);
    CHECK(n.get() == 0);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 0);
    CHECK_NOTHROW(ss >> n);
    CHECK(n.get() == 1);
    CHECK(n.size() == 1);
    CHECK(n.data()[0] == 1);
    CHECK_NOTHROW(ss >> n);
    CHECK(n.get() == 128);
    CHECK(n.size() == 2);
    CHECK(is(n.data(), {0b1000'0001, 0}));
    CHECK_NOTHROW(ss >> n);
    CHECK(n.get() == UINT64_MAX);
    CHECK(n.size() == 10);
    CHECK(is(n.data(), {0b1000'0001, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                        0xFF, 0b0111'1111}));
  }
}

TEST_SUITE("shorten int") {
  TEST_CASE("zero") {
    ShortenInt si{0};
    CHECK(si.get() == 0);
    CHECK(si.size() == 1);
    CHECK(si.data()[0] == 0);
  }
  TEST_CASE("short") {
    ShortenInt si;
    si.set(12);
    CHECK(si.get() == 12);
    CHECK(si.size() == 1);
    CHECK(si.data()[0] == 24);
    si.set(-12);
    CHECK(si.get() == -12);
    CHECK(si.size() == 1);
    CHECK(si.data()[0] == 23);
    si.set(63);
    CHECK(si.get() == 63);
    CHECK(si.size() == 1);
    CHECK(si.data()[0] == 126);
    si.set(-64);
    CHECK(si.get() == -64);
    CHECK(si.size() == 1);
    CHECK(si.data()[0] == 127);

    si.set(64);
    CHECK(si.get() == 64);
    CHECK(si.size() == 2);
    CHECK(is(si.data(), {0b1000'0001, 0}));
    si.set(-65);
    CHECK(si.get() == -65);
    CHECK(si.size() == 2);
    CHECK(is(si.data(), {0b1000'0001, 1}));
    si.set(8191);
    CHECK(si.get() == 8191);
    CHECK(si.size() == 2);
    CHECK(is(si.data(), {0xFF, 0b0111'1110}));
    si.set(-8192);
    CHECK(si.get() == -8192);
    CHECK(si.size() == 2);
    CHECK(is(si.data(), {0xFF, 0b0111'1111}));
  }
  TEST_CASE("long") {
    ShortenInt si;
    si.set(INT64_MIN);
    CHECK(si.get() == INT64_MIN);
    CHECK(si.size() == 10);
    CHECK(is(si.data(), {0b1000'0001, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                         0xFF, 0b0111'1111}));
    si.set(INT64_MAX);
    CHECK(si.get() == INT64_MAX);
    CHECK(si.size() == 10);
    CHECK(is(si.data(), {0b1000'0001, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                         0xFF, 0b0111'1110}));
  }
  TEST_CASE("io") {
    ShortenInt si[6]{INT64_MIN, -134, -1, 1, 19'096'112, INT64_MAX};
    std::stringstream ss;
    for (auto &i : si)
      ss << i;

    ShortenInt o_si[6];
    for (auto &o : o_si)
      ss >> o;

    CHECK(o_si[0] == INT64_MIN);
    CHECK(o_si[1] == -134);
    CHECK(o_si[2] == -1);
    CHECK(o_si[3] == 1);
    CHECK(o_si[4] == 19'096'112);
    CHECK(o_si[5] == INT64_MAX);
  }
}

#include <chrono>
#include <execution>
#include <format>
#include <random>
#include <vector>
constexpr size_t benchmark_iter_num = 256 * 1024 * 1024;
TEST_CASE("benchmark" * doctest::skip{true}) {
  MESSAGE("Starting benchmark...");

  auto seed = std::random_device{}();
  std::ranlux48 rng{seed};
  MESSAGE(std::format("Generating data (seed: {})...", seed));

  std::vector<uint64_t> data(benchmark_iter_num);
  std::generate(data.begin(), data.end(), rng);
  MESSAGE("Generation done. Running benchmark...");

  std::vector<ShortenUInt> inter(benchmark_iter_num);
  auto beg = std::chrono::high_resolution_clock::now();
  for (size_t i = 0; i < benchmark_iter_num; ++i)
    inter[i].set(data[i]);
  auto end = std::chrono::high_resolution_clock::now();
  MESSAGE(std::format("Values set in {}", end - beg));

  std::vector<uint64_t> out(benchmark_iter_num);
  beg = std::chrono::high_resolution_clock::now();
  for (size_t i = 0; i < benchmark_iter_num; ++i)
    out[i] = inter[i].get();
  end = std::chrono::high_resolution_clock::now();
  MESSAGE(std::format("Values got in {}", end - beg));

  MESSAGE("Checking correctness...");
  CHECK(!std::memcmp(data.data(), out.data(), data.size() * sizeof(uint64_t)));
}
TEST_CASE("benchmark signed" * doctest::skip{true}) {
  MESSAGE("Starting benchmark(signed)...");

  auto seed = std::random_device{}();
  std::ranlux48 rng{seed};
  MESSAGE(std::format("Generating data (seed: {})...", seed));

  std::vector<int64_t> data(benchmark_iter_num);
  std::generate(std::execution::seq, data.begin(), data.end(),
                [&]() -> int64_t { return std::bit_cast<int64_t>(rng()); });
  MESSAGE("Generation done. Running benchmark...");

  std::vector<ShortenUInt> inter(benchmark_iter_num);
  auto beg = std::chrono::high_resolution_clock::now();
  for (size_t i = 0; i < benchmark_iter_num; ++i)
    inter[i].set(data[i]);
  auto end = std::chrono::high_resolution_clock::now();
  MESSAGE(std::format("Values set in {}", end - beg));

  std::vector<int64_t> out(benchmark_iter_num);
  beg = std::chrono::high_resolution_clock::now();
  for (size_t i = 0; i < benchmark_iter_num; ++i)
    out[i] = inter[i].get();
  end = std::chrono::high_resolution_clock::now();
  MESSAGE(std::format("Values got in {}", end - beg));

  MESSAGE("Checking correctness...");
  CHECK(!std::memcmp(data.data(), out.data(), data.size() * sizeof(int64_t)));
}