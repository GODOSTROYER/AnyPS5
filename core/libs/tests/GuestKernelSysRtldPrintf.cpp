#include "prx/libkernel_sys/include/Api.hpp"
#include "prx/libkernel/include/Api.hpp"
#include "prx/libc/include/Api.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

void Require(bool condition, const char* what) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", what);
    std::abort();
}

template<typename TCall> std::string Capture(TCall call) {
    int pipe[2] = {-1, -1};
    Require(pipe_nid_postfix(pipe) == 0, "pipe");
    const int saved = dup_nid_postfix(1);
    Require(saved >= 0, "dup of descriptor 1");
    Require(dup2_nid_postfix(pipe[1], 1) == 1, "dup2 onto descriptor 1");
    Require(close_nid_postfix(pipe[1]) == 0, "close of the pipe writer");
    bool threw = false;
    try {
        Require(call() == 0, "rtld_printf result");
    } catch (...) {
        threw = true;
    }
    Require(dup2_nid_postfix(saved, 1) == 1, "restore of descriptor 1");
    Require(close_nid_postfix(saved) == 0, "close of the saved descriptor");
    std::string output;
    char buffer[256];
    for (std::int64_t count; (count = read_nid_postfix(pipe[0], buffer, sizeof(buffer))) > 0;) output.append(buffer, static_cast<std::size_t>(count));
    Require(close_nid_postfix(pipe[0]) == 0, "close of the pipe reader");
    if (threw) return "<threw>";
    return output;
}

#define EXPECT(expected, ...) Require(Capture([&] { return rtld_printf_nid_postfix(__VA_ARGS__); }) == (expected), #__VA_ARGS__)

void Literals() {
    EXPECT("plain % text\n", "plain %% text\n");
    EXPECT("%|", "%5%|");
    EXPECT("(fmt null)\n", nullptr);
    EXPECT("", "");
    EXPECT("a%wb%dc %d", "a%wb%dc %d", 7);
}

void Integers() {
    EXPECT("-12 34 4294967295 10 deadbeef DEADBEEF", "%d %i %u %o %x %X", -12, 34, -1, 8, 0xdeadbeefu, 0xdeadbeefu);
    EXPECT("0xff 010 0 0", "%#x %#o %#x %#o", 255, 8, 0, 0);
    EXPECT("[   42][42   ][-0042][005][5][-5]", "[%5d][%-5d][%05d][%.3d][%+d][%+d]", 42, 42, -42, 5, 5, -5);
    EXPECT("[7   ][  7][  007]", "[%*d][%*d][%*.*d]", -4, 7, 3, 7, 5, 3, 7);
    EXPECT("-9223372036854775808 18446744073709551615", "%ld %lu", std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::uint64_t>::max());
    EXPECT("-7 -6 -5 -4 -3 3", "%lld %qd %jd %td %zd %zu", std::int64_t{-7}, std::int64_t{-6}, std::int64_t{-5}, std::int64_t{-4}, std::int64_t{-3}, std::uint64_t{3});
    EXPECT("1 -1 4464 44", "%hd %hhd %hu %hhu", 65537, 0x1ff, 70000, 300);
    EXPECT("-ff 123 -123 4294967173", "%y %r %+r %r", -255, 123, -123, -123);
    EXPECT("18446744073709551612", "%tu", std::int64_t{-4});
}

void Pointers() {
    EXPECT("0x1234|      1234|0", "%p|%10p|%p", reinterpret_cast<void*>(0x1234), reinterpret_cast<void*>(0x1234), static_cast<void*>(nullptr));
}

void Text() {
    EXPECT("A abc ab [  abc][abc  ][00abc] a (null)", "%c %s %.2s [%5s][%-5s][%05s] %.*s %s", 'A', "abc", "abc", "abc", "abc", "abc", 1, "abc", static_cast<const char*>(nullptr));
    EXPECT("9", "%c", 0x139);
}

void BitFields() {
    const char* bits = "\10\2BITTWO\1BITONE";
    EXPECT("3<BITTWO,BITONE> 2<BITTWO> 0 4", "%b %b %b %b", 3, bits, 2, bits, 0, bits, 4, bits);
    EXPECT("800000ff<HIGH>", "%b", 0x800000ff, "\20\40HIGH");
    EXPECT("<threw>", "%b", 1, "\0");
    EXPECT("<threw>", "%b", 1, "\10\41BAD");
    EXPECT("<threw>", "%b", 2, "\10\1ONE\377BAD");
    EXPECT("0", "%b", 0, "\10\41BAD");
}

void Dumps() {
    const unsigned char bytes[] = {0x12, 0xab, 0xff};
    EXPECT("12:ab:ff 12-ab", "%3D %*D", bytes, ":", 2, bytes, "-");
}

void Counts() {
    int value = 77;
    std::int64_t wide = 77;
    std::int16_t half = 77;
    std::int8_t tiny = 77;
    EXPECT("ab", "a%nb%ln%hn%hhn", &value, &wide, &half, &tiny);
    Require(value == 0 && wide == 0 && half == 0 && tiny == 0, "%n stores 0");
}

void Buffering() {
    const std::string first(1100, 'x');
    std::string expected(512, 'x');
    expected.append(512, 'x');
    expected.append(74, 'x');
    EXPECT(expected, "%s", first.c_str());
    std::string exact(512, 'y');
    EXPECT(exact, "%s", exact.c_str());
}

}

int main() {
    Literals();
    Integers();
    Pointers();
    Text();
    BitFields();
    Dumps();
    Counts();
    Buffering();
    return 0;
}
