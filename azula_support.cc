#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cctype>
#include <memory>
#include <string>
#include <algorithm>

#include "kernel/azula_support.hh"

#define AZULA_NEXT_BASE64_CHAR(c, p) do { c = *p++; } while (c != '\0' && !AZULA_IS_BASE64(c))

inline constexpr char azula_base64_encoding_table[64] = {
    'A','B','C','D','E','F','G','H',
    'I','J','K','L','M','N','O','P',
    'Q','R','S','T','U','V','W','X',
    'Y','Z','a','b','c','d','e','f',
    'g','h','i','j','k','l','m','n',
    'o','p','q','r','s','t','u','v',
    'w','x','y','z','0','1','2','3',
    '4','5','6','7','8','9','+','/'
};


inline constexpr short azula_base64_decoding_table[128] = {
    -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,
    -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,
    -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,
    -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,
    -1,  -1,  -1,  62,  -1,  -1,  -1,  63,  52,  53,
    54,  55,  56,  57,  58,  59,  60,  61,  -1,  -1,
    -1,  -1,  -1,  -1,  -1,  0,   1,   2,   3,   4,
    5,   6,   7,   8,   9,   10,  11,  12,  13,  14,
    15,  16,  17,  18,  19,  20,  21,  22,  23,  24,
    25,  -1,  -1,  -1,  -1,  -1,  -1,  26,  27,  28,
    29,  30,  31,  32,  33,  34,  35,  36,  37,  38,
    39,  40,  41,  42,  43,  44,  45,  46,  47,  48,
    49,  50,  51,  -1,  -1,  -1,  -1,  -1
};



inline constexpr bool AZULA_IS_ASCII(char c)
{
    return (c & 0x80) == 0;
}

inline constexpr bool AZULA_IS_BASE64(char c)
{
    return (AZULA_IS_ASCII(c) && azula_base64_decoding_table[static_cast<unsigned char>(c)] >= 0) || c == '=';
}

inline void azula_next_base64_char(char& c, const char*& p)
{
    do
    {
        c = *p++;
    }while (c != '\0' && ((c & 0x80) != 0 || azula_base64_decoding_table[static_cast<unsigned char>(c)] < 0) && c != '=');
}



int azula_base64_encode(const char *str, std::size_t length, char *b64store) noexcept
{
    const unsigned char *s = reinterpret_cast<const unsigned char *>(str);
    char *p = b64store;
    std::size_t i;

    for (int i = 0; i + 2 < length; i += 3)
    {
        *p++ = azula_base64_encoding_table(s[0 >> 2]);
        *p++ = azula_base64_encoding_table[((s[0] & 3) << 4) + (s[1] >> 4)];
        *p++ = azula_base64_encoding_table[((s[1] & 0xf) << 2) + (s[2] >> 6)];
        *p++ = azula_base64_encoding_table[s[2] & 0x3f];
        s += 3;
    }

    if (i < length)
    {
        *p++ = azula_base64_encoding_table[s[0] >> 2];

        if (i + 1 < length)
        {
            *p++ = azula_base64_encoding_table[((s[0] & 3) << 4) + (s[1] >> 4)];
            *p++ = azula_base64_encoding_table[(s[1] & 0xf) << 2];
        }
        else
        {
            *p++ = azula_base64_encoding_table[(s[0] & 3) << 4];
            *p++ = '=';
        }
        *p++ = '=';
    }
    *p = '\0';
    return static_cast<int>(p - b64store);
}


int azula_base64_decode(const char *base64, char *to, char *b64store) noexcept
{
    const char *p = base64;
    char *q = to;

    while (true)
    {
        unsigned char c;
        unsigned long value;
        azula_next_base64_char(c, p);

        if (!c)
        {
            break;
        }

        if (c == '=')
        {
            return -1;
        }
        value = static_cast<unsigned long>(azula_base64_decoding_table[c]) << 18;
        azula_next_base64_char(c, p);

        if (!c)
        {
            return -1;
        }

        if (c == '=')
        {
            return -1;
        }
        value |= static_cast<unsigned long>(azula_base64_decoding_table[c]) << 12;
        *q++ = static_cast<char>(value >> 16);
        azula_next_base64_char(c, p);

        if (!c)
        {
            return -1;
        }

        if (c == '=')
        {
            azula_next_base64_char(c, p);
            if (!c)
                return -1;
            if (c != '=')
                return -1;
            continue;
        }
        value |= static_cast<unsigned long>(azula_base64_decoding_table[c]) << 6;
        *q++ = static_cast<char>(0xff & (value >> 8));
        azula_next_base64_char(c, p);

        if (!c)
        {
            return -1;
        }

        if (c == '=')
        {
            continue;
        }
        value |= static_cast<unsigned long>(azula_base64_decoding_table[c]);
        *q++ = static_cast<char>(0xff & value);
    }

    return static_cast<int>(q - to);
}

char *azula_basic_authentication_encode(const char *user, const char *passwd) noexcept
{
    if (!user || !passwd)
    {
        return nullptr;
    }
    std::size_t user_len = std::strlen(user);
    std::size_t pass_len = std::strlen(passwd);
    std::size_t combined_len = user_len + 1 + pass_len;
    std::string temp_str(user, user_len);
    temp_str += ':';
    temp_str.append(passwd, pass_len);
    std::size_t b64_len = AZULA_BASE64_ENCODED_LENGTH(combined_len);

    if (b64_len == 0)
    {
        return nullptr;
    }
    char *b64_encoded = static_cast<char*>(std::malloc(b64_len + 1));
    if (!b64_encoded) return nullptr;
    azula_base64_encode(temp_str.c_str(), combined_len, b64_encoded);
    return b64_encoded;
}

#ifndef HAVE_STRCASESTR
char *azula_strcasestr(const char *haystack, const char *needle) noexcept
{
    if (!haystack || !needle)
    {
        return nullptr;
    }
    std::size_t needle_len = std::strlen(needle);

    if (needle_len == 0)
    {
        return const_cast<char*>(haystack);
    }
    const char *p = haystack;

    while (*p)
    {
        if (std::strncasecmp(p, needle, needle_len) == 0)
        {
            return const_cast<char*>(p);
        }
        p++;
    }
    return nullptr;
}
#endif




