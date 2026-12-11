/**
 * @file tests/unit/platform/test_virtualhid_text.cpp
 * @brief Tests for UTF-8 code point splitting and paced text helpers.
 */

// test includes
#include "../../tests_common.h"

// standard includes
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

// local includes
#include "src/platform/virtualhid_text.h"

using namespace std::chrono_literals;
using namespace std::literals;

/**
 * @brief ASCII and multi-byte code points are split at their UTF-8 boundaries.
 */
TEST(VirtualHidTextTest, SplitsAsciiAndMultibyteCodePoints) {
  const auto code_points = platf::virtualhid::split_utf8_code_points("a你，😀"sv);

  ASSERT_EQ(code_points.size(), 4U);
  EXPECT_EQ(code_points[0], "a"sv);
  EXPECT_EQ(code_points[1], "你"sv);
  EXPECT_EQ(code_points[2], "，"sv);
  EXPECT_EQ(code_points[3], "😀"sv);
}

/**
 * @brief Invalid and truncated byte sequences are preserved as single-byte views.
 */
TEST(VirtualHidTextTest, PreservesInvalidAndTruncatedBytes) {
  const std::string invalid {"\x80\xE4\xBD", 3};
  const auto code_points = platf::virtualhid::split_utf8_code_points(invalid);

  ASSERT_EQ(code_points.size(), 3U);
  const std::string_view first {invalid.data(), 1};
  const std::string_view second {invalid.data() + 1, 1};
  const std::string_view third {invalid.data() + 2, 1};
  EXPECT_EQ(code_points[0], first);
  EXPECT_EQ(code_points[1], second);
  EXPECT_EQ(code_points[2], third);
}

/**
 * @brief Splitting preserves the original byte sequence.
 */
TEST(VirtualHidTextTest, PreservesInputBytes) {
  const auto text = "ASCII 你好，🌙"sv;
  const auto code_points = platf::virtualhid::split_utf8_code_points(text);

  std::string joined;
  for (const auto code_point : code_points) {
    joined.append(code_point);
  }

  EXPECT_EQ(joined, text);
}

/**
 * @brief Paced typing calls the callback once per code point in input order.
 */
TEST(VirtualHidTextTest, TypesEveryCodePointInOrder) {
  std::vector<std::string> typed;
  platf::virtualhid::type_text_paced(
    "a你b"sv,
    [&typed](std::string_view code_point) {
      typed.emplace_back(code_point);
    },
    0ms
  );

  EXPECT_EQ(typed, (std::vector<std::string> {"a", "你", "b"}));
}

/**
 * @brief Empty text does not invoke the callback.
 */
TEST(VirtualHidTextTest, EmptyTextDoesNotType) {
  int calls = 0;
  platf::virtualhid::type_text_paced(
    ""sv,
    [&calls](std::string_view) {
      ++calls;
    },
    0ms
  );

  EXPECT_EQ(calls, 0);
}
