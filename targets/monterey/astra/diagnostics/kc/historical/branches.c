// SPDX-License-Identifier: GPL-2.0-only
/* Linkage inventory only. Capstone 5 C API. The returned array contains branch type markers. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stddef.h>
typedef size_t csh;
struct cs_insn;
extern int cs_open(int, int, csh *);
extern unsigned int cs_version(int *, int *);
extern int cs_close(csh *);
extern struct cs_insn *cs_malloc(csh);
extern void cs_free(struct cs_insn *, size_t);
extern bool cs_disasm_iter(csh, const uint8_t **, size_t *, uint64_t *, struct cs_insn *);
extern const char *cs_insn_name(csh,unsigned int);
enum { ARCH_X86=3, MODE_64=8 };
struct stats { uint64_t decoded, undecoded, direct; };

int classify(const uint8_t *data,size_t size,uint8_t *kinds,struct stats *total) {
    int major=0,minor=0;
    csh handle=0;
    uint64_t pc=0;
    cs_version(&major,&minor);
    if (major!=5 || !size || cs_open(ARCH_X86,MODE_64,&handle)) return -1;
    struct cs_insn *ins=cs_malloc(handle);
    if (!ins) { cs_close(&handle); return -1; }
    int rc=0;
    const uint8_t *cursor=data;
    while (size) {
        size_t available=size;
        if (!cs_disasm_iter(handle,&cursor,&size,&pc,ins)) {
            if (size!=available) { rc=-1; break; }
            ++pc;
            ++cursor;
            --size;
            ++total->undecoded;
            continue;
        }
        if (size>=available || available-size>15 || pc!=(uint64_t)(cursor-data)) { rc=-1; break; }
        ++total->decoded;
        const size_t n=available-size;
        if (n<5) continue;
        int tag=0;
        if (cursor[-5]==0xe8) tag=1;
        else if (cursor[-5]==0xe9) tag=2;
        else if (n>=6 && cursor[-6]==0x0f && (cursor[-5]&0xf0)==0x80) tag=3;
        if (!tag) continue;
        /* id is the first unsigned int in the Capstone 5 cs_insn public record. */
        unsigned int id;
        memcpy(&id,ins,sizeof(id));
        const char *mn=cs_insn_name(handle,id);
        if (!mn) continue;
        if ((tag==1 && !strcmp(mn,"call")) || (tag==2 && !strcmp(mn,"jmp")) ||
            (tag==3 && mn[0]=='j' && strcmp(mn,"jmp"))) {
            kinds[pc-4]=(uint8_t)tag;
            ++total->direct;
        }
    }
    cs_free(ins,1);
    if (cs_close(&handle)) return -1;
    return rc;
}

