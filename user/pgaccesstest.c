#include "kernel/types.h"
#include "kernel/riscv.h"
#include "user/user.h"

static void
check(int ok, const char *message)
{
  if(!ok){
    fprintf(2, "pgaccesstest: %s failed\n", message);
    exit(1);
  }
}

static void
test_accesses(char *buf)
{
  uint64 mask;

  check(pgaccess(buf, 64, &mask) == 0, "initial scan of 64 pages");
  buf[0] = 42;
  // sbrk memory is zeroed by uvmalloc(), so this read sees 0.
  check(*(volatile char *)(buf + 8 * PGSIZE) == 0, "read a fresh page");
  buf[63 * PGSIZE] = 42;
  check(pgaccess(buf + 1, 64, &mask) == 0 &&
        mask == (1ULL | (1ULL << 8) | (1ULL << 63)),
        "read, writes, unaligned base and bit 63");
  check(pgaccess(buf, 64, &mask) == 0 && mask == 0,
        "second scan without new accesses");
}

static void
test_copy_size(char *buf)
{
  uchar mask[] = {0xff, 0xff, 0xff};

  buf[8 * PGSIZE] = 42;
  check(pgaccess(buf, 9, mask) == 0 &&
        mask[0] == 0 && mask[1] == 1 && mask[2] == 0xff,
        "copy exactly two bytes for nine pages");
}

static void
test_ranges(char *buf)
{
  uchar mask;
  char *last = buf + 63 * PGSIZE;

  check(pgaccess(buf, 0, &mask) == -1, "zero pages");
  check(pgaccess(buf, -1, &mask) == -1, "negative page count");
  check(pgaccess(buf, 65, &mask) == -1, "more than 64 pages");
  check(pgaccess((void *)MAXVA, 1, &mask) == -1, "base at MAXVA");
  check(pgaccess((void *)(MAXVA - 1), 2, &mask) == -1, "range past MAXVA");
  check(pgaccess((void *)-PGSIZE, 1, &mask) == -1, "base wraps past 2^64");
  check(pgaccess((void *)(MAXVA - 1), 1, &mask) == 0 && mask == 0,
        "range ending at MAXVA with a supervisor-only page");

  last[0] = 43;
  check(pgaccess(last, 2, &mask) == 0 && mask == 1,
        "range with an unmapped page");

  buf[0] = 43;
  check(pgaccess(buf, 1, last + PGSIZE) == -1, "unmapped result buffer");
  check(pgaccess(buf, 1, &mask) == 0 && mask == 0,
        "access bit cleared after copyout failure");
}

int
main(void)
{
  char *buf = sbrk(64 * PGSIZE);
  check(buf != (char *)-1, "heap allocation");

  test_accesses(buf);
  printf("pgaccesstest: access tracking OK\n");
  test_copy_size(buf);
  printf("pgaccesstest: mask size OK\n");
  test_ranges(buf);
  printf("pgaccesstest: address and argument checks OK\n");
  printf("pgaccesstest: all tests passed\n");
  exit(0);
}
