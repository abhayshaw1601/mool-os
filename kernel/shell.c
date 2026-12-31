#include "shell.h"
#include "string.h"
#include "timer.h"
#include "pmm.h"
#include "thread.h"
#include "vfs.h"
#include "elf.h"
#include "usermode.h"
#include "vga.h"

#define SHELL_BUF_SIZE 128

static char input_buf[SHELL_BUF_SIZE];
static int  input_len = 0;

static void print_prompt(void) {
    vga_puts("mool> ");
}

static void print_uint(uint32_t value) {
    char tmp[11];
    int i = 0;

    if (value == 0) {
        vga_putchar('0');
        return;
    }

    while (value > 0) {
        tmp[i++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (i > 0) {
        vga_putchar(tmp[--i]);
    }
}

static void execute_command(const char* cmd) {
    if (cmd[0] == '\0') {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        vga_puts("Available commands:\n");
        vga_puts("  help         - list available commands\n");
        vga_puts("  clear        - clear the screen\n");
        vga_puts("  echo <text>  - print text back to screen\n");
        vga_puts("  uptime       - show elapsed seconds since boot\n");
        vga_puts("  mem          - show physical memory stats\n");
        vga_puts("  threads      - show active kernel thread count\n");
        vga_puts("  ls           - list files in initrd\n");
        vga_puts("  cat <file>   - display contents of a file\n");
        vga_puts("  ps           - show active tasks\n");
        vga_puts("  exec <prog>  - load and run an ELF binary from initrd\n");
    } else if (strcmp(cmd, "clear") == 0) {
        vga_clear();
    } else if (strncmp(cmd, "echo ", 5) == 0) {
        vga_puts(cmd + 5);
        vga_putchar('\n');
    } else if (strcmp(cmd, "echo") == 0) {
        vga_putchar('\n');
    } else if (strcmp(cmd, "uptime") == 0) {
        vga_puts("Uptime: ");
        print_uint(timer_get_seconds());
        vga_puts("s\n");
    } else if (strcmp(cmd, "mem") == 0) {
        uint32_t total_kb = pmm_get_total_kb();
        vga_puts("Total RAM:   ");
        print_uint(total_kb / 1024);
        vga_puts(" MB (");
        print_uint(total_kb);
        vga_puts(" KB)\n");
        vga_puts("Total frames: ");
        print_uint(pmm_get_total_frames());
        vga_putchar('\n');
        vga_puts("Used frames:  ");
        print_uint(pmm_get_used_frames());
        vga_putchar('\n');
        vga_puts("Free frames:  ");
        print_uint(pmm_get_free_frames());
        vga_putchar('\n');
    } else if (strcmp(cmd, "threads") == 0) {
        vga_puts("Active threads: ");
        print_uint(thread_count());
        vga_putchar('\n');
    } else if (strcmp(cmd, "ls") == 0) {
        vfs_node_t* root = vfs_get_root();
        if (root == 0) {
            vga_puts("No filesystem mounted.\n");
        } else {
            uint32_t i = 0;
            vfs_node_t* node;
            while ((node = vfs_readdir(root, i++)) != 0) {
                vga_puts(node->name);
                vga_puts(" (");
                print_uint(node->length);
                vga_puts(" bytes)\n");
            }
        }
    } else if (strncmp(cmd, "cat ", 4) == 0) {
        vfs_node_t* root = vfs_get_root();
        if (root == 0) {
            vga_puts("No filesystem mounted.\n");
        } else {
            vfs_node_t* node = vfs_finddir(root, cmd + 4);
            if (node == 0) {
                vga_puts("File not found: ");
                vga_puts(cmd + 4);
                vga_putchar('\n');
            } else {
                uint8_t buf[128];
                uint32_t offset = 0;
                uint32_t n;
                while ((n = vfs_read(node, offset, sizeof(buf), buf)) > 0) {
                    for (uint32_t i = 0; i < n; i++) {
                        vga_putchar((char)buf[i]);
                    }
                    offset += n;
                }
            }
        }
    } else if (strcmp(cmd, "ps") == 0) {
        vga_puts("Active tasks: ");
        print_uint(thread_count());
        vga_puts(" (current PID: ");
        thread_t* cur = thread_current();
        print_uint(cur ? cur->id : 0);
        vga_puts(")\n");
    } else if (strncmp(cmd, "exec ", 5) == 0) {
        vfs_node_t* root = vfs_get_root();
        if (root == 0) {
            vga_puts("No filesystem mounted.\n");
        } else {
            vfs_node_t* node = vfs_finddir(root, cmd + 5);
            if (node == 0) {
                vga_puts("Program not found: ");
                vga_puts(cmd + 5);
                vga_putchar('\n');
            } else {
                uint32_t entry = elf_load(node);
                if (entry == 0) {
                    vga_puts("Failed to load ELF binary.\n");
                } else {
                    usermode_run((void (*)(void))entry);
                }
            }
        }
    } else {
        vga_puts("Unknown command: ");
        vga_puts(cmd);
        vga_putchar('\n');
    }
}

void shell_init(void) {
    input_len = 0;
    input_buf[0] = '\0';
    print_prompt();
}

void shell_handle_char(char c) {
    if (c == '\b') {
        if (input_len > 0) {
            input_len--;
            input_buf[input_len] = '\0';
            vga_putchar('\b');
        }
        return;
    }

    if (c == '\n') {
        vga_putchar('\n');
        input_buf[input_len] = '\0';
        execute_command(input_buf);
        input_len = 0;
        input_buf[0] = '\0';
        print_prompt();
        return;
    }

    if (input_len < SHELL_BUF_SIZE - 1) {
        input_buf[input_len++] = c;
        vga_putchar(c);
    }
}
