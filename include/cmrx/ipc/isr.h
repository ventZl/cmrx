#pragma once

/** @defgroup api_isr Interrupt Service Routines
 * @ingroup api
 * Kernel services accessible from interrupt service handlers.
 *
 * `#include <cmrx/ipc/isr.h>`
 *
 * Kernel interface is not considered accessible from the realm of interrupt
 * service routines. Usually, hardware prevents interrupt service routines from
 * calling kernel due to ISRs having higher priority than the syscall handler.
 * Even if hardware doesn't prevent this, CMRX kernel doesn't support this.
 *
 * Interrupt service handlers are not supposed to call kernel services. The only
 * way how interrupt service handlers can interact with the rest of the system
 * is by means of functions listed in this group.
 *
 * The idea is to do as little of work in the context of the ISR handler and
 * then either pass the CPU to the interrupted thread, or wake up some specific
 * thread to finish the work.
 *
 * These functions are not system calls and can therefore not be called from
 * normal thread context.
 * @{
 */

#include <cmrx/defines.h>
#include <stdint.h>

/** Send signal from ISR context.
 * This routine is a functional equivalent of \ref kill() syscall
 * callable from interrupt service routine context.
 * @param thread_id thread, which should receive the signal
 * @param signal signal to be sent
 */
void isr_kill(Thread_t thread_id, uint32_t signal);

/** Notify object from ISR context.
 * This routine is a functional equivalent of \ref notify_object() syscall
 * callable from interrupt service routine context.
 * @param object object to be notified
 */
void isr_notify_object(const void * object);


/** @} */
