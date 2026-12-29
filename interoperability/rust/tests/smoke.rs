use core_engine::CoreEngineLib;

#[test]
fn smoke() {
    let lib = CoreEngineLib::new(None).unwrap();
    assert_eq!(lib.abi_version(), 1);
    assert_eq!(lib.version(), "0.2.0");

    let mut sm = lib.create_state_machine();
    sm.add_state(1, "idle").add_state(2, "running");
    sm.set_initial(1).add_transition(1, 2).transition(2);
    assert_eq!(sm.current(), 2);
    sm.reset();
    assert_eq!(sm.current(), 1);

    // invalid transition panics
    let mut sm2 = lib.create_state_machine();
    sm2.add_state(1, "idle").add_state(2, "running").set_initial(1);
    let panicked = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        sm2.transition(2);
    })).is_err();
    assert!(panicked, "expected panic on invalid transition");
}