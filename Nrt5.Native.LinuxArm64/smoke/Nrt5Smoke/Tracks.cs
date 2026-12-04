// Nrt5.Native.LinuxArm64/smoke/Nrt5Smoke/Tracks.cs
using System;
using System.Collections.Generic;
using System.IO;

internal enum TrackKind { ClaStream, ObdStream, Seg, Ocr, Anc, Flowchart }

internal sealed class TrackRow
{
    public TrackRow(string name, TrackKind kind, string modelRel, string[] imagesRel)
    {
        Name = name; Kind = kind; ModelRel = modelRel; ImagesRel = imagesRel;
    }
    public string Name { get; }
    public TrackKind Kind { get; }
    public string ModelRel { get; }
    public string[] ImagesRel { get; }
}

internal static class Tracks
{
    // Relative paths stay valid when --data points at any copy of nrt_sample.
    public static readonly IReadOnlyList<TrackRow> All = new TrackRow[]
    {
        new TrackRow("cla_stream", TrackKind.ClaStream, "example_data/cla_stream_model.net", new[] { "example_data/cla_ex_imgs/normal1.png", "example_data/cla_ex_imgs/rotten1.png" }),
        new TrackRow("obd_stream", TrackKind.ObdStream, "example_data/obd_stream_model.net", new[] { "example_data/obd_ex_imgs/0.png", "example_data/obd_ex_imgs/1.png" }),
        new TrackRow("seg", TrackKind.Seg, "example_data/seg_ex_model.net", new[] { "example_data/seg_ex_imgs/Normal_1_resize_2048.png" }),
        new TrackRow("ocr", TrackKind.Ocr, "example_data/ocr_ex_model.net", new[] { "example_data/ocr_ex_imgs/1.png" }),
        new TrackRow("anc", TrackKind.Anc, "example_data/anc_ex_model.net", new[] { "example_data/ano_ex_imgs/0.png", "example_data/ano_ex_imgs/1.png" }),
        new TrackRow("flowchart", TrackKind.Flowchart, "example_data/det_cla_ex_flowchart.nrfc", new[] { "example_data/flowchart_ex_imgs/OK_1.png", "example_data/flowchart_ex_imgs/NG_1.png" }),
    };

    public static string ResolveDataDir(string[] args)
    {
        for (int i = 0; i + 1 < args.Length; i++)
            if (args[i] == "--data") return Path.GetFullPath(args[i + 1]);
        return Path.Combine(AppContext.BaseDirectory, "nrt_sample");
    }
}
