# ==========================================
# Compiler configuration
# ==========================================

HOST_CXX    ?= aarch64-linux-gnu-g++
LINUX_CXX   ?= g++
WINDOWS_CXX ?= x86_64-w64-mingw32-g++

# ==========================================
# Compiler flags
# ==========================================

CPPFLAGS = -Iinclude -Ishared
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# ==========================================
# Windows system libraries
# ==========================================

WINDOWS_LIBS = \
	-lws2_32 \
	-static-libgcc \
	-static-libstdc++

# ==========================================
# SFML configuration
# ==========================================

# Linux SFML: native Ubuntu installation
SFML_PKG ?= sfml-graphics

SFML_CFLAGS := $(shell pkg-config --cflags $(SFML_PKG))
SFML_LIBS   := $(shell pkg-config --libs $(SFML_PKG))

# Windows SFML: MinGW-compatible Windows build
WINDOWS_SFML_ROOT ?= /opt/sfml-windows

WINDOWS_SFML_CFLAGS = \
	-I$(WINDOWS_SFML_ROOT)/include

WINDOWS_SFML_LIBS = \
	-L$(WINDOWS_SFML_ROOT)/lib \
	-lsfml-graphics \
	-lsfml-window \
	-lsfml-system \
	-lopengl32 \
	-lwinmm \
	-lgdi32

# MinGW runtime DLL locations
WINDOWS_LIBSTDCPP_DLL = $(shell $(WINDOWS_CXX) -print-file-name=libstdc++-6.dll)
WINDOWS_LIBGCC_DLL = $(shell $(WINDOWS_CXX) -print-file-name=libgcc_s_seh-1.dll)

# ==========================================
# Source files
# ==========================================

COMMON_SRC = \
	shared/api.cpp \
	shared/GameState.cpp \
	shared/Item.cpp \
	shared/Map.cpp \
	shared/net-common.cpp \
	shared/net-platform.cpp \
	shared/Order.cpp \
	shared/packetmaker.cpp \
	shared/Player.cpp \
	shared/Station.cpp \
	shared/string_helpers.cpp

# Raspberry Pi host
HOST_SRC = \
	server/main.cpp

# Client
CLIENT_SRC = \
	client/main.cpp \
	client/LobbyRenderer.cpp \
	client/GameRenderer.cpp

# Test programs
TEST_GEN_SRC = tests/test-main.cpp
TEST_GEN_WINDOWS_SRC = tests/test-main.cpp

# ==========================================
# Object files
# ==========================================

HOST_OBJ = $(patsubst %.cpp,build/host/%.o,$(COMMON_SRC) $(HOST_SRC))

LINUX_OBJ = $(patsubst %.cpp,build/linux/%.o,$(COMMON_SRC) $(CLIENT_SRC))

WINDOWS_OBJ = $(patsubst %.cpp,build/windows/%.o,$(COMMON_SRC) $(CLIENT_SRC))

TEST_GEN_OBJ = $(patsubst %.cpp,build/tests/%.o,$(COMMON_SRC) $(TEST_GEN_SRC))

TEST_GEN_WINDOWS_OBJ = $(patsubst %.cpp,build/tests/windows/%.o,$(COMMON_SRC) $(TEST_GEN_WINDOWS_SRC))

# ==========================================
# Build targets
# ==========================================

.PHONY: all host linux windows test test-windows clean check-linux-sfml

all: host linux windows

# ------------------------------------------
# Check Linux SFML installation
# ------------------------------------------

check-linux-sfml:
	@pkg-config --exists $(SFML_PKG) || \
		(echo "Error: Linux SFML not found. Install it with:"; \
		 echo "  sudo apt install libsfml-dev"; exit 1)

# ------------------------------------------
# Raspberry Pi host
# ------------------------------------------

host: build/host/host.out

build/host/host.out: $(HOST_OBJ)
	mkdir -p $(dir $@)
	$(HOST_CXX) $^ -o $@

# ------------------------------------------
# Linux client
# ------------------------------------------

linux: check-linux-sfml build/linux/client.out

build/linux/client.out: $(LINUX_OBJ)
	mkdir -p $(dir $@)
	$(LINUX_CXX) $^ -o $@ $(SFML_LIBS)

# ------------------------------------------
# Windows client
# ------------------------------------------

windows: build/windows/client.exe

build/windows/client.exe: $(WINDOWS_OBJ)
	mkdir -p $(dir $@)

	# Link Windows executable
	$(WINDOWS_CXX) $^ -o $@ $(WINDOWS_SFML_LIBS) $(WINDOWS_LIBS)

	# Copy SFML runtime DLLs
	cp $(WINDOWS_SFML_ROOT)/bin/*.dll build/windows/

	# Copy MinGW runtime DLLs
	cp "$(WINDOWS_LIBSTDCPP_DLL)" build/windows/
	cp "$(WINDOWS_LIBGCC_DLL)" build/windows/

# ------------------------------------------
# Linux tests
# ------------------------------------------

test: build/tests/test-general.out

build/tests/test-general.out: $(TEST_GEN_OBJ)
	mkdir -p $(dir $@)
	$(LINUX_CXX) $^ -o $@

# ------------------------------------------
# Windows tests
# ------------------------------------------

test-windows: build/tests/windows/test-general.exe

build/tests/windows/test-general.exe: $(TEST_GEN_WINDOWS_OBJ)
	mkdir -p $(dir $@)
	$(WINDOWS_CXX) $^ -o $@ $(WINDOWS_LIBS)

# ==========================================
# Compilation rules
# ==========================================

# Raspberry Pi host
build/host/%.o: %.cpp
	mkdir -p $(dir $@)
	$(HOST_CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-DHOST_BUILD -MMD -MP -c $< -o $@

# Linux client
build/linux/%.o: %.cpp
	mkdir -p $(dir $@)
	$(LINUX_CXX) $(CPPFLAGS) $(CXXFLAGS) $(SFML_CFLAGS) \
		-DCLIENT_BUILD -MMD -MP -c $< -o $@

# Windows client
build/windows/%.o: %.cpp
	mkdir -p $(dir $@)
	$(WINDOWS_CXX) $(CPPFLAGS) $(CXXFLAGS) $(WINDOWS_SFML_CFLAGS) \
		-DCLIENT_BUILD -MMD -MP -c $< -o $@

# Linux tests
build/tests/%.o: %.cpp
	mkdir -p $(dir $@)
	$(LINUX_CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-DTEST_BUILD -MMD -MP -c $< -o $@

# Windows tests
build/tests/windows/%.o: %.cpp
	mkdir -p $(dir $@)
	$(WINDOWS_CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-DTEST_BUILD -MMD -MP -c $< -o $@

# ==========================================
# Automatically include generated dependencies
# ==========================================

-include $(HOST_OBJ:.o=.d)
-include $(LINUX_OBJ:.o=.d)
-include $(WINDOWS_OBJ:.o=.d)
-include $(TEST_GEN_OBJ:.o=.d)
-include $(TEST_GEN_WINDOWS_OBJ:.o=.d)

# ==========================================
# Cleanup
# ==========================================

clean:
	rm -rf build