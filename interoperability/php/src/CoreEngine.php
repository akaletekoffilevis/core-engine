<?php
declare(strict_types=1);

namespace CoreEngine;

/**
 * Typed PHP wrapper around the CORE ENGINE C ABI (v1) via ext-ffi.
 *
 * Requires extension=ffi in php.ini and a shared build (CORE_ENGINE_BUILD_SHARED=ON).
 */
class CoreEngine
{
    private \FFI $ffi;

    public function __construct(?string $libPath = null)
    {
        $lib = $libPath ?? getenv('CORE_ENGINE_LIB') ?: $this->defaultLib();
        $this->ffi = \FFI::cdef($this->declarations(), $lib);
    }

    private function defaultLib(): string
    {
        return PHP_OS_FAMILY === 'Windows' ? 'core_engine_c.dll'
            : (PHP_OS_FAMILY === 'Darwin' ? 'libcore_engine_c.dylib' : 'libcore_engine_c.so');
    }

    private function declarations(): string
    {
        return <<<'C'
            unsigned int core_engine_abi_version(void);
            const char* core_engine_version_string(void);
            const char* core_engine_status_name(int status);
            void* core_engine_state_machine_create(void);
            void core_engine_state_machine_destroy(void* sm);
            int core_engine_state_machine_add_state(void* sm, unsigned long long id, const char* name);
            int core_engine_state_machine_set_initial(void* sm, unsigned long long id);
            int core_engine_state_machine_add_transition(void* sm, unsigned long long from, unsigned long long to);
            int core_engine_state_machine_transition(void* sm, unsigned long long to);
            int core_engine_state_machine_current(void* sm, unsigned long long* out);
            int core_engine_state_machine_reset(void* sm);
C;
    }

    public function abiVersion(): int { return $this->ffi->core_engine_abi_version(); }
    public function version(): string { return \FFI::string($this->ffi->core_engine_version_string()); }

    public function createStateMachine(): StateMachine
    {
        return new StateMachine($this->ffi);
    }
}

class StateMachine
{
    private \FFI $ffi;
    private \FFI\CData $handle;

    public function __construct(\FFI $ffi)
    {
        $this->ffi = $ffi;
        $this->handle = $ffi->core_engine_state_machine_create();
        if ($this->handle === null) {
            throw new \RuntimeException('create failed');
        }
    }

    public function addState(int $id, string $name): self
    {
        $st = $this->ffi->core_engine_state_machine_add_state($this->handle, $id, $name);
        $this->check($st);
        return $this;
    }

    public function setInitial(int $id): self
    {
        $this->check($this->ffi->core_engine_state_machine_set_initial($this->handle, $id));
        return $this;
    }

    public function addTransition(int $from, int $to): self
    {
        $this->check($this->ffi->core_engine_state_machine_add_transition($this->handle, $from, $to));
        return $this;
    }

    public function transition(int $to): self
    {
        $this->check($this->ffi->core_engine_state_machine_transition($this->handle, $to));
        return $this;
    }

    public function current(): int
    {
        $out = $this->ffi->new('unsigned long long');
        $this->check($this->ffi->core_engine_state_machine_current($this->handle, \FFI::addr($out)));
        return (int) $out->cdata;
    }

    public function reset(): self
    {
        $this->check($this->ffi->core_engine_state_machine_reset($this->handle));
        return $this;
    }

    public function close(): void
    {
        if ($this->handle !== null) {
            $this->ffi->core_engine_state_machine_destroy($this->handle);
            $this->handle = null;
        }
    }

    public function __destruct()
    {
        $this->close();
    }

    private function check(int $st): void
    {
        if ($st !== 0) {
            throw new \RuntimeException(\FFI::string($this->ffi->core_engine_status_name($st)));
        }
    }
}
