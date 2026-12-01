#include <Python.h>
#include <pyawaitable.h>
#include "pyawaitable_test.h"

static PyObject *
generic_awaitable(PyObject *self, PyObject *coro)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    if (coro != Py_None) {
        if (PyAwaitable_AddAwait(awaitable, coro, NULL, NULL) < 0) {
            Py_DECREF(awaitable);
            return NULL;
        }
    }

    return awaitable;
}

static PyObject *
test_awaitable_new(PyObject *self, PyObject *nothing)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    TEST_ASSERT(Py_IS_TYPE(awaitable, PyAwaitable_GetType()));
    PyAwaitable_Cancel(awaitable); // Prevent warning
    Py_DECREF(awaitable);

    Test_SetNoMemory();
    PyObject *fail_alloc = PyAwaitable_New();
    Test_UnSetNoMemory();
    EXPECT_ERROR(PyExc_MemoryError);
    TEST_ASSERT(fail_alloc == NULL);
    Py_RETURN_NONE;
}

static PyObject *
test_free_with_no_memory(PyObject *self, PyObject *nothing)
{
    void *raw = PyMem_RawMalloc(16);
    void *mem = PyMem_Malloc(16);
    void *obj = PyObject_Malloc(16);
    if (raw == NULL || mem == NULL || obj == NULL) {
        PyMem_RawFree(raw);
        PyMem_Free(mem);
        PyObject_Free(obj);
        return PyErr_NoMemory();
    }

    Test_SetNoMemory();
    PyMem_RawFree(raw);
    PyMem_Free(mem);
    PyObject_Free(obj);
    Test_UnSetNoMemory();

    Py_RETURN_NONE;
}

static PyObject *
test_set_result(PyObject *self, PyObject *nothing)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    PyObject *value = PyLong_FromLong(42);
    if (value == NULL) {
        Py_DECREF(awaitable);
        return NULL;
    }

    if (PyAwaitable_SetResult(awaitable, value) < 0) {
        Py_DECREF(value);
        Py_DECREF(awaitable);
        return NULL;
    }

    TEST_ASSERT(Py_REFCNT(value) > 1);
    Py_DECREF(value);
    return Test_RunAndCheck(awaitable, value);
}

static PyObject *
test_add_await(PyObject *self, PyObject *coro)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    TEST_ASSERT(PyAwaitable_AddAwait(awaitable, self, NULL, NULL) < 0);
    EXPECT_ERROR(PyExc_TypeError);

    TEST_ASSERT(PyAwaitable_AddAwait(awaitable, NULL, NULL, NULL) < 0);
    EXPECT_ERROR(PyExc_ValueError);

    TEST_ASSERT(PyAwaitable_AddAwait(awaitable, awaitable, NULL, NULL) < 0);
    EXPECT_ERROR(PyExc_ValueError);

    if (PyAwaitable_AddAwait(awaitable, coro, NULL, NULL) < 0) {
        Py_DECREF(awaitable);
        return NULL;
    }

    return Test_RunAwaitable(awaitable);
}

static PyObject *
test_add_await_special_cases(PyObject *self, PyObject *coro)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    // Exhaust any preallocated buffers
    for (int i = 0; i < 16; ++i) {
        PyObject *dummy = PyAwaitable_New();
        if (dummy == NULL) {
            return NULL;
        }

        if (PyAwaitable_AddAwait(awaitable, dummy, NULL, NULL) < 0) {
            Py_DECREF(awaitable);
            Py_DECREF(dummy);
            return NULL;
        }

        TEST_ASSERT(Py_REFCNT(dummy) > 1);
        Py_DECREF(dummy);
    }
#if PY_MINOR_VERSION < 11
/* Apparently, it's not a MemoryError for exceptions on <3.11 */
#define EXPECT_ERROR_NOMEM(exc) EXPECT_ERROR(exc)
#else
#define EXPECT_ERROR_NOMEM(exc) EXPECT_ERROR(PyExc_MemoryError)
#endif

    int res;
    Test_SetNoMemory();
    res = PyAwaitable_AddAwait(awaitable, NULL, NULL, NULL);
    Test_UnSetNoMemory();
    EXPECT_ERROR_NOMEM(PyExc_ValueError);
    TEST_ASSERT(res < 0);

    Test_SetNoMemory();
    res = PyAwaitable_AddAwait(awaitable, awaitable, NULL, NULL);
    Test_UnSetNoMemory();
    EXPECT_ERROR_NOMEM(PyExc_ValueError);
    TEST_ASSERT(res < 0);

    Test_SetNoMemory();
    res = PyAwaitable_AddAwait(awaitable, coro, NULL, NULL);
    Test_UnSetNoMemory();
    EXPECT_ERROR_NOMEM(PyExc_TypeError);
    TEST_ASSERT(res < 0);

    // Actually await it to prevent the warning
    if (PyAwaitable_AddAwait(awaitable, coro, NULL, NULL) < 0) {
        Py_DECREF(awaitable);
        return NULL;
    }

    return Test_RunAwaitable(awaitable);
}

static PyObject *
coroutine_trampoline(PyObject *self, PyObject *coro)
{
    TEST_ASSERT(Py_IS_TYPE(coro, &PyCoro_Type));
    PyObject *awaitable = Test_NewAwaitableWithCoro(coro, NULL, NULL);
    return awaitable;
}

static PyObject *
test_add_await_expr(PyObject *self, PyObject *nothing)
{
    PyObject *awaitable = PyAwaitable_New();
    if (awaitable == NULL) {
        return NULL;
    }

    int res = PyAwaitable_AddExpr(awaitable, NULL, NULL, NULL);
    TEST_ASSERT(res == -1);

    res = PyAwaitable_AddExpr(awaitable, PyAwaitable_New(), NULL, NULL);
    TEST_ASSERT(res == 0);

    PyAwaitable_Cancel(awaitable);
    Py_RETURN_NONE;
}

TESTS(awaitable) = {
    TEST_UTIL(generic_awaitable),
    TEST(test_awaitable_new),
    TEST(test_free_with_no_memory),
    TEST(test_set_result),
    TEST_CORO(test_add_await),
    TEST_CORO(test_add_await_special_cases),
    TEST_UTIL(coroutine_trampoline),
    TEST(test_add_await_expr),
    {NULL}
};
