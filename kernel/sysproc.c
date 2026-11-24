#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;


  argint(0, &n);
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}


#ifdef LAB_PGTBL
uint64
sys_pgaccess(void)
{
  uint64 base, dst;
  int npages;
  uint64 mask = 0;
  pagetable_t pagetable = myproc()->pagetable;
  uint64 want = PTE_V | PTE_U | PTE_A;  // valid user page, accessed

  argaddr(0, &base);
  argint(1, &npages);
  argaddr(2, &dst);

  if(npages <= 0 || npages > 64)
    return -1;
  base = PGROUNDDOWN(base);
  if(base >= MAXVA || (uint64)npages * PGSIZE > MAXVA - base)
    return -1;

  for(int i = 0; i < npages; i++){
    pte_t *pte = walk(pagetable, base + (uint64)i * PGSIZE, 0);
    if(pte == 0 || (*pte & want) != want)
      continue;
    mask |= 1ULL << i;
    *pte &= ~PTE_A;
  }

  // The trampoline flushes cached translations on return to user mode.
  return copyout(pagetable, dst, (char *)&mask, (npages + 7) / 8);
}
#endif

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
