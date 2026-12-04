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

        if (Array.Exists(args, a => a == "--list"))
        {
            foreach (var t in Tracks.All) Out("track=" + t.Name + " kind=" + t.Kind + " model=" + t.ModelRel);
            return 0;
        }
        string full = Path.GetFullPath(args[0]);
        Out("pwd=" + Directory.GetCurrentDirectory());
        Out("path=" + full);
        Out("exists=" + File.Exists(full));

        bool anyOk = false;

        Out("calling Device.get_num_devices...");
        try
        {
            Out("devices=" + Device.get_num_devices());
        }
        catch (Exception ex)
        {
            Out("devices_exception=" + ex.GetType().FullName + ": " + ex.Message);
        }

        Out("calling new Model...");
        try
        {
            using (var model = new Model(full))
            {
                Status st = model.get_status();
                Out("model_status=" + st);
                if (st == Status.STATUS_SUCCESS)
                {
                    anyOk = true;
                    Out("inputs=" + model.get_num_inputs());
                    Out("outputs=" + model.get_num_outputs());
                    Out("model=" + (model.get_model_name() ?? "<null>"));
                    Out("version=" + (model.get_model_version() ?? "<null>"));
                }
                else
                {
                    Out("model_load_failed_skip_getters");
                }
            }
        }
        catch (Exception ex)
        {
            Out("model_exception=" + ex.GetType().FullName + ": " + ex.Message);
        }

        Out("calling new ModelV2...");
        try
        {
            using (var model = new ModelV2(full))
            {
                Status st = model.get_status();
                Out("modelv2_status=" + st);
                if (st == Status.STATUS_SUCCESS)
                {
                    anyOk = true;
                    Out("modelv2_inputs=" + model.get_num_inputs());
                    Out("modelv2_outputs=" + model.get_num_outputs());
                    Out("modelv2_model=" + (model.get_model_name() ?? "<null>"));
                }
                else
                {
                    Out("modelv2_load_failed_skip_getters");
                }
            }
        }
        catch (Exception ex)
        {
            Out("modelv2_exception=" + ex.GetType().FullName + ": " + ex.Message);
        }

        Out("result=" + (anyOk ? "ok" : "load_failed"));
        return anyOk ? 0 : 4;
    }
}
