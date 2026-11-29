cdef extern from "pyawaitable.h":
    ctypedef int (*PyAwaitable_Callback)(object awaitable, object result)
    ctypedef int (*PyAwaitable_Error)(object awaitable, object result)
    ctypedef int (*PyAwaitable_Defer)(object awaitable)

    int PyAwaitable_Init() except -1

    object PyAwaitable_New()

    int PyAwaitable_SetResult(object awaitable, object result) except -1
  
    int PyAwaitable_AddAwait(
        object aw,
        object coro,
        PyAwaitable_Callback cb,
        PyAwaitable_Error err
    ) except -1

    int PyAwaitable_AddExpr(
        object awaitable, 
        object expr, 
        PyAwaitable_Callback result_callback, 
        PyAwaitable_Error error_callback
    ) except -1

    int PyAwaitable_SaveValues(
        object awaitable, 
        Py_ssize_t nargs, 
        ...
    ) except -1
    int PyAwaitable_UnpackValues(object awaitable, ...) except -1

    int PyAwaitable_SetValue(object awaitable, Py_ssize_t index, object value) except -1
    object PyAwaitable_GetValue(object awaitable, Py_ssize_t index)
    int PyAwaitable_SaveArbValues(object awaitable, Py_ssize_t nargs, ...) except -1
    int PyAwaitable_UnpackArbValues(object awaitable, ...) except -1
    void *PyAwaitable_GetArbValue(object awaitable, Py_ssize_t index)

    int PyAwaitable_AsyncWith(object aw, object ctx, PyAwaitable_Callback cb, PyAwaitable_Error err) except -1






