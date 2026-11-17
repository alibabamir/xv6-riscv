
#include "kernel/pinfo.h"
#include "kernel/param.h"
#include "user/user.h"

static struct pinfo procs[NPROC];
static int children[3];

int
main(void)
{
  int parent_pid = getpid();
  int n;
  int found = 0;

  printf("=== getprocs test ===\n");

  // Create three child processes
  for(int i = 0; i < 3; i++){
    int pid = fork();

    if(pid < 0){
      printf("fork failed\n");
      exit(1);
    }

    if(pid == 0){
      pause(100);
      exit(0);
    }

    children[i] = pid;
    printf("Created child PID=%d\n", pid);
  }

  // Give children time to enter SLEEPING state
  pause(10);


  // Test max smaller than process count
  n = getprocs(procs, 2);
  printf("Test max=2: returned %d\n", n);

  if(n != 2)
    printf("FAIL: max=2\n");
  else
    printf("PASS: max=2\n");

  // Test max larger than active process count
  n = getprocs(procs, NPROC);
  printf("Test max=64: returned %d\n", n);

  if(n < 0){
    printf("FAIL: getprocs\n");
    exit(1);
  }

  // Check parent-child relationships
  for(int i = 0; i < n; i++){
    for(int j = 0; j < 3; j++){
      if(procs[i].pid == children[j]){
        printf("Child PID=%d PPID=%d STATE=%d\n",
               procs[i].pid,
               procs[i].ppid,
               procs[i].state);

        if(procs[i].ppid == parent_pid)
          found++;
      }
    }
  }

  if(found == 3)
    printf("PASS: PID and PPID\n");
  else
    printf("FAIL: PID and PPID\n");

  // Test invalid arguments
  if(getprocs(procs, -1) == -1)
    printf("PASS: negative max\n");
  else
    printf("FAIL: negative max\n");

  if(getprocs(0, 1) == -1)
    printf("PASS: null buffer\n");
  else
    printf("FAIL: null buffer\n");

  if(getprocs(procs, 0) == 0)
    printf("PASS: zero max\n");
  else
    printf("FAIL: zero max\n");

  // Run ps while children exist
  int pid = fork();

  if(pid == 0){
    char *args[] = {"ps", 0};
    exec("ps", args);
    printf("exec ps failed\n");
    exit(1);
  }

  if(pid > 0)
    wait(0);

  // Wait for the three children
  for(int i = 0; i < 3; i++)
    wait(0);

  printf("=== Test finished ===\n");
  exit(0);
}
