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
        if (args.Length != 1)
        {
            Console.Error.WriteLine("usage: Nrt5Smoke <model path>");
            return 2;
        }

        string full = Path.GetFullPath(args[0]);
        Out("pwd=" + Directory.GetCurrentDirectory());
        Out("path=" + full);
        Out("exists=" + File.Exists(full));

        try
        {
            using (var model = new Model(full))
            {
                Out("status=" + model.get_status());
                Out("inputs=" + model.get_num_inputs());
                Out("outputs=" + model.get_num_outputs());
                Out("model=" + (model.get_model_name() ?? "<null>"));
                Out("version=" + (model.get_model_version() ?? "<null>"));
            }
        }
        catch (Exception ex)
        {
            Out("exception=" + ex.GetType().FullName + ": " + ex.Message);
            return 3;
        }

        Out("result=ok");
        return 0;
    }
}
