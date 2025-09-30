#pragma once

#include <cstdlib>
#include <csignal>
#include <cerrno>
#include <pthread.h>
#include <memory>
#include <vector>
#include <chrono>
#include <ctime>
#include <cstring>

#include "kernel/azula.hh"
#include "kernel/azula_thread_pool.hh"



static azula_thr_pool_t* thr_pools = nullptr;
static pthread_mutex_t thr_pool_lock = PTHREAD_MUTEX_INITIALIZER;
static sigset_t fillset{};


static int azula_create_worker(azula_thr_pool_t* pool) noexcept
{
    sigset_t oset;
    int error;
    pthread_t thread_id;
    (void) pthread_sigmask(SIG_SETMASK, &fillset, &oset);
    error = pthread_create(&thread_id, &pool->pool_attr, azula_worker_thread, pool);
    (void) pthread_sigmask(SIG_SETMASK, &oset, nullptr);
    return error;
}

static void azula_worker_cleanup(void* arg) noexcept
{
    azula_thr_pool_t* pool = static_cast<azula_thr_pool_t*>(arg);
    --pool->pool_nthreads;

    if (pool->pool_flags & AZULA_POOL_DESTROY)
    {
        if (pool->pool_nthreads == 0)
        {
            (void) pthread_cond_broadcast(&pool->pool_busycv);
        }
    }
    else if (pool->pool_head != nullptr &&pool->pool_nthreads < pool->pool_maximum &&azula_create_worker(pool) == 0)
    {
        pool->pool_nthreads++;
    }
    (void) pthread_mutex_unlock(&pool->pool_mutex);
}

static void azula_notify_waiters(azula_thr_pool_t* pool) noexcept
{
    if (pool->pool_head == nullptr && pool->pool_active == nullptr)
    {
        pool->pool_flags &= ~AZULA_POOL_WAIT;
        (void) pthread_cond_broadcast(&pool->pool_waitcv);
    }
}

static void azula_job_cleanup(void* arg) noexcept
{
    azula_thr_pool_t* pool = static_cast<azula_thr_pool_t*>(arg);
    pthread_t my_tid = pthread_self();
    AzulaActive* activep;
    AzulaActive** activepp;
    (void) pthread_mutex_lock(&pool->pool_mutex);

    for (activepp = &pool->pool_active; (activep = *activepp) != nullptr; activepp = &activep->active_next)
    {
        if (activep->active_tid == my_tid)
        {
            *activepp = activep->active_next;
            break;
        }
    }
    if (pool->pool_flags & AZULA_POOL_WAIT)
    {
        azula_notify_waiters(pool);
    }
}

static void* azula_worker_thread(void* arg) noexcept
{
    azula_thr_pool_t* pool = static_cast<azula_thr_pool_t*>(arg);
    int timedout;
    AzulaJob* job;
    void* (*func)(void*);
    void* func_arg;
    AzulaActive active{};
    struct timespec ts{};

    (void) pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push(azula_worker_cleanup, pool);
    active.active_tid = pthread_self();
    for (;;) {
        (void) pthread_sigmask(SIG_SETMASK, &fillset, nullptr);
        (void) pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, nullptr);
        (void) pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, nullptr);

        timedout = 0;
        pool->pool_idle++;
        if (pool->pool_flags & AZULA_POOL_WAIT)
            notify_waiters(pool);
        while (pool->pool_head == nullptr &&!(pool->pool_flags & AZULA_POOL_DESTROY))
        {
            if (pool->pool_nthreads <= pool->pool_minimum)
            {
                (void) pthread_cond_wait(&pool->pool_workcv, &pool->pool_mutex);
            }
            else
            {
#ifndef HAVE_CLOCK_GETTIME
                struct timeval tv;
                (void) gettimeofday(&tv, nullptr);
                ts.tv_sec = tv.tv_sec;
                ts.tv_nsec = tv.tv_usec * 1000;
#else
                (void) clock_gettime(CLOCK_REALTIME, &ts);
#endif
                ts.tv_sec += pool->pool_linger;

                if (pool->pool_linger == 0 || pthread_cond_timedwait(&pool->pool_workcv, &pool->pool_mutex, &ts) == ETIMEDOUT)
                {
                    timedout = 1;
                    break;
                }
            }
        }
        pool->pool_idle--;

        if (pool->pool_flags & AZULA_POOL_DESTROY)
        {
            break;
        }

        if ((job = pool->pool_head) != nullptr)
        {
            timedout = 0;
            func = job->job_func;
            func_arg = job->job_arg;
            pool->pool_head = job->job_next;

            if (job == pool->pool_tail)
            {
                pool->pool_tail = nullptr;
            }
            active.active_next = pool->pool_active;
            pool->pool_active = &active;
            (void) pthread_mutex_unlock(&pool->pool_mutex);
            pthread_cleanup_push(job_cleanup, pool);
            free(job);
            (void) func(func_arg);
            pthread_cleanup_pop(1);
        }
        if (timedout && pool->pool_nthreads > pool->pool_minimum)
        {
            break;
        }
    }
    pthread_cleanup_pop(1);
    return nullptr;
}

static void azula_clone_attributes(pthread_attr_t* new_attr, const pthread_attr_t* old_attr) noexcept
{
    struct sched_param param{};
    void* addr = nullptr;
    size_t size = 0;
    int value = 0;
    (void) pthread_attr_init(new_attr);

    if (old_attr != nullptr)
    {
        (void) pthread_attr_getstack(old_attr, &addr, &size);
        (void) pthread_attr_setstack(new_attr, nullptr, size);
        (void) pthread_attr_getscope(old_attr, &value);
        (void) pthread_attr_setscope(new_attr, value);
        (void) pthread_attr_getinheritsched(old_attr, &value);
        (void) pthread_attr_setinheritsched(new_attr, value);
        (void) pthread_attr_getschedpolicy(old_attr, &value);
        (void) pthread_attr_setschedpolicy(new_attr, value);
        (void) pthread_attr_getschedparam(old_attr, &param);
        (void) pthread_attr_setschedparam(new_attr, &param);
        (void) pthread_attr_getguardsize(old_attr, &size);
        (void) pthread_attr_setguardsize(new_attr, size);
    }
    (void) pthread_attr_setdetachstate(new_attr, PTHREAD_CREATE_DETACHED);
}



azula_thr_pool_t* thr_pool_create(azula_pool_size_t min_threads, azula_pool_size_t max_threads, azula_pool_size_t linger,pthread_attr_t* attr) noexcept
{
    azula_thr_pool_t* pool;

    (void) sigfillset(&fillset);

    if (min_threads > max_threads || max_threads < 1) {
        errno = EINVAL;
        return nullptr;
    }

    if ((pool = static_cast<azula_thr_pool_t*>(malloc(sizeof(*pool)))) == nullptr)
    {
        errno = ENOMEM;
        return nullptr;
    }
    (void) pthread_mutex_init(&pool->pool_mutex, nullptr);
    (void) pthread_cond_init(&pool->pool_busycv, nullptr);
    (void) pthread_cond_init(&pool->pool_workcv, nullptr);
    (void) pthread_cond_init(&pool->pool_waitcv, nullptr);
    pool->pool_active = nullptr;
    pool->pool_head = nullptr;
    pool->pool_tail = nullptr;
    pool->pool_flags = 0;
    pool->pool_linger = linger;
    pool->pool_minimum = static_cast<int>(min_threads);
    pool->pool_maximum = static_cast<int>(max_threads);
    pool->pool_nthreads = 0;
    pool->pool_idle = 0;
    clone_attributes(&pool->pool_attr, attr);
    (void) pthread_mutex_lock(&azula_thr_pool_lock);


    if (azula_thr_pools == nullptr)
    {
        pool->pool_forw = pool;
        pool->pool_back = pool;
        azula_thr_pools = pool;
    }
    else
    {
        azula_thr_pools->pool_back->pool_forw = pool;
        pool->pool_forw = azula_thr_pools;
        pool->pool_back = azula_thr_pools->pool_back;
        AzulaThrPools->pool_back = pool;
    }
    (void) pthread_mutex_unlock(&azula_thr_pool_lock);

    return pool;
}

int azula_thr_pool_queue(azula_thr_pool_t* pool, void* func, void* arg) noexcept
{
    AzulaJob* job;

    if ((job = static_cast<AzulaJob*>(malloc(sizeof(*job)))) == nullptr)
    {
        errno = ENOMEM;
        return -1;
    }
    job->job_next = nullptr;
    job->job_func = static_cast<void* (*)(void*)>(func);
    job->job_arg = arg;
    (void) pthread_mutex_lock(&pool->pool_mutex);

    if (pool->pool_head == nullptr)
    {
        pool->pool_head = job;
    }
    else
    {
        pool->pool_tail->job_next = job;
    }
    pool->pool_tail = job;

    if (pool->pool_idle > 0)
    {
        (void) pthread_cond_signal(&pool->pool_workcv);
    }
    else if (pool->pool_nthreads < pool->pool_maximum && azula_create_worker(pool) == 0)
    {
        pool->pool_nthreads++;
    }
    (void) pthread_mutex_unlock(&pool->pool_mutex);
    return 0;
}

void azula_thr_pool_wait(azula_thr_pool_t* pool) noexcept
{
    (void) pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push(static_cast<void (*)(void*)>(pthread_mutex_unlock), &pool->pool_mutex);

    while (pool->pool_head != nullptr || pool->pool_active != nullptr)
    {
        pool->pool_flags |= AZULA_POOL_WAIT;
        (void) pthread_cond_wait(&pool->pool_waitcv, &pool->pool_mutex);
    }
    pthread_cleanup_pop(1);
}

void azula_thr_pool_destroy(azula_thr_pool_t* pool) noexcept
{
    AzulaActive* activep;
    AzulaJob* job;
    (void) pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push(static_cast<void (*)(void*)>(pthread_mutex_unlock), &pool->pool_mutex);
    pool->pool_flags |= AZULA_POOL_DESTROY;
    (void) pthread_cond_broadcast(&pool->pool_workcv);

    for (activep = pool->pool_active; activep != nullptr; activep = activep->active_next)
    {
        (void) pthread_cancel(activep->active_tid);
    }

    while (pool->pool_active != nullptr)
    {
        pool->pool_flags |= AZULA_POOL_WAIT;
        (void) pthread_cond_wait(&pool->pool_waitcv, &pool->pool_mutex);
    }

    while (pool->pool_nthreads != 0)
    {
        (void) pthread_cond_wait(&pool->pool_busycv, &pool->pool_mutex);
    }
    pthread_cleanup_pop(1);
    (void) pthread_mutex_lock(&azula_Thr_pool_lock);

    if (AzulaThrPools == pool)
    {
        AzulaThrPools = pool->pool_forw;
    }
    if (AzulaThrPools == pool)
    {
        AzulaThrPools = nullptr;
    }
    else
    {
        pool->pool_back->pool_forw = pool->pool_forw;
        pool->pool_forw->pool_back = pool->pool_back;
    }
    (void) pthread_mutex_unlock(&azula_thr_pool_lock);

    for (job = pool->pool_head; job != nullptr; job = pool->pool_head)
    {
        pool->pool_head = job->job_next;
        free(job);
    }
    (void) pthread_attr_destroy(&pool->pool_attr);
    free(pool);
}













