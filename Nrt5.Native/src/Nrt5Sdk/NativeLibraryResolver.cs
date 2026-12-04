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

      if (!NativeLibrary.TryLoad(ShimFileName, assembly, searchPath, out IntPtr handle))
      {
        // Returning Zero would let .NET probe "nrt" and bind the vendor libnrt.so,
        // which exports no CSharp_nrt_* entry points and fails later with a
        // misleading EntryPointNotFoundException. Fail here with the real cause:
        // TryLoad hides whether the file is absent or a dependency of the shim
        // or the vendor chain could not resolve, so load once more and surface
        // the operating system error message.
        try
        {
          handle = NativeLibrary.Load(ShimFileName, assembly, searchPath);
        }
        catch (Exception loadError)
        {
          throw new DllNotFoundException(
            $"failed to load {ShimFileName} from the application directory; " +
            "the vendor libnrt.so dependency chain must resolve too", loadError);
        }
      }

      return handle;
    }
  }
}
