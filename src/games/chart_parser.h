#pragma once
#include "kernel/base/base.h"
namespace hrk::chart_json {
inline void check(bool valid) { require(valid, Error::ChartParseError); }

// Fixed-depth grammar. All permitted keys and string values are ASCII,
// including their JSON Unicode escape spellings.
class Parser {
protected:
  explicit Parser(const std::string &s) : text(s) {}
  const std::string &text;
  size_t pos = 0;
  char peek() const { return pos < text.size() ? text[pos] : '\0'; }
  char read() {
    check(pos < text.size());
    return text[pos++];
  }
  void space() {
    while (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r')
      ++pos;
  }
  bool take(char c) {
    space();
    if (peek() != c)
      return false;
    ++pos;
    return true;
  }
  void expect(char c) { check(take(c)); }
  std::string token(size_t limit = 11) {
    expect('"');
    std::string value;
    while (peek() != '"') {
      unsigned code = static_cast<unsigned char>(read());
      if (code == '\\') {
        check(read() == 'u');
        code = 0;
        for (int i = 0; i < 4; ++i) {
          char c = read();
          code *= 16;
          if (c >= '0' && c <= '9')
            code += c - '0';
          else if (c >= 'a' && c <= 'f')
            code += c - 'a' + 10;
          else if (c >= 'A' && c <= 'F')
            code += c - 'A' + 10;
          else
            check(false);
        }
      }
      check(code >= 32 && code < 128 && value.size() < limit);
      value.push_back(static_cast<char>(code));
    }
    ++pos;
    return value;
  }
  TimeNs number() {
    space();
    bool negative = peek() == '-';
    if (negative)
      ++pos;
    if (peek() == '0') {
      ++pos;
      return 0;
    }
    check(!negative && peek() >= '1' && peek() <= '9');
    TimeNs n = 0;
    while (peek() >= '0' && peek() <= '9') {
      n = n * 10 + (read() - '0');
      check(n <= maxTime / ms);
    }
    return n;
  }
  template <class F> void object(F field, unsigned required) {
    expect('{');
    unsigned seen = 0;
    do {
      auto key = token();
      expect(':');
      unsigned bit = field(key);
      check(bit && !(seen & bit));
      seen |= bit;
    } while (take(','));
    expect('}');
    check((seen & required) == required);
  }
};
} // namespace hrk::chart_json
