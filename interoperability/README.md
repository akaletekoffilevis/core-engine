# Future interoperability contract

This directory is reserved for the future stable C ABI facade.

Rules (from the spec):
- No C++ types cross the boundary; use primitives, versioned C structs, and opaque handles.
- Explicit create/destroy, error, buffer and version contracts.
- Language bindings (Python, C#, Java, JS, Dart, PHP, etc.) live in separate modules/repos and depend on this contract, never on core internals.

Nothing is implemented here in the initial version.
