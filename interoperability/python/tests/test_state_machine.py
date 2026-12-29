import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from core_engine import load, StateMachine, CoreEngineError


def test_version_and_abi():
    lib = load()
    assert lib.abi_version() == 1
    assert lib.version() == "0.2.0"
    assert lib.version_tuple() == (0, 2, 0)


def test_state_machine_flow():
    with StateMachine() as sm:
        sm.add_state(1, "idle").add_state(2, "running")
        sm.set_initial(1).add_transition(1, 2).transition(2)
        assert sm.current() == 2
        sm.reset()
        assert sm.current() == 1


def test_invalid_transition_raises():
    with StateMachine() as sm:
        sm.add_state(1, "idle").add_state(2, "running")
        sm.set_initial(1)
        # no transition registered -> should fail
        try:
            sm.transition(2)
        except CoreEngineError as exc:
            assert "invalid_transition" in str(exc).lower() or "invalid" in str(exc).lower()
        else:
            raise AssertionError("expected CoreEngineError")


def test_status_message():
    lib = load()
    msg = lib.status_message(5)  # CORE_ENGINE_INVALID_TRANSITION
    assert msg == "invalid_transition"