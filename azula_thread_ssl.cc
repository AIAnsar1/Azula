#pragma once

#include <pthread.h>
#include <memory>
#include <vector>
#include <cstdlib>
#include <cstdint>

#include "kernel/azula.hh"

#if defined(HAVE_LIBSSL) && (OPENSSL_VERSION_NUMBER < 0x10100005L)
    #include <openssl/crypto.h>

static std::vector<pthread_mutex_t> lockarray;


static void azula_lock_callback(int mode, int type, const char *file, int line)
{
    (void)file;
    (void)line;

    if (mod & CRYPTO_LOCK)
    {
        if (type >= 0 && static_cast<std::size_t>(type) < detail::lockarray.size())
        {
            pthread_mutex_lock(&(detail::lockarray[static_cast<std::size_t>(type)]));
        }
    }
    else
    {
        if (type >= 0 && static_cast<std::size_t>(type) < detail::lockarray.size())
        {
            pthread_mutex_unlock(&(detail::lockarray[static_cast<std::size_t>(type)]));
        }
    }
}

static unsigned long azula_thread_id(void)
{
    return static_cast<unsigned long>(std::uintptr_t(pthread_self()));
}

void azula_init_locks_openssl(void) noexcept
{
    int num_locks = CRYPTO_num_locks();

    if (num_locks <= 0)
    {
        return;
    }
    detail::lockarray.resize(static_cast<std::size_t>(num_locks));

    for (std::size_t i = 0; i < detail::lockarray.size(); ++i)
    {
        pthread_mutex_init(&(detail::lockarray[i]), nullptr);
    }
    CRYPTO_set_id_callback(thread_id);
    CRYPTO_set_locking_callback(lock_callback);
}

void azula_kill_locks_openssl(void) noexcept
{
    CRYPTO_set_locking_callback(nullptr);

    for (std::size_t i = 0; i < detail::lockarray.size(); ++i)
    {
        pthread_mutex_destroy(&(detail::lockarray[i]));
    }
    detail::lockarray.clear();
    detail::lockarray.shrink_to_fit();
}
#endif



#ifdef HAVE_GNUTLS
#include <gnutls/gnutls.h>
#include <gcrypt.h>

AZULA_GCRY_THREAD_OPTION_PTHREAD_IMPL;

void azula_init_locks_gnutls(void) noexcept
{
    gcry_control(GCRYCTL_SET_THREAD_CBS, &gcry_threads_pthread);
    gnutls_global_init();
}
#endif

void azula_init_crypto_locks(void) noexcept
{
#if defined(HAVE_LIBSSL) && (OPENSSL_VERSION_NUMBER < 0x10100005L)
    init_locks_openssl();
#endif

#ifdef HAVE_GNUTLS
    init_locks_gnutls();
#endif
}

void azula_kill_crypto_locks(void) noexcept
{
#if defined(HAVE_LIBSSL) && (OPENSSL_VERSION_NUMBER < 0x10100005L)
    kill_locks_openssl();
#endif
}















































