"use strict";

const koffi = require("koffi");
const path = require("node:path");
const fs = require("node:fs");

const CORE_ENGINE_OK = 0;

function defaultLibPath() {
  if (process.env.CORE_ENGINE_LIB) return process.env.CORE_ENGINE_LIB;
  const name =
    process.platform === "win32" ? "core_engine_c.dll"
    : process.platform === "darwin" ? "libcore_engine_c.dylib"
    : "libcore_engine_c.so";
  // Developer convenience: look in repo build dirs.
  const repoRoot = path.resolve(__dirname, "..", "..", "..");
  const candidates = [
    path.join(repoRoot, "build", "dev-shared", "Debug", name),
    path.join(repoRoot, "build", "dev-shared", "Release", name),
    path.join(repoRoot, "build", "shared", "Debug", name),
    path.join(repoRoot, "build", "shared", "Release", name),
    path.join(process.cwd(), name),
  ];
  for (const c of candidates) {
    if (fs.existsSync(c)) return c;
  }
  return name;
}

class CoreEngineLib {
  constructor(libPath) {
    this.lib = koffi.load(libPath || defaultLibPath());
    this._declare();
  }

  _declare() {
    const L = this.lib;
    this.abiVersion = L.func("core_engine_abi_version", "uint32", []);
    this.versionString = L.func("core_engine_version_string", "str", []);
    this.statusName = L.func("core_engine_status_name", "str", ["int"]);
    this.statusMessageCopy = L.func("core_engine_status_message_copy", "size_t", ["int", "str", "size_t"]);
    this.create = L.func("core_engine_state_machine_create", "void *", []);
    this.destroy = L.func("core_engine_state_machine_destroy", "void", ["void *"]);
    this.addState = L.func("core_engine_state_machine_add_state", "int", ["void *", "uint64", "str"]);
    this.setInitial = L.func("core_engine_state_machine_set_initial", "int", ["void *", "uint64"]);
    this.addTransition = L.func("core_engine_state_machine_add_transition", "int", ["void *", "uint64", "uint64"]);
    this.transition = L.func("core_engine_state_machine_transition", "int", ["void *", "uint64"]);
    this.current = L.func("core_engine_state_machine_current", "int", ["void *", "void *"]);
    this.reset = L.func("core_engine_state_machine_reset", "int", ["void *"]);
  }

  version() { return this.versionString(); }
  abi() { return this.abiVersion(); }

  _check(st) {
    if (st !== CORE_ENGINE_OK) {
      throw new Error(`${this.statusName(st)}: ${this.statusMessage(st)}`);
    }
  }

  statusMessage(status) {
    const needed = this.statusMessageCopy(status, null, 0);
    const buf = Buffer.alloc(needed + 1);
    this.statusMessageCopy(status, buf, needed + 1);
    return buf.toString("utf8").replace(/\0.*$/, "");
  }

  createStateMachine() {
    const h = this.create();
    if (!h) throw new Error("create returned null");
    return h;
  }
}

class StateMachine {
  constructor(lib) {
    this.lib = lib || new CoreEngineLib();
    this.handle = this.lib.createStateMachine();
  }
  addState(id, name) { this.lib._check(this.lib.addState(this.handle, BigInt(id), name)); return this; }
  setInitial(id) { this.lib._check(this.lib.setInitial(this.handle, BigInt(id))); return this; }
  addTransition(from, to) { this.lib._check(this.lib.addTransition(this.handle, BigInt(from), BigInt(to))); return this; }
  transition(to) { this.lib._check(this.lib.transition(this.handle, BigInt(to))); return this; }
  current() {
    const out = Buffer.alloc(8);
    this.lib._check(this.lib.current(this.handle, out));
    return Number(out.readBigUInt64LE());
  }
  reset() { this.lib._check(this.lib.reset(this.handle)); return this; }
  close() { if (this.handle) { this.lib.destroy(this.handle); this.handle = null; } }
}

module.exports = { CoreEngineLib, StateMachine, CORE_ENGINE_OK, defaultLibPath };
module.exports.default = { CoreEngineLib, StateMachine, CORE_ENGINE_OK, defaultLibPath };