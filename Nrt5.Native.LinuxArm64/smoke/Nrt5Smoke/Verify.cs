// Nrt5.Native.LinuxArm64/smoke/Nrt5Smoke/Verify.cs
using System;
using System.IO;
using nrt;

internal static class Verify
{
    // Returns true when the row loads and predicts. Prints its own lines.
    // Structural checks only. Value asserts against goldens.json come later.
    public static bool VerifyRow(TrackRow row, string dataDir, Action<string> wash)
    {
        string modelPath = Path.Combine(dataDir, row.ModelRel);
        wash("track=" + row.Name + " model_exists=" + File.Exists(modelPath));
        try
        {
            if (row.Kind == TrackKind.Flowchart) return VerifyFlowchart(row, dataDir, wash);
            using (var predictor = new PredictorV2(modelPath, ModelV2.MODELIO_DEFAULT, 0, 1, false, false, DevType.DEVICE_CUDA_GPU))
            {
                if (predictor.get_status() != Status.STATUS_SUCCESS)
                {
                    wash("track=" + row.Name + " fail=load_status_" + predictor.get_status() + " err=" + global::nrt.nrt.get_last_error_msg());
                    return false;
                }
                string joined = string.Join("\n", Abs(row.ImagesRel, dataDir));
                using (var input = new InputV2(joined))
                using (Result r = predictor.predict(input))
                {
                    if (row.Kind == TrackKind.ObdStream)
                        wash("track=" + row.Name + " bboxes=" + r.bboxes.get_count());
                    // cla_stream / anc: structural pass when predict returns without throw.
                    // seg / ocr: same structural pass for now (value asserts come with goldens).
                    wash("track=" + row.Name + " pass");
                    return true;
                }
            }
        }
        catch (Exception ex) { wash("track=" + row.Name + " exception=" + ex.GetType().Name + ": " + ex.Message); return false; }
    }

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
