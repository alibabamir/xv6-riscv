#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "pinfo.h"

extern struct proc proc[NPROC];
extern struct spinlock wait_lock;

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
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

uint64
sys_getprocs(void)
{
  uint64 addr;
  int max;
  int count = 0;
  struct proc *p;

  argaddr(0, &addr);
  argint(1, &max);

  if(max < 0)
    return -1;

  if(max == 0)
    return 0;

  if(addr == 0)
    return -1;

  if(max > NPROC)
    max = NPROC;

  struct pinfo *info = (struct pinfo *)kalloc();
  if(info == 0)
    return -1;

  acquire(&wait_lock);

  for(p = proc; p < &proc[NPROC] && count < max; p++){
    acquire(&p->lock);

    if(p->state != UNUSED){
      struct pinfo *item = &info[count];

      memset(item, 0, sizeof(*item));
      item->pid = p->pid;
      item->ppid = p->parent ? p->parent->pid : 0;
      item->state = p->state;
      item->sz = p->sz;
      safestrcpy(item->name, p->name, sizeof(item->name));

      count++;
    }

    release(&p->lock);
  }

  release(&wait_lock);

  struct proc *current = myproc();

  if(copyout(current->pagetable, current->sz, addr,
             (char *)info, count * sizeof(struct pinfo)) < 0){
    kfree(info);
    return -1;
  }

  kfree(info);
  return count;
}
