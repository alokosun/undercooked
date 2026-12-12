# undercooked
A two-player networked cooking game using TCP/UDP socket programming and a Raspberry Pi server. Operates using two files:
- `host.out` - runs a host. Compiled for the Raspberry Pi's AARM64 architecture in `build/host/host.out`
- `client.out/client.exe {IPv4 address}` - connects to the specified IP address. If argument not included, defualts to loopback address 128.0.0.1. `build/linux/client.out` is for Linux, and `build/windows/client.exe` is for Windows. Both programs should run identically even though they compile differently.

# Compilation and Build Guide

# 0. Quick Reference

| Command | Purpose |
|---|---|
| `make` | Compile all targets |
| `make host` | Compile Raspberry Pi host |
| `make linux` | Compile Linux client |
| `make windows` | Compile Windows client |
| `make test` | Compile Linux tests |
| `make test-windows` | Compile Windows tests |
| `make clean` | Remove build directory |
| `make -j$(nproc)` | Parallel compilation |
| `pkg-config --modversion sfml-graphics` | Check Linux SFML version |
| `x86_64-w64-mingw32-g++ --version` | Check Windows compiler |
| `aarch64-linux-gnu-g++ --version` | Check Raspberry Pi compiler |

**Recommended workflow:**

For normal development, compile the project using:

```bash
make -j$(nproc)
```

For a clean rebuild:

```bash
make clean && make -j$(nproc)
```

This produces the Raspberry Pi host, Linux client, and Windows client in their respective build directories.

## 1. Overview

This project uses a Makefile to compile the same codebase for three different environments:

| Target | Compiler | Output |
|---|---|---|
| Raspberry Pi host | `aarch64-linux-gnu-g++` | `build/host/host.out` |
| Linux client | `g++` | `build/linux/client.out` |
| Windows client | `x86_64-w64-mingw32-g++` | `build/windows/client.exe` |
| Linux tests | `g++` | `build/tests/test-general.out` |
| Windows tests | `x86_64-w64-mingw32-g++` | `build/tests/windows/test-general.exe` |

The project uses:
- **C++17** as the language standard.
- **GCC** for native Linux compilation.
- **MinGW-w64** for Windows cross-compilation.
- **AArch64 GCC** for Raspberry Pi compilation.
- **SFML 2.5.1** for client-side graphics and window management.

The Windows executable is cross-compiled from Linux using MinGW. This means Windows does not need to be running during compilation.

---

# 2. Installing the Required Compilers

The following instructions assume Ubuntu or WSL Ubuntu.

Update the package manager:

```bash
sudo apt update
sudo apt upgrade
```

Install the native Linux compiler and build tools:

```bash
sudo apt install build-essential make cmake pkg-config git
```

Install the Raspberry Pi cross-compiler:

```bash
sudo apt install g++-aarch64-linux-gnu
```

Install the Windows cross-compiler:

```bash
sudo apt install g++-mingw-w64-x86-64
```

Verify the compilers:

```bash
g++ --version
aarch64-linux-gnu-g++ --version
x86_64-w64-mingw32-g++ --version
```

All three commands should return compiler version information.

---

# 3. Installing SFML 2.5.1 on Linux

The Linux client uses the native Ubuntu installation of SFML. For most distributions of Linux, APT does not provide SFML version 2.5.1, so it must be built manually.

First, install the dependencies:

```bash
sudo apt install \
    build-essential \
    cmake \
    libx11-dev \
    libxrandr-dev \
    libxcursor-dev \
    libxi-dev \
    libudev-dev \
    libfreetype6-dev \
    libopenal-dev \
    libflac-dev \
    libvorbis-dev \
    libgl1-mesa-dev \
    libegl1-mesa-dev
```

Download the SFML 2.5.1 source code from:

https://www.sfml-dev.org/download/sfml/2.5.1/

Alternatively, clone the official repository:

```bash
git clone --branch 2.5.1 \
    https://github.com/SFML/SFML.git
```

Navigate into the source directory:

```bash
cd SFML
```

Create a separate build directory:

```bash
mkdir build
cd build
```

Configure SFML using CMake:

```bash
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr/local \
    -DSFML_BUILD_EXAMPLES=OFF
```

Compile and install:

```bash
cmake --build . -j$(nproc)
sudo cmake --install .
```

Update the dynamic library cache:

```bash
sudo ldconfig
```

Verify the installation:

```bash
pkg-config --modversion sfml-graphics
```

The expected output is:

```text
2.5.1
```

The Makefile automatically locates the Linux SFML installation using `pkg-config`, so no additional include or library paths should be necessary.

---

# 4. Installing SFML 2.5.1 for Windows

The Windows client is compiled using MinGW-w64 from within WSL.

Unlike Linux, the Windows build requires a separate SFML installation specifically compiled for the Windows target.

The Makefile expects this installation to be located at:

```text
/opt/sfml-windows/
```

The directory should contain:

```text
/opt/sfml-windows/
├── include/
│   └── SFML/
├── lib/
│   ├── libsfml-graphics.a
│   ├── libsfml-window.a
│   └── libsfml-system.a
└── bin/
    ├── sfml-graphics-2.dll
    ├── sfml-window-2.dll
    └── sfml-system-2.dll
```

The exact DLL filenames may vary depending on the build configuration.

### Important: Compiler compatibility

The official SFML 2.5.1 Windows downloads include a 64-bit MinGW package compiled with GCC 7.3.0 (SEH).

However, the Makefile uses:

```bash
x86_64-w64-mingw32-g++
```

The precompiled SFML libraries must be compatible with the actual MinGW compiler and runtime being used.

Matching the architecture alone is not sufficient. Different MinGW builds can use incompatible runtimes and exception-handling configurations.

For this project, building SFML from source using the same MinGW cross-compiler is the most reliable approach.

### Step 1: Download SFML 2.5.1 source

Download the source code:

https://www.sfml-dev.org/download/sfml/2.5.1/

Or clone it:

```bash
git clone --branch 2.5.1 \
    https://github.com/SFML/SFML.git
```

### Step 2: Create a Windows cross-compilation toolchain file

Inside the SFML source directory, create a file called:

```text
mingw-toolchain.cmake
```

Add the following:

```cmake
set(CMAKE_SYSTEM_NAME Windows)

set(CMAKE_C_COMPILER
    x86_64-w64-mingw32-gcc)

set(CMAKE_CXX_COMPILER
    x86_64-w64-mingw32-g++)

set(CMAKE_RC_COMPILER
    x86_64-w64-mingw32-windres)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)

set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
```

This tells CMake to generate Windows binaries using the MinGW cross-compiler rather than the native Linux compiler.

### Step 3: Configure SFML

From the SFML source directory:

```bash
mkdir build-windows
cd build-windows
```

Configure the build:

```bash
cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=../mingw-toolchain.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/opt/sfml-windows \
    -DBUILD_SHARED_LIBS=ON \
    -DSFML_BUILD_EXAMPLES=OFF
```

This configures a 64-bit Windows SFML build with dynamically linked libraries.

### Step 4: Compile and install

Compile SFML:

```bash
cmake --build . -j$(nproc)
```

Install the resulting files:

```bash
sudo cmake --install .
```

After installation, the headers, libraries, and DLLs should be located under:

```text
/opt/sfml-windows/
```

The Makefile uses this directory automatically.

### Step 5: Verify the installation

Check the library directory:

```bash
ls /opt/sfml-windows/lib
```

Check the runtime DLL directory:

```bash
ls /opt/sfml-windows/bin
```

Check that the import libraries are compatible with the target architecture:

```bash
file /opt/sfml-windows/lib/libsfml-system.a
```

The output should identify an archive containing Windows object files, rather than Linux ELF object files.

---

# 5. Compiling the Project

Run all commands from the root project directory, where the Makefile is located.

### Compile everything

```bash
make
```

Or explicitly:

```bash
make all
```

This compiles:
1. Raspberry Pi host.
2. Linux client.
3. Windows client.

### Compile individual targets

**Raspberry Pi host:**

```bash
make host
```

**Linux client:**

```bash
make linux
```

**Windows client:**

```bash
make windows
```

### Compile test programs

**Linux tests:**

```bash
make test
```

**Windows tests:**

```bash
make test-windows
```

### Compile using multiple CPU cores

To speed up compilation, use:

```bash
make -j$(nproc)
```

For an individual target:

```bash
make -j$(nproc) windows
```

---

# 6. Running the Compiled Programs

After successful compilation, the executables are located in the following directories:

| Program | Location |
|---|---|
| Raspberry Pi host | `build/host/host.out` |
| Linux client | `build/linux/client.out` |
| Windows client | `build/windows/client.exe` |
| Linux tests | `build/tests/test-general.out` |
| Windows tests | `build/tests/windows/test-general.exe` |

### Running the Raspberry Pi host

Copy the executable to the Raspberry Pi:

```bash
scp build/host/host.out rpi@RPI-imposter.local:~/
```

Then connect to the Raspberry Pi:

```bash
ssh rpi@RPI-imposter.local
```

Run the host:

```bash
chmod +x host.out
./host.out
```

### Running the Linux client

From WSL:

```bash
./build/linux/client.out
```

### Running the Windows client

The Windows executable can be launched directly from Windows.

From WSL, open its directory:

```bash
explorer.exe build/windows
```

Alternatively, launch it using:

```bash
./build/windows/client.exe
```

The Makefile automatically copies the SFML DLLs and MinGW runtime DLLs into `build/windows/` after linking.

These DLLs must remain accessible alongside the executable when running it on Windows.

---

# 7. Cleaning the Build

To remove all previously compiled object files and executables:

```bash
make clean
```

This deletes the entire `build/` directory.

The next compilation will rebuild the project from scratch.

For example:

```bash
make clean
make -j$(nproc)
```

This is particularly useful after changing compiler versions, changing SFML installations, or modifying compiler flags.

---

# 8. Common Compilation Problems

### SFML not found on Linux

Example:

```text
Error: Linux SFML not found.
```

Check that SFML is installed:

```bash
pkg-config --modversion sfml-graphics
```

If the command fails, verify that the SFML pkg-config files are installed and accessible.

### Undefined references to SFML functions

This generally indicates that the linker cannot find the required SFML libraries or that the libraries are incompatible with the compiler.

Check:

```bash
ls /opt/sfml-windows/lib
```

For Linux, check:

```bash
pkg-config --libs sfml-graphics
```

### Windows DLL errors

If Windows reports that an SFML DLL cannot be found, verify that the required DLLs exist in:

```text
build/windows/
```

Also verify that the MinGW runtime DLLs were copied successfully.

### Windows linker errors

Errors such as:

```text
undefined reference to ...
```

may indicate a mismatch between the MinGW compiler and the SFML libraries.

Verify that:
- SFML was built for 64-bit Windows.
- SFML was compiled with the same MinGW toolchain.
- The correct import libraries are being linked.
- The SFML version is 2.5.1.

### Raspberry Pi compiler not found

Verify that the cross-compiler is installed:

```bash
which aarch64-linux-gnu-g++
```

If it is missing:

```bash
sudo apt install g++-aarch64-linux-gnu
```

---
