#include "kernel/param.h"
#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

// Tests for the USYSCALL page (part 4.1), beyond pgtbltest's
// ugetpid_test: page contents, read-only mapping, exec, and leaks.

static void
check(int ok, const char *message)
{
  if(!ok){
    fprintf(2, "usyscalltest: %s failed\n", message);
    exit(1);
  }
}

// Number of free physical pages: a child grabs memory until sbrk fails.
static int
countfree(void)
{
  int n = 0;
  int status;

  int pid = fork();
  check(pid >= 0, "fork for countfree");
  if(pid == 0){
    while(sbrk(PGSIZE) != (char *)-1)
      n++;
    exit(n);
  }
  wait(&status);
  return status;
}

// Fork a child that execs this program with argument "child";
// return the child's exit status.
static int
fork_exec_child(void)
{
  char *args[] = { "usyscalltest", "child", 0 };
  int status;

  int pid = fork();
  check(pid >= 0, "fork for exec");
  if(pid == 0){
    exec("usyscalltest", args);
    exit(2);
  }
  wait(&status);
  return status;
}

static void
test_contents(void)
{
  uchar *page = (uchar *)USYSCALL;

  check(ugetpid() == getpid(), "ugetpid() == getpid()");
  for(int i = sizeof(struct usyscall); i < PGSIZE; i++)
    check(page[i] == 0, "rest of the USYSCALL page is zero");
}

static void
test_read_only(void)
{
  int status;

  printf("usyscalltest: expect one 'unexpected scause 0xf' below\n");
  int pid = fork();
  check(pid >= 0, "fork for write test");
  if(pid == 0){
    *(volatile int *)USYSCALL = 1234;
    exit(0);    // not reached: the store must page-fault
  }
  wait(&status);
  check(status == -1, "write to USYSCALL kills the process");
  check(ugetpid() == getpid(), "parent page unchanged after child write");
}

static void
test_exec(void)
{
  int status;

  for(int i = 0; i < 64; i++)
    check(fork_exec_child() == 0, "ugetpid() after fork + exec");

  // A failed exec must leave the old page table, and the page, usable.
  int pid = fork();
  check(pid >= 0, "fork for failed exec");
  if(pid == 0){
    char *args[] = { "nonexistent", 0 };
    exec("nonexistent", args);
    exit(ugetpid() == getpid() ? 0 : 1);
  }
  wait(&status);
  check(status == 0, "ugetpid() after a failed exec");
}

static void
test_no_leak(void)
{
  int status;
  int before = countfree();

  for(int i = 0; i < 200; i++)
    fork_exec_child();
  for(int i = 0; i < 200; i++){
    int pid = fork();
    check(pid >= 0, "fork in leak test");
    if(pid == 0)
      exit(0);
    wait(&status);
  }
  check(countfree() == before, "no page leak after 400 processes");

  // Fork until the process table is full; every child checks its pid.
  int n = 0, bad = 0;
  for(;;){
    int pid = fork();
    if(pid < 0)
      break;
    if(pid == 0){
      sleep(10);
      exit(ugetpid() == getpid() ? 0 : 1);
    }
    n++;
  }
  while(wait(&status) > 0)
    if(status != 0)
      bad++;
  check(n > 0 && bad == 0, "ugetpid() in every child up to NPROC");
  check(countfree() == before, "no page leak after fork exhaustion");
}

int
main(int argc, char *argv[])
{
  if(argc > 1 && strcmp(argv[1], "child") == 0)
    exit(ugetpid() == getpid() ? 0 : 1);

  test_contents();
  printf("usyscalltest: page contents OK\n");
  test_read_only();
  printf("usyscalltest: read-only mapping OK\n");
  test_exec();
  printf("usyscalltest: exec OK\n");
  test_no_leak();
  printf("usyscalltest: no leak OK\n");
  printf("usyscalltest: all tests passed\n");
  exit(0);
}
