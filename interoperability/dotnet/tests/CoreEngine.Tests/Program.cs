using CoreEngine;

class Program
{
    static int Main()
    {
        if (NativeLib.AbiVersion() != 1) return 1;
        if (NativeLib.Version() != "0.2.0") return 1;
        Console.WriteLine($"core {NativeLib.Version()} (abi {NativeLib.AbiVersion()})");

        using var sm = new StateMachine();
        sm.AddState(1, "idle").AddState(2, "running");
        sm.SetInitial(1).AddTransition(1, 2).Transition(2);
        if (sm.Current() != 2) return 1;
        sm.Reset();
        if (sm.Current() != 1) return 1;

        // invalid transition should throw
        using var sm2 = new StateMachine();
        sm2.AddState(1, "idle").AddState(2, "running").SetInitial(1);
        try { sm2.Transition(2); }
        catch (InvalidOperationException) { /* expected */ }
        catch { return 1; }

        Console.WriteLine("DOTNET SMOKE: PASS");
        return 0;
    }
}
