/** @defgroup api_rpc Remote Procedure Calls
 * @ingroup api
 * API to create remote procedure call services and to call them.
 *
 * `#include <cmrx/ipc/rpc.h>` when executing RPC calls
 *
 * `#include <cmrx/rpc/interface.h>` when declaring RPC interfaces
 *
 * `#include <cmrx/rpc/implementation.h>` when implementing RPC interfaces
 *
 * Remote Procedure Calls are main mechanism to perform IPC (inter-process calls) in CMRX.
 *
 * RPC servers provide implementation of some (possibly generic) RPC interface which
 * clients call.
 */
#pragma once

#include <arch/sysenter.h>
#include <stddef.h>

// Return 1 if type of x is pointer-to-something, 0 otherwise
#define __is_pointer(x)     (__builtin_classify_type(x) == 5)
// Convert x to pointer to something if it is not already
#define __make_pointer_to(x)    __builtin_choose_expr(!__is_pointer(x), &(x), (x))
// Dereference x if it is pointer. Do nothing if it is not.
#define __strip_pointer_from(x) *(__make_pointer_to(x))

/*
 * Rearrange arguments to rpc_call syscall.
 * We want to move RPC call arguments to occupy argument 1 .. 4 position.
 * service and method goes next. The macro magic below deals with varying amount
 * of arguments so that all calls to rpc_call() with less than 4 RPC arguments are
 * padded to actual 4 arguments.
 */

#define CMRX_RPC_GET_ARG_COUNT_HELPER(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, N, ...)	N
#ifdef __clang__
#	define CMRX_RPC_GET_ARG_COUNT(...)			CMRX_RPC_GET_ARG_COUNT_HELPER(10, ## __VA_ARGS__ , 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#else
#	define CMRX_RPC_GET_ARG_COUNT(...)			CMRX_RPC_GET_ARG_COUNT_HELPER(__VA_ARGS__ __VA_OPT__(,) 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#endif

#define CMRX_RPC_PASTER(argcount)	            CMRX_RPC_CALL_ ## argcount
#define CMRX_RPC_EVALUATOR(argcount)	        CMRX_RPC_PASTER(argcount)
#define CMRX_RPC_CALL_4(si, mi, _0, _1, _2, _3)	_rpc_call((unsigned long) _0, (unsigned long) _1, (unsigned long) _2, (unsigned long) _3, si, mi, 0xAA55AA55)
#define CMRX_RPC_CALL_3(si, mi, _0, _1, _2)		_rpc_call((unsigned long) _0, (unsigned long) _1, (unsigned long) _2, 0, si, mi, 0xAA55AA55)
#define CMRX_RPC_CALL_2(si, mi, _0, _1)			_rpc_call((unsigned long) _0, (unsigned long) _1, 0, 0, si, mi, 0xAA55AA55)
#define CMRX_RPC_CALL_1(si, mi, _0)				_rpc_call((unsigned long) _0, 0, 0, 0, (void *) si, mi, 0xAA55AA55)
#define CMRX_RPC_CALL_0(si, mi)					_rpc_call(0, 0, 0, 0, si, mi, 0xAA55AA55)

/*
 * Perform compile time type checking of the RPC call arguments.
 * This will emit code which apparently calls the rpc method directly. This call
 * is never made in the runtime (and is optimized out as dead code anyway) but it will
 * emit a fairly readable error if types of arguments to the RPC call don't match.
 */ 

#if defined __clang__
#	define CMRX_RPC_TYPE_CHECKER(argcount, object, ...)      if (0) { object((void *) 0 , ##__VA_ARGS__); }
#else
#	define CMRX_RPC_TYPE_CHECKER(argcount, object, ...)      if (0) { object((void *) 0 __VA_OPT__(,) __VA_ARGS__); }
#endif

#define CMRX_RPC_CHECK_TYPE_4(object, _0, _1, _2, _3)	CMRX_RPC_CHECK_TYPE(object, (_0, _1, _2, _3))
#define CMRX_RPC_CHECK_TYPE_3(object, _0, _1, _2)		CMRX_RPC_CHECK_TYPE(object, (_0, _1, _2))
#define CMRX_RPC_CHECK_TYPE_2(object, _0, _1)			CMRX_RPC_CHECK_TYPE(object, (_0, _1))
#define CMRX_RPC_CHECK_TYPE_1(object, _0)				CMRX_RPC_CHECK_TYPE(object, (_0))
#define CMRX_RPC_CHECK_TYPE_0(object, foo)				CMRX_RPC_CHECK_TYPE(object, ())

#define CMRX_RPC_CHECK_TYPE(object, args)				if (0) { object ## args }

/*
 * Checker to make sure that the service instance is being called by pointer.
 */ 

#define CMRX_RPC_SERVICE_FORM_CHECKER_IMPL(object) "Service `" #object "` must be of a pointer to structure type!"
#define CMRX_RPC_SERVICE_FORM_CHECKER_AUX(object) CMRX_RPC_SERVICE_FORM_CHECKER_IMPL(object)
#define CMRX_RPC_SERVICE_FORM_CHECKER(object)   _Static_assert(__builtin_classify_type(object) == 5, CMRX_RPC_SERVICE_FORM_CHECKER_AUX(object))

/*
 * Checker to make sure that the layout of type being used to perform calls is correct.
 * The CMRX ABI requires, that the `vtable` member is the first member in the struct.
 * Otherwise kernel won't be able to locate the virtual method table during rpc_call()
 * execution.
 */

#define CMRX_RPC_INTERFACE_CHECKER_IMPL(service_instance) "Service `" #service_instance "` has invalid layout! VTable must be the first member!"
#define CMRX_RPC_INTERFACE_CHECKER_AUX(service_instance) CMRX_RPC_INTERFACE_CHECKER_IMPL(service_instance)
#define CMRX_RPC_INTERFACE_CHECKER(service_instance) _Static_assert(offsetof(typeof(*(service_instance)), vtable) == 0, CMRX_RPC_INTERFACE_CHECKER_AUX(service_instance))

/*
 * The master RPC call macro.
 * This macro will emit several checks:
 *  - check that RPC service instance is a pointer to something.
 *  - check that va_args are actually compatible to what RPC method expects.
 *  - check the layout of RPC service (especially the position of the VTable)
 * If all the checks will pass then RPC call is emitted. Note that all
 * the checking is performed in the compile time.
 */

#define CMRX_RPC_CALL(service_instance, method_name, ...) \
	CMRX_RPC_EVALUATOR(CMRX_RPC_GET_ARG_COUNT(__VA_ARGS__))(\
		(service_instance), \
		offsetof(typeof(*((service_instance)->vtable)), method_name) / sizeof(void *), \
		##__VA_ARGS__); \
	CMRX_RPC_SERVICE_FORM_CHECKER(service_instance); \
	CMRX_RPC_TYPE_CHECKER(CMRX_RPC_GET_ARG_COUNT(__VA_ARGS__), (service_instance)->vtable->method_name, ##__VA_ARGS__) \
    CMRX_RPC_INTERFACE_CHECKER(service_instance); \

/**
 * @ingroup api_rpc
 * @{
 */

/** Perform typecast of the service if and only if both services implement the same interface.
 *
 * This is a helper macro to perform type-safe typecasting of services to another compatible service type.
 * The most common usage of this macro is during implementation of dependency injection. Objects which
 * are injected with dependencies only care about interface and not about specific details but they will
 * be injected with specific object type.
 *
 * Injected object may perform type-safe type erasure by declaring semi-opaque type, like:
 * ~~~
 * struct DigestedInterfaceVtable; // forward declaration of consumed interface
 *
 * struct InjectedService {
 *     const struct DigestedInterfaceVtable * vtable;
 * };
 * ~~~
 *
 * Whenever pointer to dependency needs to be used, `InjectedService` type will be used instead. To ensure
 * that injected dependency interface will match expected interface `interface_cast` can be used:
 *
 * ~~~
 * // provides dependency_inst variable
 * #include <dependency/interface.>
 * // Forward declaration of vtable for this service
 * extern struct MyVtable service_vtable;
 *
 * // Declaration of service instance structure
 * typedef struct {
 *     const struct MyVtable * vtable;
 *     struct InjectedService * dependency;
 * } MyService_t;
 *
 * // Instantiaton of service
 * MyService_t service_inst {
 *     .vtable = &service_vtable,
 *     .dependency = interface_cast(struct InjectedService, &dependency_inst)
 * };
 * ~~~
 *
 * interface_cast will only be perform type cast if interface type `services` implements matches the interface
 * implemented by `type`. Otherwise typecast won't be performed, most probably leading to type mismatch
 * warnings or errors. In above example, interface_cast will perform cast only if `vtable` of `dependency_inst`
 * has the same type as `vtable` in `MyService_t` type.
 * @param type resulting service type
 * @param service pointer to incoming service
 */
#define interface_cast(type, service) _Generic(((service)->vtable), typeof((*((type*) 0))->vtable) : (type) service, default: service)

/** User-visible way to perform remote procedure call.
 *
 * Calls service published by different thread and/or process. Service can take 0 to 4
 * arguments, which are passed down to it. Return value of service is passed back to the
 * caller.
 * Services are represented by structures allocated in service provider thread. These 
 * structures have to contain pointer to their virtual method table as their first member.
 * Virtual method table is then queried for presence of method name used to perform the call.
 * If such method exists, then arguments used to perform the call are checked against
 * method prototype.
 * This call will perform compile-time type checking of amount and types of arguments to
 * RPC call to the same extent standard function calls get. If there is fewer or more arguments
 * than there should be, build will fail. If types of arguments to RPC call are not compatible
 * build will also fail. If method specified by `method_name` doesn't exist in interface
 * implemented by `service_instance`, build will fail.
 * At runtime, it will be checked if `service_instance` passed is eligible for being called
 * as service.
 * @param service_instance address of service instance, which is being called
 * @param method_name name of method within service, which has to be called
 * @returns whatever value service returned
 */
#ifdef __clang__
#define rpc_call(service_instance, method_name, ...) CMRX_RPC_CALL(service_instance, method_name, ##__VA_ARGS__)
#else
#define rpc_call(service_instance, method_name, ...) CMRX_RPC_CALL(service_instance, method_name __VA_OPT__(,) __VA_ARGS__)
#endif
/** @} */

/* Internal implementation of remote procedure call in userspace.
 *
 * This function is actually called when user calles @ref rpc_call(). The only difference is,
 * that this signature takes method number instead it's name. Macro rpc_call will figure this
 * out automatically.
 *
 * @note Don't use this call directly, use @ref rpc_call macro that performs some essential type checking before performing the call.
 *
 * @param service address of service instance
 * @param method offset of method in VMT of service
 * @param arg0 1st argument to the RPC call
 * @param arg1 2nd argument to the RPC call
 * @param arg2 3rd argument to the RPC call
 * @param arg3 4th argument to the RPC call
 * @param canary canary value passed to the call
 * @return whatever service method returns
 */
__SYSCALL int _rpc_call(unsigned long arg0, unsigned long arg1, unsigned long arg2, unsigned long arg3, void * service, unsigned method, unsigned canary);

/* The way how RPC returns. Used automatically.
 *
 * Kernel uses this to return from RPC. It is injected on call stack during RPC call chain automatically, no need
 * to call it manually from RPC method. It is sufficient to normally return from RPC to call this.
 */
__SYSCALL void rpc_return(void);

