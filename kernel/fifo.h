#ifndef XV6_FIFO_H
#define XV6_FIFO_H

struct proc;
void fifo_init(void);
void fifo_enqueue(struct proc *p);
struct proc *fifo_peek(void);
int fifo_take(struct proc *p);

#endif
