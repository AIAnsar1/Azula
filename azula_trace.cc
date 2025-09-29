#pragma once

#include "kernel/azula.hh"
#include "kernel/azula_trace.hh"

#include <cstdio>
#include <unistd.h>
#include <cstdlib>
#include <pthread.h>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <cctype>
#include <memory>
#include <string>


std::string azula_escape_non_printable(const char *input, std::size_t len)
{
    if (!input)
    {
        return {};
    }
    std::string output;
    output.reserve(len * 4);

    for (std::size_t i = 0; i < len; ++i)
    {
        unsigned char c = static_cast<unsigned char>(input[i]);

        if ((c < 32 && c != '\n' && c != '\r' && c != '\t') || c > 126)
        {
            char hex_str[5];
            std::snprintf(hex_str, sizeof(hex_str), "[ ETA ]: ( %02X )", c);
            output += hex_str;
        }
        else
        {
            output += static_cast<char>(c);
        }
    }
    return output;
}

std::string azula_get_current_time_string()
{
    std::time_t the_time = std::time(nullptr);
    std::tm* tm_ptr = std::localtime(&the_time);
    char time_buf[256];
    std::strftime(time_buf, sizeof(time_buf), "[ ETA ]: %Y-%m-%d %H:%M:%S", tm_ptr);
    return std::string(time_buf);
}


void azula_write_verbose(int level, char *pmsg, ...) noexcept
{
    va_list ap;
    char buf[512];
    char temp[6];
    unsigned char cTemp;
    unsigned int i = 0;
    char time_buf[256];

    if (pmsg == nullptr)
        {
        std::fprintf(stderr, "[ ETA ]: CRITICAL writeDebug() called with NULL message.\n");
    }
    else if (static_cast<int>(level) <= iVerboseLevel)
    {
        va_start(ap, pmsg);
        std::memset(buf, 0, sizeof(buf));
        std::vsnprintf(buf, sizeof(buf) - 1, pmsg, ap);
        std::string buf_out = azula_escape_non_printable(buf, std::strlen(buf));
        std::string time_str = azula_get_current_time_string();

        switch (level)
        {
          case AZULA_VB_FOUND:
            std::fprintf(stdout, "[ ETA ]: %s Account Found %s\n", time_str.c_str(), buf_out.c_str());

            if (pOutputFile != nullptr)
            {
              pthread_mutex_lock(&ptmFileMutex);
              std::fprintf(pOutputFile, "[ ETA ]: %s Account Found %s\n", time_str.c_str(), buf);
              std::fflush(pOutputFile);
              pthread_mutex_unlock(&ptmFileMutex);
            }

            va_end(ap);
            break;
          case AZULA_VB_CHECK:
            std::fprintf(stdout, "[ ETA ]: %s Account Check %s\n", time_str.c_str(), buf_out.c_str());
            va_end(ap);
            break;
          case AZULA_VB_IMPORTANT:
            std::fprintf(stdout, "[ ETA ]: IMPORTANT %s\n", buf_out.c_str());
            va_end(ap);
            break;
          case AZULA_VB_GENERAL:
            std::fprintf(stdout, "[ ETA ]: GENERAL %s\n", buf_out.c_str());
            va_end(ap);
            break;
          case AZULA_VB_NONE:
            std::fprintf(stdout, "%s\n", buf_out.c_str());
            va_end(ap);
            break;
          case AZULA_VB_NONE_FILE:
            if (pOutputFile != nullptr)
            {
              pthread_mutex_lock(&ptmFileMutex);
              std::fprintf(pOutputFile, "%s", buf_out.c_str());
              std::fflush(pOutputFile);
              pthread_mutex_unlock(&ptmFileMutex);
            }
            va_end(ap);
            break;
          case AZULA_VB_EXIT:
            std::fprintf(stdout, "%s\n", buf_out.c_str());
            va_end(ap);
            std::exit(EXIT_SUCCESS);
            break;
          default:
            std::fprintf(stdout, "[ ETA ]: UNKNOWN: %s\n", buf_out.c_str());
            va_end(ap);
            break;
        }
    }
    return;
}


void azula_write_error(int level, char *pmsg, ...) noexcept
{
    va_list ap;
    char buf[4096];
    char temp[6];
    unsigned char cTemp;
    unsigned int i = 0, len;

    if (pmsg == nullptr) {
        std::fprintf(stderr, "CRITICAL: writeError() called with NULL message.\n");
    }
    else if (static_cast<int>(level) <= iErrorLevel)
    {
        va_start(ap, pmsg);
        std::memset(buf, 0, sizeof(buf));
        len = std::vsnprintf(buf, sizeof(buf), pmsg, ap);
        std::string buf_out = azula_escape_non_printable(buf, len);

        switch (level)
        {
          case AZULA_ERR_FATAL:
            std::fprintf(stderr, "FATAL: %s\n", buf_out.c_str());
            va_end(ap);
            std::exit(EXIT_FAILURE);
            break;
          case AZULA_ERR_ALERT:
            std::fprintf(stderr, "[ ETA ]: ALERT ");
            break;
          case AZULA_ERR_CRITICAL:
            std::fprintf(stderr, "[ ETA ]: CRITICAL ");
            break;
          case AZULA_ERR_ERROR:
            std::fprintf(stderr, "[ ETA ]: ERROR ");
            break;
          case AZULA_ERR_WARNING:
            std::fprintf(stderr, "[ ETA ]: WARNING ");
            break;
          case AZULA_ERR_NOTICE:
            std::fprintf(stderr, "[ ETA ]: NOTICE ");
            break;
          case AZULA_ERR_INFO:
            std::fprintf(stderr, "[ ETA ]: INFO ");
            break;
          case AZULA_ERR_DEBUG:
            std::fprintf(stderr, "[ ETA ]: DEBUG [%lX]: ", static_cast<unsigned long>(pthread_self()));
            break;
          case AZULA_ERR_DEBUG_AUDIT:
            std::fprintf(stderr, "[ ETA ]: DEBUG AUDIT [%lX]: ", static_cast<unsigned long>(pthread_self()));
            break;
          case AZULA_ERR_DEBUG_SERVER:
            std::fprintf(stderr, "[ ETA ]: DEBUG SERVER [%lX]: ", static_cast<unsigned long>(pthread_self()));
            break;
          case AZULA_ERR_DEBUG_MODULE:
            std::fprintf(stderr, "[ ETA ]: DEBUG MODULE [%lX]: ", static_cast<unsigned long>(pthread_self()));
            break;
          default:
            std::fprintf(stdout, "[ ETA ]: UNKNOWN ERROR [%lX]: ", static_cast<unsigned long>(pthread_self()));
            break;
        }
        std::fprintf(stderr, "%s\n", buf_out.c_str());
        va_end(ap);
    }
    return;
}

void azula_write_error_bin(int level, char *pmsg, unsigned char *pdata, int length) noexcept
{
    if (static_cast<int>(level) <= level)
    {
        std::fprintf(stderr, "[ ETA ]: DATA %s ", pmsg ? pmsg : "");

        if (pdata != nullptr)
        {
            for(std::size_t i = 0; i < length; ++i)
            {
                std::fprintf(stderr, "[ ETA ]: %02X", pdata[i] & 0xFF);
            }
        }
        std::fprintf(stderr, "\n");
    }
    return;
}




















