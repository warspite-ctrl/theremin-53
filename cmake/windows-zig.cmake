# SPDX-License-Identifier: GPL-3.0-or-later
# builds the Windows version on Linux with the zig compiler (pip install ziglang); set ZIG_WRAP to the folder cmake/zig
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(W "$ENV{ZIG_WRAP}")
set(CMAKE_C_COMPILER ${W}/cc)
set(CMAKE_CXX_COMPILER ${W}/c++)
set(CMAKE_AR ${W}/ar)
set(CMAKE_RANLIB ${W}/ranlib)
set(CMAKE_RC_COMPILER ${W}/rc)
