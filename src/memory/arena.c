#include "shic/memory/arena.h"
#include "shic/math/util.h"
#include "shic/types/defs.h"

#define PAGE_MINSIZE 512

static void *allocImpl(void *allocator, u64 size) {
	return arena_alloc((Arena *)allocator, size);
}

static void freeImpl(void *, void *) {}

static u64 pageHeaderSize() {
	return math_roundupPow2(sizeof(ArenaPage), MAX_ALIGN);
}

static ArenaPage *pageCreate(Allocator *allocator, u64 size) {
	ArenaPage *page = 
		allocator_alloc(allocator,
			pageHeaderSize() + size);

	*page = (ArenaPage){
		.reserved = size,
	};
	return page;
}

Arena *arena_create(Allocator *parent, u64 minPageSize) {
	Dynlist(ArenaPage *) pages;
	dynlist_init(parent, &pages);

	ArenaPage *firstPage = 
		pageCreate(parent, math_max(minPageSize, PAGE_MINSIZE));
	dynlist_pushBack(&parent, &firstPage);

	Arena *arena = allocator_alloc(parent, sizeof(Arena));
	*arena = (Arena){
		._base = {
			._allocImpl = allocImpl,
			._freeImpl = freeImpl,
		},
		.parent = parent,
		.pages = pages,
	};

	return arena;
}

void *arena_alloc(Arena *arena, u64 size) {
	ArenaPage *page = nullptr;

	dynlist_forEach(arena->pages, it) {
		ArenaPage *current  = *it.elem;

		if (current->used + size < current->reserved) {
			page = current;
			break ;
		}
	}

	if (!page) {
		u64 newPageSize = arena->pages[dynlist_size(arena->pages) - 1]->reserved;

		while (newPageSize < size)
			newPageSize *= 2;
		page = pageCreate(arena->parent, newPageSize);
		dynlist_pushBack(&arena->pages, &page);
	}

	void *retPtr = 
		(u8 *)page + pageHeaderSize() + page->used;
	page->used += size;
	return retPtr;
}

void arena_clear(Arena *arena) {
	arena->offset = 0;
	dynlist_forEach(arena->pages, it) {
		ArenaPage *current = *it.elem;

		current->used = 0;
	}
}

void arena_destroy(Arena *arena) {
	if (!arena)
		return ;
	dynlist_forEach(arena->pages, it)
		allocator_free(arena->parent, *it.elem);
	dynlist_destroy(arena->pages);
	allocator_free(arena->parent, arena);
}
