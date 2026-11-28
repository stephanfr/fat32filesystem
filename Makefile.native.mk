# Copyright 2026 Stephan Friedl. All rights reserved.
# Use of this source code is governed by a BSD-style
# license that can be found in the LICENSE file.

include Makefile.toolchain.native.mk

MINIMALCLIB_DIR ?= ../minimalclib
MINIMALSTDIO_DIR ?= ../minimalstdio
MINIMALSTDLIB_DIR ?= ../minimalstdlib
BAREMETALBASE_DIR ?= ../baremetalbase
RPIBAREMETALOS_DIR ?= ../../rpibaremetalos

CPP_SRC_DIR := src

OBJ_DIR := build/$(NATIVE_BUILD_DIR)
LIB_DIR := lib/$(NATIVE_BUILD_DIR)

LIB := $(LIB_DIR)/libfat32filesystem.a
CPP_SRC := $(wildcard $(CPP_SRC_DIR)/*.cpp)
CPP_OBJ := $(CPP_SRC:$(CPP_SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
CPP_DEP := $(CPP_OBJ:.o=.d)
DEPFLAGS := -MMD -MP

INCLUDE_DIRS := -Iinclude -I$(RPIBAREMETALOS_DIR)/kernel/include -I$(RPIBAREMETALOS_DIR)/include -I$(BAREMETALBASE_DIR)/include -I$(MINIMALCLIB_DIR)/include -I$(MINIMALSTDIO_DIR)/include -I$(MINIMALSTDLIB_DIR)/include $(INCLUDE_DIRS)

$(LIB): $(CPP_OBJ)
	$(AR) rcs $(LIB) $(CPP_OBJ)

$(OBJ_DIR)/%.o: $(CPP_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(OBJ_DIR) $(LIB_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(DEPFLAGS) -c $< -o $@

-include $(CPP_DEP)

lib: $(LIB)

native: lib

clean:
	/bin/rm $(LIB_DIR)/*.* $(OBJ_DIR)/*.o $(OBJ_DIR)/*.d > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(LIB_DIR) > /dev/null 2> /dev/null || true
