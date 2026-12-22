/* Force-included (-include) when building upstream's sources with clang. Upstream is written for
 * GCC, whose <stdatomic.h> macros accept plain (non-_Atomic) objects; clang's reject them. These
 * map the same calls to the __atomic builtins on the unqualified type, so plain and _Atomic objects both work. */
#define HAMI_U(p) ((__typeof_unqual__(*(p)) *)(p))
#ifndef HAMI_MAYHEM_ATOMIC_COMPAT_H
#define HAMI_MAYHEM_ATOMIC_COMPAT_H
#include <stdatomic.h>
#undef atomic_load_explicit
#undef atomic_store_explicit
#undef atomic_fetch_add_explicit
#undef atomic_fetch_sub_explicit
#undef atomic_compare_exchange_strong
#undef atomic_compare_exchange_strong_explicit
#undef atomic_compare_exchange_weak_explicit
#define atomic_load_explicit(p, o) __atomic_load_n((HAMI_U(p)), (o))
#define atomic_store_explicit(p, v, o) __atomic_store_n((HAMI_U(p)), (v), (o))
#define atomic_fetch_add_explicit(p, v, o) __atomic_fetch_add((HAMI_U(p)), (v), (o))
#define atomic_fetch_sub_explicit(p, v, o) __atomic_fetch_sub((HAMI_U(p)), (v), (o))
#define atomic_compare_exchange_strong(p, e, d) \
    __atomic_compare_exchange_n((HAMI_U(p)), (e), (d), 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define atomic_compare_exchange_strong_explicit(p, e, d, s, f) \
    __atomic_compare_exchange_n((HAMI_U(p)), (e), (d), 0, (s), (f))
#define atomic_compare_exchange_weak_explicit(p, e, d, s, f) \
    __atomic_compare_exchange_n((HAMI_U(p)), (e), (d), 1, (s), (f))
#endif
