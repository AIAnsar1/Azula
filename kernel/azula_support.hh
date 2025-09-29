#pragma once

#ifndef AZULA_AZULA_SUPPORT_HH
#define AZULA_AZULA_SUPPORT_HH

#include <cstdint>
#include <cstddef>


// Macros
// use a Constexpr function instead of a complex macro to calculate the length of base64
// it is safe and more typed in C++ 23 CC
[[nodiscard]]
constexpr std::size_t AZULA_BASE64_ENCODED_LENGTH(std::size_t len) noexcept
{
    if (len > (std::size_t(-1) - 2) / 3)
    {
        return 0;
    }
    return 4 * ((len + 2) / 3);
}

// The Function takes to the string length instead of relying on '\0'
// This might be safer, but std::string is often used in C++
// In this case, we'll keep the C-like style, but use size_t
int azula_base64_encode(const char *, std::size_t , char *) noexcept;
int azula_base64_decode(const char *, char *, char *) noexcept;

char *azula_basic_authentication_encode(const char *, const char *) noexcept;

#ifndef HAVE_STRCASESTR
    char *azula_strcasestr(const char *, const char *) noexcept;
#endif
























#endif //AZULA_AZULA_SUPPORT_HH


