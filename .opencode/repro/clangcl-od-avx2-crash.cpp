// clang-cl /Od + /arch:AVX2 accesses-violation repro (no EVE)
//
// Compiler Explorer, SELF-CONTAINED durable link (state embedded in the URL hash, never expires):
//   https://godbolt.org/#z:OYLghAFBqRAWIDGB7AJgUwKKoJYBdkAnAGhxAgCsQBGYgGwEMA7URAUgCYAhTr45AA54cyJgGdy6AB7pEAVzzoQAcgAMygJTExyOYURLlAeiMBqRIxYBaC6aMB5VKd52G%2BhAEEAagA0OphkQDMTF0MSsANxFGYVFTQnQBQmRTCCYUzC9MDTZVDxNc/LMAYWQAWwEcOnRCU0wpAToiGtSGBWQraVkFMOJTMThkAHcxU1UpYtUp6YBWDRBTODw8AQkTYDQAI2Q6PAA6ImAjAC8jCIAzJgBOQgBZAHYAcWRCk1N3tgBmABFzS2AbHRTBwOHtqHsAGx9c6MYCjTgcKyOUxWNyITy%2BDgIvoI%2BrdRSmPBwdDmNDoBHmYmIADW6FQe1eZnet2YcgYQPO7Lom0C1NSTHQERa0kqCTE81JFSqNS%2B3wszABthBYMhqSIwM%2BKs%2BWgChDhsqRTlR7hA3j8xEZ71M6CYDE21WcILx8gJRJJKAwCL2pi4yCJ5kIDAGXy4KPs/iSOCYeFGYrku1loMZloAKsTTJs5KA/grAXZkWUcGIUFLqqMGBmAJ6RdlyEliPCoEAgNyBytfYqmADqfX8X0wpiGxIS3cHgdWAXi6HZltQunt5JmXCxM1%2BAGUAJK3X5CxAEWoQAD6h7K1A4AA4nOgAI5yHARdk2vAaQeDUKmB90OuSsKmc7JMpJzoe8SQSYAi0UQhLSSNA5AMJxNkrUwTzKDgZghQ9EAqQ8BCcCAuSsURfzKINqQ0b00xJGDgEDQDcF/IZ8DgUwPGKYpMDXNdTC8Dd7AAGQ8FNeIAOUtCBxkmaYpjmUwowbacnGQc5TEjaMo2AKcxHjPBEwZPICn0pkURzaxbAcJwjDRDE/CtKx%2BwCIIwlGKIdgYWImDGCYpOk1JEEDAYckM2yTMVIEHH8SyTTNfx3jsz4BzjBMfn8CAUEIBI90CopgvlUywuREJ0Cxe5igYCIpBmM9YvsixpyYS1YtMW1hCFEK7FMYBeBcK0erihKwm0xNfKIDLn2TIK0yLUxC3SohRkyTAwGUUYUDkaNDzwQg6wgAgBEPTZ8DENh7i4JpwMQGdPmKRjPSuuc5AXYhz37F77m%2BF9vnQTMNPMgMgzgPpmCcItLTdP94zoJCMCsBalqvQqmAMBYEnZSUBDcIs4jAiCWj6wkhhSY9TwvJwxGA4IUXsxDFCsRjQktFABCQqMCA/WRDzA2nx0qFh%2Bk2uCY0p%2BKqxrL960bZtWwYdsrsPYgsWFhI8D0Jg9I8ThPijCw5AwZwrpwMpC2jQgoz2OAXryDWta/XWO0QBtcBeeLCitxGbZJO2GxNlgLfVjhNbdnWPauqWZcwF28jkMR1LZxAOfQDTZVMe6F2Qw83M2nBM0UY8oF3fdD2j450AgagIQ0CuQzsMxZSTomz0vCOPEUCoYnJK68ErAQbQYMoSTXfcGGAduBy9gXBxwDBC8H4fnBOnqF/eN5BSUEBD2bG70Gnogh/JPJ3ijmOGx34eNq74P1xn9ueH3iep%2BPwNh4gF8k4wTlBs%2BG%2BPHeTft8fkuH67zPt3Uk4gdIcAhPEF8CxUBuQYIeCAhAX4nWOt8Qo7xAGn07iAlAYDOCQMwSXF8uCGz4KasgaQBghBz1DErFWyc4GHirqg9BfMT5b2weSCBi82H/2fo6SBi90iUMSHgGhU5laEA8rAvA8DmFvVYYQ4BJIeGEP4fgshC9hFSCoWI46tD0CSOkYw%2BRaDb6CBqG5dUSjOGgNIdw/hJDwGQO0bo8RdCpEMNkUwz%2Bc8zHf1MBYwM%2B5eFAM4Zohe6juFCIoTo0R7jDH0JkXI3xLDzHd2CdYq%2ByieGpBfhAiJVpXHxP0RIpJJjUkKP3jBRQe46QLAHuwrxKSv4sM/k3Mee404ZxNtnLeCCIAkUrOnYCQYK6mDOjgC6dBDyoH8AsX%2BhCOy7njp1YWpTl5CmbJM6ZHYV4b0nu3YoKdqjyxes7W%2BOz2SzI4Oon4yd0DvySl/d4VyZlzIgDY8%2BdjnFQNMAsw5f9d7LPZmBfsiDkE8CqQE7YOwOqGIgCzWSxDRANnISI6hpSPEeTUTkJcOA2CrlMGAMASdVB7FUKYl2Cj2mWzyEikiUZ1EoNvkTNCEInARA%2BPclC7LC6GJwqgCA9wKV9AhKK0wMwJUABYKU5FpQEtl6EnCAT1r8Xl6FMLYVwhACIfQNUYVCHgaggqICalUDqQ8xRbgAAVDyPBTIeewABFeVoY3goyBARIiowfC3FuNNUirD64kwmSkOuhs%2BUXQbLhPluEG6DJ1HAHAarkKRs1dITagQ8DnAbqasofRqButYSssC8Qmh9EIMmquDtmx9zKIgJmEB8GEArQIttZc3V8ybCAetjbKzNogVWnAOIIHJsLeXEMiiJYtnStLDsbybm9nsq2Upi65n6NbS8N6fR13FS4MO1Bfiq5vEQqLb8Q8aIJzcnvAJTReaBEQKmiA97gAaFXUuSlq49jDzwOJfJoYX2iDfR%2Brg1BCXfB/Qii1U7b6qRzYOjgiUdI/E4DMOgqBCXFHqiCQGQQu3YtSCzd9QRYPq2hZoegKgZiUfgEgcolRqgkDIKlBj0pCBIH%2BICEEZdiDnCqJBCQEAugukMOoLQ/wkBdW4PwIQIhxAqENCiKyppMTKG0LofQSgi1UeUDRiuumOCaC0EKQg0dRAgGlUAA%3D%3D%3D
//   = clang-cl 22.1.6, flags "-Od -arch:AVX2", "Execute the code" checked (self-contained; generated
//     by godbolt's own serialiseState and round-trip-verified through godbolt's own deserialiseState).
//     BROWSER-CONFIRMED today: Program returned: 3221225477 (= 0xC0000005 access violation).
//   Manual fallback (never expires): compiler=clang-cl 22.1.6 (or 23.1.3), args=-Od -arch:AVX2,
//   enable "Execute the code". Both crash; -O2 prints result=2.
//
// The bug: clang-cl /Od miscompiles a by-value std::array< W, 2 > where W wraps a real
// double[2] SIMD vector (__m128d equivalent) whose value comes from a live register
// produced by _mm256_cmp_pd (all-ones mask). The program dies with ACCESS VIOLATION
// (0xC0000005) instead of printing result=2.
//
//   - clang-cl /Od /arch:AVX2   -> access violation 0xC0000005 (crash)
//   - clang-cl /O2 /arch:AVX2   -> result=2 (correct)
//   - clang-cl /Od sse2|avx512  -> clean
//   - native clang / g++        -> result=2 (correct)
//
// This mirrors EVE's count_true(top_bits{logical<wide<double,8>>}) Debug /Od crash, and is
// the fully de-EVE'd essence: real comparison register -> two __m128d slices -> byte-wise
// copy into vec_reg-wrapping structs -> by-value std::array<_,2> return.
#include <immintrin.h>
#include <cstdio>
#include <cstring>
#include <array>

using vec_reg = double __attribute__((vector_size(16))); // == __m128d

template<typename Storage> struct wide_storage {           // eve::_::wide_storage
  using storage_type = Storage;
  wide_storage() = default;
  wide_storage(storage_type const& r) : data_(r) {}
  storage_type const& storage() const& noexcept { return data_; }
  storage_type&       storage() &       noexcept { return data_; }
  storage_type        storage() &&      noexcept { return data_; }
  operator storage_type const& () const& noexcept { return data_; }
  operator storage_type&       () &       noexcept { return data_; }
  operator storage_type        () &&      noexcept { return data_; }
 protected: Storage data_;
};

struct __attribute__((may_alias)) logical_d2 : wide_storage<vec_reg> { // eve::logical<eve::wide<double,2>>
  logical_d2() = default;
  logical_d2(storage_type const& r) : wide_storage<vec_reg>(r) {}
  bool get(int i) const noexcept { return storage()[i] != 0.0; }
};

int main() {
  __m256d v  = _mm256_set_pd(7.0, 6.0, 5.0, 4.0);
  __m256d m  = _mm256_cmp_pd(v, _mm256_set1_pd(3.0), _CMP_GT_OQ); // real all-ones XMM mask
  __m128d lo = _mm256_castpd256_pd128(m), hi = _mm256_extractf128_pd(m, 1);
  vec_reg rlo, rhi; std::memcpy(&rlo, &lo, 16); std::memcpy(&rhi, &hi, 16);
  std::array<logical_d2, 2> arr{ logical_d2{rlo}, logical_d2{rhi} }; // by-value aggregate
  long acc = (long)arr[0].get(0) + (long)arr[1].get(0);
  printf("result=%ld\n", acc); return (int)acc;
}
