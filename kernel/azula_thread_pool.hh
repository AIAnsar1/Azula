#pragma once

#ifndef AZULA_AZULA_THREAD_POOL_HH
#define AZULA_AZULA_THREAD_POOL_HH

#include <cstdint>
#include <cstddef>
#include <pthread.h>

struct AzulaJob
{
    AzulaJob* job_next = nullptr;
    void* (*job_func)(void*) = nullptr;
    void* job_arg = nullptr;
};

struct AzulaActive {
    AzulaActive* active_next = nullptr;
    pthread_t active_tid{};
};

struct AzulaThrPool {
    thr_pool* pool_forw = nullptr;
    thr_pool* pool_back = nullptr;
    pthread_mutex_t pool_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t pool_busycv = PTHREAD_COND_INITIALIZER;
    pthread_cond_t pool_workcv = PTHREAD_COND_INITIALIZER;
    pthread_cond_t pool_waitcv = PTHREAD_COND_INITIALIZER;
    detail::active* pool_active = nullptr;
    detail::job* pool_head = nullptr;
    detail::job* pool_tail = nullptr;
    pthread_attr_t pool_attr{};
    int pool_flags = 0;
    pool_size_t pool_linger = 0;
    int pool_minimum = 0;
    int pool_maximum = 0;
    int pool_nthreads = 0;
    int pool_idle = 0;
};

using azula_pool_size_t = std::uint32_t;

struct AzulaThrPool;

using azula_thr_pool_t = struct AzulaThrPool;

static void* azula_worker_thread(void* arg) noexcept;
static int azula_create_worker(azula_thr_pool_t* pool) noexcept;
static void azula_worker_cleanup(void* arg) noexcept;
static void azula_notify_waiters(azula_thr_pool_t* pool) noexcept;
static void azula_job_cleanup(void* arg) noexcept;
static void azula_clone_attributes(pthread_attr_t* new_attr, const pthread_attr_t* old_attr) noexcept;


azula_thr_pool_t *azula_thr_pool_crate(azula_pool_size_t min_threads, azula_pool_size_t max_threads, azula_pool_size_t linger, pthread_attr_t *attr) noexcept;

int azula_thr_pool_queue(azula_thr_pool_t *pool, void *(*fund)(void *), void *arg) noexcept;
void azula_thr_pool_wait(azula_thr_pool_t *pool) noexcept;
void azula_thr_pool_destroy(azula_thr_pool_t *pool) noexcept;































#endif //AZULA_AZULA_THREAD_POOL_HH