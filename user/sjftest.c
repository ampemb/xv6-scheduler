#include "kernel/types.h"
#include "kernel/schedstat.h"
#include "user/user.h"

#define NCHILD 3
#define TEST_NAME "SJF"

int
main(void)
{
  int bursts[NCHILD] = {60, 30, 10};
  int expected[NCHILD] = {2, 1, 0};
  int gates[NCHILD][2], ready[2];
  int pids[NCHILD], status, pid;
  struct schedstat stats[NCHILD];
  uint64 total_wait = 0, total_turnaround = 0;
  char token;
  int failed = 0;

  printf("Starting %s scheduling test\n", TEST_NAME);
  if (pipe(ready) < 0)
    exit(1);
  for (int i = 0; i < NCHILD; i++) {
    if (pipe(gates[i]) < 0)
      exit(1);
  }

  for (int i = 0; i < NCHILD; i++) {
    pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      close(ready[0]);
      for (int j = 0; j < NCHILD; j++) {
        close(gates[j][1]);
        if (j != i)
          close(gates[j][0]);
      }

      // Set the estimate before entering the ready queue for the workload.
      if (setburst(bursts[i]) < 0) {
        printf("setburst failed\n");
        exit(1);
      }

      // Notify the parent, then block until our gate is released.
      token = 'R';
      if (write(ready[1], &token, 1) != 1)
        exit(1);
      close(ready[1]);
      if (read(gates[i][0], &token, 1) != 1)
        exit(1);
      close(gates[i][0]);

      volatile uint64 result = 0;
      int start = uptime();
      while (uptime() - start < bursts[i]) {
        for (int j = 0; j < 10000; j++)
          result += j % 7;
      }
      (void)result;
      exit(0);
    }
    pids[i] = pid;
  }

  close(ready[1]);
  for (int i = 0; i < NCHILD; i++)
    close(gates[i][0]);

  // Wait until every child has reached its gate.
  for (int i = 0; i < NCHILD; i++) {
    if (read(ready[0], &token, 1) != 1) {
      printf("child setup failed\n");
      exit(1);
    }
  }
  close(ready[0]);

  // On one CPU, pause ensures the last setup child can block even
  // if the parent resumed before it reached its gate.
  pause(2);

  printf("Expected completion order:");
  for (int i = 0; i < NCHILD; i++)
    printf(" %d", pids[expected[i]]);
  printf("\n");

  // On one CPU with non-preemptive scheduling, the parent releases
  // all gates before yielding the CPU in waitstat().
  for (int i = 0; i < NCHILD; i++) {
    token = 'G';
    if (write(gates[i][1], &token, 1) != 1)
      exit(1);
    close(gates[i][1]);
  }

  for (int i = 0; i < NCHILD; i++) {
    struct schedstat st;
    pid = waitstat(&status, &st);
    if (pid < 0) {
      printf("waitstat failed\n");
      exit(1);
    }
    int k = 0;
    while (k < NCHILD && pids[k] != pid)
      k++;
    if (k == NCHILD)
      exit(1);
    stats[k] = st;
    if (status != 0)
      failed = 1;

    uint turnaround = st.completion_tick - st.arrival_tick;
    total_wait += st.total_wait_ticks;
    total_turnaround += turnaround;
    printf("\nPID %d Scheduling Metrics (burst=%d):\n", pid, bursts[k]);
    printf("  Turnaround Time: %d ticks\n", turnaround);
    printf("  Response Time: %d ticks\n", st.first_run_tick - st.arrival_tick);
    printf("  Waiting Time: %d ticks\n", st.total_wait_ticks);
    printf("  CPU Runtime: %d ticks\n", st.total_run_ticks);
    printf("  Scheduling Dispatches: %d\n", st.context_switches);
    printf("  Maximum Wait Interval: %d ticks\n", st.max_wait_ticks);
    printf("  Sleeping Time: %d ticks\n", st.total_sleep_ticks);
    uint64 overhead = st.context_switches ?
      st.sched_select_time / st.context_switches : 0;
    printf("  Average selection overhead: %ld timer units\n", overhead);
  }

  // waitstat may reap in process-table order, not completion order.
  int order[NCHILD] = {0, 1, 2};
  for (int i = 0; i < NCHILD; i++) {
    for (int j = i + 1; j < NCHILD; j++) {
      if (stats[order[j]].completion_tick < stats[order[i]].completion_tick) {
        int tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
      }
    }
  }
  printf("\nActual completion order:");
  for (int i = 0; i < NCHILD; i++) {
    printf(" %d", pids[order[i]]);
    if (order[i] != expected[i])
      failed = 1;
  }
  printf("\nAverage waiting time: %ld ticks\n", total_wait / NCHILD);
  printf("Average turnaround time: %ld ticks\n", total_turnaround / NCHILD);
  printf("%s scheduling test: %s\n", TEST_NAME, failed ? "FAIL" : "PASS");
  exit(failed);
}
