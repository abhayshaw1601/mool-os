#include "vfs.h"
#include "vga.h"

static vfs_node_t* vfs_root = 0;
static vfs_node_t  console_node;
static vfs_node_t* fd_table[VFS_MAX_FDS];

static uint32_t console_write(vfs_node_t* node, uint32_t offset, uint32_t size, const uint8_t* buf) {
    (void)node;
    (void)offset;
    for (uint32_t i = 0; i < size; i++) {
        vga_putchar((char)buf[i]);
    }
    return size;
}

static uint32_t console_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf) {
    (void)node;
    (void)offset;
    (void)size;
    (void)buf;
    return 0;
}

void vfs_init(void) {
    for (int i = 0; i < VFS_MAX_FDS; i++) {
        fd_table[i] = 0;
    }

    console_node.name[0] = 'c';
    console_node.name[1] = 'o';
    console_node.name[2] = 'n';
    console_node.name[3] = '\0';
    console_node.flags   = VFS_FILE;
    console_node.inode   = 0;
    console_node.length  = 0;
    console_node.impl    = 0;
    console_node.read    = console_read;
    console_node.write   = console_write;
    console_node.open    = 0;
    console_node.close   = 0;
    console_node.readdir = 0;
    console_node.finddir = 0;

    /* Default file descriptors: 0=stdin, 1=stdout, 2=stderr */
    fd_table[0] = &console_node;
    fd_table[1] = &console_node;
    fd_table[2] = &console_node;
}

void vfs_set_root(vfs_node_t* root) {
    vfs_root = root;
}

vfs_node_t* vfs_get_root(void) {
    return vfs_root;
}

vfs_node_t* vfs_get_fd(int fd) {
    if (fd < 0 || fd >= VFS_MAX_FDS) {
        return 0;
    }
    return fd_table[fd];
}

uint32_t vfs_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf) {
    if (node != 0 && node->read != 0) {
        return node->read(node, offset, size, buf);
    }
    return 0;
}

uint32_t vfs_write(vfs_node_t* node, uint32_t offset, uint32_t size, const uint8_t* buf) {
    if (node != 0 && node->write != 0) {
        return node->write(node, offset, size, buf);
    }
    return 0;
}

void vfs_open(vfs_node_t* node) {
    if (node != 0 && node->open != 0) {
        node->open(node);
    }
}

void vfs_close(vfs_node_t* node) {
    if (node != 0 && node->close != 0) {
        node->close(node);
    }
}

vfs_node_t* vfs_readdir(vfs_node_t* node, uint32_t index) {
    if (node != 0 && (node->flags & VFS_DIR) && node->readdir != 0) {
        return node->readdir(node, index);
    }
    return 0;
}

vfs_node_t* vfs_finddir(vfs_node_t* node, const char* name) {
    if (node != 0 && (node->flags & VFS_DIR) && node->finddir != 0) {
        return node->finddir(node, name);
    }
    return 0;
}
