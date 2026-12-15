/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_TOPOLOGY_INPUT_H
#define XNUL_TOPOLOGY_INPUT_H
struct xnul_topology_input {
 uint32_t core_count, thread_count;
 uint32_t cpuid_cores_per_package, cpuid_logical_per_package;
 uint32_t cache_size[LCACHE_MAX],cache_sharing[LCACHE_MAX],cache_partitions[LCACHE_MAX];
 uint32_t cache_linesize;
};
static inline void
xnul_topology_copy(struct xnul_topology_input *out,const i386_cpu_info_t *info)
{
 out->core_count=info->core_count;
 out->thread_count=info->thread_count;
 out->cpuid_cores_per_package=info->cpuid_cores_per_package;
 out->cpuid_logical_per_package=info->cpuid_logical_per_package;
 out->cache_linesize=info->cache_linesize;
 for(unsigned i=0;i<LCACHE_MAX;i++){
  out->cache_size[i]=info->cache_size[i];
  out->cache_sharing[i]=info->cache_sharing[i];
  out->cache_partitions[i]=info->cache_partitions[i];
 }
}
extern boolean_t xnul_amd_boot_topology_input(struct xnul_topology_input *);
#endif
