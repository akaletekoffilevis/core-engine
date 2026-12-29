import 'dart:ffi';
import 'dart:io' show Platform;
import 'package:ffi/ffi.dart';

// ---------------------------------------------------------------------------
// Low-level bindings
// ---------------------------------------------------------------------------

final DynamicLibrary _lib = DynamicLibrary.open(
  Platform.isWindows
      ? (Platform.environment['CORE_ENGINE_LIB'] ?? 'core_engine_c.dll')
      : Platform.isMacOS
          ? (Platform.environment['CORE_ENGINE_LIB'] ?? 'libcore_engine_c.dylib')
          : (Platform.environment['CORE_ENGINE_LIB'] ?? 'libcore_engine_c.so'),
);

final int Function() _abiVersion =
    _lib.lookupFunction<Uint32 Function(), int Function()>('core_engine_abi_version');
final Pointer<Utf8> Function() _versionString = _lib.lookupFunction<
    Pointer<Utf8> Function(), Pointer<Utf8> Function()>('core_engine_version_string');
final Pointer<Void> Function() _create =
    _lib.lookupFunction<Pointer<Void> Function(), Pointer<Void> Function()>(
        'core_engine_state_machine_create');
final void Function(Pointer<Void>) _destroy = _lib.lookupFunction<
    Void Function(Pointer<Void>), void Function(Pointer<Void>)>(
    'core_engine_state_machine_destroy');
final int Function(Pointer<Void>, Uint64, Pointer<Utf8>) _addState =
    _lib.lookupFunction<Int32 Function(Pointer<Void>, Uint64, Pointer<Utf8>),
        int Function(Pointer<Void>, int, Pointer<Utf8>)>(
    'core_engine_state_machine_add_state');
final int Function(Pointer<Void>, Uint64) _setInitial = _lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64), int Function(Pointer<Void>, int)>(
    'core_engine_state_machine_set_initial');
final int Function(Pointer<Void>, Uint64, Uint64) _addTransition =
    _lib.lookupFunction<Int32 Function(Pointer<Void>, Uint64, Uint64),
        int Function(Pointer<Void>, int, int)>('core_engine_state_machine_add_transition');
final int Function(Pointer<Void>, Uint64) _transition = _lib.lookupFunction<
    Int32 Function(Pointer<Void>, Uint64), int Function(Pointer<Void>, int)>(
    'core_engine_state_machine_transition');
final int Function(Pointer<Void>, Pointer<Uint64>) _current = _lib.lookupFunction<
    Int32 Function(Pointer<Void>, Pointer<Uint64>),
    int Function(Pointer<Void>, Pointer<Uint64>)>('core_engine_state_machine_current');
final int Function(Pointer<Void>) _reset = _lib.lookupFunction<
    Int32 Function(Pointer<Void>), int Function(Pointer<Void>)>(
    'core_engine_state_machine_reset');

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

int abiVersion() => _abiVersion();
String version() => _versionString().toDartString();

class StateMachine {
  final Pointer<Void> _handle;
  StateMachine() : _handle = _create() {
    if (_handle == nullptr) throw StateError('create failed');
  }

  StateMachine addState(int id, String name) {
    final native = name.toNativeUtf8();
    final st = _addState(_handle, id, native);
    calloc.free(native);
    if (st != 0) throw StateError('add_state failed: $st');
    return this;
  }

  StateMachine setInitial(int id) {
    if (_setInitial(_handle, id) != 0) throw StateError('set_initial failed');
    return this;
  }

  StateMachine addTransition(int from, int to) {
    if (_addTransition(_handle, from, to) != 0) throw StateError('add_transition failed');
    return this;
  }

  StateMachine transition(int to) {
    if (_transition(_handle, to) != 0) throw StateError('transition failed');
    return this;
  }

  int current() {
    final out = calloc<Uint64>();
    final st = _current(_handle, out);
    if (st != 0) {
      calloc.free(out);
      throw StateError('current failed');
    }
    final v = out.value;
    calloc.free(out);
    return v;
  }

  StateMachine reset() {
    if (_reset(_handle) != 0) throw StateError('reset failed');
    return this;
  }

  void close() => _destroy(_handle);
}
