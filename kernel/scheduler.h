#ifndef XV6_SCHEDULER_H
#define XV6_SCHEDULER_H

#define SCHED_CFS 0
#define SCHED_FIFO 1
#define SCHED_SJF 2
#ifndef SCHEDULER
#define SCHEDULER SCHED_CFS
#endif

#if SCHEDULER == SCHED_CFS
#include "cfs.h"
#define sched_init() cfs_init()
#define sched_enqueue(p, n) cfs_enqueue(p, n)
#define sched_peek() cfs_peek()
#define sched_take(p) cfs_take(p)
#define SCHED_PREEMPTIVE 1

#elif SCHEDULER == SCHED_FIFO
#include "fifo.h"
#define sched_init() fifo_init()
#define sched_enqueue(p, n) fifo_enqueue(p)
#define sched_peek() fifo_peek()
#define sched_take(p) fifo_take(p)
#define SCHED_PREEMPTIVE 0

#elif SCHEDULER == SCHED_SJF
#include "sjf.h"
#define sched_init() sjf_init()
#define sched_enqueue(p, n) sjf_enqueue(p)
#define sched_peek() sjf_peek()
#define sched_take(p) sjf_take(p)
#define SCHED_PREEMPTIVE 0

#else
#error "Invalid scheduler"
#endif
#endif
