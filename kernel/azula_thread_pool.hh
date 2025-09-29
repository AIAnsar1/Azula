#pragma once

#ifndef AZULA_AZULA_THREAD_POOL_HH
#define AZULA_AZULA_THREAD_POOL_HH

#include <cstdint>
#include <cstddef>
#include <pthread.h>


using azula_pool_size_t = std::uint32_t;

struct AzulaThrPool;

using azula_thr_pool_t = struct AzulaThrPool;

azula_thr_pool_t *azula_thr_pool_crate(azula_pool_size_t min_threads, azula_pool_size_t max_threads, azula_pool_size_t linger, pthread_attr_t *attr) noexcept;

int azula_thr_pool_queue(azula_thr_pool_t *pool, void *(*fund)(void *), void *arg) noexcept;
void azula_thr_pool_wait(azula_thr_pool_t *pool) noexcept;
void azula_thr_pool_destroy(azula_thr_pool_t *pool) noexcept;































#endif //AZULA_AZULA_THREAD_POOL_HH