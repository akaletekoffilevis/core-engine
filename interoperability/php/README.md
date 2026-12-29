# core-engine (PHP bindings)

Typed PHP wrapper around the CORE ENGINE C ABI (v1) via ext-ffi.

## Requirements
- PHP >= 8.1 with `extension=ffi` enabled.
- Shared build (`CORE_ENGINE_BUILD_SHARED=ON`) with `core_engine_c.dll/.so/.dylib` on the load path (or `CORE_ENGINE_LIB` env var).

## Usage
```php
require __DIR__ . '/vendor/autoload.php';
$ce = new CoreEngine\CoreEngine();
echo $ce->version() . ' abi ' . $ce->abiVersion() . "\\n";
$sm = $ce->createStateMachine();
$sm->addState(1, 'idle')->addState(2, 'running')->setInitial(1)->addTransition(1, 2)->transition(2);
echo 'current: ' . $sm->current() . "\\n";
$sm->close();
```