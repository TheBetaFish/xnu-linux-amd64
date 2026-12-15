# Run with the path to the reconstructed trap.c.
# Host-only model of xnufusion_sidt_cpu() from osfmk/i386/trap.c. No privileged
# instruction, real trap, user return or kernel memory layout is exercised.
# Claude (Anthropic) rev2 2026-12-15, replaces the GPT five-form test.
#
# Valid encodings come from GNU as (table below, generated once with
# "as --64" + objdump); expected effective addresses are computed here from
# the operand description, independently of the C decoder. If as/objdump are
# installed, every encoding is re-assembled and compared first.
import json, shutil, subprocess, tempfile
from pathlib import Path

CASES = [
    [["rax", None, 1, 0], "0f0108"],
    [["rax", None, 1, -128], "0f014880"],
    [["rax", None, 1, -72], "0f0148b8"],
    [["rax", None, 1, -64], "0f0148c0"],
    [["rax", None, 1, -136], "0f018878ffffff"],
    [["rax", None, 1, 16], "0f014810"],
    [["rax", None, 1, -16], "0f0148f0"],
    [["rax", None, 1, 127], "0f01487f"],
    [["rax", None, 1, -4096], "0f018800f0ffff"],
    [["rax", None, 1, 74565], "0f018845230100"],
    [["rcx", None, 1, 0], "0f0109"],
    [["rcx", None, 1, -128], "0f014980"],
    [["rcx", None, 1, -72], "0f0149b8"],
    [["rcx", None, 1, -64], "0f0149c0"],
    [["rcx", None, 1, -136], "0f018978ffffff"],
    [["rcx", None, 1, 16], "0f014910"],
    [["rcx", None, 1, -16], "0f0149f0"],
    [["rcx", None, 1, 127], "0f01497f"],
    [["rcx", None, 1, -4096], "0f018900f0ffff"],
    [["rcx", None, 1, 74565], "0f018945230100"],
    [["rdx", None, 1, 0], "0f010a"],
    [["rdx", None, 1, -128], "0f014a80"],
    [["rdx", None, 1, -72], "0f014ab8"],
    [["rdx", None, 1, -64], "0f014ac0"],
    [["rdx", None, 1, -136], "0f018a78ffffff"],
    [["rdx", None, 1, 16], "0f014a10"],
    [["rdx", None, 1, -16], "0f014af0"],
    [["rdx", None, 1, 127], "0f014a7f"],
    [["rdx", None, 1, -4096], "0f018a00f0ffff"],
    [["rdx", None, 1, 74565], "0f018a45230100"],
    [["rbx", None, 1, 0], "0f010b"],
    [["rbx", None, 1, -128], "0f014b80"],
    [["rbx", None, 1, -72], "0f014bb8"],
    [["rbx", None, 1, -64], "0f014bc0"],
    [["rbx", None, 1, -136], "0f018b78ffffff"],
    [["rbx", None, 1, 16], "0f014b10"],
    [["rbx", None, 1, -16], "0f014bf0"],
    [["rbx", None, 1, 127], "0f014b7f"],
    [["rbx", None, 1, -4096], "0f018b00f0ffff"],
    [["rbx", None, 1, 74565], "0f018b45230100"],
    [["rsp", None, 1, 0], "0f010c24"],
    [["rsp", None, 1, -128], "0f014c2480"],
    [["rsp", None, 1, -72], "0f014c24b8"],
    [["rsp", None, 1, -64], "0f014c24c0"],
    [["rsp", None, 1, -136], "0f018c2478ffffff"],
    [["rsp", None, 1, 16], "0f014c2410"],
    [["rsp", None, 1, -16], "0f014c24f0"],
    [["rsp", None, 1, 127], "0f014c247f"],
    [["rsp", None, 1, -4096], "0f018c2400f0ffff"],
    [["rsp", None, 1, 74565], "0f018c2445230100"],
    [["rbp", None, 1, 0], "0f014d00"],
    [["rbp", None, 1, -128], "0f014d80"],
    [["rbp", None, 1, -72], "0f014db8"],
    [["rbp", None, 1, -64], "0f014dc0"],
    [["rbp", None, 1, -136], "0f018d78ffffff"],
    [["rbp", None, 1, 16], "0f014d10"],
    [["rbp", None, 1, -16], "0f014df0"],
    [["rbp", None, 1, 127], "0f014d7f"],
    [["rbp", None, 1, -4096], "0f018d00f0ffff"],
    [["rbp", None, 1, 74565], "0f018d45230100"],
    [["rsi", None, 1, 0], "0f010e"],
    [["rsi", None, 1, -128], "0f014e80"],
    [["rsi", None, 1, -72], "0f014eb8"],
    [["rsi", None, 1, -64], "0f014ec0"],
    [["rsi", None, 1, -136], "0f018e78ffffff"],
    [["rsi", None, 1, 16], "0f014e10"],
    [["rsi", None, 1, -16], "0f014ef0"],
    [["rsi", None, 1, 127], "0f014e7f"],
    [["rsi", None, 1, -4096], "0f018e00f0ffff"],
    [["rsi", None, 1, 74565], "0f018e45230100"],
    [["rdi", None, 1, 0], "0f010f"],
    [["rdi", None, 1, -128], "0f014f80"],
    [["rdi", None, 1, -72], "0f014fb8"],
    [["rdi", None, 1, -64], "0f014fc0"],
    [["rdi", None, 1, -136], "0f018f78ffffff"],
    [["rdi", None, 1, 16], "0f014f10"],
    [["rdi", None, 1, -16], "0f014ff0"],
    [["rdi", None, 1, 127], "0f014f7f"],
    [["rdi", None, 1, -4096], "0f018f00f0ffff"],
    [["rdi", None, 1, 74565], "0f018f45230100"],
    [["r8", None, 1, 0], "410f0108"],
    [["r8", None, 1, -128], "410f014880"],
    [["r8", None, 1, -72], "410f0148b8"],
    [["r8", None, 1, -64], "410f0148c0"],
    [["r8", None, 1, -136], "410f018878ffffff"],
    [["r8", None, 1, 16], "410f014810"],
    [["r8", None, 1, -16], "410f0148f0"],
    [["r8", None, 1, 127], "410f01487f"],
    [["r8", None, 1, -4096], "410f018800f0ffff"],
    [["r8", None, 1, 74565], "410f018845230100"],
    [["r9", None, 1, 0], "410f0109"],
    [["r9", None, 1, -128], "410f014980"],
    [["r9", None, 1, -72], "410f0149b8"],
    [["r9", None, 1, -64], "410f0149c0"],
    [["r9", None, 1, -136], "410f018978ffffff"],
    [["r9", None, 1, 16], "410f014910"],
    [["r9", None, 1, -16], "410f0149f0"],
    [["r9", None, 1, 127], "410f01497f"],
    [["r9", None, 1, -4096], "410f018900f0ffff"],
    [["r9", None, 1, 74565], "410f018945230100"],
    [["r10", None, 1, 0], "410f010a"],
    [["r10", None, 1, -128], "410f014a80"],
    [["r10", None, 1, -72], "410f014ab8"],
    [["r10", None, 1, -64], "410f014ac0"],
    [["r10", None, 1, -136], "410f018a78ffffff"],
    [["r10", None, 1, 16], "410f014a10"],
    [["r10", None, 1, -16], "410f014af0"],
    [["r10", None, 1, 127], "410f014a7f"],
    [["r10", None, 1, -4096], "410f018a00f0ffff"],
    [["r10", None, 1, 74565], "410f018a45230100"],
    [["r11", None, 1, 0], "410f010b"],
    [["r11", None, 1, -128], "410f014b80"],
    [["r11", None, 1, -72], "410f014bb8"],
    [["r11", None, 1, -64], "410f014bc0"],
    [["r11", None, 1, -136], "410f018b78ffffff"],
    [["r11", None, 1, 16], "410f014b10"],
    [["r11", None, 1, -16], "410f014bf0"],
    [["r11", None, 1, 127], "410f014b7f"],
    [["r11", None, 1, -4096], "410f018b00f0ffff"],
    [["r11", None, 1, 74565], "410f018b45230100"],
    [["r12", None, 1, 0], "410f010c24"],
    [["r12", None, 1, -128], "410f014c2480"],
    [["r12", None, 1, -72], "410f014c24b8"],
    [["r12", None, 1, -64], "410f014c24c0"],
    [["r12", None, 1, -136], "410f018c2478ffffff"],
    [["r12", None, 1, 16], "410f014c2410"],
    [["r12", None, 1, -16], "410f014c24f0"],
    [["r12", None, 1, 127], "410f014c247f"],
    [["r12", None, 1, -4096], "410f018c2400f0ffff"],
    [["r12", None, 1, 74565], "410f018c2445230100"],
    [["r13", None, 1, 0], "410f014d00"],
    [["r13", None, 1, -128], "410f014d80"],
    [["r13", None, 1, -72], "410f014db8"],
    [["r13", None, 1, -64], "410f014dc0"],
    [["r13", None, 1, -136], "410f018d78ffffff"],
    [["r13", None, 1, 16], "410f014d10"],
    [["r13", None, 1, -16], "410f014df0"],
    [["r13", None, 1, 127], "410f014d7f"],
    [["r13", None, 1, -4096], "410f018d00f0ffff"],
    [["r13", None, 1, 74565], "410f018d45230100"],
    [["r14", None, 1, 0], "410f010e"],
    [["r14", None, 1, -128], "410f014e80"],
    [["r14", None, 1, -72], "410f014eb8"],
    [["r14", None, 1, -64], "410f014ec0"],
    [["r14", None, 1, -136], "410f018e78ffffff"],
    [["r14", None, 1, 16], "410f014e10"],
    [["r14", None, 1, -16], "410f014ef0"],
    [["r14", None, 1, 127], "410f014e7f"],
    [["r14", None, 1, -4096], "410f018e00f0ffff"],
    [["r14", None, 1, 74565], "410f018e45230100"],
    [["r15", None, 1, 0], "410f010f"],
    [["r15", None, 1, -128], "410f014f80"],
    [["r15", None, 1, -72], "410f014fb8"],
    [["r15", None, 1, -64], "410f014fc0"],
    [["r15", None, 1, -136], "410f018f78ffffff"],
    [["r15", None, 1, 16], "410f014f10"],
    [["r15", None, 1, -16], "410f014ff0"],
    [["r15", None, 1, 127], "410f014f7f"],
    [["r15", None, 1, -4096], "410f018f00f0ffff"],
    [["r15", None, 1, 74565], "410f018f45230100"],
    [["rbp", "rcx", 1, 0], "0f014c0d00"],
    [["rbp", "rcx", 1, -32], "0f014c0de0"],
    [["rbp", "rcx", 1, 1024], "0f018c0d00040000"],
    [["rbp", "rcx", 2, 0], "0f014c4d00"],
    [["rbp", "rcx", 2, -32], "0f014c4de0"],
    [["rbp", "rcx", 2, 1024], "0f018c4d00040000"],
    [["rbp", "rcx", 4, 0], "0f014c8d00"],
    [["rbp", "rcx", 4, -32], "0f014c8de0"],
    [["rbp", "rcx", 4, 1024], "0f018c8d00040000"],
    [["rbp", "rcx", 8, 0], "0f014ccd00"],
    [["rbp", "rcx", 8, -32], "0f014ccde0"],
    [["rbp", "rcx", 8, 1024], "0f018ccd00040000"],
    [["rsp", "r12", 1, 0], "420f010c24"],
    [["rsp", "r12", 1, -32], "420f014c24e0"],
    [["rsp", "r12", 1, 1024], "420f018c2400040000"],
    [["rsp", "r12", 2, 0], "420f010c64"],
    [["rsp", "r12", 2, -32], "420f014c64e0"],
    [["rsp", "r12", 2, 1024], "420f018c6400040000"],
    [["rsp", "r12", 4, 0], "420f010ca4"],
    [["rsp", "r12", 4, -32], "420f014ca4e0"],
    [["rsp", "r12", 4, 1024], "420f018ca400040000"],
    [["rsp", "r12", 8, 0], "420f010ce4"],
    [["rsp", "r12", 8, -32], "420f014ce4e0"],
    [["rsp", "r12", 8, 1024], "420f018ce400040000"],
    [["r13", "rax", 1, 0], "410f014c0500"],
    [["r13", "rax", 1, -32], "410f014c05e0"],
    [["r13", "rax", 1, 1024], "410f018c0500040000"],
    [["r13", "rax", 2, 0], "410f014c4500"],
    [["r13", "rax", 2, -32], "410f014c45e0"],
    [["r13", "rax", 2, 1024], "410f018c4500040000"],
    [["r13", "rax", 4, 0], "410f014c8500"],
    [["r13", "rax", 4, -32], "410f014c85e0"],
    [["r13", "rax", 4, 1024], "410f018c8500040000"],
    [["r13", "rax", 8, 0], "410f014cc500"],
    [["r13", "rax", 8, -32], "410f014cc5e0"],
    [["r13", "rax", 8, 1024], "410f018cc500040000"],
    [["rax", "r15", 1, 0], "420f010c38"],
    [["rax", "r15", 1, -32], "420f014c38e0"],
    [["rax", "r15", 1, 1024], "420f018c3800040000"],
    [["rax", "r15", 2, 0], "420f010c78"],
    [["rax", "r15", 2, -32], "420f014c78e0"],
    [["rax", "r15", 2, 1024], "420f018c7800040000"],
    [["rax", "r15", 4, 0], "420f010cb8"],
    [["rax", "r15", 4, -32], "420f014cb8e0"],
    [["rax", "r15", 4, 1024], "420f018cb800040000"],
    [["rax", "r15", 8, 0], "420f010cf8"],
    [["rax", "r15", 8, -32], "420f014cf8e0"],
    [["rax", "r15", 8, 1024], "420f018cf800040000"],
    [["r12", "rbx", 1, 0], "410f010c1c"],
    [["r12", "rbx", 1, -32], "410f014c1ce0"],
    [["r12", "rbx", 1, 1024], "410f018c1c00040000"],
    [["r12", "rbx", 2, 0], "410f010c5c"],
    [["r12", "rbx", 2, -32], "410f014c5ce0"],
    [["r12", "rbx", 2, 1024], "410f018c5c00040000"],
    [["r12", "rbx", 4, 0], "410f010c9c"],
    [["r12", "rbx", 4, -32], "410f014c9ce0"],
    [["r12", "rbx", 4, 1024], "410f018c9c00040000"],
    [["r12", "rbx", 8, 0], "410f010cdc"],
    [["r12", "rbx", 8, -32], "410f014cdce0"],
    [["r12", "rbx", 8, 1024], "410f018cdc00040000"],
    [[None, "rcx", 1, 8192], "0f010c0d00200000"],
    [[None, "rcx", 8, 8192], "0f010ccd00200000"],
    [[None, "r9", 1, 8192], "420f010c0d00200000"],
    [[None, "r9", 8, 8192], "420f010ccd00200000"],
    [["rip", None, 1, 256], "0f010d00010000"],
    [["rip", None, 1, -64], "0f010dc0ffffff"]
]
REGS = ['rax','rcx','rdx','rbx','rsp','rbp','rsi','rdi','r8','r9','r10','r11','r12','r13','r14','r15']
CODE, DATA = 0x40000000, 0x70000000  # synthetic addresses
PC = CODE + 0x8fb

def operand(b, ix, s, d):
    if b == 'rip':
        return f'{d}(%rip)'
    return f'{d}(' + (f'%{b}' if b else '') + (f',%{ix},{s}' if ix else '') + ')'

def reassemble():
    if not (shutil.which('as') and shutil.which('objdump')):
        print('SKIP re-assembly: as/objdump not installed, using embedded table')
        return
    with tempfile.TemporaryDirectory() as t:
        src = Path(t, 'a.s')
        src.write_text('.text\n' + ''.join(f'sidt {operand(*c[0])}\n' for c in CASES))
        subprocess.run(['as', '--64', '-o', Path(t, 'a.o'), src], check=True)
        out = subprocess.check_output(['objdump', '-d', '--insn-width=16', Path(t, 'a.o')], text=True)
    got = [''.join(l.split('\t')[1].split()) for l in out.splitlines() if '\tsidt' in l]
    assert got == [c[1] for c in CASES], 'assembler encodings differ from table'
    print('re-assembled', len(got), 'encodings: identical')

def valid_case(spec, hexbytes):
    b, ix, s, d = spec
    regs = {r: DATA + 0x8000 + 0x10 * k for k, r in enumerate(REGS)}
    n = len(hexbytes) // 2
    if b == 'rip':
        dest = PC + n + d
    else:
        if ix:
            regs[ix] = 0x18 if b else (DATA + 0x4000) // s
        if b == 'rsp' and ix is None:
            pass
        dest = (regs[b] if b else 0) + ((regs[ix] * s) if ix else 0) + d
    return dict(code=hexbytes, regs=[regs[r] for r in REGS], len=n, dest=dest)

def c_case(c):
    regs = ','.join(f'0x{v:x}ULL' for v in c['regs'])
    code = ','.join('0x' + c['code'][i:i+2] for i in range(0, len(c['code']), 2))
    return f'{{{{{code}}},{len(c["code"])//2},{{{regs}}},{c["len"]},0x{c["dest"]:x}ULL}}'

def main():
    reassemble()
    s = Path(__import__('sys').argv[1]).read_text()
    helper = s[s.index('/*\n * XNULINUX, 2026-12-15. Hosted'):s.index('/*\n *\tTrap from user mode.')]
    valid = [valid_case(*c) for c in CASES]
    # Exercise a stack slot with synthetic registers.
    regs = [0] * 16
    regs[5] = DATA + 0x6a20
    valid.append(dict(code='0f014d80', len=4, dest=DATA+0x69a0, regs=regs))
    test = TEMPLATE.replace('@HELPER@', helper).replace('@VALID@', ',\n'.join(c_case(c) for c in valid)) \
                   .replace('@NVALID@', str(len(valid))).replace('@CODE@', hex(CODE)).replace('@DATA@', hex(DATA)) \
                   .replace('@PC@', hex(PC))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / 'test'
        Path(tmp, 'test.c').write_text(test)
        subprocess.run(['clang', '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-fsanitize=undefined', '-fsanitize-trap=undefined',
                        Path(tmp, 'test.c'), '-o', exe], check=True)
        subprocess.run([exe], check=True)

TEMPLATE = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t user_addr_t;
typedef int boolean_t;
typedef struct { uint64_t rip, rsp, cs, err, rflags; } isf_t;
typedef struct { uint64_t rdi, rsi, rdx, r10, r8, r9, r15, r14, r13, r12, r11, rbp, rbx, rcx, rax; isf_t isf; } x86_saved_state64_t;
#define USER64_CS 0x2b
#define VM_MAX_USER_PAGE_ADDRESS 0x00007FFFFFFFF000ULL
#define PAGE_SIZE 4096
#define PAGE_MASK 4095
#define EFL_TF 0x100
#define EFL_VM 0x20000
#define TRUE 1
#define FALSE 0
static int xnufusion_owned_bsp = 1, hosted, umip = 1;
static int beringia_hosted(void) { return hosted; }
static unsigned long get_cr4(void) { return umip ? 0x370ef0UL : 0x3706f0UL; }
/* Sparse user memory: a few pages with read and write permission. */
struct page { uint64_t va; int r, w; unsigned char b[PAGE_SIZE]; };
static struct page pages[24];
static int npages, copies_out;
static void map(uint64_t va, int r, int w) { pages[npages].va = va; pages[npages].r = r; pages[npages].w = w; memset(pages[npages].b, 0xaa, PAGE_SIZE); npages++; }
static struct page *find(uint64_t a) { for (int i = 0; i < npages; i++) if (a - pages[i].va < PAGE_SIZE) return &pages[i]; return 0; }
static int copyin(uint64_t a, void *d, size_t n) {
  for (size_t i = 0; i < n; i++) { struct page *p = find(a + i); if (!p || !p->r) return 14; ((unsigned char *)d)[i] = p->b[(a + i) & PAGE_MASK]; }
  return 0; }
static int copyout(const void *s, uint64_t a, size_t n) {
  assert(n == 10);
  for (size_t i = 0; i < n; i++) { struct page *p = find(a + i); if (!p || !p->w) return 14; }
  for (size_t i = 0; i < n; i++) find(a + i)->b[(a + i) & PAGE_MASK] = ((const unsigned char *)s)[i];
  copies_out++; return 0; }
static unsigned char peek(uint64_t a) { struct page *p = find(a); assert(p); return p->b[a & PAGE_MASK]; }
static void poke(uint64_t a, unsigned char v) { struct page *p = find(a); assert(p); p->b[a & PAGE_MASK] = v; }
@HELPER@
struct vcase { unsigned char code[15]; int n; uint64_t regs[16]; int len; uint64_t dest; };
static const struct vcase V[] = {
@VALID@
};
static void setregs(x86_saved_state64_t *r, const uint64_t *v, uint64_t pc) {
  memset(r, 0, sizeof *r);
  r->rax = v[0]; r->rcx = v[1]; r->rdx = v[2]; r->rbx = v[3]; r->isf.rsp = v[4]; r->rbp = v[5]; r->rsi = v[6]; r->rdi = v[7];
  r->r8 = v[8]; r->r9 = v[9]; r->r10 = v[10]; r->r11 = v[11]; r->r12 = v[12]; r->r13 = v[13]; r->r14 = v[14]; r->r15 = v[15];
  r->isf.rip = pc; r->isf.cs = USER64_CS; r->isf.rflags = 0x10246; }
static void reset(void) {
  npages = 0; copies_out = 0;
  map(@CODE@ , 1, 1);                          /* code page, writable only for rip-relative stores */
  for (int i = 0; i < 16; i++) map(@DATA@ + (uint64_t)i * PAGE_SIZE, 1, 1);
  map(0x70006000ULL, 1, 1); map(0x70007000ULL, 1, 1); }
static void put(uint64_t pc, const unsigned char *c, int n) { for (int i = 0; i < n; i++) poke(pc + i, c[i]); }
static int ok_case(const struct vcase *c, int cpu) {
  x86_saved_state64_t r, before; reset();
  for (uint64_t a = c->dest & ~(uint64_t)PAGE_MASK; a <= ((c->dest + 9) & ~(uint64_t)PAGE_MASK); a += PAGE_SIZE) if (!find(a)) map(a, 1, 1);
  put(@PC@, c->code, c->n); setregs(&r, c->regs, @PC@); before = r;
  if (!xnufusion_sidt_cpu(&r, cpu)) return 0;
  assert(copies_out == 1 && r.isf.rip == @PC@ + (uint64_t)c->len);
  r.isf.rip = before.isf.rip; assert(!memcmp(&r, &before, sizeof r));
  unsigned limit = 0x1000u + (unsigned)cpu;
  assert(peek(c->dest) == (limit & 0xff) && peek(c->dest + 1) == (limit >> 8));
  for (int j = 2; j < 10; j++) assert(peek(c->dest + j) == 0);
  /* Neighbouring bytes stay untouched, unless they are the instruction itself. */
  if (find(c->dest - 1) && !(c->dest - 1 >= @PC@ && c->dest - 1 < @PC@ + 15)) assert(peek(c->dest - 1) == 0xaa);
  if (find(c->dest + 10)) assert(peek(c->dest + 10) == 0xaa || (c->dest + 10 >= @PC@ && c->dest + 10 < @PC@ + 15));
  /* What libsyscall _os_cpu_number() then computes from the stored p1. */
  uint64_t p1 = 0; for (int j = 7; j >= 0; j--) p1 = (p1 << 8) | peek(c->dest + j);
  assert((p1 & 0xfff) == (unsigned)cpu);
  return 1; }
static int rejects(const unsigned char *code, int n, uint64_t pc, void (*tweak)(x86_saved_state64_t *), int cpu) {
  x86_saved_state64_t r, before; reset(); if (find(pc) && find(pc + n - 1)) put(pc, code, n);
  setregs(&r, V[@NVALID@ - 1].regs, pc); if (tweak) tweak(&r); before = r;
  int got = xnufusion_sidt_cpu(&r, cpu);
  if (got) return 0;
  assert(!memcmp(&r, &before, sizeof r) && copies_out == 0); return 1; }
static void cs32(x86_saved_state64_t *r) { r->isf.cs = 0x1b; }
static void cs0(x86_saved_state64_t *r) { r->isf.cs = 0x08; }
static void err1(x86_saved_state64_t *r) { r->isf.err = 0x10; }
static void tf(x86_saved_state64_t *r) { r->isf.rflags |= EFL_TF; }
static void vm86(x86_saved_state64_t *r) { r->isf.rflags |= EFL_VM; }
static void rbp_unmapped(x86_saved_state64_t *r) { r->rbp = 0x5000; }
static void rbp_top(x86_saved_state64_t *r) { r->rbp = VM_MAX_USER_PAGE_ADDRESS + 0x40; }
static void rbp_kernel(x86_saved_state64_t *r) { r->rbp = 0xffffff8000100080ULL; }
int main(void) {
  int nv = 0, nr = 0;
  for (int i = 0; i < @NVALID@; i++) {
    const int cpus[] = { 0, 1, 7, 63, 0xfff };
    for (unsigned k = 0; k < sizeof cpus / sizeof cpus[0]; k++) { assert(ok_case(&V[i], cpus[k])); nv++; }
  }
  /* Instruction split across a page boundary: second page mapped, then unmapped. */
  { const unsigned char c[] = { 0x0f, 0x01, 0x8d, 0x78, 0xff, 0xff, 0xff };
    x86_saved_state64_t r; uint64_t pc = @DATA@ + 2 * PAGE_SIZE - 3; reset(); put(pc, c, 7);
    setregs(&r, V[@NVALID@ - 1].regs, pc); r.rbp = @DATA@ + 0x9000;
    assert(xnufusion_sidt_cpu(&r, 5) && r.isf.rip == pc + 7 && peek(@DATA@ + 0x9000 - 0x88) == 5 && peek(@DATA@ + 0x9000 - 0x87) == 0x10); nv++;
    pc = @DATA@ + 16 * PAGE_SIZE - 3; reset(); put(pc, c, 3);
    setregs(&r, V[@NVALID@ - 1].regs, pc); r.rbp = @DATA@ + 0x9000;
    assert(!xnufusion_sidt_cpu(&r, 5) && copies_out == 0); nr++; }
  const unsigned char base[] = { 0x0f, 0x01, 0x4d, 0x80 };
  struct { unsigned char c[8]; int n; } bad[] = {
    {{0x66,0x0f,0x01,0x4d,0x80},5}, {{0x67,0x0f,0x01,0x4d,0x80},5}, {{0x64,0x0f,0x01,0x4d,0x80},5},
    {{0x65,0x0f,0x01,0x4d,0x80},5}, {{0xf0,0x0f,0x01,0x4d,0x80},5}, {{0xf3,0x0f,0x01,0x4d,0x80},5},
    {{0x2e,0x0f,0x01,0x4d,0x80},5}, {{0x48,0x48,0x0f,0x01,0x4d,0x80},6}, {{0x48,0x90},2},
    {{0x0f,0x01,0xc8},3}, {{0x0f,0x01,0xd0},3}, {{0x0f,0x01,0xf9},3}, {{0x0f,0x01,0xe0},3}, {{0x0f,0x01,0xc9},3},
    {{0x0f,0x01,0x45,0x80},4}, {{0x0f,0x01,0x55,0x80},4}, {{0x0f,0x01,0x5d,0x80},4}, {{0x0f,0x01,0x65,0x80},4},
    {{0x0f,0x01,0x7d,0x80},4}, {{0x0f,0x00,0x45,0x80},4}, {{0x0f,0x00,0x4d,0x80},4}, {{0x90,0x0f,0x01,0x4d},4},
  };
  for (unsigned k = 0; k < sizeof bad / sizeof bad[0]; k++) { assert(rejects(bad[k].c, bad[k].n, @PC@, 0, 1)); nr++; }
  void (*tw[])(x86_saved_state64_t *) = { cs32, cs0, err1, tf, vm86, rbp_unmapped, rbp_top, rbp_kernel };
  for (unsigned k = 0; k < sizeof tw / sizeof tw[0]; k++) { assert(rejects(base, 4, @PC@, tw[k], 1)); nr++; }
  assert(rejects(base, 4, @PC@, 0, -1)); assert(rejects(base, 4, @PC@, 0, 0x1000)); nr += 2;
  umip = 0; assert(rejects(base, 4, @PC@, 0, 1)); umip = 1; nr++;
  xnufusion_owned_bsp = 0; assert(rejects(base, 4, @PC@, 0, 1)); nr++;
  assert(rejects(base, 4, 0x5000, 0, 1)); nr++;                         /* unreadable code */
  assert(rejects(base, 4, VM_MAX_USER_PAGE_ADDRESS - 8, 0, 1)); nr++;     /* pc at the top */
  { /* read-only destination */ x86_saved_state64_t r; reset(); put(@PC@, base, 4); setregs(&r, V[@NVALID@ - 1].regs, @PC@);
    for (int i = 0; i < npages; i++) if (pages[i].va == 0x70006000ULL) pages[i].w = 0;
    assert(!xnufusion_sidt_cpu(&r, 1) && r.isf.rip == @PC@ && copies_out == 0); nr++; }
  hosted = 1; assert(ok_case(&V[@NVALID@ - 1], 3)); nv++;               /* generic Hosted path */
  printf("PASS %d completions (%d encodings x 5 CPUs + split page + Hosted), %d rejections\n", nv, @NVALID@, nr);
  return 0; }
'''

if __name__ == '__main__':
    main()
