#pragma once

#include <pthread.h>
#include <regex.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <sys/select.h>
#include <cctype>
#include <pthread.h>
#include <regex.h>

#include "kernel/azula.hh"
#include "kernel/azula_trace.hh"
#include "kernel/azula_net.hh"
#include "kernel/uthash.h"


#ifdef HAVE_LIBSSL
  #include <openssl/ssl.h>
  #include <openssl/err.h>
#endif


#ifdef HAVE_LIBSSL
struct SSLSocketInfo {
    int id = 0;
    int nUseSSL = 0;
    SSL *ssl = nullptr;
    SSL_CTX *sslContext = nullptr;
    UT_hash_handle hh{};
};
static SSLSocketInfo *psSSLSocketInfo = nullptr;
static pthread_mutex_t ptmSSLMutex = PTHREAD_MUTEX_INITIALIZER;
#endif

static int azula_connect_internal(unsigned long nHost, int nPort, int nProtocol, int nType, int nWaitTime, int nRetries, int nRetryWait,unsigned long nProxyStringIP, int nProxyStringPort, char* szProxyAuthentication, int nSourcePort) noexcept;
static int azula_connect_SSL_internal(AzulaSConnectParams* pParams, int hSocket) noexcept;
static int azula_receive_internal(int socket, unsigned char *buf, int length) noexcept;
static unsigned char* azula_receive_data_internal(int socket, int* nBufferSize, int nConvertNullsToSpaces, int nReceiveDelay1, int nReceiveDelay2) noexcept;
static int azula_send_internal(int socket, unsigned char *buf, int size, int options) noexcept;




void azula_init_connection_params(AzulaSLogin* pLogin, AzulaSConnectParams* pParams) noexcept
{
    if (!pLogin || !pParams)
    {
        return;
    }
    pParams->nHost = inet_addr(pLogin->psServer->pHostIP);

    if (pLogin->psServer->psHost->iPortOverride != 0)
    {
        pParams->nPort = pLogin->psServer->psHost->iPortOverride;
    }
    pParams->nUseSSL = pLogin->psServer->psHost->iUseSSL ? 1 : 0;
    pParams->nTimeout = pLogin->psServer->psHost->iTimeout;
    pParams->nRetryWait = pLogin->psServer->psHost->iRetryWait;
    pParams->nRetries = pLogin->psServer->psHost->iRetries;

    if (pParams->nProtocol == 0)
    {
        pParams->nProtocol = SOCK_STREAM;
    }

    if (pParams->nType == 0)
    {
        pParams->nType = 6;
    }
}


static int azula_connect_internal(unsigned long nHost, int nPort, int nProtocol, int nType, int nWaitTime, int nRetries, int nRetryWait,unsigned long nProxyStringIP, int nProxyStringPort, char* szProxyAuthentication, int nSourcePort) noexcept
{
    int s = -1, ret = -1;
    int nFail = 0;
    struct sockaddr_in target{}, source{};
    char *buf = nullptr, *tmpptr = nullptr;
    char out[INET_ADDRSTRLEN] = {0};
    long flag = 0;
    int nOpt = 0;
    unsigned int nSize = 0;
    fd_set myset{};
    struct timeval tv{};
    int nUseProxy = nProxyStringIP > 0 ? 1 : 0;
    s = socket(PF_INET, nProtocol, nType);

    if (s >= 0)
    {
        if ( nSourcePort != 0 )
        {
            int bind_ok=0;
            source.sin_family = PF_INET;
            source.sin_port = htons(nSourcePort);
            source.sin_addr.s_addr = INADDR_ANY;

            while (!bind_ok && nSourcePort >= 512)
            {
                if (bind(s, (struct sockaddr *)&source, sizeof(source))==-1)
                {
                    if (errno == EADDRINUSE)
                    {
                        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Port %d in use trying next lower port.", nSourcePort);
                        nSourcePort--;
                        source.sin_port = htons(nSourcePort);
                    }
                    else
                    {
                        if (errno == EACCES && (getuid() > 0))
                        {
                            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Source port for this service requires root privileges.");
                            close(s);
                            return AzulaResult::Failure;
                        }
                    }
                }
                else
                {
                    bind_ok=1;
                }
            }
        }

        if (nUseProxy > 0)
        {
            target.sin_port = htons(nProxyStringPort);
            memcpy(&target.sin_addr.s_addr, &nProxyStringIP, sizeof(unsigned long));
        }
        else
        {
            target.sin_port = htons(nPort);
            memcpy(&target.sin_addr.s_addr, &nHost, sizeof(unsigned long));
        }
        target.sin_family = AF_INET;

        if((flag = fcntl(s, F_GETFL, 0)) < 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error fcntl(..., F_GETFL) (%s)", strerror(errno));
            close(s);
            return -1;
        }
        flag |= O_NONBLOCK;
        if(fcntl(s, F_SETFL, flag) < 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error fcntl(..., F_SETFL) (%s)", strerror(errno));
            close(s);
            return -1;
        }

        nFail = 0;
        ret = connect(s, (struct sockaddr*)&target, sizeof(struct sockaddr_in));
        if (errno == EINPROGRESS)
        {
            do
            {
                if (nFail > 0 && nFail <= nRetries)
                {
                    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Thread %lX: Host: %s Cannot connect [unreachable], retrying (%d of %d retries)",static_cast<unsigned long>(pthread_self()), sleep(nRetryWait);
                }
                else if (nFail > nRetries)
                {
                    close(s);
                    return -1;
                }
                tv.tv_sec = nWaitTime;
                tv.tv_usec = 0;
                FD_ZERO(&myset);
                FD_SET(s, &myset);
                ret = select(s + 1, nullptr, &myset, nullptr, &tv);

                if (ret < 0 && errno != EINTR)
                {
                    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error connecting to host: %s", strerror(errno));
                    close(s);
                    return -1;
                }
                else if (ret > 0)
                {
                    nSize = sizeof(int);
                    if (getsockopt(s, SOL_SOCKET, SO_ERROR, (void*)(&nOpt), &nSize) < 0)
                    {
                        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error in getsockopt() %s", strerror(errno));
                        close(s); // Закрываем сокет перед возвратом
                        return -1;
                    }
                    if (nOpt != 0)
                    {
                        azula_write_verbose(AZULA_VB_GENERAL, "[ ETA ]: Unable to connect (invalid socket): unreachable destination - %s", inet_ntop(AF_INET, &target.sin_addr, out, sizeof(out)));
                        close(s);
                        return -1;
                    }
                    ret = 0;
                    break;
                }
                else
                {
                    nFail++;
                }
            } while (1);
        }
        if (ret != 0 || nFail > nRetries)
        {
            azula_write_verbose(AZULA_VB_GENERAL, "[ ETA ]: Unable to connect: unreachable destination");
            ret = -1;
            close(s);
            return ret;
        }

        if((flag = fcntl(s, F_GETFL, 0)) < 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error fcntl(..., F_GETFL) (%s)", strerror(errno));
            close(s);
            return -1;
        }
        flag &= ~O_NONBLOCK;
        if(fcntl(s, F_SETFL, flag) < 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error fcntl(..., F_SETFL) (%s)", strerror(errno));
            close(s);
            return -1;
        }
        ret = s;
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Connected (internal)");

        if (nUseProxy > 0)
        {
            buf = static_cast<char*>(malloc(4096));
            if (!buf)
            {
                azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory allocation failed in medusaConnectInternal");
                close(s);
                return -1;
            }
            memset(buf, 0, 4096);
            memset(&target, 0, sizeof(struct sockaddr_in));
            memcpy(&target.sin_addr.s_addr, &nHost, sizeof(unsigned long));
            target.sin_family = AF_INET;

            if (szProxyAuthentication == nullptr)
            {
                snprintf(buf, 4095, "[ ETA ]: CONNECT %s:%d HTTP/1.0\r\n\r\n",inet_ntop(AF_INET, &target.sin_addr, out, sizeof(out)), nPort);
            }
            else
            {
                snprintf(buf, 4095, "[ ETA ]: CONNECT %s:%d HTTP/1.0\r\nProxy-Authorization: Basic %s\r\n\r\n", inet_ntop(AF_INET, &target.sin_addr, out, sizeof(out)), nPort, szProxyAuthentication);
            }
            send(s, buf, strlen(buf), 0);
            recv(s, buf, 4096, 0);

            if (strncmp("HTTP/", buf, strlen("HTTP/")) == 0 && (tmpptr = strchr(buf, ' ')) != nullptr && *++tmpptr == '2') // Используем strchr вместо index
            {
                azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Connected (with proxy)");
            }
            else
            {
                azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: CONNECT call to proxy failed with code %c%c%c", *tmpptr, *(tmpptr + 1), *(tmpptr + 2));

                close(s);
                ret = -1;
                free(buf);
                return ret;
            }
            free(buf);
        }
        nFail = 0;
        return ret;
    }
    return ret;
}

static int azula_connect_SSL_Internal(AzulaSConnectParams* pParams, int hSocket) noexcept
{
#ifdef HAVE_LIBSSL
    int err = 0;
    detail::SSLSocketInfo *s = nullptr;
    SSL *ssl = nullptr;
    SSL_CTX *sslContext = nullptr;

    pthread_mutex_lock(&detail::ptmSSLMutex);

    SSL_load_error_strings();
    SSLeay_add_ssl_algorithms();

    // OpenSSL 1.1.0 introduced TLS_client_method() and deprecated all version specific functions.
    sslContext = SSL_CTX_new(TLS_client_method());
    if (sslContext == nullptr)
    {
        err = ERR_get_error();
        writeError(ErrorLevel::Error, "SSL: Error allocating context: %s", ERR_error_string(err, nullptr));
        pthread_mutex_unlock(&detail::ptmSSLMutex);
        return -1;
    }

    // set the compatibility mode
    SSL_CTX_set_options(sslContext, SSL_OP_ALL);

    // we set the default verifiers and dont care for the results
    SSL_CTX_set_default_verify_paths(sslContext);
    SSL_CTX_set_verify(sslContext, SSL_VERIFY_NONE, nullptr);

    if ((hSocket < 0) && ((hSocket = medusaConnect(pParams)) < 0))
    {
        pthread_mutex_unlock(&detail::ptmSSLMutex);
        return -1;
    }

    if ((ssl = SSL_new(sslContext)) == nullptr)
    {
        err = ERR_get_error();
        writeError(ErrorLevel::Error, "Error preparing an SSL context: %s", ERR_error_string(err, nullptr));
        pthread_mutex_unlock(&detail::ptmSSLMutex);
        return -1;
    }

    SSL_set_fd(ssl, hSocket);
    if (SSL_connect(ssl) <= 0)
    {
        err = ERR_get_error();
        writeError(ErrorLevel::Error, "Could not create an SSL session: %s", ERR_error_string(err, nullptr));
        pthread_mutex_unlock(&detail::ptmSSLMutex);
        return -1;
    }

    writeError(ErrorLevel::Debug, "SSL negotiated cipher: %s", SSL_get_cipher(ssl));

    s = static_cast<detail::SSLSocketInfo*>(malloc(sizeof(detail::SSLSocketInfo))); // Используем static_cast
    if (!s) { // Проверка на неудачное выделение памяти
        writeError(ErrorLevel::Error, "Memory allocation failed for SSLSocketInfo");
        pthread_mutex_unlock(&detail::ptmSSLMutex);
        return -1;
    }
    memset(s, 0, sizeof(detail::SSLSocketInfo));
    s->id = hSocket;
    s->nUseSSL = 1;
    s->ssl = ssl;
    s->sslContext = sslContext;

    HASH_ADD_INT( detail::psSSLSocketInfo, id, s );

    pthread_mutex_unlock(&detail::ptmSSLMutex);

    return hSocket;
#else
    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Trying to connect via SSL, but medusa was not compiled with OPENSSL support. Using non-SSL connection.");
    return (azula_connect(pParams));
#endif
}

static int azula_receive_internal(int socket, unsigned char *buf, int length) noexcept
{
#ifdef HAVE_LIBSSL
    int err = 0;
    int nRet = 0;
    detail::SSLSocketInfo *s = nullptr;

    HASH_FIND_INT( detail::psSSLSocketInfo, &socket, s );
    if ((s != nullptr) && (s->nUseSSL))
    {
        do
        {
            nRet = SSL_read(s->ssl, buf, length);

            if (nRet <= 0)
            {
                err = SSL_get_error(s->ssl, nRet);
                switch(err)
                {
                    case SSL_ERROR_ZERO_RETURN:
                        writeError(ErrorLevel::Debug, "The TLS/SSL connection has been closed.");
                        break;
                    case SSL_ERROR_SSL:
                        writeError(ErrorLevel::Error, "A failure in the SSL library occurred, usually a protocol error.");
                        break;
                    case SSL_ERROR_SYSCALL:
                        writeError(ErrorLevel::Debug, "TLS/SSL I/O error occurred (%d - %s)", err, ERR_error_string(err, nullptr));
                        break;
                    default:
                        writeError(ErrorLevel::Error, "Unknown TLS/SSL error occurred (%d - %s)", err, ERR_error_string(err, nullptr));
                }
            }
        }
        while (nRet == -1 && err == SSL_ERROR_SYSCALL && errno == EINTR);

        return nRet;
    }
    else
#endif
        return recv(socket, buf, length, 0);
}


static unsigned char* azula_receive_data_internal(int socket, int* nBufferSize, int nConvertNullsToSpaces, int nReceiveDelay1, int nReceiveDelay2) noexcept
{
    const int BUFFER_SIZE = 1500;
    unsigned char *szBufReceive = nullptr, *szBufReceiveTmp = nullptr;
    int nBufReceive = 0, nBufReceiveTmp = 0, BufReceiveIndex = 0;
    int bSocketStatus = 0;
    int nReceiveDelay1sec = 0, nReceiveDelay1usec = 0;
    int nReceiveDelay2sec = 0, nReceiveDelay2usec = 0;

    *nBufferSize = 0;

    szBufReceive = static_cast<unsigned char*>(malloc(BUFFER_SIZE + 1));
    if (!szBufReceive)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory allocation failed in medusaReceiveDataInternal");
        return nullptr;
    }
    memset(szBufReceive, 0, BUFFER_SIZE + 1);
    nReceiveDelay1sec = nReceiveDelay1 / 1000000;
    nReceiveDelay1usec = nReceiveDelay1 % 1000000;
    nReceiveDelay2sec = nReceiveDelay2 / 1000000;
    nReceiveDelay2usec = nReceiveDelay2 % 1000000;

    bSocketStatus = azula_data_ready_timed(socket, nReceiveDelay1sec, nReceiveDelay1usec);
    if (bSocketStatus > 0)
    {
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data receive: Data waiting.");
        nBufReceive = azula_receive(socket, szBufReceive, BUFFER_SIZE);
        if (nBufReceive <= 0)
        {
            azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data receive: Socket indicated data present, but none found.");
            free(szBufReceive);
            return nullptr;
        }
    }
    else if (bSocketStatus == 0)
    {
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data receive: No data.");
        free(szBufReceive);
        return nullptr;
    }
    else
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Data receive: Failed to read from network socket.");
        free(szBufReceive);
        return nullptr;
    }

    while (azula_data_ready_timed(socket, nReceiveDelay2sec, nReceiveDelay2usec) > 0)
    {
        szBufReceiveTmp = static_cast<unsigned char*>(malloc(BUFFER_SIZE + 1));
        if (!szBufReceiveTmp)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory allocation failed for temporary buffer in medusaReceiveDataInternal");
            free(szBufReceive);
            return nullptr;
        }
        memset(szBufReceiveTmp, 0, BUFFER_SIZE + 1);
        nBufReceiveTmp = azula_receive(socket, szBufReceiveTmp, BUFFER_SIZE);
        if (nBufReceiveTmp <= 0)
        {
            azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data receive: No additional data.");
            free(szBufReceiveTmp);
            break;
        }

        if (nBufReceive + nBufReceiveTmp > BUFFER_SIZE)
        {
            azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Additional data received. Increasing receive buffer %d bytes to %d.", nBufReceiveTmp, nBufReceive + nBufReceiveTmp + 1);
            unsigned char* szBufReceiveRealloc = static_cast<unsigned char*>(realloc(szBufReceive, nBufReceive + nBufReceiveTmp + 1)); // Используем static_cast
            if (!szBufReceiveRealloc)
            {
                azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory reallocation failed in medusaReceiveDataInternal");
                free(szBufReceive);
                free(szBufReceiveTmp);
                return nullptr;
            }
            szBufReceive = szBufReceiveRealloc;
        }

        memcpy(szBufReceive + nBufReceive, szBufReceiveTmp, nBufReceiveTmp);
        nBufReceive += nBufReceiveTmp;
        nBufReceiveTmp = 0;
        free(szBufReceiveTmp);
    }
    szBufReceive[nBufReceive] = 0;

    if (nConvertNullsToSpaces != 0)
    {
        for (BufReceiveIndex = 0; BufReceiveIndex < nBufReceive; BufReceiveIndex++)
        {
            if (szBufReceive[BufReceiveIndex] == 0)
            {
                szBufReceive[BufReceiveIndex] = 32;
            }
        }
    }
    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Formatted data received (size %d): %s", nBufReceive, szBufReceive);
    *nBufferSize = nBufReceive;
    return szBufReceive;
}

static int azula_send_internal(int socket, unsigned char *buf, int size, int options) noexcept
{
#ifdef HAVE_LIBSSL
    detail::SSLSocketInfo *s = nullptr;

    HASH_FIND_INT( detail::psSSLSocketInfo, &socket, s );
    if ((s != nullptr) && (s->nUseSSL))
    {
        return SSL_write(s->ssl, buf, size);
    }
    else
    {
#endif
        int nRet = 0;
        //char *bufReceive = NULL;
        //int nReceiveBufferSize = 0;

        /* flush any extraneous data remaining on socket */
        //while (medusaDataReadyTimed(socket, 0, 1) > 0)
        //{
        //  bufReceive = medusaReceiveRaw(socket, &nReceiveBufferSize);
        //  writeError(ERR_DEBUG, "Purging extraneous data on socket from previous request (size %d): %s", nReceiveBufferSize, bufReceive);
        //  if (bufReceive == NULL) { break; }
        //}

        nRet = send(socket, buf, size, options);
        if (nRet < 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Error in send() %s", strerror(errno));
        }

        return nRet;
#ifdef HAVE_LIBSSL
    }
#endif
}


int azula_connect(AzulaSConnectParams* pParams) noexcept
{
    if (!pParams) return -1;
    {
        return medusaConnectInternal(pParams->nHost, pParams->nPort, pParams->nProtocol, pParams->nType, pParams->nTimeout, pParams->nRetries, pParams->nRetryWait,pParams->nProxyStringIP, pParams->nProxyStringPort, pParams->szProxyAuthentication, pParams->nSourcePort);
    }
}

int azula_connect_SSL(AzulaSConnectParams* pParams) noexcept
{
#ifdef HAVE_LIBSSL
    int hSocket = -1;

    hSocket = medusaConnectSSLInternal(pParams, -1);

    if (hSocket > 0)
    {
        pParams->nUseSSL = 1;
    }
    return hSocket;
#else
    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Trying to connect via SSL, but medusa was not compiled with OPENSSL support. Using non-SSL connection.");
    pParams->nUseSSL = 0;
    return (azula_connect(pParams));
#endif
}

int azula_connect_socket_SSL(AzulaSConnectParams* pParams, int hSocket) noexcept
{
#ifdef HAVE_LIBSSL
    if (hSocket > 0)
    {
        pParams->nUseSSL = 1;
        return (azula_connect_SSL_internal(pParams, hSocket));
    }
    else
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Invalid socket handle.");
        pParams->nUseSSL = 0;
        return AzulaResult::Failure;
    }
#else
    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Trying to connect via SSL, but medusa was not compiled with OPENSSL support.");
    pParams->nUseSSL = 0;
    return AzulaResult::Failure;
#endif
}

int azula_connect_TCP(AzulaSConnectParams* pParams) noexcept
{
    if (!pParams) return -1;
    pParams->nProtocol = SOCK_STREAM;
    pParams->nType = 6;
    return (azula_connect(pParams));
}

int azula_connect_UDP(AzulaSConnectParams* pParams) noexcept
{
    if (!pParams)
    {
        return -1;
    }
    pParams->nProtocol = SOCK_DGRAM;
    pParams->nType = 17;
    return (azula_connect(pParams));
}

int azula_disconnect(int hSocket) noexcept
{
#ifdef HAVE_LIBSSL
    SSLSocketInfo *s = nullptr;

    if (hSocket <= 0)
    {
        return -1;
    }

    pthread_mutex_lock(&detail::ptmSSLMutex);

    HASH_FIND_INT( detail::psSSLSocketInfo, &hSocket, s );
    if (s != nullptr)
    {
        HASH_DEL( detail::psSSLSocketInfo, s );
    }

    close(hSocket);

    pthread_mutex_unlock(&detail::ptmSSLMutex);

    writeError(ErrorLevel::Debug, "Disconnect successful");
    return -1;
#else
    if (hSocket <= 0)
        return -1;

    close(hSocket);
    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Disconnect successful");
    return -1;
#endif
}

int azula_data_ready_writing_timed(int socket, std::time_t sec, std::time_t usec) noexcept
{
    fd_set fds{};
    struct timeval tv{};
    FD_ZERO(&fds);
    FD_SET(socket, &fds);
    tv.tv_sec = static_cast<long>(sec);
    tv.tv_usec = static_cast<long>(usec);
    return (select(socket + 1, &fds, nullptr, nullptr, &tv));
}

int azula_data_ready_writing(int socket) noexcept
{
    return (azula_data_ready_writing_timed(socket, 30, 0));
}

int azula_data_ready_timed(int socket, std::time_t sec, std::time_t usec) noexcept
{
    fd_set fds{};
    struct timeval tv{};
    FD_ZERO(&fds);
    FD_SET(socket, &fds);
    tv.tv_sec = static_cast<long>(sec);
    tv.tv_usec = static_cast<long>(usec);
    return (select(socket + 1, &fds, nullptr, nullptr, &tv));
}

int azula_data_ready(int socket) noexcept
{
    return (azula_data_ready_timed(socket, 0, 0));
}

int azula_check_socket(int socket, int usec) noexcept
{
    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Socket Check - wait time: %d", usec);

    if (azula_data_ready_timed(socket, 0, usec) == 0)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int azula_receive(int socket, unsigned char *buf, int length) noexcept
{
    int ret = 0;
    ret = medusaReceiveInternal(socket, buf, length);

    if (ret > 0) {
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data received (%d bytes)", ret);
    }
    else if (ret == 0)
    {
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Connection closed by peer");
    }
    else {
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Error receiving data: %s", strerror(errno));
    }
    return ret;
}

unsigned char* azula_receive_raw(int socket, int* nBufferSize) noexcept
{
    return azula_receive_data_internal(socket, nBufferSize, 0, AZULA_READ_WAIT_TIME, 0);
}

unsigned char* azula_receive_raw_delay(int socket, int* nBufferSize, int nReceiveDelay1, int nReceiveDelay2) noexcept
{
    return azula_receive_data_internal(socket, nBufferSize, 0, nReceiveDelay1, nReceiveDelay2);
}

unsigned char* azula_receive_line(int socket, int* nBufferSize) noexcept
{
    return azula_receive_data_internal(socket, nBufferSize, 1, AZULA_READ_WAIT_TIME, 0);
}

unsigned char* azula_receive_line_delay(int socket, int* nBufferSize, int nReceiveDelay1, int nReceiveDelay2) noexcept
{
    return azula_receive_data_internal(socket, nBufferSize, 1, nReceiveDelay1, nReceiveDelay2);
}



int azula_receive_regex(int hSocket, unsigned char **szBufReceive, int* nBufReceive, const char* regex) noexcept
{
    unsigned char *szBufReceiveTmp = nullptr;
    int nBufReceiveTmp = 0;
    regex_t preg{};
    int errcode = REG_NOMATCH;
    char errmsg[512] = {0};
    int nAttempt = 1;
    const int BUFFER_SIZE = 1500;

    if (!szBufReceive || !nBufReceive || !regex)
    {
        return AzulaResult::Failure;
    }
    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Regular expression: \"%s\"", regex);
    errcode = regcomp(&preg, regex, REG_EXTENDED|REG_ICASE|REG_NOSUB);
    if (errcode)
    {
        memset(errmsg, 0, sizeof(errmsg));
        regerror(errcode, &preg, errmsg, sizeof(errmsg));
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Regex compilation failed: %s", errmsg);
        return AzulaResult::Failure;
    }

    *szBufReceive = azula_receive_data_internal(hSocket, nBufReceive, 0, AZULA_READ_WAIT_TIME, 0);
    if (*szBufReceive == nullptr)
    {
        regfree(&preg);
        return AzulaResult::Failure;
    }

    do
    {
        errcode = regexec(&preg, reinterpret_cast<const char*>(*szBufReceive), 0, nullptr, 0);
        if (errcode == REG_NOMATCH)
        {
            azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Failed to match regex. Checking for additional data.");

            if (azula_data_ready_timed(hSocket, 0, 20000 * nAttempt) > 0)
            {
                szBufReceiveTmp = static_cast<unsigned char*>(malloc(BUFFER_SIZE + 1));
                if (!szBufReceiveTmp)
                {
                    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory allocation failed for temporary buffer in medusaReceiveRegex");
                    regfree(&preg);
                    free(*szBufReceive);
                    *szBufReceive = nullptr;
                    *nBufReceive = 0;
                    return AzulaResult::Failure;
                }
                memset(szBufReceiveTmp, 0, BUFFER_SIZE + 1);
                nBufReceiveTmp = azula_receive(hSocket, szBufReceiveTmp, BUFFER_SIZE);

                if (nBufReceiveTmp <= 0)
                {
                    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data receive: No additional data.");
                    free(szBufReceiveTmp);
                    break;
                }

                if (*nBufReceive + nBufReceiveTmp > BUFFER_SIZE)
                {
                    azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Additional data received. Increasing receive buffer %d bytes to %d.", nBufReceiveTmp, *nBufReceive + nBufReceiveTmp + 1);
                    unsigned char* szBufReceiveRealloc = static_cast<unsigned char*>(realloc(*szBufReceive, *nBufReceive + nBufReceiveTmp + 1));

                    if (!szBufReceiveRealloc)
                    {
                        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory reallocation failed in medusaReceiveRegex");
                        regfree(&preg);
                        free(*szBufReceive);
                        free(szBufReceiveTmp);
                        *szBufReceive = nullptr;
                        *nBufReceive = 0;
                        return AzulaResult::Failure;
                    }
                    *szBufReceive = szBufReceiveRealloc;
                }

                memcpy(*szBufReceive + *nBufReceive, szBufReceiveTmp, nBufReceiveTmp);
                *nBufReceive += nBufReceiveTmp;
                nBufReceiveTmp = 0;
                free(szBufReceiveTmp);
            }
            else
            {
                azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: No additional data found (attempt %d/5)", nAttempt);
                nAttempt++;
            }
        }
        else
        {
            regfree(&preg);
            azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Successfully matched regex.");
            return AzulaResult::Success;
        }
    } while (nAttempt <= 5);

    regfree(&preg);
    azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Failed to match regex pattern within server's response.");
    return AzulaResult::Failure;
}

int azula_send(int socket, unsigned char *buf, int size, int options) noexcept
{
    if (!buf)
    {
        return -1;
    }
    char* debugbuf = static_cast<char*>(malloc(size + 1));

    if (debugbuf)
    {
        memset(debugbuf, 0, size + 1);

        for (int k = 0; k < size; k++)
        {
            if (buf[k] == 0)
            {
                debugbuf[k] = 32;
            }
            else
            {
                debugbuf[k] = static_cast<char>(buf[k]);
            }
        }
        azula_write_error(AZULA_ERR_DEBUG, "[ ETA ]: Data sent: %s", debugbuf);
        free(debugbuf);
    }
    else
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: Memory allocation failed for debug buffer in medusaSend");
    }
    return (medusaSendInternal(socket, buf, size, options));
}

int azula_make_to_lower(char *buf) noexcept
{
    if (buf == nullptr)
    {
        return 1;
    }
    char* p = buf;

    while (*p != '\0')
    {
        *p = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
        p++;
    }
    return 1;
}






















































