//futher more modifications
#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "sjf.h"

static struct {
  struct spinlock lock;
  struct proc *heap[NPROC];
  int count;
} runqueue;

// To break ties
static int
sjf_less(struct proc *a, struct proc *b)
{
  if (a->estimated_burst != b->estimated_burst) {
    return a->estimated_burst < b->estimated_burst;
  }
  if (a->runnable_since != b->runnable_since)
    return a->runnable_since < b->runnable_since;
  return a->pid < b->pid;
}

// ofc to swap to process in the tree/heap
static void
sjf_swap(int i, int j)
{
  struct proc *tmp = runqueue.heap[i];
  runqueue.heap[i] = runqueue.heap[j];
  runqueue.heap[j] = tmp;
}

// adjusting to a new process being add
static void
sjf_sift_up(int i)
{
  while (i > 0) {
    int parent = (i - 1) / 2;
    if (!sjf_less(runqueue.heap[i], runqueue.heap[parent])) {
      break;
    }
    sjf_swap(i, parent);
    i = parent;
  }
}

// recalibrating after the root node is removed
static void
sjf_sift_down(int i)
{
  for (;;) {
    int left = (2 * i) + 1;
    int right = left + 1;
    int smallest = i;

    if (left < runqueue.count &&
        sjf_less(runqueue.heap[left], runqueue.heap[smallest])) {
      smallest = left;
    }

    if (right < runqueue.count &&
        sjf_less(runqueue.heap[right], runqueue.heap[smallest])) {
      smallest = right;
    }

    if (smallest == i) {
      break;
    }

    sjf_swap(i, smallest);
    i = smallest;
  }
}

void
sjf_init(void)
{
  initlock(&runqueue.lock, "sjf");
  runqueue.count = 0;
}

// insert new RUNNABle process in runqueue
// caller must hold p->lock.
void
sjf_enqueue(struct proc *p)
{
  if (!holding(&p->lock))
    panic("sjf_enqueue lock");
  acquire(&runqueue.lock);

  if (p->in_runqueue || p->state != RUNNABLE) {
    panic("sjf_enqueue state");
  }

  if (runqueue.count == NPROC) {
    panic("sjf queue full");
  }

  p->in_runqueue = 1;

  runqueue.heap[runqueue.count] = p;
  sjf_sift_up(runqueue.count);
  runqueue.count++;


  release(&runqueue.lock);
}

// gives the root of the tree
struct proc *
sjf_peek(void)
{
  struct proc *p;
  acquire(&runqueue.lock);
  p = runqueue.count ? runqueue.heap[0] : 0;

  release(&runqueue.lock);
  return p;
}

// removes a process from runqueue
// Caller must hold p->lock.
int
sjf_take(struct proc *p)
{
  if (!holding(&p->lock))
    panic("sjf_take lock");
  int taken = 0;
  acquire(&runqueue.lock);

  if (runqueue.count > 0 && runqueue.heap[0] == p && p->in_runqueue &&
      p->state == RUNNABLE) {

    p->in_runqueue = 0;
    runqueue.count--;

    if (runqueue.count > 0) {
      runqueue.heap[0] = runqueue.heap[runqueue.count];
      sjf_sift_down(0);
    }

    runqueue.heap[runqueue.count] = 0;
    taken = 1;
  }
  release(&runqueue.lock);
  return taken;
}
