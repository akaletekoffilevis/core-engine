using System;
using System.Runtime.InteropServices;

namespace CoreEngine
{
    public sealed class NativeLib
    {
        private const string Lib = "core_engine_c";

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern uint core_engine_abi_version();

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr core_engine_version_string();

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr core_engine_state_machine_create();

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern void core_engine_state_machine_destroy(IntPtr sm);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        public static extern int core_engine_state_machine_add_state(IntPtr sm, ulong id, string name);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern int core_engine_state_machine_set_initial(IntPtr sm, ulong id);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern int core_engine_state_machine_add_transition(IntPtr sm, ulong from, ulong to);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern int core_engine_state_machine_transition(IntPtr sm, ulong to);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern int core_engine_state_machine_current(IntPtr sm, out ulong id);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern int core_engine_state_machine_reset(IntPtr sm);

        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr core_engine_status_name(int status);

        public static string Version()
            => Marshal.PtrToStringAnsi(core_engine_version_string()) ?? "";

        public static uint AbiVersion() => core_engine_abi_version();

        public static void Check(int status)
        {
            if (status != 0)
                throw new InvalidOperationException(Marshal.PtrToStringAnsi(core_engine_status_name(status)));
        }
    }

    public sealed class StateMachine : IDisposable
    {
        private IntPtr _handle;

        public StateMachine()
        {
            _handle = NativeLib.core_engine_state_machine_create();
            if (_handle == IntPtr.Zero) throw new InvalidOperationException("create failed");
        }

        public StateMachine AddState(ulong id, string name)
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_add_state(_handle, id, name));
            return this;
        }

        public StateMachine SetInitial(ulong id)
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_set_initial(_handle, id));
            return this;
        }

        public StateMachine AddTransition(ulong from, ulong to)
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_add_transition(_handle, from, to));
            return this;
        }

        public StateMachine Transition(ulong to)
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_transition(_handle, to));
            return this;
        }

        public ulong Current()
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_current(_handle, out var id));
            return id;
        }

        public StateMachine Reset()
        {
            NativeLib.Check(NativeLib.core_engine_state_machine_reset(_handle));
            return this;
        }

        public void Dispose()
        {
            if (_handle != IntPtr.Zero)
            {
                NativeLib.core_engine_state_machine_destroy(_handle);
                _handle = IntPtr.Zero;
            }
        }
    }
}
