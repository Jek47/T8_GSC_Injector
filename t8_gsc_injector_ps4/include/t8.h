#pragma once
#include <stddef.h>
#include <stdint.h>

/* BO4 1.26 PS4, from ACTs src/core/acts/tools/bo4/ps4inject.cpp */
#define T8_GAME_VERSION   "01.26"
#define T8_POOL_TABLE     0x4A303C0ull
#define T8_ASSET_SPT      48
#define T8_MAGIC          0x36000A0D43534780ull

typedef struct {
	uint64_t pool;
	uint32_t item_size;
	int32_t  item_count;
	uint8_t  is_singleton;
	int32_t  item_alloc_count;
	uint64_t free_head;
} T8Pool;

typedef struct {
	uint64_t name;
	uint64_t pad0;
	uint8_t* buffer;
	uint32_t size;
	uint32_t pad1;
} T8Spt;

/* ACTs data/gsc_data_t8.hpp */
typedef struct {
	uint64_t magic;
	int32_t  crc, pad;
	uint64_t name;
	int32_t  include_offset;
	uint16_t string_count, exports_count;
	int32_t  cseg_offset, string_offset;
	int16_t  imports_count;
	uint16_t fixup_count;
	int32_t  devblock_string_offset, export_table_offset, ukn34, imports_offset;
	uint16_t globalvar_count;
	int32_t  fixup_offset, globalvar_offset, script_size, requires_implements_offset;
	int16_t  ukn50, devblock_string_count;
	int32_t  cseg_size;
	uint16_t include_count;
	uint8_t  flags, requires_implements_count;
} T8Obj;

_Static_assert(sizeof(T8Pool) == 32, "pool");
_Static_assert(sizeof(T8Spt) == 32, "spt");
_Static_assert(offsetof(T8Obj, name) == 0x10, "name");

typedef enum {
	T8_OK = 0,
	T8_BAD_FILE,
	T8_BAD_POOL,
	T8_NO_HOOK,
	T8_NO_REPLACED,
	T8_NO_MEMORY,
} T8Result;

uint64_t t8_hash(const char* path);
T8Result t8_inject(const T8Pool* pool, const uint8_t* file, size_t size, const char** hook_used);
void     t8_restore(const T8Pool* pool);
const char* t8_strerror(T8Result r);
