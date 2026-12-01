from pyawaitable cimport (
    PyAwaitable_AddAwait,
    PyAwaitable_Init,
    PyAwaitable_New,
    PyAwaitable_SetResult,
)


PyAwaitable_Init()


cdef int set_result(object awaitable, object result) noexcept:
    return PyAwaitable_SetResult(awaitable, result)


def await_result(coro):
    awaitable = PyAwaitable_New()
    PyAwaitable_AddAwait(awaitable, coro, set_result, NULL)
    return awaitable
