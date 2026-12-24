/** @defgroup api_mutex Mutexes / Futexes
 * @ingroup api
 * Basic synchronization primitives for use inside one process.
 *
 * `#include <cmrx/ipc/mutex.h>`
 *
 * CMRX offers mutual exclusive access facilities for userspace processes based on
 * concept of futexes (fast userspace mutexes) which is available on all platforms
 * that support atomic operations. Futexes are implemented in userspace which
 * gives them speed advantage by avoiding entering kernel mode in many scenarios.
 *
 * Platforms which don't support atomics will fall-back to kernel-based mutex
 * implementation which provides same features yet it is considerably slower due
 * to the need to enter kernel mode with every mutex action.
 *
 * This selection is made automatically depending on atomics support.
 *
 * Regardless of which implementation is used, mutexes are always process-local.
 * Two processes can't share single mutex. This behavior is by design. If two
 * processes need to synchronize, they have to use some other mechanism, such as
 * notifications or RPC calls.
 *
 * @{
 */
#pragma once

#include <stdint.h>
#include <arch/sysenter.h>

#define MUTEX_INITIALIZED				1

/** Compile time initialization of futex.
 * If futex is initialized using this value, then it is not necessary
 * to call futex_init() during runtime.
 */
#define FUTEX_STATIC_INIT		{ 0xFF, 0, 0 }

/** Success return value from futex API */
#define FUTEX_SUCCESS					0

/** Unsuccessful return value from futex API */
#define FUTEX_FAILURE					1

/** Futex structure.
 * This is fast userspace mutex, which avoids calling kernel.
 * It provides basic functionality for locking, unlocking and
 * non-blocking lock. It can be single-issue, or recursive.
 *
 * @note This structure is shared between the kernel and the userspace to implement futex semantics
 */
typedef struct {
	uint8_t state;
	uint8_t owner;
} futex_t;

/* Mutex structure.
 * It wraps futex, which is being operated from within
 * kernel context. Kernel is using futex internally, so
 * there is no need to use big kernel lock.
 */
typedef futex_t mutex_t;

/* Futexes
 * Futex is fast userspace mutex. Advantage of futex
 * over mutex is, that it can be locked and unlocked completely
 * from userspace. Futexes can be shared safely between threads
 * of single process, yet can't be normally shared between threads
 * of multiple processes unless explicitly placed into shared
 * memory region.
 */

/** Initialize futex.
 * This function will initialize futex structure before first use.
 * It is an alternatvie to using @ref FUTEX_STATIC_INIT for cases
 * when mutex is created at runtime.
 * @param futex pointer to futex structure to be initialized
 * @returns FUTEX_SUCCESS
 */
int futex_init(futex_t * restrict futex);

/** Destroy futex.
 * This function will clean-up futex structure after it was used.
 * Technically it performs same action as @ref futex_init.
 * @param futex pointer to futex structure to be cleared
 * @return FUTEX_SUCCESS
 */
int futex_destroy(futex_t * futex);

/** Lock futex.
 * This function will lock the futex. If futex is already locked by some
 * other thread, this call will block until futex is unlocked by its
 * current holder. Thread waiting for futex is put into sleep and will be
 * woken up once futex is unlocked.
 *
 * If there are multiple threads waiting for mutex to be
 * unlocked then the waiting thread with highest priority will be the one which
 * gets hold of futex once it is unlocked.
 *
 * If futex is already locked when trying to lock it and the thread
 * which holds the futex has lower priority than the waiting thread
 * then the priority of thread holding the futex will be increased to
 * the priority of the waiting thread until it releases the futex.
 * Once the futex is released the priority boost is cancelled.
 * This can happen multiple times. Each time thread is waiting for
 * mutex, the priority of mutex holder will be raised to the priority
 * of waiter, if it is lower.
 * @note On platforms with atomics support this function bypasses kernel
 * as long as mutex can be locked without contention.
 * @param futex pointer to futex structure to be locked
 * @return FUTEX_SUCCESS
 */
int futex_lock(futex_t * futex);

/** Unlock futex.
 * This function will unlock the futex. Only futex locked by current thread
 * can be unlocked.
 *
 * If there are any other threads waiting for futex to be unlocked, then the
 * thread with highest priority is resumed and becomes new owner of the futex.
 *
 * If the priority of current thread was boosted due to blocking another thread
 * with higher priority, this boost is dropped.
 *
 * @warning Unlocking futex locked by another thread is considered programmer
 * error. It is detected in debug build via ASSERT but ignored in release build.
 *
 * @param futex pointer to futex structure to be unlocked
 * @return FUTEX_SUCCESS
 */
int futex_unlock(futex_t * futex);

/** Try to lock futex but don't block.
 * This function will try to lock futex. If futex is free, it gets locked
 * as if @ref futex_lock() was called. If futex is already locked by another
 * thread then this function will return with error instead of blocking.
 *
 * Unlike `futex_lock`, this function doesn't perform priority boost of
 * mutex holder.
 *
 * @param futex pointer to futex structure to be locked
 * @return @ref FUTEX_SUCCESS if mutex was locked, @ref FUTEX_FAILURE if mutex is already locked by other thread and locking failed.
 */
int futex_trylock(futex_t * futex);

/** @} */
