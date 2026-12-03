#!/usr/bin/env -S uv run --script --quiet
# Copyright (c) 2024 - 2026 Chair for Design Automation, TUM
# Copyright (c) 2025 - 2026 Munich Quantum Software Company GmbH
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

# /// script
# dependencies = [
#   "nox>=2026.10.20",
#   "mqt-nox~=1.0.2",
# ]
# ///

"""Nox sessions."""

from __future__ import annotations

import shutil
from pathlib import Path

import mqt.nox
import nox
from mqt.nox import utils

nox.needs_version = ">=2026.10.20"
nox.options.default_venv_backend = "uv"

PYTHON_ALL_VERSIONS = ["3.11", "3.12", "3.13", "3.14", "3.15"]


@nox.session(reuse_venv=True, default=True)
def lint(session: nox.Session) -> None:
    """Run the linter."""
    mqt.nox.lint(session)


@nox.session(python=PYTHON_ALL_VERSIONS, reuse_venv=True, default=True)
def tests(session: nox.Session) -> None:
    """Run the test suite."""
    mqt.nox.tests(session, build_isolation=False)


@nox.session(python=PYTHON_ALL_VERSIONS, reuse_venv=True, default=True)
def minimums(session: nox.Session) -> None:
    """Test the minimum versions of dependencies."""
    mqt.nox.minimums(session, build_isolation=False)


@nox.session(reuse_venv=True, python=PYTHON_ALL_VERSIONS)
def qiskit(session: nox.Session) -> None:
    """Test against Qiskit's main branch."""
    mqt.nox.qiskit(session, build_isolation=False)


@nox.session(python="3.14", reuse_venv=True)
def docs(session: nox.Session) -> None:
    """Build the docs.

    Use "--non-interactive" to avoid serving. Pass "-b linkcheck" to check links.
    """
    utils.install(session, build_isolation=False, groups=["docs"])
    # build the C++ API docs using doxygen
    with session.chdir("docs"):
        if shutil.which("doxygen") is None:
            session.error("doxygen is required to build the C++ API docs")

        Path("_build/doxygen").mkdir(parents=True, exist_ok=True)
        session.run("doxygen", "Doxyfile", external=True)
        Path("api/cpp").mkdir(parents=True, exist_ok=True)
        session.run(
            "breathe-apidoc",
            "-o",
            "api/cpp",
            "-m",
            "-f",
            "-g",
            "namespace",
            "doxygen/xml/",
            external=True,
        )

    utils.run_sphinx(session)


@nox.session(reuse_venv=True)
def stubs(session: nox.Session) -> None:
    """Generate type stubs for Python bindings using nanobind."""
    mqt.nox.stubs(session, modules=["mqt.debugger.pydebugger"])


if __name__ == "__main__":
    nox.main()
