"""Low-level ctypes loader and typed declarations for the CORE ENGINE C ABI."""

from __future__ import annotations

import ctypes
import os
import sys
from pathlib import Path
from typing import Optional

# Status codes (mirror of core_engine_status_t).
CORE_ENGINE_OK = 0


class CoreEngineError(Exception):
    """Raised when a C ABI call returns a non-OK status."""


def _default_lib_name() -> str:
    if sys.platform == "win32":
        return "core_engine_c.dll"
    if sys.platform == "darwin":
        return "libcore_engine_c.dylib"
    return "libcore_engine_c.so"


def _candidate_paths(name: str) -> list[Path]:
    candidates: list[Path] = []
    env = os.environ.get("CORE_ENGINE_LIB")
    if env:
        candidates.append(Path(env))
    # Relative to this package (if a copy was bundled).
    here = Path(__file__).resolve().parent
    candidates.append(here / name)
    # Relative to repo build directories (developer convenience).
    repo_root = here.parents[2]  # interoperability/python/core_engine -> repo root
    for sub in ("build/dev-shared/Debug", "build/dev-shared/Release",
                "build/shared/Debug", "build/shared/Release",
                "build/shared", "build/dev/Debug"):
        candidates.append(repo_root / sub / name)
    # Current working directory.
    candidates.append(Path.cwd() / name)
    return candidates


def _load_ctypes(name: str) -> ctypes.CDLL:
    last_err: Optional[Exception] = None
    for path in _candidate_paths(name):
        if not path.is_file():
            continue
        try:
            if sys.platform == "win32":
                os.add_dll_directory(str(path.parent))
            return ctypes.CDLL(str(path))
        except OSError as exc:
            last_err = exc
    raise FileNotFoundError(
        f"could not load {name}; set CORE_ENGINE_LIB to its full path"
    ) from last_err


class CoreEngineLib:
    """Typed handle around the loaded shared library."""

    def __init__(self, lib: Optional[ctypes.CDLL] = None, path: Optional[str] = None):
        if lib is not None:
            self._lib = lib
        else:
            name = Path(path).name if path else _default_lib_name()
            self._lib = _load_ctypes(name) if path is None else ctypes.CDLL(path)
            if path is not None and sys.platform == "win32":
                os.add_dll_directory(str(Path(path).parent))
        self._declare()

    # -- declaration ---------------------------------------------------------
    def _declare(self) -> None:
        lib = self._lib
        lib.core_engine_abi_version.restype = ctypes.c_uint32
        lib.core_engine_version_string.restype = ctypes.c_char_p
        lib.core_engine_version_major.restype = ctypes.c_uint32
        lib.core_engine_version_minor.restype = ctypes.c_uint32
        lib.core_engine_version_patch.restype = ctypes.c_uint32

        lib.core_engine_status_name.argtypes = [ctypes.c_int]
        lib.core_engine_status_name.restype = ctypes.c_char_p

        lib.core_engine_status_message_copy.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_size_t]
        lib.core_engine_status_message_copy.restype = ctypes.c_size_t

        lib.core_engine_state_machine_create.restype = ctypes.c_void_p
        lib.core_engine_state_machine_destroy.argtypes = [ctypes.c_void_p]

        lib.core_engine_state_machine_add_state.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_char_p]
        lib.core_engine_state_machine_add_state.restype = ctypes.c_int
        lib.core_engine_state_machine_set_initial.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
        lib.core_engine_state_machine_set_initial.restype = ctypes.c_int
        lib.core_engine_state_machine_add_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64]
        lib.core_engine_state_machine_add_transition.restype = ctypes.c_int
        lib.core_engine_state_machine_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
        lib.core_engine_state_machine_transition.restype = ctypes.c_int
        lib.core_engine_state_machine_current.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
        lib.core_engine_state_machine_current.restype = ctypes.c_int
        lib.core_engine_state_machine_reset.argtypes = [ctypes.c_void_p]
        lib.core_engine_state_machine_reset.restype = ctypes.c_int

    # -- public API ----------------------------------------------------------
    def abi_version(self) -> int:
        return int(self._lib.core_engine_abi_version())

    def version(self) -> str:
        return self._lib.core_engine_version_string().decode("utf-8")

    def version_tuple(self) -> tuple[int, int, int]:
        return (int(self._lib.core_engine_version_major()),
                int(self._lib.core_engine_version_minor()),
                int(self._lib.core_engine_version_patch()))

    def status_name(self, status: int) -> str:
        return self._lib.core_engine_status_name(status).decode("utf-8")

    def status_message(self, status: int) -> str:
        needed = self._lib.core_engine_status_message_copy(status, None, 0)
        buf = ctypes.create_string_buffer(needed + 1)
        self._lib.core_engine_status_message_copy(status, buf, needed + 1)
        return buf.value.decode("utf-8")

    # state machine factory
    def create_state_machine(self) -> "ctypes.c_void_p":
        handle = self._lib.core_engine_state_machine_create()
        if not handle:
            raise CoreEngineError("core_engine_state_machine_create returned NULL")
        return handle

    def destroy_state_machine(self, handle) -> None:
        self._lib.core_engine_state_machine_destroy(handle)

    def _check(self, status: int) -> None:
        if status != CORE_ENGINE_OK:
            raise CoreEngineError(f"{self.status_name(status)}: {self.status_message(status)}")

    def sm_add_state(self, handle, state_id: int, name: str) -> None:
        self._check(self._lib.core_engine_state_machine_add_state(handle, state_id, name.encode("utf-8")))

    def sm_set_initial(self, handle, state_id: int) -> None:
        self._check(self._lib.core_engine_state_machine_set_initial(handle, state_id))

    def sm_add_transition(self, handle, from_id: int, to_id: int) -> None:
        self._check(self._lib.core_engine_state_machine_add_transition(handle, from_id, to_id))

    def sm_transition(self, handle, to_id: int) -> None:
        self._check(self._lib.core_engine_state_machine_transition(handle, to_id))

    def sm_current(self, handle) -> int:
        out = ctypes.c_uint64()
        self._check(self._lib.core_engine_state_machine_current(handle, ctypes.byref(out)))
        return int(out.value)

    def sm_reset(self, handle) -> None:
        self._check(self._lib.core_engine_state_machine_reset(handle))


def load(path: Optional[str] = None) -> CoreEngineLib:
    """Load the shared library and return a typed wrapper."""
    return CoreEngineLib(path=path)
