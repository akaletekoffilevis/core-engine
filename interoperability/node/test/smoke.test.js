const { CoreEngineLib, StateMachine } = require("../src/index.js");

const lib = new CoreEngineLib();
console.log(`core ${lib.version()} (abi ${lib.abi()})`);
if (lib.abi() !== 1) throw new Error("abi");
if (lib.version() !== "0.2.0") throw new Error("version");

const sm = new StateMachine(lib);
sm.addState(1, "idle").addState(2, "running");
sm.setInitial(1).addTransition(1, 2).transition(2);
if (sm.current() !== 2) throw new Error("state");
sm.reset();
if (sm.current() !== 1) throw new Error("reset");

// invalid transition throws
const sm2 = new StateMachine(lib);
sm2.addState(1, "idle").addState(2, "running").setInitial(1);
let threw = false;
try { sm2.transition(2); } catch (e) { threw = true; }
if (!threw) throw new Error("expected throw");

sm.close();
sm2.close();
console.log("NODE BINDING SMOKE: PASS");
