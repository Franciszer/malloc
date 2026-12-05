# ft_malloc

A from-scratch `malloc`/`free`/`calloc`/`realloc` in C11 for Linux and macOS, built for École 42's curriculum and preloaded over the system allocator.

## Overview

Small requests come from `mmap`-backed slabs, large ones from dedicated mappings. A slab has one zone descriptor plus one occupancy byte per block, with no per-block header and no free list: block index and zone are derived from the pointer.

## Highlights

- **Classes.** Requests up to 128 B are `TINY`, up to 1024 B `SMALL`, anything larger a capacity-one `LARGE` zone; thresholds live in `lib/heap/heap.h` and each class has one bin size.
- **Layout.** Each slab is one `mmap`: an aligned `t_zone` header, the payload, then one occupancy byte per block. Zero-fill makes `0` mean free, so no init loop is needed.
- **Search.** Blocks are found by scanning occupancy from a rotating `next_free_hint` with wraparound; the first zone in the class list with space wins. No best-fit or worst-fit.
- **Alignment and mappings.** `FT_ALIGN` is 16, applied to header, bins and payload base, so pointers are 16-byte aligned. All memory is anonymous `mmap`; `brk`/`sbrk` are unused, and `LARGE` is unmapped on free.
- **Trimming.** A fully free slab is unmapped if its class holds another; at most one empty slab per class is kept.
- **`realloc`.** `NULL` acts as `malloc`; size 0 frees and returns `NULL`; a size that still fits the bin (including shrinking) keeps the pointer; otherwise copy and free, leaving the original intact on failure.
- **`calloc`.** Clears every allocation explicitly, since a recycled slab block keeps its previous contents; `nmemb * size` is overflow-checked and fails with `ENOMEM` instead of wrapping.
- **Introspection.** `show_alloc_mem` prints TINY/SMALL/LARGE and a total via `write(2)`, avoiding allocator re-entry; `-fvisibility=hidden` exports only the five API symbols.

## Build & Run

```sh
make          # shared library + libft_malloc.so symlink
make re       # clean rebuild
make fclean   # remove artifacts
```

```sh
LD_PRELOAD="$PWD/libft_malloc.so" ./program
DYLD_INSERT_LIBRARIES="$PWD/libft_malloc.so" DYLD_FORCE_FLAT_NAMESPACE=1 ./program   # macOS
```

## Testing

`make test` builds `lib/**/*_test.c` against vendored munit: 41 tests over lists, zone layout, occupancy and bounds, zone-list helpers, reuse, trimming, realloc and invalid frees. `lib/malloc.c` is excluded, so tests call `ft_heap_*` directly. `make itest` builds `itests/*.c` and runs them with the preload variable set, so the binaries use this allocator; they cover boundaries, patterns, `calloc` zero-filling on recycled blocks, overflow rejection, `show_alloc_mem`, and a 12,000-slot, 200,000-operation stress run. No system-allocator benchmark is included.

## Architecture

```
includes/malloc.h     public API
lib/malloc.c          exported wrappers
lib/heap/             classes, global heap, allocation
lib/zone/             slabs, occupancy, zone lists
lib/data_structures/  intrusive list, FT_CONTAINER_OF
lib/helpers/          alignment, page size, write(2) printing
third_party/          munit
itests/               seven preload programs
```

## Notes

- Single-threaded: one global heap with no mutex or atomics.
- `calloc` clears memory itself: the allocator zero-fills only fresh `mmap` pages, so a recycled block comes back with its previous contents.
- One bin per class fragments internally: 1 B takes a 128 B block, 129 B a 1024 B block, 1025 B a page-rounded `LARGE` mapping.
- No block lengths are stored, so `realloc` copies up to the old bin size.
- `free` ignores pointers this heap does not own; owner lookup scans class lists, so cost grows with zone count.
- Portability assumes anonymous `mmap` and `getpagesize` (macOS) or `sysconf(_SC_PAGESIZE)` (Linux).
