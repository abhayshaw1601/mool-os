#ifndef VFS_H
#define VFS_H

#include <stdint.h>

#define VFS_FILE 0x01
#define VFS_DIR  0x02

#define VFS_MAX_FDS 16

struct vfs_node;

typedef uint32_t (*vfs_read_t)(struct vfs_node* node, uint32_t offset, uint32_t size, uint8_t* buf);
typedef uint32_t (*vfs_write_t)(struct vfs_node* node, uint32_t offset, uint32_t size, const uint8_t* buf);
typedef void     (*vfs_open_t)(struct vfs_node* node);
typedef void     (*vfs_close_t)(struct vfs_node* node);
typedef struct vfs_node* (*vfs_readdir_t)(struct vfs_node* node, uint32_t index);
typedef struct vfs_node* (*vfs_finddir_t)(struct vfs_node* node, const char* name);

typedef struct vfs_node {
    char          name[128];
    uint32_t      flags;
    uint32_t      inode;
    uint32_t      length;
    void*         impl;
    vfs_read_t    read;
    vfs_write_t   write;
    vfs_open_t    open;
    vfs_close_t   close;
    vfs_readdir_t readdir;
    vfs_finddir_t finddir;
} vfs_node_t;

void vfs_init(void);
void vfs_set_root(vfs_node_t* root);
vfs_node_t* vfs_get_root(void);
vfs_node_t* vfs_get_fd(int fd);

uint32_t vfs_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf);
uint32_t vfs_write(vfs_node_t* node, uint32_t offset, uint32_t size, const uint8_t* buf);
void vfs_open(vfs_node_t* node);
void vfs_close(vfs_node_t* node);
vfs_node_t* vfs_readdir(vfs_node_t* node, uint32_t index);
vfs_node_t* vfs_finddir(vfs_node_t* node, const char* name);

#endif
