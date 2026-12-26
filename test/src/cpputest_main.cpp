// Copyright 2024 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/CommandLineTestRunner.h>

#include "os_config.h"
#include "heaps.h"
#include "__memory_resource/memory_heap_resource_adapter.h"
#include "single_block_memory_heap"

#include "platform/platform_sw_rngs.h"

#include "utility/test_task_mutex.h"

#undef EOF
#include <stdio.h>


//  The tests run as one task, owner 1.  A test may briefly pose as another task.

uintptr_t g_test_task_owner_id = 1;

uintptr_t GetCurrentTaskOwnerId() noexcept
{
    return g_test_task_owner_id;
}

TestTaskMutexCalls g_test_task_mutex_calls;

minstd::unique_ptr<filesystems::TaskMutex> filesystems::MakeTaskMutex()
{
    return make_dynamic_unique<TestTaskMutex, filesystems::TaskMutex>();
}

//  Initialize SW RNGs

extern void InitializeSWRandomNumberGenerators(MurmurHash64ASeed os_entity_hash_seed,
                                               minstd::xoroshiro128_plus_plus::seed_type xoroshiro_seed);

//
//  Define heaps and allocators for tests
//

#define TEST_STATIC_HEAP_SIZE BYTES_4M
#define TEST_DYNAMIC_HEAP_SIZE 256 * BYTES_1M

#define TEST_HEAP_ALIGNMENT 16

alignas(TEST_HEAP_ALIGNMENT) static char static_heap_buffer[TEST_STATIC_HEAP_SIZE];
alignas(TEST_HEAP_ALIGNMENT) static char dynamic_heap_buffer[TEST_DYNAMIC_HEAP_SIZE];

minstd::single_block_memory_heap __os_static_heap_core(static_heap_buffer, TEST_STATIC_HEAP_SIZE, TEST_HEAP_ALIGNMENT);

minstd::single_block_memory_heap __os_dynamic_heap_core(dynamic_heap_buffer, TEST_DYNAMIC_HEAP_SIZE, TEST_HEAP_ALIGNMENT);

minstd::pmr::memory_heap_resource_adapter __os_static_heap_resource_core(__os_static_heap_core);
minstd::pmr::memory_heap_resource_adapter __os_dynamic_heap_resource_core(__os_dynamic_heap_core);

minstd::pmr::memory_resource &__os_static_heap_resource = __os_static_heap_resource_core;
minstd::pmr::memory_resource &__os_dynamic_heap_resource = __os_dynamic_heap_resource_core;
minstd::pmr::memory_resource &__os_filesystem_cache_heap_resource = __os_dynamic_heap_resource;

dynamic_allocator<char> __dynamic_string_allocator;

//
//  putchar_ is required for the minimalstdio implementation of 'printf' to output characters.
//

extern "C" void putchar_(char c)
{
    putchar(c);
}

/*
typedef enum class LogLevel : uint32_t
{
    FATAL = 0,
    ERROR,
    WARNING,
    INFO,
    DEBUG_1,
    DEBUG_2,
    DEBUG_3,
    TRACE,

    ALL
} LogLevel;
*/

void __LogInternal(LogLevel log_level, const char *filename, int line_number, const char *function, const char *format, ...)
{
    //    va_list args;
    //    va_start(args, format);
    //    vprintf(format, args);
    //    va_end(args);
}

void __LogWithoutLineNumberInternal(LogLevel log_level, const char *filename, const char *function, const char *format, ...)
{
    //    va_list args;
    //    va_start(args, format);
    //    vprintf(format, args);
    //    va_end(args);
}

//
//  Main that invokes tests
//

int main(int argc, char **argv)
{
    //  Initialize the software RNGs - needed for UUIDs which are used everywhere.

    InitializeSWRandomNumberGenerators(MurmurHash64ASeed(1), minstd::xoroshiro128_plus_plus::seed_type(2, 3));

    //  Run the tests

    return CommandLineTestRunner::RunAllTests(argc, argv);
}
