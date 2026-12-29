# core-engine (Dart bindings)

Typed Dart wrapper around the CORE ENGINE C ABI (v1) via `dart:ffi`.

## Usage
```dart
import 'package:core_engine/core_engine.dart';

void main() {
  print('core ${version()} (abi ${abiVersion()})');
  final sm = StateMachine();
  sm.addState(1, 'idle').addState(2, 'running').setInitial(1).addTransition(1, 2).transition(2);
  print('current: ${sm.current()}');
  sm.close();
}
```

Set `CORE_ENGINE_LIB` env var to override the library path.