using System;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace nrt
{
  // Routes the platform invoke name "nrt" to the Linux arm64 wrapper shim,
  // which carries the CSharp_nrt_* layer that the vendor compiles into nrt.dll
  // on Windows. Runs when the binding module loads, so the first native call
  // needs no setup by the consumer.
  internal static class NativeLibraryResolver
  {
    internal const string ShimFileName = "libnrt_csharp_shim.so";

    [ModuleInitializer]
    internal static void Register()
    {
      NativeLibrary.SetDllImportResolver(typeof(NativeLibraryResolver).Assembly, Resolve);
    }

    private static IntPtr Resolve(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
    {
      if (libraryName != "nrt" || !OperatingSystem.IsLinux())
        return IntPtr.Zero;

      return NativeLibrary.TryLoad(ShimFileName, assembly, searchPath, out IntPtr handle)
        ? handle
        : IntPtr.Zero;
    }
  }
}
