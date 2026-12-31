#include "ulib.h"

int main(void) {
    const char msg[] = "Hello from Ring 3 ELF binary!\n";
    write(1, msg, sizeof(msg) - 1);
    return 0;
}
