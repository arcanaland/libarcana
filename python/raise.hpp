// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <nanobind/nanobind.h>

#include <expected>
#include <utility>

// Raises `type`, an exception class carrying `code` and `message`
[[noreturn]] inline void raise_error(PyObject* type, arcana::error const& problem)
{
    namespace nb = nanobind;

    // sanitize messages that might contain raw non UTF-8 bytes
    PyObject* const decoded = PyUnicode_DecodeUTF8(
        problem.message.data(), static_cast<Py_ssize_t>(problem.message.size()), "backslashreplace"
    );

    if (decoded == nullptr)
        throw nb::python_error();

    nb::object const message = nb::steal(decoded);
    nb::object const exception = nb::handle{type}(message);

    exception.attr("code") = problem.code;
    exception.attr("message") = message;

    PyErr_SetObject(type, exception.ptr());
    throw nb::python_error();
}

template <typename T>
T unwrap_or_raise(PyObject* type, std::expected<T, arcana::error> result)
{
    if (!result)
        raise_error(type, result.error());

    return std::move(*result);
}
