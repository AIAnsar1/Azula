#pragma once

#ifndef AZULA_AZULA_NET_HH
#define AZULA_AZULA_NET_HH

#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <cstdlib>
#include <csignal>
#include <ctime>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <cctype>
#include <sys/resource.h>
#include <sys/wait.h>
#include <cerrno>
#include <cstdint>

#include "azula.hh"

inline constexpr int AZULA_OPTION_SSL = 1;
inline constexpr int AZULA_MAX_CONNECT_RETRY = 3;
inline constexpr int AZULA_WAIT_BETWEEN_CONNECT_RETRY = 3;
inline constexpr int AZULA_DEFAULT_WAIT_TIME = 3;
inline constexpr long AZULA_READ_WAIT_TIME = 20L * 1000000L;


struct AzulaSConnectParams {
    std::int64_t nHost = 0;
    std::int32_t nPort = 0;
    std::int32_t nUseSSL = 0;
    float nSSLVersion = 0.0f;
    std::int32_t nProtocol = 0;
    std::int32_t nType = 0;
    std::uint32_t nProxyStringIP = 0;
    std::int32_t nProxyStringPort = 0;
    char* szProxyAuthentication = nullptr;
    std::int32_t nTimeout = 0;
    std::int32_t nRetries = 0;
    std::int32_t nRetryWait = 0;
    std::int32_t nSourcePort = 0;
};




int azula_connect(AzulaSConnectParams* pParams) noexcept;
int azula_connect_SSL(AzulaSConnectParams* pParams) noexcept;
int azula_connect_socket_SSL(AzulaSConnectParams* pParams, int hSocket) noexcept;
int azula_connect_TCP(AzulaSConnectParams* pParams) noexcept;
int azula_connect_UDP(AzulaSConnectParams* pParams) noexcept;
int azula_disconnect(int socket) noexcept;
int azula_data_ready_writing_timed(int socket, std::time_t sec, std::time_t usec) noexcept;
int azula_data_ready_writing(int socket) noexcept;
int azula_data_ready_timed(int socket, std::time_t sec, std::time_t usec) noexcept;
int azula_data_ready(int socket) noexcept;
int azula_check_socket(int socket, std::int32_t usec) noexcept;
int azula_receive(int socket, unsigned char *buf, int length) noexcept;
unsigned char* azula_receive_raw(int socket, int* nBufferSize) noexcept;
unsigned char* azula_receive_RawDelay(int socket, int* nBufferSize, int nReceiveDelay1, int nReceiveDelay2) noexcept;
unsigned char* azula_receive_line(int socket, int* nBufferSize) noexcept;
unsigned char* azula_receive_line_delay(int socket, int* nBufferSize, int nReceiveDelay, int nReceiveDelay2) noexcept;
int azula_receive_regex(int hSocket, unsigned char **szBufReceive, int* nBufReceive, const char* regex) noexcept;
int azula_send(int socket, unsigned char *buf, int size, int options) noexcept;
int azula_make_to_lower(char *buf) noexcept;









#endif //AZULA_AZULA_NET_HH