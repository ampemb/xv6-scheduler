#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "fifo.h"

static struct {
  struct spinlock lock;
  struct proc *queue[NPROC];
  int head, tail, count;
} runqueue;

void
fifo_init(void)
{
  initlock(&runqueue.lock, "fifo");
  runqueue.head = runqueue.tail = runqueue.count = 0;
}

// Caller holds p->lock.
void
fifo_enqueue(struct proc *p)
{
  if (!holding(&p->lock))
    panic("fifo_enqueue lock");
  acquire(&runqueue.lock);
  if (p->in_runqueue || p->state != RUNNABLE)
    panic("fifo_enqueue state");
  if (runqueue.count == NPROC)
    panic("fifo queue full");
  p->in_runqueue = 1;
  runqueue.queue[runqueue.tail] = p;
  runqueue.tail = (runqueue.tail + 1) % NPROC;
  runqueue.count++;
  release(&runqueue.lock);
}

struct proc *
fifo_peek(void)
{
  acquire(&runqueue.lock);
  struct proc *p = runqueue.count ? runqueue.queue[runqueue.head] : 0;
  release(&runqueue.lock);
  return p;
}

// Caller holds p->lock; revalidate the head after peek.
int
fifo_take(struct proc *p)
{
  int taken = 0;
  if (!holding(&p->lock))
    panic("fifo_take lock");
  acquire(&runqueue.lock);
  if (runqueue.count && runqueue.queue[runqueue.head] == p &&
      p->in_runqueue && p->state == RUNNABLE) {
    p->in_runqueue = 0;
    runqueue.queue[runqueue.head] = 0;
    runqueue.head = (runqueue.head + 1) % NPROC;
    runqueue.count--;
    taken = 1;
  }
  release(&runqueue.lock);
  return taken;
}
