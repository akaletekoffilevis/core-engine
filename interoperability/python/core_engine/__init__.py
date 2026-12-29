"""Python bindings for the CORE ENGINE C ABI (v1).

Usage::

    from core_engine import load, StateMachine

    lib = load()  # locates core_engine_c.dll/.so/.dylib
    print(lib.version(), lib.abi_version())
    with StateMachine() as sm:
        sm.add_state(1, "idle")
        sm.add_state(2, "running")
        sm.set_initial(1)
        sm.add_transition(1, 2)
        sm.transition(2)
        print("current:", sm.current())
"""

from .lib import CoreEngineLib, load, CoreEngineError
from .state_machine import StateMachine

__all__ = ["CoreEngineLib", "load", "CoreEngineError", "StateMachine"]
__version__ = "0.2.0"