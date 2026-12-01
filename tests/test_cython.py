import asyncio

from pytest import raises

import _pyawaitable_cython_test


def test_cython_awaitable_result():
    result = object()
    coro = asyncio.sleep(0, result=result)
    assert asyncio.run(_pyawaitable_cython_test.await_result(coro)) is result


def test_cython_awaitable_exception():
    error = ValueError("Cython coroutine failed")

    async def raising_coroutine():
        await asyncio.sleep(0)
        raise error

    with raises(ValueError) as exc_info:
        asyncio.run(_pyawaitable_cython_test.await_result(raising_coroutine()))

    assert exc_info.value is error
