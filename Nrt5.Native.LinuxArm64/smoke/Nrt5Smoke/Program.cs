using System;
using nrt;

internal static class Program
{
    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("usage: Nrt5Smoke <model path>");
            return 2;
        }

        using (var model = new Model(args[0]))
        {
            Console.WriteLine("model=" + model.get_model_name());
            Console.WriteLine("version=" + model.get_model_version());
            Console.WriteLine("status=" + model.get_status());
            Console.WriteLine("inputs=" + model.get_num_inputs());
            Console.WriteLine("outputs=" + model.get_num_outputs());
        }

        Console.WriteLine("result=ok");
        return 0;
    }
}
