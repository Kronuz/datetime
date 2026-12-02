// Force-included (-include) into the datetime sources of datetime_isdigit_poison_test:
// a cctype classifier called with a value outside 0..255 aborts.
#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <locale>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <vector>
namespace std {
inline int poison_isdigit(int c) { if (c < 0 || c > 255) { std::fprintf(stderr, "POISON isdigit(%d)\n", c); std::abort(); } return ::isdigit(c); }
inline int poison_isspace(int c) { if (c < 0 || c > 255) { std::fprintf(stderr, "POISON isspace(%d)\n", c); std::abort(); } return ::isspace(c); }
}
#define isdigit poison_isdigit
#define isspace poison_isspace
