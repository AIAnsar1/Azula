#pragma once

#ifndef AZULA_AZULA_TRACE_HH
#define AZULA_AZULA_TRACE_HH

#include <cstdint>
#include <cstdarg>
#include <cstddef>

inline constexpr std::int32_t AZULA_VB_EXIT = 0;
inline constexpr std::int32_t AZULA_VB_NONE = 1;
inline constexpr std::int32_t AZULA_VB_NONE_FILE = 2;
inline constexpr std::int32_t AZULA_VB_IMPORTANT = 3;
inline constexpr std::int32_t AZULA_VB_FOUND = 4;
inline constexpr std::int32_t AZULA_VB_CHECK = 5;
inline constexpr std::int32_t AZULA_VB_GENERAL = 6;

inline constexpr std::int32_t AZULA_ERR_FATAL = 0;
inline constexpr std::int32_t AZULA_ERR_ALERT = 1;
inline constexpr std::int32_t AZULA_ERR_CRITICAL = 2;
inline constexpr std::int32_t AZULA_ERR_ERROR = 3;
inline constexpr std::int32_t AZULA_ERR_WARNING = 4;
inline constexpr std::int32_t AZULA_ERR_NOTICE = 5;
inline constexpr std::int32_t AZULA_ERR_INFO = 6;
inline constexpr std::int32_t AZULA_ERR_DEBUG = 7;
inline constexpr std::int32_t AZULA_ERR_DEBUG_AUDIT = 8;
inline constexpr std::int32_t AZULA_ERR_DEBUG_SERVER = 9;
inline constexpr std::int32_t AZULA_ERR_DEBUG_MODULE = 10;



void azula_write_verbose(int level, char *pmsg, ...) noexcept;
void azula_write_error(int level, char *pmsg, ...) noexcept;
void azula_write_error_bin(int level, char *pmsg, unsigned char *pdata, int length) noexcept;















#endif //AZULA_AZULA_TRACE_HH

