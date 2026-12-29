"""High-level, typed wrapper around the C state machine handle."""

from __future__ import annotations

from typing import Optional

from .lib import CoreEngineLib, load as _default_load


class StateMachine:
    """Context-managed state machine backed by an opaque C handle."""

    def __init__(self, lib: Optional[CoreEngineLib] = None):
        self._lib = lib or _default_load()
        self._handle = self._lib.create_state_machine()

    # -- operations ---------------------------------------------------------
    def add_state(self, state_id: int, name: str) -> "StateMachine":
        self._lib.sm_add_state(self._handle, state_id, name)
        return self

    def set_initial(self, state_id: int) -> "StateMachine":
        self._lib.sm_set_initial(self._handle, state_id)
        return self

    def add_transition(self, from_id: int, to_id: int) -> "StateMachine":
        self._lib.sm_add_transition(self._handle, from_id, to_id)
        return self

    def transition(self, to_id: int) -> "StateMachine":
        self._lib.sm_transition(self._handle, to_id)
        return self

    def current(self) -> int:
        return self._lib.sm_current(self._handle)

    def reset(self) -> "StateMachine":
        self._lib.sm_reset(self._handle)
        return self

    # -- lifecycle -----------------------------------------------------------
    @property
    def handle(self):
        return self._handle

    def close(self) -> None:
        if self._handle is not None:
            self._lib.destroy_state_machine(self._handle)
            self._handle = None

    def __enter__(self) -> "StateMachine":
        return self

    def __exit__(self, *exc) -> None:
        self.close()

    def __del__(self) -> None:
        self.close()
