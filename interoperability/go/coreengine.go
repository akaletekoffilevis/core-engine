// Package coreengine provides Go bindings for the CORE ENGINE C ABI (v1) via cgo.
package coreengine

/*
#cgo CFLAGS: -I${SRCDIR}/../../interoperability/c/include
#cgo LDFLAGS: -L${SRCDIR}/../../build/dev-shared/Debug -lcore_engine_c -lstdc++
#include "core_engine/core_engine.h"
#include <stdlib.h>
*/
import "C"

import (
	"fmt"
	"unsafe"
)

// CoreEngineError is returned when a C ABI call fails.
type CoreEngineError struct{ Msg string }

func (e *CoreEngineError) Error() string { return e.Msg }

func check(st C.core_engine_status_t) error {
	if st != C.CORE_ENGINE_OK {
		return &CoreEngineError{Msg: C.GoString(C.core_engine_status_name(st))}
	}
	return nil
}

// Lib is a handle to the loaded ABI (stateless; functions are global).
type Lib struct{}

func NewLib() *Lib { return &Lib{} }

func (l *Lib) AbiVersion() uint32 { return uint32(C.core_engine_abi_version()) }
func (l *Lib) Version() string     { return C.GoString(C.core_engine_version_string()) }

// StateMachine wraps an opaque C handle.
type StateMachine struct {
	handle *C.core_engine_state_machine_t
}

func (l *Lib) NewStateMachine() (*StateMachine, error) {
	h := C.core_engine_state_machine_create()
	if h == nil {
		return nil, &CoreEngineError{Msg: "create failed"}
	}
	return &StateMachine{handle: h}, nil
}

func (sm *StateMachine) Close() {
	if sm.handle != nil {
		C.core_engine_state_machine_destroy(sm.handle)
		sm.handle = nil
	}
}

func (sm *StateMachine) AddState(id uint64, name string) error {
	cname := C.CString(name)
	defer C.free(unsafe.Pointer(cname))
	return check(C.core_engine_state_machine_add_state(sm.handle, C.uint64_t(id), cname))
}

func (sm *StateMachine) SetInitial(id uint64) error {
	return check(C.core_engine_state_machine_set_initial(sm.handle, C.uint64_t(id)))
}

func (sm *StateMachine) AddTransition(from, to uint64) error {
	return check(C.core_engine_state_machine_add_transition(sm.handle, C.uint64_t(from), C.uint64_t(to)))
}

func (sm *StateMachine) Transition(to uint64) error {
	return check(C.core_engine_state_machine_transition(sm.handle, C.uint64_t(to)))
}

func (sm *StateMachine) Current() (uint64, error) {
	var out C.uint64_t
	if err := check(C.core_engine_state_machine_current(sm.handle, &out)); err != nil {
		return 0, err
	}
	return uint64(out), nil
}

func (sm *StateMachine) Reset() error {
	return check(C.core_engine_state_machine_reset(sm.handle))
}

// Example usage (not a test):
func Example() {
	lib := NewLib()
	fmt.Println("core", lib.Version(), "abi", lib.AbiVersion())
	sm, _ := lib.NewStateMachine()
	defer sm.Close()
	_ = sm.AddState(1, "idle")
	_ = sm.AddState(2, "running")
	_ = sm.SetInitial(1)
	_ = sm.AddTransition(1, 2)
	_ = sm.Transition(2)
	if cur, err := sm.Current(); err == nil {
		fmt.Println("current:", cur)
	}
}
