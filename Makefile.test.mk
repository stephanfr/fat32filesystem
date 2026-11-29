# Copyright 2026 Stephan Friedl. All rights reserved.
# Use of this source code is governed by a BSD-style
# license that can be found in the LICENSE file.

include Makefile.toolchain.native.mk

ifneq ($(wildcard /opt/cpputest/include/CppUTest/TestHarness.h),)
CPPUTEST_PATH := /opt/cpputest
endif

MINIMALCLIB_DIR ?= ../minimalclib
MINIMALSTDIO_DIR ?= ../minimalstdio
MINIMALSTDLIB_DIR ?= ../minimalstdlib
BAREMETALBASE_DIR ?= ../baremetalbase
RPIBAREMETALOS_DIR ?= ../../rpibaremetalos

SRC_ROOT := src
#  The OS keeps these sources in kernel/src/c, or in src/c in checkouts without a kernel directory
SUPPORT_SRC_ROOT := $(RPIBAREMETALOS_DIR)/$(if $(wildcard $(RPIBAREMETALOS_DIR)/kernel/src/c),kernel/src/c,src/c)
CPP_TEST_SRC_ROOT := test/src
TEST_BUILD_ROOT := test/build
OBJ_DIR := $(TEST_BUILD_ROOT)
TEST_OBJ_DIR := $(TEST_BUILD_ROOT)

CPP_TEST_SRC_DIRS := test/src test/src/filesystem test/src/filesystem/fat32_filesystem test/src/utility

DEP_CPP_SRC := $(wildcard $(SRC_ROOT)/*.cpp)
SUPPORT_CPP_SRC := $(SUPPORT_SRC_ROOT)/platform/platform_sw_rngs.cpp \
			   $(SUPPORT_SRC_ROOT)/services/os_entity_registry.cpp \
			   $(SUPPORT_SRC_ROOT)/services/murmur_hash.cpp \
			   $(SUPPORT_SRC_ROOT)/services/uuid.cpp

CPP_SRC := $(DEP_CPP_SRC) $(SUPPORT_CPP_SRC)
CPP_TEST_SRC := $(foreach sdir,$(CPP_TEST_SRC_DIRS),$(wildcard $(sdir)/*.cpp))

DEP_OBJ := $(patsubst $(SRC_ROOT)/%.cpp,$(TEST_BUILD_ROOT)/src/%.o,$(DEP_CPP_SRC))
SUPPORT_OBJ := $(patsubst $(SUPPORT_SRC_ROOT)/%.cpp,$(TEST_BUILD_ROOT)/support/%.o,$(SUPPORT_CPP_SRC))
OBJ := $(DEP_OBJ) $(SUPPORT_OBJ)
TEST_OBJ := $(patsubst $(CPP_TEST_SRC_ROOT)/%.cpp,$(TEST_BUILD_ROOT)/%.o,$(CPP_TEST_SRC))

TEST_BUILD_DIRS := $(sort $(dir $(OBJ)) $(dir $(TEST_OBJ)))

TEST_EXE := $(TEST_OBJ_DIR)/cpputest_main.exe

INCLUDE_DIRS := -Iinclude -I$(RPIBAREMETALOS_DIR)/kernel/include -I$(RPIBAREMETALOS_DIR)/include -I$(BAREMETALBASE_DIR)/include -I$(MINIMALSTDIO_DIR)/include -I$(MINIMALCLIB_DIR)/include -I$(MINIMALSTDLIB_DIR)/include $(INCLUDE_DIRS) -I$(CPPUTEST_PATH)/include
LDFLAGS += -L$(MINIMALCLIB_DIR)/lib/$(NATIVE_BUILD_DIR) -L$(MINIMALSTDIO_DIR)/lib/$(NATIVE_BUILD_DIR) -L$(MINIMALSTDLIB_DIR)/lib/$(NATIVE_BUILD_DIR) -L$(CPPUTEST_PATH)/lib
LDLIBS = -lCppUTest -lCppUTestExt -lminimalclib -lminimalstdio -lminimalstdlib

CDEFINES += -D__NO_LOGGING__

.PRECIOUS: $(TEST_EXE)

test: clean checkdirs $(TEST_EXE)

$(TEST_EXE): $(TEST_OBJ) $(OBJ)
	$(LD) $(OBJ) $(TEST_OBJ) $(LDFLAGS) $(LDLIBS) $(TEST_LIB) -o $(TEST_EXE)
	./$(TEST_EXE)

$(TEST_BUILD_ROOT)/src/%.o: $(SRC_ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(CDEFINES) -c $< -o $@

$(TEST_BUILD_ROOT)/support/%.o: $(SUPPORT_SRC_ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(CDEFINES) -c $< -o $@

$(TEST_BUILD_ROOT)/%.o: $(CPP_TEST_SRC_ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(CDEFINES) -c $< -o $@

checkdirs: $(TEST_BUILD_DIRS)

$(TEST_BUILD_DIRS):
	@mkdir -p $@

clean:
	@rm -rf $(TEST_BUILD_ROOT)

echo:
	@echo "CPP Sources:            " $(CPP_SRC)
	@echo "CPP Test Sources:       " $(CPP_TEST_SRC)
	@echo "Object Files:           " $(OBJ)
	@echo "CPP Test Object Files:  " $(TEST_OBJ)

#  Coverage and sanitizer builds.  Target-specific variables propagate to prerequisites, so
#      every object and the link pick them up.  Use '=' (deferred), not ':='.

.PHONY: coverage asan tsan

coverage: TEST_CPP_FLAGS = $(COVERAGE_CPP_FLAGS)
coverage: TEST_OPTIMIZATION_FLAGS = $(COVERAGE_OPTIMIZATION_FLAGS)
coverage: LDFLAGS += --coverage
coverage: test
	gcov -r -n -o $(TEST_BUILD_ROOT)/src $(SRC_ROOT)/*.cpp | grep -A1 "^File '$(SRC_ROOT)/"

#  ASan cannot see allocations made through __os_dynamic_heap_resource - the test heap is a
#      static array carved by single_block_memory_heap.  This target is for UBSan and stack
#      faults, not heap lifetime bugs inside that array.

asan: TEST_CPP_FLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
asan: TEST_OPTIMIZATION_FLAGS = -O1
asan: LDFLAGS += -fsanitize=address,undefined
asan: test

# -no-pie keeps segments below TSan's shadow region when kernel mmap_rnd_bits=32
tsan: TEST_CPP_FLAGS += -fsanitize=thread -fno-omit-frame-pointer
tsan: TEST_OPTIMIZATION_FLAGS = -O1
tsan: LDFLAGS += -fsanitize=thread -no-pie
tsan: test

#  Optional: merged per-file coverage for sources AND headers.  Requires `pip install gcovr`.
.PHONY: coverage-full
coverage-full: coverage
	gcovr -r . --filter 'src/' --filter 'include/' $(TEST_BUILD_ROOT)