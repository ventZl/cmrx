/** @defgroup api Kernel API
 *
 * Public API for userspace code to interface with the kernel.
 *
 * This API provides access to all services of the CMRX RTOS and covers all callbacks CMRX 
 * might have into integrators's code. This API is designed to be cross-platform compatible
 * and from the userspace point of view, it is presented as functions that can be called.
 *
 * These functions fall in one of several categories:
 * - *kernel system calls* - calling these functions will switch into kernel mode to execute
 *   actions which are mostly privileged
 * - *library functions* - implement functionality completely in userspace, no kernel mode
 *   switch is performed
 * - *callbacks from kernel* - user code doesn't call these functions. Instead kernel will
 *   call them at appropriate time. In most cases these functions are called from within
 *   kernel context
 *
 * In general system calls and library functions are something CMRX provides and callbacks
 * are something CMRX kernel expects to be provided by integrator. Where possible, CMRX itself,
 * CPU or platform integration will provide sane default implementation for callback so
 * integrator doesn't have to implement each and every callback on his own. In some specific
 * cases there is no in-kernel default implementation of callbacks, rather the implementation
 * is in auxiliary library. This is the case for *timing provider API*.
 *
 */
#pragma once

#include <stdint.h>

/** @defgroup api_errors Named constants for errors
 * @ingroup api
 * Types of errors system calls in CMRX can return.
 *
 * `#include <cmrx/defines.h>`
 *
 * These are names for error returned by CMRX system call API.
 * @{
 */
/// No error. Operation completed successfully
#define E_OK					0
/// Object ID passed by the caller is out of range
#define E_OUT_OF_RANGE			1
/// There is no stack space to be allocated for the thread
#define E_OUT_OF_STACKS			2
/// Internal error. Suggests that operation is made on thread that is already running while the semantics of the operation suggests is should not be
#define E_TASK_RUNNING			3
/// Internal error. Invalid address has been passed by the caller
#define E_INVALID_ADDRESS		4
/// Internal error. MPU region is misaligned and can't be configured into the hardware
#define E_MISALIGNED			5
/// Internal error. MPU region size is wrong.
#define E_WRONG_SIZE			6
/// Object is busy and can't complete the requested operation
#define E_BUSY					7
/// Deadlock detected
#define E_DEADLK				8
/// Object or service is not available
#define E_NOTAVAIL				9
/// Caller passed generally invalid argument
#define E_INVALID				10
/// RPC call cannot be dispatched because this thread is already too deep in the RPC call tree
#define E_IN_TOO_DEEP			11
/// Too many pending notifications for differnt objects
#define E_OUT_OF_NOTIFICATIONS  12
/// Scheduler yield is required
#define E_YIELD                 13
/// Operation timed out
#define E_TIMEOUT               14
/// Access denied
#define E_ACCESS                15
/// No error. Operation completed successfully with no waiting.
/// @note This error code is only reported where there is possibility of waiting and it makes sense to report waited/not waited state.
#define E_OK_NO_WAIT            16
/// Internal error. No more free threads
#define E_OUT_OF_THREADS        0xFF
/** @} */

/** @ingroup api_standard
 * @{ */

/** Name the null pointer.
 * NULL is not a C name, rather than POSIX one. Introduce it here so we can
 * have a named null pointer rather than a magic constant.
 */
#ifndef NULL
#   define NULL					((void *) 0)
#endif

/** Data type used for thread IDs */
typedef uint8_t Thread_t;

/** Data type used for process IDs */
typedef uint8_t Process_t;

/** @} */

