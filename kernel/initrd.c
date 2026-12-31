#include "initrd.h"
#include "vfs.h"
#include "string.h"

#define MULTIBOOT2_MAGIC 0x36D76289U
#define MB2_TAG_END      0
#define MB2_TAG_MODULE   3

#define INITRD_MAGIC     0x4D4F4F4CU /* "MOOL" */
#define INITRD_MAX_FILES 32

struct mb2_header {
    uint32_t total_size;
    uint32_t reserved;
} __attribute__((packed));

struct mb2_tag {
    uint32_t type;
    uint32_t size;
} __attribute__((packed));

struct mb2_tag_module {
    uint32_t type;
    uint32_t size;
    uint32_t mod_start;
    uint32_t mod_end;
} __attribute__((packed));

typedef struct {
    char     name[64];
    uint32_t offset;
    uint32_t size;
} initrd_entry_t;

typedef struct {
    uint32_t magic;
    uint32_t count;
} initrd_header_t;

static uint8_t*       initrd_base = 0;
static initrd_entry_t* initrd_entries = 0;
static uint32_t       initrd_count = 0;

static vfs_node_t root_node;
static vfs_node_t file_nodes[INITRD_MAX_FILES];

static uint32_t initrd_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf) {
    uint32_t idx = node->inode;
    if (idx >= initrd_count) {
        return 0;
    }

    initrd_entry_t* e = &initrd_entries[idx];
    if (offset >= e->size) {
        return 0;
    }
    if (offset + size > e->size) {
        size = e->size - offset;
    }

    uint8_t* src = initrd_base + e->offset + offset;
    for (uint32_t i = 0; i < size; i++) {
        buf[i] = src[i];
    }
    return size;
}

static vfs_node_t* initrd_readdir(vfs_node_t* node, uint32_t index) {
    (void)node;
    if (index >= initrd_count) {
        return 0;
    }
    return &file_nodes[index];
}

static vfs_node_t* initrd_finddir(vfs_node_t* node, const char* name) {
    (void)node;
    for (uint32_t i = 0; i < initrd_count; i++) {
        if (strcmp(file_nodes[i].name, name) == 0) {
            return &file_nodes[i];
        }
    }
    return 0;
}

static uint32_t find_initrd_module(uint32_t mb_magic, uint32_t mb_info_addr) {
    if (mb_magic != MULTIBOOT2_MAGIC || mb_info_addr == 0) {
        return 0;
    }

    struct mb2_header* mb = (struct mb2_header*)mb_info_addr;
    uint32_t offset = sizeof(struct mb2_header);

    while (offset < mb->total_size) {
        struct mb2_tag* tag = (struct mb2_tag*)(mb_info_addr + offset);
        if (tag->type == MB2_TAG_END) {
            break;
        }
        if (tag->type == MB2_TAG_MODULE) {
            struct mb2_tag_module* mod = (struct mb2_tag_module*)tag;
            return mod->mod_start;
        }
        offset += (tag->size + 7U) & ~7U;
    }

    return 0;
}

int initrd_init(uint32_t mb_magic, uint32_t mb_info_addr) {
    uint32_t mod_start = find_initrd_module(mb_magic, mb_info_addr);
    if (mod_start == 0) {
        return 0;
    }

    initrd_header_t* hdr = (initrd_header_t*)mod_start;
    if (hdr->magic != INITRD_MAGIC) {
        return 0;
    }

    initrd_base    = (uint8_t*)mod_start;
    initrd_entries = (initrd_entry_t*)(mod_start + sizeof(initrd_header_t));
    initrd_count   = (hdr->count > INITRD_MAX_FILES) ? INITRD_MAX_FILES : hdr->count;

    root_node.name[0] = '/';
    root_node.name[1] = '\0';
    root_node.flags   = VFS_DIR;
    root_node.inode   = 0;
    root_node.length  = initrd_count;
    root_node.impl    = 0;
    root_node.read    = 0;
    root_node.write   = 0;
    root_node.open    = 0;
    root_node.close   = 0;
    root_node.readdir = initrd_readdir;
    root_node.finddir = initrd_finddir;

    for (uint32_t i = 0; i < initrd_count; i++) {
        uint32_t j = 0;
        while (j < 63 && initrd_entries[i].name[j] != '\0') {
            file_nodes[i].name[j] = initrd_entries[i].name[j];
            j++;
        }
        file_nodes[i].name[j] = '\0';
        file_nodes[i].flags   = VFS_FILE;
        file_nodes[i].inode   = i;
        file_nodes[i].length  = initrd_entries[i].size;
        file_nodes[i].impl    = 0;
        file_nodes[i].read    = initrd_read;
        file_nodes[i].write   = 0;
        file_nodes[i].open    = 0;
        file_nodes[i].close   = 0;
        file_nodes[i].readdir = 0;
        file_nodes[i].finddir = 0;
    }

    vfs_set_root(&root_node);
    return 1;
}
