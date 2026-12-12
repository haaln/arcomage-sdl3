#ifndef ASSET_PACKER_H
#define ASSET_PACKER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

typedef struct asset_metadata_t {
    char type[4];   // PICS/WAVE/FONT/...
    u32 hash;       // filename hash.
    u8 compression; // 0 = No compression, 1 = lz4.
    b8 flags;       // Additional bitfield flags.
    u32 size;
    u32 next; // Offset to next chunk header.
    u32 res;  // Reserved.
} asset_metadata_t;

typedef struct asset_data_t {
    u64 res; // Reserved.
    void *data;
} asset_data_t;

typedef struct asset_t {
    asset_metadata_t info;
    asset_data_t data;
    u32 crc;
} asset_t;

#define FILE_NAME_SIZE 256
typedef struct asset_data_entry_t {
    u32 id;
    u32 offset;
    char file_name[FILE_NAME_SIZE];
} asset_data_entry_t;

typedef struct asset_data_directory_t {
    u32 count;
    asset_data_entry_t *entries;
} asset_data_directory_t;

typedef enum asset_compression_t {
    COMPRESSION_NONE = 0,
    COMPRESSION_LZ4 = 1,
} asset_compression_t;

#ifdef __cplusplus
}
#endif
#endif // !ASSET_PACKER_H
