#include "os.h"
#define PAGE 4096u
#define FRAMES 3072u
#define HEAP_BASE 0x1000000u
static u32 directory[1024] __attribute__((aligned(4096)));
static u32 tables[5][1024] __attribute__((aligned(4096)));
static u32 used[FRAMES / 32];
static unsigned allocated;
static u32 frame(void) {
  for (unsigned w = 0; w < FRAMES / 32; w++) {
    if (used[w] == ~0u)
      continue;
    unsigned b = __builtin_ctz(~used[w]);
    used[w] |= 1u << b;
    allocated++;
    return 0x200000 + (32 * w + b) * PAGE;
  }
  return 0;
}
static void release(u32 addr) {
  unsigned i = (addr - 0x200000) / PAGE;
  used[i / 32] &= ~(1u << (i % 32));
  allocated--;
}
typedef struct Block {
  unsigned bytes, free;
  struct Block *next;
  unsigned reserved;
} Block;
static Block *head;
void memory_init(void) {
  // QEMU PC profile with at least 16 MiB RAM. Page zero stays unmapped.
  for (unsigned i = 0; i < 5; i++)
    directory[i] = (u32)tables[i] | 3;
  for (unsigned i = 1; i < 4096; i++)
    tables[i / 1024][i % 1024] = i * PAGE | 3;
  for (unsigned i = 0; i < 64; i++)
    tables[4][i] = frame() | 3;
  asm volatile("mov %0,%%cr3" ::"r"(directory) : "memory");
  u32 cr;
  asm volatile("mov %%cr0,%0" : "=r"(cr));
  cr |= 0x80000000u;
  asm volatile("mov %0,%%cr0" ::"r"(cr) : "memory");
  head = (Block *)HEAP_BASE;
  *head = (Block){64 * PAGE - sizeof(Block), 1, 0, 0};
}
// Only the shell uses the heap. Split on allocation, merge adjacent free runs
// on free.
static void *kmalloc(unsigned n) {
  if (!n || n > 64 * PAGE)
    return 0;
  n = (n + 15) & ~15u;
  for (Block *b = head; b; b = b->next) {
    if (!b->free || b->bytes < n)
      continue;
    if (b->bytes >= n + sizeof(Block) + 16) {
      Block *next = (Block *)((u8 *)(b + 1) + n);
      *next = (Block){b->bytes - n - sizeof(Block), 1, b->next, 0};
      b->bytes = n;
      b->next = next;
    }
    b->free = 0;
    return b + 1;
  }
  return 0;
}
static void kfree(void *p) {
  if (!p)
    return;
  ((Block *)p - 1)->free = 1;
  for (Block *b = head; b && b->next;) {
    if (b->free && b->next->free) {
      b->bytes += sizeof(Block) + b->next->bytes;
      b->next = b->next->next;
    } else
      b = b->next;
  }
}
void memory_stats(void) {
  unsigned avail = 0, biggest = 0;
  for (Block *b = head; b; b = b->next)
    if (b->free) {
      avail += b->bytes;
      if (b->bytes > biggest)
        biggest = b->bytes;
    }
  print("frames free: ");
  number(FRAMES - allocated);
  print(" / ");
  number(FRAMES);
  print("\nheap free: ");
  number(avail);
  print(" bytes   largest: ");
  number(biggest);
  put('\n');
}
void memory_test(void) {
  u32 a = frame(), b = frame();
  release(a);
  u32 c = frame();
  int ok = a && a != b && a == c;
  release(b);
  release(c);
  u8 *p = kmalloc(512), *q = kmalloc(111), *r = kmalloc(2048);
  if (!p || !q || !r) {
    print("FAIL alloc\n");
    return;
  }
  p[511] = 7;
  r[0] = 42;
  kfree(q);
  q = kmalloc(32);
  ok = ok && p[511] == 7 && r[0] == 42 && q && !kmalloc(64 * PAGE);
  kfree(p);
  kfree(r);
  kfree(q);
  print(ok && !head->next && head->free &&
                head->bytes == 64 * PAGE - sizeof(Block)
            ? "PASS frames, split, coalesce, bounds\n"
            : "FAIL memory\n");
}
static inline u32 cycles(void) {
  u32 lo, hi;
  asm volatile("rdtsc" : "=a"(lo), "=d"(hi)::"memory");
  return lo;
}
void benchmark(void) {
  void *p[32];
  u32 begin = cycles();
  for (int n = 0; n < 256; n++) {
    for (int i = 0; i < 32; i++)
      p[i] = kmalloc(16 + 16 * i);
    for (int i = 0; i < 32; i++)
      kfree(p[i]);
  }
  u32 elapsed = cycles() - begin;
  print("8192 allocation/free pairs, guest TSC delta: ");
  number(elapsed);
  put('\n');
}
