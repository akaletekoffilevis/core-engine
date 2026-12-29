use libloading::{Library, Symbol};
use std::ffi::{c_char, c_int, c_void, CStr, CString};
use std::sync::Arc;

pub const CORE_ENGINE_OK: c_int = 0;

#[derive(Clone)]
pub struct CoreEngineLib {
    lib: Arc<Library>,
}

impl CoreEngineLib {
    pub fn new(path: Option<&str>) -> Result<Self, libloading::Error> {
        let p = path.map(|s| s.to_string()).unwrap_or_else(|| {
            if let Ok(env) = std::env::var("CORE_ENGINE_LIB") { return env; }
            // Developer convenience: repo build dirs.
            let name = if cfg!(target_os = "windows") {
                "core_engine_c.dll"
            } else if cfg!(target_os = "macos") {
                "libcore_engine_c.dylib"
            } else {
                "libcore_engine_c.so"
            };
            let candidates = [
                format!("../../../build/dev-shared/Debug/{}", name),
                format!("../../../build/dev-shared/Release/{}", name),
                format!("../../../build/shared/Debug/{}", name),
                format!("../../../build/shared/Release/{}", name),
                name.to_string(),
            ];
            for c in &candidates {
                if std::path::Path::new(c).exists() {
                    return c.clone();
                }
            }
            name.to_string()
        });
        let lib = unsafe { Library::new(&p)? };
        Ok(Self { lib: Arc::new(lib) })
    }

    pub fn abi_version(&self) -> u32 {
        unsafe {
            let f: Symbol<unsafe extern "C" fn() -> u32> =
                self.lib.get(b"core_engine_abi_version\0").unwrap();
            f()
        }
    }

    pub fn version(&self) -> String {
        unsafe {
            let f: Symbol<unsafe extern "C" fn() -> *const c_char> =
                self.lib.get(b"core_engine_version_string\0").unwrap();
            CStr::from_ptr(f()).to_string_lossy().into_owned()
        }
    }

    fn check(&self, st: c_int) {
        if st != CORE_ENGINE_OK {
            let name = unsafe {
                let f: Symbol<unsafe extern "C" fn(c_int) -> *const c_char> =
                    self.lib.get(b"core_engine_status_name\0").unwrap();
                CStr::from_ptr(f(st)).to_string_lossy().into_owned()
            };
            panic!("core engine error: {}", name);
        }
    }

    pub fn create_state_machine(&self) -> StateMachine {
        unsafe {
            let f: Symbol<unsafe extern "C" fn() -> *mut c_void> =
                self.lib.get(b"core_engine_state_machine_create\0").unwrap();
            let h = f();
            assert!(!h.is_null());
            StateMachine { lib: self.lib.clone(), handle: h }
        }
    }
}

pub struct StateMachine {
    lib: Arc<Library>,
    handle: *mut c_void,
}

impl StateMachine {
    pub fn add_state(&mut self, id: u64, name: &str) -> &mut Self {
        let cname = CString::new(name).unwrap();
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void, u64, *const c_char) -> c_int> =
                self.lib.get(b"core_engine_state_machine_add_state\0").unwrap();
            let st = f(self.handle, id, cname.as_ptr());
            if st != CORE_ENGINE_OK {
                let n: Symbol<unsafe extern "C" fn(c_int) -> *const c_char> =
                    self.lib.get(b"core_engine_status_name\0").unwrap();
                panic!("{}", CStr::from_ptr(n(st)).to_string_lossy());
            }
        }
        self
    }

    pub fn set_initial(&mut self, id: u64) -> &mut Self {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void, u64) -> c_int> =
                self.lib.get(b"core_engine_state_machine_set_initial\0").unwrap();
            let st = f(self.handle, id);
            if st != CORE_ENGINE_OK { panic!("set_initial failed"); }
        }
        self
    }

    pub fn add_transition(&mut self, from: u64, to: u64) -> &mut Self {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void, u64, u64) -> c_int> =
                self.lib.get(b"core_engine_state_machine_add_transition\0").unwrap();
            let st = f(self.handle, from, to);
            if st != CORE_ENGINE_OK { panic!("add_transition failed"); }
        }
        self
    }

    pub fn transition(&mut self, to: u64) -> &mut Self {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void, u64) -> c_int> =
                self.lib.get(b"core_engine_state_machine_transition\0").unwrap();
            let st = f(self.handle, to);
            if st != CORE_ENGINE_OK {
                let n: Symbol<unsafe extern "C" fn(c_int) -> *const c_char> =
                    self.lib.get(b"core_engine_status_name\0").unwrap();
                panic!("{}", CStr::from_ptr(n(st)).to_string_lossy());
            }
        }
        self
    }

    pub fn current(&self) -> u64 {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void, *mut u64) -> c_int> =
                self.lib.get(b"core_engine_state_machine_current\0").unwrap();
            let mut out: u64 = 0;
            let st = f(self.handle, &mut out);
            if st != CORE_ENGINE_OK { panic!("current failed"); }
            out
        }
    }

    pub fn reset(&mut self) -> &mut Self {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void) -> c_int> =
                self.lib.get(b"core_engine_state_machine_reset\0").unwrap();
            let st = f(self.handle);
            if st != CORE_ENGINE_OK { panic!("reset failed"); }
        }
        self
    }
}

impl Drop for StateMachine {
    fn drop(&mut self) {
        unsafe {
            let f: Symbol<unsafe extern "C" fn(*mut c_void)> =
                self.lib.get(b"core_engine_state_machine_destroy\0").unwrap();
            f(self.handle);
        }
    }
}
