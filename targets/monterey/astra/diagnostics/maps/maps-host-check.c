
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef unsigned long long u64;
#define PAGE_SIZE 4096UL
#define PAGE_MASK (~(PAGE_SIZE-1))
#define IS_ENABLED(x) 1
#define CONFIG_DEBUG_ENTRY 1
#define noinline __attribute__((noinline))
#define pr_info printf
#define EPERM 1
#define ESTALE 116
#define EINVAL 22
#define EOPNOTSUPP 95
#define BH_BSP_MAPS_CALL 0x584e554d41505331ULL
#define BH_BSP_PAGE_CALL 2
struct fki_regs { u64 rax, rdi, rsi, rdx, rsp; };
struct fki_cpu { struct fki_regs regs; bool user_mode, user_window; u64 user_kstack_base, foreign_cr3, kernel_cr3, user_cr3, owned_generation, dynamic_start; void *user_abi; };
struct fki_interval { int x; };
struct xnufusion_mm_lease { int x; };
struct fki_task_mm { u64 epoch; struct fki_interval interval; struct xnufusion_mm_lease lease; };
struct bh_loan_work { u64 generation; };
static int svc_rc;
int fki_interval_check_service(struct fki_task_mm *t, u64 e, u64 g, u64 s){ return svc_rc; }
static int sw_rc;
int xnufusion_mm_switch_task(struct xnufusion_mm_lease *l, struct fki_interval *i, u64 e, u64 s, struct fki_cpu *c, unsigned long r, unsigned long u, unsigned long end){ return sw_rc; }
#define BH_MONTEREY_STACK_BYTES (4 * PAGE_SIZE)

static noinline void bh_bsp_maps_rejected(struct bh_loan_work *run, struct fki_task_mm *task,
					  const struct fki_cpu *c, u64 seq, int rc, bool called,
					  bool from_task, unsigned long idle_end)
{
	const u64 rsp = c->regs.rsp, kbase = c->user_kstack_base;
	const bool window_stack = kbase && rsp >= kbase && rsp - kbase < BH_MONTEREY_STACK_BYTES;
	int service = fki_interval_check_service(task, task->epoch, run->generation, seq);

	pr_info("fki: maps rejected seq=%llu rc=%d called=%d gen_ok=%d to_task=%d from_task=%d "
		"user_mode=%d window=%d window_stack=%d kernel_cr3=%d user_cr3=%d "
		"owned_gen=%d dynamic=%d service=%d\n",
		seq, rc, called, c->regs.rdx == run->generation, !!c->regs.rsi, from_task,
		c->user_mode, c->user_window, window_stack, c->foreign_cr3 == c->kernel_cr3,
		!!c->user_cr3, c->owned_generation == run->generation,
		c->dynamic_start == idle_end, service);
}


static int run_case(struct bh_loan_work *run, struct fki_task_mm *task, struct fki_cpu *c, u64 sequence,
  bool idle, unsigned long idle_root, unsigned long idle_end, bool sealed,
  unsigned long *task_root_p, unsigned long *task_user_p)
{
	int rc = 0; unsigned long task_root=*task_root_p, task_user=*task_user_p;
	switch (c->regs.rax) {
		case BH_BSP_MAPS_CALL: {
			bool maps_called = false;

			/* RDI is a logical kernel PML4, RSI the separate user
			 * PML4 (zero only for Idle). Keep MAPS off the PMAP
			 * revision stream. Interval sequence always advances. */
			if (!idle || !idle_root)
				rc = -EPERM;
			else if (c->regs.rdx != run->generation)
				rc = -ESTALE;
			else if (!c->regs.rdi || ((c->regs.rdi | c->regs.rsi) & ~PAGE_MASK) ||
				 ((c->regs.rdi == idle_root) != !c->regs.rsi))
				rc = -EINVAL;
			else if (c->regs.rsi && !sealed)
				rc = -EPERM;
			else if (c->regs.rsi && !c->user_abi)
				rc = -EOPNOTSUPP;
			else {
				maps_called = true;
				rc = xnufusion_mm_switch_task(&task->lease, &task->interval,
						task->epoch, sequence, c, c->regs.rdi,
						c->regs.rsi, idle_end);
			}
			if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc)
				bh_bsp_maps_rejected(run, task, c, sequence, rc, maps_called,
						     !!task_root, idle_end);
			if (!rc) {
				task_root = c->regs.rsi ? c->regs.rdi : 0;
				task_user = c->regs.rsi;
			}
			break;
		}

	default: rc = -EOPNOTSUPP;
	}
	*task_root_p = task_root; *task_user_p = task_user;
	return rc;
}
int main(void){
	struct bh_loan_work run={.generation=1}; struct fki_task_mm t={.epoch=2}; int fails=0;
	struct fki_cpu c={0}; unsigned long tr, tu; int rc; void *abi=(void*)1;
	/* 1: task switch accepted */
	c=(struct fki_cpu){.regs={BH_BSP_MAPS_CALL,0x5000,0x6000,1,0},.user_abi=abi}; tr=0;tu=0; sw_rc=0;
	rc=run_case(&run,&t,&c,10,true,0x1000,0x4000,true,&tr,&tu); fails+= !(rc==0&&tr==0x5000&&tu==0x6000);
	/* 2: return to Idle accepted */
	c.regs=(struct fki_regs){BH_BSP_MAPS_CALL,0x1000,0,1,0};
	rc=run_case(&run,&t,&c,11,true,0x1000,0x4000,true,&tr,&tu); fails+= !(rc==0&&tr==0&&tu==0);
	/* 3: wrong generation rejected, state unchanged, switch not called */
	tr=0x5000;tu=0x6000; sw_rc=999;
	c.regs=(struct fki_regs){BH_BSP_MAPS_CALL,0x7000,0x8000,9,0};
	rc=run_case(&run,&t,&c,12,true,0x1000,0x4000,true,&tr,&tu); fails+= !(rc==-ESTALE&&tr==0x5000&&tu==0x6000);
	/* 4: commit refusal propagated unchanged, state unchanged, regs unchanged */
	sw_rc=-ESTALE; c.user_window=true; c.user_kstack_base=0x10000; c.regs=(struct fki_regs){BH_BSP_MAPS_CALL,0x7000,0x8000,1,0x20000};
	rc=run_case(&run,&t,&c,13,true,0x1000,0x4000,true,&tr,&tu); fails+= !(rc==-ESTALE&&tr==0x5000&&tu==0x6000&&c.regs.rdi==0x7000&&c.regs.rsp==0x20000);
	printf("fails=%d\n",fails); return fails;
}
