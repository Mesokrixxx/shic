#pragma once

#include "shic/container/dynlist.h"

typedef struct {
	u64 used;
	u64 reserved;
} ArenaPage;

typedef struct {
	Allocator _base;
	Allocator *parent;

	Dynlist(ArenaPage *) pages;
	u64 offset;
} Arena;

Arena *arena_create(Allocator *parent, u64 minPageSize);
void arena_clear(Arena *arena);
void *arena_alloc(Arena *arena, u64 size);
void arena_destroy(Arena *arena);
