// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#pragma once

#include "os_config.h"

#include <memory>
#include <mutex>
#include <stdint.h>

//
//  FILESYSTEM_LOCKING selects whether the filesystem serialises access across tasks.
//
//      1 (default)  every volume is guarded by a lock its waiters sleep on, and the global FileMap by
//                   a spin lock.  Required whenever more than one task - or core - can call into the
//                   filesystem.
//
//      0            the locks compile to nothing.  Only for builds where a single task ever
//                   touches the filesystem; GetCurrentTaskOwnerId() and MakeTaskMutex() then need
//                   no definition.
//
//  Set it in os_config.h or with -DFILESYSTEM_LOCKING=0.  It must be the same for every
//      translation unit that includes the filesystem headers.
//

#ifndef FILESYSTEM_LOCKING
#define FILESYSTEM_LOCKING 1
#endif

//  An ID unique to the calling task while it lives, and never 0.  Defined by whatever links the
//      filesystem: RPIBareMetalOS on the target, test/src/cpputest_main.cpp in the unit tests.
//      Only referenced when FILESYSTEM_LOCKING is 1.

uintptr_t GetCurrentTaskOwnerId() noexcept;

namespace filesystems
{
    //  A lock that puts a waiting task to sleep, implemented by the OS.  It need not be recursive.

    class TaskMutex
    {
    public:
        TaskMutex() = default;
        virtual ~TaskMutex() = default;

        TaskMutex(const TaskMutex &) = delete;
        TaskMutex &operator=(const TaskMutex &) = delete;

        virtual void lock() = 0;
        virtual bool try_lock() = 0;
        virtual void unlock() = 0;
    };

    //  Defined, like GetCurrentTaskOwnerId(), by whatever links the filesystem, and only referenced when
    //      FILESYSTEM_LOCKING is 1.  Called once for each volume mounted; never returns an empty pointer.

    minstd::unique_ptr<TaskMutex> MakeTaskMutex();

    //  Satisfies the same lock()/try_lock()/unlock() interface as the minstd mutexes, and does
    //      nothing.  Every call inlines away.

    class NullMutex
    {
    public:
        constexpr NullMutex() noexcept = default;

        NullMutex(const NullMutex &) = delete;
        NullMutex &operator=(const NullMutex &) = delete;

        void lock() noexcept {}

        bool try_lock() noexcept
        {
            return true;
        }

        void unlock() noexcept {}
    };

#if FILESYSTEM_LOCKING

    //  One per mounted volume.  Recursive: public operations call one another (Append -> SeekEnd
    //      -> Seek, GetDirectory("..") -> FAT32Filesystem::GetDirectory), and VisitDirectory
    //      callbacks may call back in.
    //
    //  It is held through the device's reads and writes, so a waiter sleeps: one that spun could keep the
    //      holder, on the same core, from running.  Not for interrupt handlers or holders of a spin lock.

    class FilesystemMutex
    {
    public:
        FilesystemMutex()
            : mutex_(MakeTaskMutex())
        {
        }

        FilesystemMutex(const FilesystemMutex &) = delete;
        FilesystemMutex &operator=(const FilesystemMutex &) = delete;

        void lock()
        {
            if (nested())
            {
                return;
            }

            mutex_->lock();
            take_ownership();
        }

        bool try_lock()
        {
            if (nested())
            {
                return true;
            }

            if (!mutex_->try_lock())
            {
                return false;
            }

            take_ownership();

            return true;
        }

        void unlock()
        {
            if (owner_.load(minstd::memory_order_relaxed) != GetCurrentTaskOwnerId())
            {
                minstd::contract_violation("FilesystemMutex unlocked by a task that does not hold it", __FILE__, __LINE__);
                return;
            }

            if (--depth_ == 0)
            {
                owner_.store(NO_OWNER, minstd::memory_order_relaxed);
                mutex_->unlock();
            }
        }

    private:
        static constexpr uintptr_t NO_OWNER = 0;

        minstd::unique_ptr<TaskMutex> mutex_;
        minstd::atomic<uintptr_t> owner_{NO_OWNER};     //  only its owner can read its own id here
        uint32_t depth_ = 0;

        bool nested()
        {
            if (owner_.load(minstd::memory_order_relaxed) != GetCurrentTaskOwnerId())
            {
                return false;
            }

            depth_++;

            return true;
        }

        void take_ownership()
        {
            owner_.store(GetCurrentTaskOwnerId(), minstd::memory_order_relaxed);
            depth_ = 1;
        }
    };

    //  The one global FileMap.  Its methods never call one another, so it need not be recursive.

    using FileMapMutex = minstd::spin_mutex;

#else

    using FilesystemMutex = NullMutex;
    using FileMapMutex = NullMutex;

#endif
} // namespace filesystems
