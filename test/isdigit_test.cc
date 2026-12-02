// Every byte 0x80-0xFF at every digit position of a valid string is refused,
// whatever the signedness of char. Checks use CHECK, not assert (NDEBUG-proof).
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

#include "datetime.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { ++failures; \
	std::fprintf(stderr, "FAILED %s:%d: %s [%s @%zu byte 0x%02x]\n", __FILE__, __LINE__, #cond, base.c_str(), pos, b); } } while (0)

template <typename F>
static bool throws(F f) {
	try { f(); } catch (const DatetimeError&) { return true; }
	return false;
}

// Positions of '0'-'9' in `base`, each replaced by every byte 0x80-0xFF.
template <typename Check>
static void each_digit_byte(const std::string& base, Check check) {
	for (size_t pos = 0; pos < base.size(); ++pos) {
		if (base[pos] < '0' || base[pos] > '9') { continue; }
		for (unsigned b = 0x80; b <= 0xFF; ++b) {
			auto s = base;
			s[pos] = static_cast<char>(b);
			check(base, pos, b, s);
		}
	}
}

int main() {
	using namespace Datetime;
	size_t checked = 0;

	for (const char* t : {"12:34", "12:34:56", "12:34:56+07:08", "12:34:56-07:08", "12:34:56.789", "12:34:56.789+07:08", "12:34:56.7"}) {
		if (!isTime(t)) { std::fprintf(stderr, "base %s not a time\n", t); return 1; }
		each_digit_byte(t, [&](const std::string& base, size_t pos, unsigned b, const std::string& s) {
			++checked;
			CHECK(!isTime(s));
			CHECK(throws([&] { TimeParser(s); }));
		});
	}

	for (const char* t : {"+12:34", "-12:34:56", "+12:34:56.789"}) {
		if (!isTimedelta(t)) { std::fprintf(stderr, "base %s not a timedelta\n", t); return 1; }
		each_digit_byte(t, [&](const std::string& base, size_t pos, unsigned b, const std::string& s) {
			++checked;
			CHECK(!isTimedelta(s));
			CHECK(throws([&] { TimedeltaParser(s); }));
		});
	}

	for (const char* t : {"2021-03-04", "2021-03-04T12:34:56", "2021-03-04 12:34:56.789", "2021-03-04T12:34:56.789+07:08", "2021-03-04||+1d", "2021-03-04||+12d"}) {
		const bool math = std::string_view(t).find("||") != std::string_view::npos;
		if (math ? throws([&] { DatetimeParser(std::string_view(t)); }) : Iso8601Parser(std::string_view(t)) != Format::VALID) {
			std::fprintf(stderr, "base %s not valid\n", t); return 1;
		}
		each_digit_byte(t, [&](const std::string& base, size_t pos, unsigned b, const std::string& s) {
			++checked;
			CHECK(Iso8601Parser(std::string_view(s)) != Format::VALID);
			CHECK(throws([&] { DatetimeParser(std::string_view(s)); }));
		});
	}

	if (failures != 0) { std::fprintf(stderr, "%d failures\n", failures); return 1; }
	std::printf("datetime isdigit OK: %zu byte-substituted strings refused\n", checked);
	return 0;
}
