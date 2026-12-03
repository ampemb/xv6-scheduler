#ifndef XV6_SJF_H
#define XV6_SJF_H

struct proc;
void sjf_init(void);
void sjf_enqueue(struct proc *p);
struct proc *sjf_peek(void);
int sjf_take(struct proc *p);

#endif
