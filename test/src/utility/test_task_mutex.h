// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#pragma once

#include <mutex>
#include <stdint.h>

#include "filesystem/filesystem_lock.h"

struct TestTaskMutexCalls
{
    uint32_t locks_ = 0;
    uint32_t failed_try_locks_ = 0;
    uint32_t unlocks_ = 0;
};

extern TestTaskMutexCalls g_test_task_mutex_calls;

//  Stands in for the OS's sleeping lock, counting the calls that reach it.

class TestTaskMutex : public filesystems::TaskMutex
{
public:
    void lock() override
    {
        mutex_.lock();
        g_test_task_mutex_calls.locks_++;
    }

    bool try_lock() override
    {
        if (!mutex_.try_lock())
        {
            g_test_task_mutex_calls.failed_try_locks_++;
            return false;
        }

        g_test_task_mutex_calls.locks_++;

        return true;
    }

    void unlock() override
    {
        g_test_task_mutex_calls.unlocks_++;
        mutex_.unlock();
    }

private:
    minstd::spin_mutex mutex_;
};
