#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/init.h>
#include <linux/kprobes.h>
#include <linux/version.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Affix");
MODULE_DESCRIPTION("A simple kernel module");
MODULE_VERSION("1.0");

typedef asmlinkage long (*t_syscall)(const struct pt_regs *);
static t_syscall orig_kill;

unsigned long *get_syscall_table(void);
static unsigned long *syscall_table;

static inline void custom_write_cr0(unsigned long value)
{
  unsigned long __forced_order;

  asm volatile(
    "mov %0, %%cr0" : "+r"(value), "+m"(__forced_order)
  );
}

unsigned long * get_syscall_table(void) {

  static struct kprobe kp = {
      .symbol_name = "kallsyms_lookup_name"
  };

  unsigned long *syscall_table;
  typedef unsigned long (*kallsyms_lookup_name_t)(const char *name);
  kallsyms_lookup_name_t kallsyms_lookup_name;
  register_kprobe(&kp);
  kallsyms_lookup_name = (kallsyms_lookup_name_t)kp.addr;
  unregister_kprobe(&kp);
  syscall_table = (unsigned long *)kallsyms_lookup_name("sys_call_table");
  pr_info("Silverback: Found syscall table at %px\n", syscall_table);
  return syscall_table;
}

noinline asmlinkage long
silverback_kill(const struct pt_regs *pt_regs)
{
  pid_t pid = (pid_t)pt_regs->di;
  int sig = (int)pt_regs->si;

  pr_info("Silverback: Intercepted kill signal %d\n", sig);
  switch (sig) {
  case 64:
    pr_info("Silverback: Caught SIG64\n");
    break;
  default:
    pr_info("Silverback: Calling Original __NR_kill\n");
    return orig_kill(pt_regs);
  }
  return 0;
}
NOKPROBE_SYMBOL(silverback_kill);

static int __init silverback_start(void) {
  pr_info("Silverback: Loading...\n");

  syscall_table = get_syscall_table();
  unsigned long cr0 = read_cr0();

  orig_kill = (t_syscall)syscall_table[__NR_kill];
  pr_info("Silverback: Original kill syscall address: %px\n", orig_kill);

  custom_write_cr0(cr0 & ~0x00010000);
  WRITE_ONCE(syscall_table[__NR_kill], (unsigned long)silverback_kill);
  custom_write_cr0(cr0);
  pr_info("Silverback: orig=%px (%pS), ours=%px (%pS), hooked=%px (%pS)\n", orig_kill, orig_kill, silverback_kill, silverback_kill, (void *)syscall_table[__NR_kill], (void *)syscall_table[__NR_kill]);

  return 0;
}

static void __exit silverback_end(void) {
  printk(KERN_INFO "Silverback: Unloading...\n");
  unsigned long cr0 = read_cr0();
  custom_write_cr0(cr0 & ~0x00010000);
  syscall_table[__NR_kill] = (unsigned long)orig_kill;
  custom_write_cr0(cr0);
  pr_info("Silverback: Restored original kill syscall address: %px\n", orig_kill);
}

module_init(silverback_start);
module_exit(silverback_end);