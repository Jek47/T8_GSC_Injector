#include <stdlib.h>
#include <string.h>

#include "../include/t8.h"

/* First one found in the pool wins. load_shared is last: every mode may have it. */
static const char* const HOOKS[] = {
	"scripts/zm_common/load.gsc",
	"scripts/mp_common/bb.gsc",
	"scripts/core_common/load_shared.gsc",
};
/* Existing script whose buffer is swapped for yours. */
#define REPLACED "scripts/core_common/clientids_shared.gsc"

/* What we changed, so it can be undone before the next injection. */
static struct patch {
	T8Spt* entry;
	uint64_t name;
	uint8_t *ours, *original;
	uint32_t original_size;
} g_hook, g_repl;

/* FNV-1a 64, lowercase, '\' -> '/', top bit cleared */
uint64_t t8_hash(const char* s)
{
	uint64_t h = 0xcbf29ce484222325ull;
	for (; *s; s++)
	{
		uint8_t c = (uint8_t)*s;
		if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
		if (c == '\\') c = '/';
		h = (h ^ c) * 0x100000001b3ull;
	}
	return h & 0x7FFFFFFFFFFFFFFFull;
}

static T8Spt* find(const T8Pool* pool, uint64_t name)
{
	T8Spt* e = (T8Spt*)pool->pool;
	for (int32_t i = 0; i < pool->item_alloc_count; i++)
		if (e[i].name == name && e[i].buffer && e[i].size >= sizeof(T8Obj))
			return &e[i];
	return NULL;
}

static int pool_ok(const T8Pool* pool)
{
	return pool->pool && pool->item_size == sizeof(T8Spt) && pool->item_alloc_count > 0
		&& pool->item_alloc_count <= pool->item_count;
}

static void undo(const T8Pool* pool, struct patch* p)
{
	T8Spt* e = p->entry;
	T8Spt* first = (T8Spt*)pool->pool;
	/* only touch the entry if it still holds our buffer (the pool can be reloaded) */
	if (e && e >= first && e < first + pool->item_alloc_count && e->name == p->name && e->buffer == p->ours)
	{
		e->size = p->original_size;
		e->buffer = p->original;
	}
	/* ours is not freed on purpose: the VM may still point into it */
	p->entry = NULL;
}

void t8_restore(const T8Pool* pool)
{
	if (!pool_ok(pool)) return;
	undo(pool, &g_hook);
	undo(pool, &g_repl);
}

static uint8_t* alloc16(size_t n)
{
	uint8_t* raw = malloc(n + 15);
	return raw ? (uint8_t*)(((uintptr_t)raw + 15) & ~(uintptr_t)15) : NULL;
}

static void apply(struct patch* p, T8Spt* e, uint8_t* buf, uint32_t size)
{
	*p = (struct patch){ e, e->name, buf, e->buffer, e->size };
	e->size = size;
	e->buffer = buf;
}

T8Result t8_inject(const T8Pool* pool, const uint8_t* file, size_t size, const char** hook_used)
{
	uint64_t magic = 0;
	if (size >= sizeof(T8Obj)) memcpy(&magic, file, 8);
	if (magic != T8_MAGIC || size > 0x7FFFFFFF) return T8_BAD_FILE;
	if (!pool_ok(pool)) return T8_BAD_POOL;

	t8_restore(pool); /* always work from the game's own buffers */

	T8Spt* hook = NULL;
	for (size_t i = 0; i < sizeof(HOOKS) / sizeof(*HOOKS) && !hook; i++)
		if ((hook = find(pool, t8_hash(HOOKS[i]))))
			*hook_used = HOOKS[i];
	if (!hook) return T8_NO_HOOK;

	uint64_t repl_hash = t8_hash(REPLACED);
	T8Spt* repl = find(pool, repl_hash);
	if (!repl) return T8_NO_REPLACED;

	uint8_t* script = alloc16(size);
	if (!script) return T8_NO_MEMORY;
	memcpy(script, file, size);
	/* take the identity of the script we stand in for */
	((T8Obj*)script)->crc = ((T8Obj*)repl->buffer)->crc;
	((T8Obj*)script)->name = ((T8Obj*)repl->buffer)->name;

	/* Does the hook already include it? */
	const T8Obj* h = (const T8Obj*)hook->buffer;
	size_t count = h->include_count;
	if (h->include_offset < 0 || (size_t)h->include_offset + count * 8 > hook->size)
		return T8_BAD_POOL;
	int included = 0;
	for (size_t i = 0; i < count; i++)
	{
		uint64_t inc;
		memcpy(&inc, hook->buffer + h->include_offset + i * 8, 8);
		included |= inc == repl_hash;
	}

	if (!included)
	{
		/* Copy the hook script and move its include table to the end,
		   so nothing after the old table gets overwritten. */
		size_t table = (hook->size + 7) & ~(size_t)7;
		size_t new_size = table + (count + 1) * 8;
		uint8_t* copy = alloc16(new_size);
		if (!copy) return T8_NO_MEMORY;
		memset(copy, 0, new_size);
		memcpy(copy, hook->buffer, hook->size);
		memcpy(copy + table, hook->buffer + h->include_offset, count * 8);
		memcpy(copy + table + count * 8, &repl_hash, 8);
		((T8Obj*)copy)->include_offset = (int32_t)table;
		((T8Obj*)copy)->include_count = (uint16_t)(count + 1);
		apply(&g_hook, hook, copy, (uint32_t)new_size);
	}
	apply(&g_repl, repl, script, (uint32_t)size);
	return T8_OK;
}

const char* t8_strerror(T8Result r)
{
	switch (r)
	{
		case T8_OK: return "OK";
		case T8_BAD_FILE: return "Not a T8 (VM 36) compiled script";
		case T8_BAD_POOL: return "Script pool looks wrong";
		case T8_NO_HOOK: return "No hook script loaded, go to a lobby";
		case T8_NO_REPLACED: return "clientids_shared not loaded";
		case T8_NO_MEMORY: return "Out of memory";
	}
	return "Unknown error";
}
