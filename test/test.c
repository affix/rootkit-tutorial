#define _GNU_SOURCE
#include <unistd.h>
#include <sys/syscall.h>
#include <signal.h>
#include <stdio.h>

int main(void)
{
  long r = syscall(SYS_kill, getpid(), "1337"); // must go through __NR_kill
  printf("SYS_kill => %ld\n", r);
  return 0;
}