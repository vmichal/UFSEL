/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2025 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This source file contains dummy definitions of some syscall-related functions so that the compiler (or linker)
 * does not complain about them missing. This is a very minimal setup, all function signatures are wrong.
 * 
 * Test whether this works and if not, replace these with less minimal but more legit definitions from syscalls.cpp
 * removed in commit 98d652d from ARB repo.
 * 
 */

/*
 * The provided dummy definitions are meant to silence errors such as the following:
 * C:/PROGRA~2/ARMGNU~1/142BCE~1.3RE/bin/../lib/gcc/arm-none-eabi/14.3.1/../../../../arm-none-eabi/bin/ld.exe: C:/PROGRA~2/ARMGNU~1/142BCE~1.3RE/bin/../lib/gcc/arm-none-eabi/14.3.1/../../../../arm-none-eabi/lib/thumb/v7e-m+fp/hard\libg_nano.a(libc_a-lseekr.o): in function `_lseek_r':
 * lseekr.c:(.text._lseek_r+0x10): warning: _lseek is not implemented and will always fail
 */

extern "C" {
    void _write() {}
    void _read() {}
    void _lseek() {}
    void _kill() {}
    void _isatty() {}
    void _getpid() {}
    void _close() {}
    void _fstat() {}
}
