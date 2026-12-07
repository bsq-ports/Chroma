#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace Chroma {
enum struct LerpType { RGB, HSV };

static LerpType LerpTypeFromString(std::string_view str) {
  std::string converted(str);
  std::transform(converted.begin(), converted.end(), converted.begin(),
                 [](unsigned char c) { return std::tolower(c); });

  if (converted == "hsv") return LerpType::HSV;

  return LerpType::RGB;
}
} // namespace Chroma