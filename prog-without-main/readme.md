## Program without `main` function

This program bypasses the C++ runtime startup (`crt0` / `crt1`) and the C standard library (`libc`), talking directly to the Linux kernel via raw x86-64 system calls.

### compile and run the program

```bash
g++ -nostdlib -fno-stack-protector main.cpp -o main
```

### Why everything is written this way

- **`extern "C" void _start()`:** C++ name-mangles function names (turning `_start` into something like `_Z6_startv`), while the linker looks for the exact symbol `_start` as the default ELF entry point. `extern "C"` disables name mangling so the symbol stays `_start`.
    
- **No `main()` needed:** Normally, runtime startup code initializes globals, sets up I/O streams, and calls `main(argc, argv)`, then passes `main`'s return value to `exit()`. By defining `_start` directly, `_start` itself is the entry point.
    
- **`-nostdlib`:** Tells `g++` not to link standard startup files or standard libraries (such as `libc` and `libstdc++`). Because `libc` isn't linked, standard functions like `std::cout` or `printf` are unavailable—which is why raw syscalls are used instead.
    
- **`constexpr char message[] = {"Hello, World\n"};`:** Stores the string as a local stack byte array with a known compile-time size (`sizeof(message)` includes the trailing `'\0'` null terminator).
    
- **`sizeof(message) - 1`:** Excludes the trailing null byte `'\0'` so `write` only outputs the 13 characters of `"Hello, World\n"`.
    
- **First `asm volatile("syscall" ...)` (`sys_write`):** On x86-64 Linux, `syscall` reads arguments from specific CPU registers:
    
    - `"a"(1)` (`rax = 1`): syscall number for `write`.
        
    - `"D"(1)` (`rdi = 1`): file descriptor `1` (`stdout`).
        
    - `"S"(message)` (`rsi = message`): pointer to the buffer.
        
    - `"d"(sizeof(message) - 1)` (`rdx = 13`): byte count to write.
        
- **Clobbers (`"rcx"`, `"r11"`, `"memory"`):** The x86-64 `syscall` instruction overwrites `rcx` (saves `rip`) and `r11` (saves `rflags`), so listing them tells GCC not to rely on their prior values across the instruction. `"memory"` tells GCC that memory state may be read/affected and prevents unwanted reordering around the syscall.
    
- **Second `asm volatile("syscall" ::"a"(60), "D"(0))` (`sys_exit`):** Syscall `60` is `exit` with status `0` in `rdi`. Without an explicit `exit` syscall, execution would fall off the end of `_start` into unmapped/invalid memory and crash with a segmentation fault (`SIGSEGV`).
    
- **`-fno-stack-protection`:** Normally, GCC emits stack-canary checks that read a guard value from thread-local storage (`%fs:0x28`) and call `__stack_chk_fail` if corrupted. Without `libc` and full runtime/TLS setup, stack protector code can fail to link or crash at startup.
