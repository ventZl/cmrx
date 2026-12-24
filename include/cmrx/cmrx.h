#pragma once

/** @defgroup os Kernel documentation
 *
 * Documentation of kernel internals.
 * 
 * Covers parts of CMRX running in the privileged mode. Most of this code is accessible
 * via system calls, while some being triggered by timing provider API or occupying vital
 * system handlers. Kernel is divided into two parts: platform-independent part and part
 * that is ported to support individual platforms. 
 *
 * Documentation of kernel internals is usable if you want to understand how certain
 * features are implemented or if you are porting CMRX to another platform.
 * @{
 */

#include <stdint.h>
#include <conf/kernel.h>
#include <arch/sysenter.h>

// Declaring this as noreturn will break HIL tests
extern void _os_start(uint8_t start_core);

/** @} */

/** @defgroup api_standard Standard API
 * @ingroup api
 * API providing standardized access to various aspects required by userland.
 *
 * `#include <cmrx/cmrx.h>`
 *
 * @{ */

/** Start up the kernel.
 * This macro will start the kernel scheduler and never return. It is an
 * alias to @ref _os_start() kernel function. On unicore platforms this macro
 * takes no arguments. On SMP-capable platforms, this macro takes one argument
 * which denotes which core kernel is starting on. This value must represent
 * the core code is running on otherwise the outcome is undefined.
 *
 * It is possible to start CMRX only on some of available cores. During
 * first kernel startup all kernel structures are brought up. During subsequent
 * initialization only structures for that specific core are brought up.
 *
 * Unless system is horribly misconfigured, this call will never return.
 * Instead auto-created thread with highest priority will start execution.
 *
 * Kernel creates one idle thread during its initialization, so even if all
 * other user-created threads will return and thus cease to exist, this function
 * won't return.
 *
 * There is possibility to shut down the kernel by calling @ref shutdown() syscall.
 * This syscall will shutdown kernel scheduler destroying any context that might
 * still be existing. After kernel is stopped, **privileged** execution will
 * continue in function @ref cmrx_shutdown_handler instead. This function
 * can be overriden by integrator to perform some custom action, such as handling
 * of firmware update. If no custom override is specified, then default
 * implementation will try to reset the CPU.
 *
 * @param core core on which kernel is being started (only for SMP platforms)
 */
#ifdef CMRX_ARCH_SMP_SUPPORTED
#   define os_start(core) _os_start((core))
#else
#   define os_start() _os_start(0)
#endif

/** Obtain the current CPU frequency.
 * Give userspace applications access to the current CPU frequency.
 *
 * @returns CPU frequency in Hz or 0 if frequency is unknown or unreliable.
 */
__SYSCALL long get_cpu_freq(void);

/** Obtain the current scheduler time.
 * Returns current scheduler time. The time is returned with nanosecond
 * resolution and precision depending on the timing provider implemented.
 *
 * This value wraps around after about 4000 seconds on 32-bit CPUs
 *
 * @returns current scheduler time in nanoseconds
 */
__SYSCALL uint32_t getmicrotime(void);

/** Shutdown CMRX kernel
 *
 * This syscall will initiate CMRX kernel shutdown. Kernel shutdown ensures
 * that the timing provider is stopped. Interrupts are also disabled globally.
 * No check on existing threads status is made. It is up to the application
 * developer to ensure that threads are in stable state before kernel is shut
 * down. Any work done and not saved in threads still active will be lost.
 *
 * It is not possible to call CMRX system calls once kernel has been shut down.
 * While in general, the possibility of restarting kernel after it has been
 * shut down is not ruled out this workflow is considered as unsupported.
 *
 * After kernel is shut down the execution will continue in function named
 * cmrx_shutdown_handler(). If this function is not defined, then the CPU will
 * be reset.
 *
 * CPU state when cmrx_shutdown_handler() is called:
 * - memory protection disabled
 * - privileged mode execution
 * - all interrupts disabled
 */

__SYSCALL uint32_t shutdown(void);

/** Function executed after kernel is shut down
 * This callback is executed after kernel is shutdown by calling @ref shutdown
 * system call. Kernel guarrantees that this following is true when this handler
 * executes:
 * - memory protection disabled
 * - privileged mode execution
 * - all interrupts disabled
 *
 * Integrator can provide their own implementation. If no implementation is
 * provided, then platform code will provide default implementation which will
 * try to reset the CPU.
 *
 * The custom implementation should not try to start up the kernel again.
 */
extern void cmrx_shutdown_handler(void);

/** Calculate a distance of two timestamps
 * Small helper function to calculate the time between two timestamps.
 * It will calculate the distance of two timestamps taking possible time counter
 * wraparound. It assumes the order of timestamps is older first, newer last.
 * @note This function only returns correct results for timestamps that are
 * less than ~4000 seconds apart. For timestamps more than ~4000 seconds apart
 * two (or even more) timestamp wraparounds happen and the distance calculation
 * returns invalid values.
 * @param [in] older_timestamp timestamp of event that happened first
 * @param [in] newer_timestamp timestamp of event that happened last
 * @returns distance of timestamps in microseconds
 */
uint32_t diff_microtime(uint32_t older_timestamp, uint32_t newer_timestamp);

/** @} */
