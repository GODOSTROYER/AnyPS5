// Adapted from FreeBSD libexec/rtld-elf/rtld_printf.c (release/11.4.0): https://github.com/freebsd/freebsd-src/blob/8c639945a44588f6cfdddfb057bb5aad88735da0/libexec/rtld-elf/rtld_printf.c
/*-
 * Copyright (c) 1986, 1988, 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 * (c) UNIX System Laboratories, Inc.
 * All or some portions of this file are derived from material licensed
 * to the University of California by American Telephone and Telegraph
 * Co. or Unix System Laboratories, Inc. and are reproduced herein with
 * the permission of UNIX System Laboratories, Inc.
 * Copyright (c) 2011 Konstantin Belousov <kib@FreeBSD.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $FreeBSD$
 */

#include "prx/libkernel_sys/include/Api.hpp"
#include "prx/libkernel/include/Api.hpp"
#include "prx/libc/include/General.hpp"
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

constexpr int StandardOutput = 1;
constexpr int OutputRadix = 10;
constexpr std::size_t BufferSize = 512;
constexpr std::size_t DigitBufferSize = sizeof(std::intmax_t) * 8 + 1;
constexpr char LowerDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
constexpr char UpperDigits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

struct Output {
    int descriptor;
    std::size_t remain;
    char buffer[BufferSize];
};

void Flush(Output& output) {
    if (output.remain == BufferSize) return;
    static_cast<void>(write_nid_postfix(output.descriptor, output.buffer, static_cast<std::int64_t>(BufferSize - output.remain)));
    output.remain = BufferSize;
}

void Put(Output& output, int character) {
    if (output.remain > 0) {
        output.buffer[BufferSize - output.remain] = static_cast<char>(character);
        --output.remain;
    } else {
        Flush(output);
    }
}

int Max(int first, int second) {
    return first > second ? first : second;
}

int Wrap(std::uint32_t value) {
    return static_cast<int>(value);
}

char* Digits(char* digits, std::uintmax_t number, int base, int* length, bool upper) {
    if (base == 0) NotImplemented_nid_no_patch("rtld_printf: a %b base of 0, which divides by zero");
    const auto divisor = static_cast<std::uintmax_t>(static_cast<std::intmax_t>(base));
    char* position = digits;
    *position = '\0';
    do {
        const std::uintmax_t digit = number % divisor;
        if (digit >= sizeof(LowerDigits)) NotImplemented_nid_no_patch("rtld_printf: a %b base that reads past the digit table");
        if (position == digits + DigitBufferSize - 1) NotImplemented_nid_no_patch("rtld_printf: a %b base of 1, which overruns the digit buffer");
        *++position = upper ? UpperDigits[digit] : LowerDigits[digit];
    } while ((number /= divisor) != 0);
    if (length != nullptr) *length = static_cast<int>(position - digits);
    return position;
}

template<typename TList> int Format(const char* format, Output& output, int radix, TList& arguments) {
    char digits[DigitBufferSize];
    const char* text = nullptr;
    const char* percent = nullptr;
    const char* cursor = nullptr;
    const unsigned char* bytes = nullptr;
    int ch = 0;
    int n = 0;
    std::uintmax_t number = 0;
    int base = 0;
    int longFlag = 0;
    int quadFlag = 0;
    int width = 0;
    int leftAdjust = 0;
    int sharpFlag = 0;
    int negative = 0;
    int sign = 0;
    int dot = 0;
    int charFlag = 0;
    int halfFlag = 0;
    int maxFlag = 0;
    int ptrdiffFlag = 0;
    int sizeFlag = 0;
    int precision = 0;
    int upper = 0;
    int extra = 0;
    char pad = ' ';
    int stop = 0;
    const int written = 0;

    if (format == nullptr) format = "(fmt null)\n";
    if (radix < 2 || radix > 36) radix = 10;

    for (;;) {
        pad = ' ';
        width = 0;
        while ((ch = static_cast<unsigned char>(*format++)) != '%' || stop) {
            if (ch == '\0') return written;
            Put(output, ch);
        }
        percent = format - 1;
        quadFlag = 0;
        longFlag = 0;
        leftAdjust = 0;
        sharpFlag = 0;
        negative = 0;
        sign = 0;
        dot = 0;
        precision = 0;
        upper = 0;
        charFlag = 0;
        halfFlag = 0;
        maxFlag = 0;
        ptrdiffFlag = 0;
        sizeFlag = 0;
    reswitch:
        switch (ch = static_cast<unsigned char>(*format++)) {
        case '.':
            dot = 1;
            goto reswitch;
        case '#':
            sharpFlag = 1;
            goto reswitch;
        case '+':
            sign = 1;
            goto reswitch;
        case '-':
            leftAdjust = 1;
            goto reswitch;
        case '%':
            Put(output, ch);
            break;
        case '*':
            if (!dot) {
                width = va_arg(arguments, int);
                if (width < 0) {
                    leftAdjust = !leftAdjust;
                    width = Wrap(0u - static_cast<std::uint32_t>(width));
                }
            } else {
                precision = va_arg(arguments, int);
            }
            goto reswitch;
        case '0':
            if (!dot) {
                pad = '0';
                goto reswitch;
            }
            [[fallthrough]];
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            for (n = 0;; ++format) {
                n = Wrap(static_cast<std::uint32_t>(n) * 10u + static_cast<std::uint32_t>(ch - '0'));
                ch = *format;
                if (ch < '0' || ch > '9') break;
            }
            if (dot) precision = n;
            else width = n;
            goto reswitch;
        case 'b':
            number = va_arg(arguments, unsigned int);
            text = va_arg(arguments, const char*);
            for (cursor = Digits(digits, number, static_cast<signed char>(*text++), nullptr, false); *cursor;) Put(output, *cursor--);
            if (number == 0) break;
            for (extra = 0; *text;) {
                n = static_cast<signed char>(*text++);
                if (n < 1 || n > 32) NotImplemented_nid_no_patch("rtld_printf: a %b bit number outside 1 to 32, which shifts an int by a negative or too large count");
                if (number & static_cast<std::uintmax_t>(static_cast<std::intmax_t>(Wrap(1u << (n - 1))))) {
                    Put(output, extra ? ',' : '<');
                    for (; (n = static_cast<signed char>(*text)) > ' '; ++text) Put(output, n);
                    extra = 1;
                } else {
                    for (; static_cast<signed char>(*text) > ' '; ++text) continue;
                }
            }
            if (extra) Put(output, '>');
            break;
        case 'c':
            Put(output, va_arg(arguments, int));
            break;
        case 'D':
            bytes = va_arg(arguments, const unsigned char*);
            text = va_arg(arguments, const char*);
            if (!width) width = 16;
            while (width--) {
                Put(output, LowerDigits[*bytes >> 4]);
                Put(output, LowerDigits[*bytes & 0x0f]);
                bytes++;
                if (width)
                    for (cursor = text; *cursor; cursor++) Put(output, *cursor);
            }
            break;
        case 'd':
        case 'i':
            base = 10;
            sign = 1;
            goto handleSign;
        case 'h':
            if (halfFlag) {
                halfFlag = 0;
                charFlag = 1;
            } else {
                halfFlag = 1;
            }
            goto reswitch;
        case 'j':
            maxFlag = 1;
            goto reswitch;
        case 'l':
            if (longFlag) {
                longFlag = 0;
                quadFlag = 1;
            } else {
                longFlag = 1;
            }
            goto reswitch;
        case 'n':
            if (maxFlag) *va_arg(arguments, std::int64_t*) = written;
            else if (quadFlag) *va_arg(arguments, std::int64_t*) = written;
            else if (longFlag) *va_arg(arguments, std::int64_t*) = written;
            else if (sizeFlag) *va_arg(arguments, std::uint64_t*) = static_cast<std::uint64_t>(written);
            else if (halfFlag) *va_arg(arguments, std::int16_t*) = static_cast<std::int16_t>(written);
            else if (charFlag) *va_arg(arguments, std::int8_t*) = static_cast<std::int8_t>(written);
            else *va_arg(arguments, std::int32_t*) = written;
            break;
        case 'o':
            base = 8;
            goto handleNoSign;
        case 'p':
            base = 16;
            sharpFlag = width == 0;
            sign = 0;
            number = reinterpret_cast<std::uintptr_t>(va_arg(arguments, void*));
            goto formatNumber;
        case 'q':
            quadFlag = 1;
            goto reswitch;
        case 'r':
            base = radix;
            if (sign) goto handleSign;
            goto handleNoSign;
        case 's':
            text = va_arg(arguments, const char*);
            if (text == nullptr) text = "(null)";
            if (!dot) {
                n = static_cast<int>(std::strlen(text));
            } else {
                for (n = 0; n < precision && text[n]; n++) continue;
            }
            width -= n;
            if (!leftAdjust && width > 0)
                while (width--) Put(output, pad);
            while (n--) Put(output, *text++);
            if (leftAdjust && width > 0)
                while (width--) Put(output, pad);
            break;
        case 't':
            ptrdiffFlag = 1;
            goto reswitch;
        case 'u':
            base = 10;
            goto handleNoSign;
        case 'X':
            upper = 1;
            [[fallthrough]];
        case 'x':
            base = 16;
            goto handleNoSign;
        case 'y':
            base = 16;
            sign = 1;
            goto handleSign;
        case 'z':
            sizeFlag = 1;
            goto reswitch;
        handleNoSign:
            sign = 0;
            if (maxFlag) number = va_arg(arguments, std::uint64_t);
            else if (quadFlag) number = va_arg(arguments, std::uint64_t);
            else if (ptrdiffFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (longFlag) number = va_arg(arguments, std::uint64_t);
            else if (sizeFlag) number = va_arg(arguments, std::uint64_t);
            else if (halfFlag) number = static_cast<std::uint16_t>(va_arg(arguments, int));
            else if (charFlag) number = static_cast<std::uint8_t>(va_arg(arguments, int));
            else number = va_arg(arguments, unsigned int);
            goto formatNumber;
        handleSign:
            if (maxFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (quadFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (ptrdiffFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (longFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (sizeFlag) number = static_cast<std::uintmax_t>(va_arg(arguments, std::int64_t));
            else if (halfFlag) number = static_cast<std::uintmax_t>(static_cast<std::intmax_t>(static_cast<std::int16_t>(va_arg(arguments, int))));
            else if (charFlag) number = static_cast<std::uintmax_t>(static_cast<std::intmax_t>(static_cast<std::int8_t>(va_arg(arguments, int))));
            else number = static_cast<std::uintmax_t>(static_cast<std::intmax_t>(va_arg(arguments, int)));
        formatNumber:
            if (sign && static_cast<std::intmax_t>(number) < 0) {
                negative = 1;
                number = 0 - number;
            }
            text = Digits(digits, number, base, &n, upper);
            extra = 0;
            if (sharpFlag && number != 0) {
                if (base == 8) extra++;
                else if (base == 16) extra += 2;
            }
            if (negative) extra++;
            if (!leftAdjust && pad == '0') precision = width - extra;
            width -= extra + Max(precision, n);
            precision -= n;
            if (!leftAdjust)
                while (width-- > 0) Put(output, ' ');
            if (negative) Put(output, '-');
            if (sharpFlag && number != 0) {
                if (base == 8) {
                    Put(output, '0');
                } else if (base == 16) {
                    Put(output, '0');
                    Put(output, 'x');
                }
            }
            while (precision-- > 0) Put(output, '0');
            while (*text) Put(output, *text--);
            if (leftAdjust)
                while (width-- > 0) Put(output, ' ');
            break;
        default:
            while (percent < format) Put(output, *percent++);
            stop = 1;
            break;
        }
    }
}

template<typename TList> int FdPrintf(int descriptor, const char* format, TList& arguments) {
    Output output{descriptor, BufferSize, {}};
    const int result = Format(format, output, OutputRadix, arguments);
    Flush(output);
    return result;
}

}

extern "C" {

int APS5_VABI rtld_printf_nid_postfix(const char* format, ...) {
#ifdef _WIN32
    __builtin_sysv_va_list arguments;
    __builtin_sysv_va_start(arguments, format);
    int result = 0;
    try {
        result = FdPrintf(StandardOutput, format, arguments);
    } catch (...) {
        __builtin_sysv_va_end(arguments);
        throw;
    }
    __builtin_sysv_va_end(arguments);
#else
    std::va_list arguments;
    va_start(arguments, format);
    int result = 0;
    try {
        result = FdPrintf(StandardOutput, format, arguments);
    } catch (...) {
        va_end(arguments);
        throw;
    }
    va_end(arguments);
#endif
    return result;
}

}
