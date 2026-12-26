// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include "../cpputest_support.h"

#include "filesystem/filesystem_lock.h"

#include "../utility/test_task_mutex.h"
#include "../utility/test_task_owner.h"

namespace
{
    using namespace filesystems;

#if FILESYSTEM_LOCKING

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP(FilesystemMutexTests)
    {
        void setup() override
        {
            g_test_task_mutex_calls = {};
        }
    };
#pragma GCC diagnostic pop

    TEST(FilesystemMutexTests, NestedLocksTakeTheTaskMutexOnce)
    {
        FilesystemMutex mutex;

        mutex.lock();
        mutex.lock();
        CHECK_TRUE(mutex.try_lock());

        CHECK_EQUAL(1U, g_test_task_mutex_calls.locks_);

        mutex.unlock();
        mutex.unlock();

        CHECK_EQUAL(0U, g_test_task_mutex_calls.unlocks_);
        CHECK_FALSE(LockIsFree(mutex));

        mutex.unlock();

        CHECK_EQUAL(1U, g_test_task_mutex_calls.unlocks_);
        CHECK_TRUE(LockIsFree(mutex));
    }

    TEST(FilesystemMutexTests, AnotherTaskIsLeftToTheTaskMutex)
    {
        FilesystemMutex mutex;

        CHECK_TRUE(mutex.try_lock());
        CHECK_FALSE(LockIsFree(mutex));
        CHECK_EQUAL(1U, g_test_task_mutex_calls.failed_try_locks_);

        mutex.unlock();

        {
            AsAnotherTask other_task;

            mutex.lock();
        }

        CHECK_FALSE(mutex.try_lock());
        CHECK_EQUAL(2U, g_test_task_mutex_calls.failed_try_locks_);

        {
            AsAnotherTask other_task;

            mutex.unlock();
        }

        CHECK_TRUE(LockIsFree(mutex));
    }

    TEST(FilesystemMutexTests, EachMutexHasItsOwnTaskMutex)
    {
        FilesystemMutex first;
        FilesystemMutex second;

        first.lock();

        CHECK_TRUE(LockIsFree(second));

        first.unlock();
    }

#endif
}
