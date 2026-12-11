/**
 * @file src/platform/virtualhid_text.h
 * @brief UTF-8 code point splitting and pacing helpers for Linux text injection.
 */
#pragma once

// standard includes
#include <chrono>
#include <cstddef>
#include <functional>
#include <string_view>
#include <thread>
#include <vector>

namespace platf::virtualhid {
  /**
   * @brief Split UTF-8 text into code point views.
   *
   * Invalid or truncated byte sequences are returned as single-byte views so callers can still forward every byte
   * without reading past the end of the input.
   *
   * @param text UTF-8 text to split.
   * @return Views into @p text, one per code point, in input order.
   */
  inline std::vector<std::string_view> split_utf8_code_points(std::string_view text) {
    std::vector<std::string_view> code_points;
    code_points.reserve(text.size());

    for (std::size_t offset = 0; offset < text.size();) {
      const auto lead = static_cast<unsigned char>(text[offset]);
      std::size_t length = 1;
      if ((lead & 0x80U) == 0x00U) {
        length = 1;
      } else if ((lead & 0xE0U) == 0xC0U) {
        length = 2;
      } else if ((lead & 0xF0U) == 0xE0U) {
        length = 3;
      } else if ((lead & 0xF8U) == 0xF0U) {
        length = 4;
      }

      if (offset + length > text.size()) {
        length = 1;
      }

      code_points.emplace_back(text.substr(offset, length));
      offset += length;
    }

    return code_points;
  }

  /**
   * @brief Type UTF-8 text one code point at a time with a delay between code points.
   *
   * The delay gives the host input method time to finish the previous Unicode input sequence before the next one
   * starts.
   *
   * @param text UTF-8 text to type.
   * @param type_code_point Callback that submits one code point.
   * @param delay Delay between consecutive code points.
   */
  inline void type_text_paced(
    std::string_view text,
    const std::function<void(std::string_view)> &type_code_point,
    std::chrono::milliseconds delay
  ) {
    const auto code_points = split_utf8_code_points(text);
    for (std::size_t index = 0; index < code_points.size(); ++index) {
      type_code_point(code_points[index]);
      if (index + 1 < code_points.size() && delay > std::chrono::milliseconds::zero()) {
        std::this_thread::sleep_for(delay);
      }
    }
  }
}  // namespace platf::virtualhid
