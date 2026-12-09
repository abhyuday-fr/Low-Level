extern "C" void _start() {
  constexpr char message[] = {"Hello, World\n"};

  asm volatile("syscall"
               :
               : "a"(1), "D"(1), "S"(message),
                 "d"(sizeof(message) - 1) // -1 because of null terminator
               : "rcx", "r11", "memory");

  asm volatile("syscall" ::"a"(60), "D"(0));
}
