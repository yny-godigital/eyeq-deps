using System;
using System.IO;
using nrt;

internal static class Program
{
    private static void Out(string s)
    {
        Console.WriteLine(s);
        Console.Out.Flush();
    }

    private static int Main(string[] args)
    {
        if (args.Length == 0 || Array.Exists(args, a => a == "--help"))
        {
            Console.Error.WriteLine("usage: Nrt5Smoke [--data <dir>] [--list]");
            return 2;
        }
        if (Array.Exists(args, a => a == "--list"))
        {
            foreach (var t in Tracks.All) Out("track=" + t.Name + " kind=" + t.Kind + " model=" + t.ModelRel);
            return 0;
        }
        string dataDir = Tracks.ResolveDataDir(args);
        Out("data=" + dataDir);
        bool anyFail = false;
        foreach (var row in Tracks.All) if (!Verify.VerifyRow(row, dataDir, Out)) anyFail = true;
        try { global::nrt.nrt.cleanup(); } catch (Exception ex) { Out("cleanup_error=" + ex.Message); }
        Out("result=" + (anyFail ? "fail" : "ok"));
        return anyFail ? 4 : 0;
    }
}
