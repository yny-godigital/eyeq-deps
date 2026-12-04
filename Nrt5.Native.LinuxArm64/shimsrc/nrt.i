// Nrt5.Native.LinuxArm64/shimsrc/nrt.i
// SWIG interface for the vendor NRT C++ runtime. No vendor interface file
// exists for any platform; this one is written to reproduce the wrapper layer
// the vendor compiles into nrt.dll on Windows.
%module(directors="true") nrt
%include <std_string.i>
%include <std_vector.i>
%include <std_map.i>
// CSharp_nrt_* string-marshalled entry points: [MarshalAs(UnmanagedType.LPWStr)]string
%include <std_wstring.i>
%include <arrays_csharp.i>
// CSharp_nrt_NDBuffer_copy_* buffer-array entry points: C arrays as C# arrays
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned char *buff "byte[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") float *dst_buff "float[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") float *src_buff "float[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") double *dst_buff "double[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") double *src_buff "double[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") short *dst_buff "short[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") short *src_buff "short[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") int *dst_buff "int[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") int *src_buff "int[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") long long *dst_buff "long[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") long long *src_buff "long[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned short *dst_buff "ushort[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned short *src_buff "ushort[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned int *dst_buff "uint[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned int *src_buff "uint[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned long long *dst_buff "ulong[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned long long *src_buff "ulong[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned char *dst_buff "byte[]";
%typemap(imtype, inattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.MarshalAs(global::System.Runtime.InteropServices.UnmanagedType.LPArray)]") unsigned char *src_buff "byte[]";
// CSharp_nrt_CAMList_append / NDBuffer_wrap / Input* / InputV2* void* entry points: C# IntPtr
%typemap(imtype, out="global::System.IntPtr") void *data "global::System.IntPtr";
%typemap(imtype, out="global::System.IntPtr") void *addr "global::System.IntPtr";
%typemap(imtype, out="global::System.IntPtr") void *buff "global::System.IntPtr";
// CSharp_nrt_Device_get_gpu_mem_info UInt64 out params: ref ulong
%typemap(imtype, inoutattributes="[global::System.Runtime.InteropServices.In, global::System.Runtime.InteropServices.Out]") unsigned long long &free_mem, unsigned long long &total_mem "ref ulong";
// Linux wchar_t fix: native wchar_t is UTF-32 (4 bytes) but .NET LPWStr is
// always UTF-16. Default SWIG passes the pointer straight through, so every
// path arrives garbled and the Model load fails. Keep the C# declaration
// ([MarshalAs(LPWStr)]string) identical and only reinterpret the native
// buffer as UTF-16, decoding it to wchar_t here. C# signatures are
// unchanged, so check-shim-signatures.py still passes.
%typemap(ctype) const wchar_t * "unsigned short const *"
// The input buffer is owned by the .NET marshaller; nothing to free.
// Without this, SWIG's default freearg runs against the reinterpreted
// pointer and corrupts the heap (double free in tcache).
%typemap(freearg) const wchar_t * ""
%typemap(in) const wchar_t * (std::wstring temp) %{
  if (!$input) {
    $1 = nullptr;
  } else {
    size_t u16len = 0;
    while ($input[u16len] != 0) ++u16len;
    temp.clear();
    temp.reserve(u16len);
    for (size_t i = 0; i < u16len;) {
      unsigned short cu = $input[i];
      if (cu >= 0xD800 && cu <= 0xDBFF && (i + 1) < u16len) {
        unsigned short lo = $input[i + 1];
        if (lo >= 0xDC00 && lo <= 0xDFFF) {
          unsigned int cp = 0x10000u + ((unsigned int)(cu - 0xD800) << 10) + (unsigned int)(lo - 0xDC00);
          temp.push_back(wchar_t(cp));
          i += 2;
          continue;
        }
      }
      temp.push_back(wchar_t(cu));
      ++i;
    }
    $1 = temp.data();
  }
%}
%{
#include "nrt.h"
%}
%feature("director") nrt::FlowchartResult::Visitor;
// Turn vendor C++ throws (e.g. "model file open fail") into catchable
// .NET exceptions. Without this an uncaught std::runtime_error runs
// terminate() and the process aborts with exit 134 and no stack.
// C# declarations are unchanged, so both check scripts still pass.
%exception {
  try {
    $action
  } catch (const std::exception &e) {
    SWIG_CSharpSetPendingException(SWIG_CSharpApplicationException, e.what());
    return $null;
  }
}
%include "nrt.h"
%template(StringVector) std::vector<std::string>;
%template(FloatVector) std::vector<float>;
%template(ByteVector) std::vector<unsigned char>;
%template(BoxRuleVector) std::vector<nrt::BoxRule>;
%template(ResultVector) std::vector<nrt::Result>;
%template(TextCharVector) std::vector<nrt::TextChar>;
%template(NDBufferVector) std::vector<nrt::NDBuffer>;
%template(FlowchartNodeVector) std::vector<nrt::FlowchartNode>;
%template(IntOptional) nrt::Optional<int>;
%template(StringOptional) nrt::Optional<std::string>;
%template(RoiOptional) nrt::Optional<nrt::Roi>;
%template(TextRuleOptional) nrt::Optional<nrt::TextRule>;
%template(StringMap) std::map<std::string, std::string>;
// CSharp_nrt_NDBuffer_copy_from_buffer_* typed variants: member template instantiations
%template(copy_from_buffer_float32) nrt::NDBuffer::copy_from_buffer<float>;
%template(copy_from_buffer_float64) nrt::NDBuffer::copy_from_buffer<double>;
%template(copy_from_buffer_int16) nrt::NDBuffer::copy_from_buffer<short>;
%template(copy_from_buffer_int32) nrt::NDBuffer::copy_from_buffer<int>;
%template(copy_from_buffer_int64) nrt::NDBuffer::copy_from_buffer<long long>;
%template(copy_from_buffer_uint16) nrt::NDBuffer::copy_from_buffer<unsigned short>;
%template(copy_from_buffer_uint32) nrt::NDBuffer::copy_from_buffer<unsigned int>;
%template(copy_from_buffer_uint64) nrt::NDBuffer::copy_from_buffer<unsigned long long>;
%template(copy_from_buffer_uint8) nrt::NDBuffer::copy_from_buffer<unsigned char>;
// CSharp_nrt_NDBuffer_copy_to_buffer_* typed variants: member template instantiations
%template(copy_to_buffer_float32) nrt::NDBuffer::copy_to_buffer<float>;
%template(copy_to_buffer_float64) nrt::NDBuffer::copy_to_buffer<double>;
%template(copy_to_buffer_int16) nrt::NDBuffer::copy_to_buffer<short>;
%template(copy_to_buffer_int32) nrt::NDBuffer::copy_to_buffer<int>;
%template(copy_to_buffer_int64) nrt::NDBuffer::copy_to_buffer<long long>;
%template(copy_to_buffer_uint16) nrt::NDBuffer::copy_to_buffer<unsigned short>;
%template(copy_to_buffer_uint32) nrt::NDBuffer::copy_to_buffer<unsigned int>;
%template(copy_to_buffer_uint64) nrt::NDBuffer::copy_to_buffer<unsigned long long>;
%template(copy_to_buffer_uint8) nrt::NDBuffer::copy_to_buffer<unsigned char>;
