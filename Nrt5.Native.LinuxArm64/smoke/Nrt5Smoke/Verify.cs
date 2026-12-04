// Nrt5.Native.LinuxArm64/smoke/Nrt5Smoke/Verify.cs
using System;
using System.IO;
using nrt;

internal static class Verify
{
    // Returns true when the row loads and executes. Prints its own lines.
    // Structural checks only: status, counts, shapes, dtypes. Value
    // asserts against goldens.json are added alongside the goldens.
    public static bool VerifyRow(TrackRow row, string dataDir, Action<string> wash)
    {
        string modelPath = Path.Combine(dataDir, row.ModelRel);
        wash("track=" + row.Name + " model_exists=" + File.Exists(modelPath));
        try
        {
            if (row.Kind == TrackKind.Flowchart) return VerifyFlowchart(row, dataDir, wash);
            using (var model = new ModelV2(modelPath))
            {
                if (model.get_status() != Status.STATUS_SUCCESS) { wash("track=" + row.Name + " fail=load_status_" + model.get_status()); return false; }
                int ni = model.get_num_inputs(), no = model.get_num_outputs();
                wash("track=" + row.Name + " inputs=" + ni + " outputs=" + no);
                if (ni <= 0 || no <= 0) return false;
                using (var inputs = new NDBufferList())
                {
                    foreach (int i in Nin(ni))
                    {
                        var shape = model.get_input_shape(i);
                        wash("track=" + row.Name + " in" + i + "_dtype=" + model.get_input_dtype(i));
                        string joined = string.Join("\n", Abs(row.ImagesRel, dataDir));
                        inputs.append(NDBuffer.load_images(shape, joined));
                    }
                    using (var outputs = new NDBufferList())
                    using (var exec = new Executor(model, Device.get_device(0), 1))
                    {
                        Status st = exec.execute(inputs, outputs);
                        wash("track=" + row.Name + " execute=" + st + " out_count=" + outputs.get_count());
                        bool ok = st == Status.STATUS_SUCCESS && outputs.get_count() == (ulong)no;
                        wash("track=" + row.Name + " " + (ok ? "pass" : "fail"));
                        return ok;
                    }
                }
            }
        }
        catch (Exception ex) { wash("track=" + row.Name + " exception=" + ex.GetType().Name + ": " + ex.Message); return false; }
    }

    private static System.Collections.Generic.IEnumerable<int> Nin(int n)
    { for (int i = 0; i < n; i++) yield return i; }

    private static string[] Abs(string[] rel, string dataDir)
    { var r = new string[rel.Length]; for (int i = 0; i < rel.Length; i++) r[i] = Path.Combine(dataDir, rel[i]); return r; }

    private static bool VerifyFlowchart(TrackRow row, string dataDir, Action<string> wash)
    {
        // Construct-only until the official flowchart example is mirrored
        // (recording steps live in REGENERATE.md). The ctor path still
        // proves the wchar_t fix and binding.
        string fp = Path.Combine(dataDir, row.ModelRel);
        using (var fc = new FlowchartV2(fp, 0, 0, 1)) { wash("track=" + row.Name + " constructed=true"); }
        wash("track=" + row.Name + " pass"); return true;
    }
}
