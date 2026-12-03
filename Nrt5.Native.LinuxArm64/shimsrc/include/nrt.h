#pragma once
/*
Copyright (C) 2019 NRT Dev Team.
All rights reserved.

Unauthorized use is prohibited.
*/
/**
 * @file nrt.h
 */
#if defined(_MSC_VER)
#ifndef NRT
#ifdef DLL_EXPORTS
#define NRT __declspec(dllexport)
#else
#define NRT __declspec(dllimport)
#endif
#endif
#else
#define NRT

#endif

// NRT link support. Do not modify; required for the library to load.
extern "C" NRT int nrt_abi_anchor_rt(void);
#define NRT_ABI_ANCHOR nrt_abi_anchor_rt
#if defined(_MSC_VER) && !defined(DLL_EXPORTS)
#pragma comment(linker, "/include:__imp_nrt_abi_anchor_rt")
#endif

#define NRT_INITIALIZE_PARAM 0xff7bc6;

#define NRT_MIN_IMG_HW 32
#define NRT_MAX_IMG_C 16
#define NRT_KEY_WORKSPACE_SIZE "workspace_size"

#include <array>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace nrt {

struct nullopt_t {
  constexpr explicit nullopt_t() = default;
};
constexpr nullopt_t nullopt{};

struct in_place_t {
  constexpr explicit in_place_t() = default;
};
constexpr in_place_t in_place{};

template <typename T> class Optional {
private:
  template <typename U, bool = !std::is_trivially_destructible<U>::value>
  struct OptionalStorage {
    union {
      char dummy;
      U data;
    };
    bool in_use = false;

    inline constexpr OptionalStorage() : dummy(0), in_use(false) {}
    template <typename... Args>
    inline constexpr explicit OptionalStorage(in_place_t, Args &&...args)
        : data(std::forward<Args>(args)...), in_use(true) {}
    inline ~OptionalStorage() { reset(); }

    inline void reset() {
      if (in_use)
        data.~U();
      in_use = false;
    }
  };

  template <typename U> struct OptionalStorage<U, false> {
    union {
      char dummy;
      U data;
    };
    bool in_use = false;

    inline constexpr OptionalStorage() : dummy(0), in_use(false) {}
    template <typename... Args>
    inline constexpr explicit OptionalStorage(in_place_t, Args &&...args)
        : data(std::forward<Args>(args)...), in_use(true) {}

    inline void reset() { in_use = false; }
  };

  OptionalStorage<T> storage;

  template <typename U, typename... Args>
  static void _constructor(U &obj, Args &&...args) {
    ::new (reinterpret_cast<void *>(&obj)) U(std::forward<Args>(args)...);
  }

public:
  inline constexpr Optional() = default;
  inline constexpr Optional(nullopt_t) {};
  inline Optional(const T &value) : storage(in_place, value) {}
  inline Optional(T &&value) : storage(in_place, std::move(value)) {}

  inline Optional(const Optional &opt) : storage() {
    if (opt.storage.in_use) {
      _constructor(storage.data, opt.storage.data);
      storage.in_use = true;
    }
  }

  inline Optional(Optional &&opt) : storage() {
    if (opt.storage.in_use) {
      _constructor(storage.data, std::move(opt.storage.data));
      storage.in_use = true;
    }
  }
  template <typename... Args>
  inline Optional(in_place_t, Args &&...args)
      : storage(in_place, std::forward<Args>(args)...) {}

  inline Optional &operator=(const T &value) {
    if (storage.in_use) {
      reset();
      storage.data = value;
    } else {
      _constructor(storage.data, value);
    }
    storage.in_use = true;
    return *this;
  }
  inline Optional &operator=(T &&value) {
    if (storage.in_use) {
      reset();
      storage.data = value;
    } else {
      _constructor(storage.data, std::move(value));
    }
    storage.in_use = true;
    return *this;
  }

  inline Optional &operator=(const Optional &rhs) {
    static_assert(std::is_copy_assignable<T>::value);
    if (this != &rhs) {
      if (rhs.storage.in_use) {
        if (storage.in_use) {
          reset();
          storage.data = rhs.storage.data;
        } else {
          _constructor(storage.data, rhs.storage.data);
        }
        storage.in_use = true;
      } else if (storage.in_use)
        reset();
    }
    return *this;
  }
  inline Optional &operator=(Optional &&rhs) noexcept {
    static_assert(std::is_move_assignable<T>::value);
    if (this != &rhs) {
      if (rhs.storage.in_use) {
        if (storage.in_use) {
          reset();
          storage.data = std::move(rhs.storage.data);
        } else {
          _constructor(storage.data, std::move(rhs.storage.data));
        }
        storage.in_use = true;
      } else if (storage.in_use)
        reset();
    }
    return *this;
  }

  inline constexpr Optional &operator=(nullopt_t) {
    reset();
    return *this;
  }

  inline void reset() { storage.reset(); }

  inline constexpr bool has_value() const { return storage.in_use; }
  inline constexpr explicit operator bool() const & { return storage.in_use; }

  inline constexpr const T *operator->() const { return &storage.data; }

  inline constexpr const T &operator*() const & { return storage.data; }
  inline constexpr T &&operator*() && { return std::move(storage.data); }

  inline constexpr const T &value() const & { return storage.data; }
  inline T &value() & { return storage.data; }
  inline constexpr T &&value() && { return std::move(storage.data); }

  inline constexpr T get() { return storage.data; }
  inline constexpr void set(T rhs) { *this = rhs; }

  template <class U = typename std::remove_cv<T>::type>
  inline constexpr T value_or(U &&default_value) const & {
    if (storage.in_use)
      return storage.data;
    else
      return default_value;
  }

  template <class U = typename std::remove_cv<T>::type>
  inline constexpr T value_or(U &&default_value) && {
    if (storage.in_use)
      return storage.data;
    else
      return default_value;
  }
};

template <typename T, typename... Args>
inline constexpr Optional<T> make_optional(Args &&...args) {
  return Optional<T>(in_place, std::forward<Args>(args)...);
}
/// @brief Indicates the result status of NRT API execution
enum Status {
  /// Success without any problems
  STATUS_SUCCESS = 0,
  /// Use wrong value as function or method input
  STATUS_ERROR_INVALID_VALUE = 1,
  /// Errors due to OS or other system issues
  STATUS_ERROR_SYSTEM = 2,
  /// Error for unknown reason
  STATUS_ERROR_UNKNOWN = 999,
};

typedef unsigned long long UInt64;
/// @brief Indicates the data type
enum DType {
  DTYPE_NONE = 0, /*!< Invalid data type value */
  DTYPE_INT8 = 1, /*!< Represents an 8 - bit integer (char) */
  DTYPE_UINT8 =
      2, /*!< Represents an 8 - bit unsigned integer (unsigned char) */
  DTYPE_INT16 = 3, /*!< Represents a 16 - bit integer (short) */
  DTYPE_UINT16 =
      4, /*!< Represents a 16 - bit unsigned integer (unsigned short) */
  DTYPE_INT32 = 5, /*!< Represents a 32 - bit integer (int) */
  DTYPE_UINT32 =
      6,           /*!< Represents a 32 - bit unsigned integer (unsigned int) */
  DTYPE_INT64 = 7, /*!< Represents a 64 - bit integer (long long) */
  DTYPE_UINT64 =
      8, /*!< Represents a 64 - bit unsigned integer (unsigned long long) */
  DTYPE_FLOAT16 = 9,  /*!< Represents a 16 - bit half precision float */
  DTYPE_FLOAT32 = 10, /*!< Represents a 32 - bit floating-point (float) */
  DTYPE_FLOAT64 = 11, /*!< Represents a 64 - bit floating-point (double) */
};

/// @private
template <bool b> struct sassert;
/// @private
template <> struct sassert<true> {};
/// @private
template <int I> struct int2type {
  enum { value = I };
  operator int() const { return (value); }
  int operator()() const { return (value); }
};

/*! @private */ template <typename T>
struct type2value : int2type<DTYPE_NONE> {};
// const T maps to the same dtype as T; without this a const pointer silently
// resolves to DTYPE_NONE and every copy_to/from_buffer call rejects it.
/*! @private */ template <typename T>
struct type2value<const T> : type2value<T> {};
/*! @private */ template <> struct type2value<char> : int2type<DTYPE_INT8> {};
/*! @private */ template <>
struct type2value<unsigned char> : int2type<DTYPE_UINT8> {};
/*! @private */ template <> struct type2value<short> : int2type<DTYPE_INT16> {};
/*! @private */ template <>
struct type2value<unsigned short> : int2type<DTYPE_UINT16> {};
/*! @private */ template <> struct type2value<int> : int2type<DTYPE_INT32> {};
/*! @private */ template <>
struct type2value<unsigned int> : int2type<DTYPE_UINT32> {};
/*! @private */ template <>
struct type2value<long long> : int2type<DTYPE_INT64> {};
/*! @private */ template <>
struct type2value<unsigned long long> : int2type<DTYPE_UINT64> {};
/*! @private */ template <>
struct type2value<float> : int2type<DTYPE_FLOAT32> {};
/*! @private */ template <>
struct type2value<double> : int2type<DTYPE_FLOAT64> {};

/*! @private */ template <int v>
struct sizeof_dtype : int2type<1>, sassert<true> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_INT8> : int2type<sizeof(char)>,
                                  sassert<sizeof(char) == 1> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_UINT8> : int2type<sizeof(unsigned char)>,
                                   sassert<sizeof(unsigned char) == 1> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_INT16> : int2type<sizeof(short)>,
                                   sassert<sizeof(short) == 2> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_UINT16> : int2type<sizeof(unsigned short)>,
                                    sassert<sizeof(unsigned short) == 2> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_INT32> : int2type<sizeof(int)>,
                                   sassert<sizeof(int) == 4> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_UINT32> : int2type<sizeof(unsigned int)>,
                                    sassert<sizeof(unsigned int) == 4> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_INT64> : int2type<sizeof(long long)>,
                                   sassert<sizeof(long long) == 8> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_UINT64> : int2type<sizeof(unsigned long long)>,
                                    sassert<sizeof(unsigned long long) == 8> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_FLOAT16> : int2type<2>, sassert<true> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_FLOAT32> : int2type<sizeof(float)>,
                                     sassert<sizeof(float) == 4> {};
/*! @private */ template <>
struct sizeof_dtype<DTYPE_FLOAT64> : int2type<sizeof(double)>,
                                     sassert<sizeof(double) == 8> {};

/// @brief Represents the method to use when interpolating in resize or other
/// functions.
enum InterpolationType {
  /// Invalid interpolation type value
  INTER_NONE = 0,
  /// Nearest interpolation type
  INTER_NEAREST = 1,
  /// Bi-linear interpolation type
  INTER_LINEAR = 2,
  /// Area device type value
  INTER_AREA = 3,
  /// Bi-cubic interpolation type
  INTER_CUBIC = 4,
};

/// @brief Represents the threshold mode. (only used in classification model
/// now)
enum ThresholdMode {
  /// Default value. The thresholded class set to -1 (unknown class).
  THRES_MODE_UNKNOWN = 0,
  /// The thresholded class set to the class that has second highest
  /// probability.
  THRES_MODE_SECOND = 1
};

/// @brief Returns a string of data type
NRT const char *dtype_to_str(DType dtype);

/// @brief Indicates the shape of the data\n
/// In the case of an image, the shape is represented by [height, width, 3].\n
/// Multiple images are represented by the following shapes. [num_of_images,
/// height, width, channel]\n The number of dimensions in the shape is
/// represented by the num_dim member variable, and the value at each index in
/// the dims[] represents the value on that axis.
struct NRT Shape {
  enum { DIM_UNKNOWN = -1 };
  static const int MAX_DIM = 8;
  Shape() : num_dim(0) {}
  Shape(int d0) : num_dim(1) { dims[0] = d0; }
  Shape(int d0, int d1) : num_dim(2) {
    dims[0] = d0;
    dims[1] = d1;
  }
  Shape(int d0, int d1, int d2) : num_dim(3) {
    dims[0] = d0;
    dims[1] = d1;
    dims[2] = d2;
  }
  Shape(int d0, int d1, int d2, int d3) : num_dim(4) {
    dims[0] = d0;
    dims[1] = d1;
    dims[2] = d2;
    dims[3] = d3;
  }
  Shape(const std::vector<int> &ds) : num_dim(ds.size()) {
    for (int i = 0; i < ds.size(); ++i) {
      dims[i] = ds[i];
    }
  }

  /// @brief Get the value of the axis.\n
  /// @param axis_index Index of axis to get value
  int get_axis(int axis_index) const {
    return (axis_index < num_dim) ? dims[axis_index] : 0;
  }

  /// @brief Assign values to axis\n
  /// @param axis_index axis_index Index of axis to set value
  /// @param value Value to be set for the axis
  void set_axis(int axis_index, int value) {
    if (axis_index < num_dim)
      dims[axis_index] = value;
  }

  int get_dim(int dim_index) {
    if (0 <= dim_index && dim_index < MAX_DIM)
      return dims[dim_index];
    return -1;
  }

  /// @brief Expand the shape to batch shape\n
  /// Expand the shape by putting the batch axis in front of the current
  /// shape.\n (example. [64, 64, 3] => [batch_size, 64, 64 ,3])\n
  Shape to_batch_shape(int batch_size) const;
  int dims[MAX_DIM];
  int num_dim;
};

/// @brief Represents a region of interest in an image\n
/// @param original_image_width Width of the original image
/// @param original_image_height Height of the original image
/// @param x X-coordinate of the top-left corner of the ROI
/// @param y Y-coordinate of the top-left corner of the ROI
/// @param width Width of the ROI
/// @param height Height of the ROI
NRT struct Roi {
  int original_image_width;
  int original_image_height;
  int x;
  int y;
  int width;
  int height;
};

/// @brief Represents a rule for bounding boxes\n
/// @param order_column Column order of the rule
/// @param condition_category Category of condition for the rule, the values
/// represent the following categories:\n
/// - NONE : 0 (0x00)\n
/// - DIGIT : 1 (0x01)\n
/// - ASCII_UPPERCASE : 2 (0x02)\n
/// - ASCII_LOWERCASE : 4 (0x04)\n
/// - SPECIAL_CHARACTER : 8 (0x08)\n
/// - FIXED_VALUE : 1 << 30 (0x4000_0000)\n
/// - TEXTRULE_ALL : 15 (0x0F)
/// @param condition_fixed_value Optional fixed value for the condition
/// @param condition_priority Priority of the condition (true/false)
/// @param x X-coordinate of the bounding box
/// @param y Y-coordinate of the bounding box
/// @param width Width of the bounding box
/// @param height Height of the bounding box
/// @param correction_dict Dictionary for corrections associated with the rule
NRT struct BoxRule {
  int order_column;
  Optional<int> condition_category;
  Optional<std::string> condition_fixed_value; // Only one character allowed
  bool condition_priority;
  int x;
  int y;
  int width;
  int height;
  std::map<std::string, std::string>
      correction_dict; // Only pair of one character allowed
};

/// @brief Represents a text rule for detection\n
/// @param occurrence Maximum number of groups of bounding boxes that can be
/// detected according to the rule
/// @param threshold Threshold value for the Intersection over Union (IoU) for
/// the detection
/// @param min_matches Minimum matches required to apply the rule
/// @param roi Optional region of interest for applying the text rule
/// @param textruleboxes Vector of bounding box rules associated with the text
/// rule
NRT struct TextRule {
  std::string name;
  int occurrence;
  float threshold;
  int min_matches;
  Optional<Roi> roi;
  std::vector<BoxRule> textruleboxes;
};
class NRT DataImpl;

/// @brief Buffer class to hold memory space for data I/O\n
/// It has shape and dtype and corresponding memory space\n
/// Data is stored in a contiguous memory space\n
/// The layout of the data represented by the shape is Equivalent to a memory
/// order like a C multidimensional array. example.\n If it has a shape of[2,
/// 3], the data is saved in the following order. \n
///	A[0, 0], A[0, 1], A[0, 2], A[1, 0], A[1, 1], A[1, 2]\n
/// Data memory space is managed by reference counter. Automatically released
/// when the last reference is destroyed
class NRT NDBuffer {
public:
  NDBuffer();
  NDBuffer(Shape _shape, DType _dtype = DTYPE_UINT8, bool zeroInit = false);
  NDBuffer(const unsigned char *buff, UInt64 buff_size, Shape _shape,
           DType _dtype = DTYPE_UINT8);

  static NDBuffer zeros(Shape _shape, DType _dtype);

  ~NDBuffer();

  NDBuffer(const NDBuffer &src);
  NDBuffer &operator=(const NDBuffer &rhs);

  /// @brief Copy the data of the NDBuffer object to the input buffer.\n
  /// It will not be copied beyond the allocated size corresponding to the
  /// NDBuffer's shape and dtype.
  /// @param buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of bytes.
  /// @return The size of the data that was actually copied.
  int copy_to_buffer(unsigned char *buff, UInt64 buff_size);

  /// @brief Copy the data from the input buffer to the NDBuffer object.\n
  /// It will not be copied beyond the allocated size corresponding to the
  /// NDBuffer's shape and dtype.\n
  /// @param buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of bytes.
  /// @return The size of the data that was actually copied.
  int copy_from_buffer(unsigned char *buff, UInt64 buff_size);

  /// @brief Copy the data corresponding to the index position of the NDBuffer
  /// object into the input buffer.\n The actual copied size is the size
  /// corresponding to the shape and dtype excluding the first axis.\n In many
  /// cases, the first index represents a batch, so it is mainly used to move
  /// data to each element in the batch.\n
  /// @param idx0 Index of first axis
  /// @param buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of bytes.
  /// @return The size of the data that was actually copied.
  int copy_to_buffer(int idx0, unsigned char *buff, UInt64 buff_size);
  const int copy_to_buffer(int idx0, unsigned char *buff,
                           UInt64 buff_size) const;

  /// @brief Copy data from the input buffer to the index position of the
  /// NDBuffer object.\n The actual copied size is the size corresponding to the
  /// shape and dtype excluding the first axis.\n In many cases, the first index
  /// represents a batch, so it is mainly used to move data to each element in
  /// the batch.\n
  /// @param idx0 Index of first axis
  /// @param buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of bytes.
  /// @return The size of the data that was actually copied.
  int copy_from_buffer(int idx0, unsigned char *buff, UInt64 buff_size);

  int _copy_to_buffer(void *buff, UInt64 buff_size, UInt64 sizeof_type,
                      int dtype);
  int _copy_from_buffer(void *buff, UInt64 buff_size, UInt64 sizeof_type,
                        int dtype);
  int _copy_to_buffer(int idx0, void *buff, UInt64 buff_size,
                      UInt64 sizeof_type, int dtype);
  int _copy_from_buffer(int idx0, void *buff, UInt64 buff_size,
                        UInt64 sizeof_type, int dtype);

  /// @brief Copy the data of the NDBuffer object to the input buffer.\n
  /// It will not be copied beyond the allocated size corresponding to the
  /// NDBuffer's shape and dtype.\n
  /// @param dst_buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of elements.
  /// @return The size of the data that was actually copied. If the type is
  /// different from the dtype of the buffer, return -1 and exit.
  template <typename T> int copy_to_buffer(T *dst_buff, UInt64 buff_size) {
    return _copy_to_buffer((void *)(dst_buff), buff_size, sizeof(T),
                           type2value<T>());
  }

  /// @brief Copy the data from the input buffer to the NDBuffer object.\n
  /// It will not be copied beyond the allocated size corresponding to the
  /// NDBuffer's shape and dtype.\n
  /// @param src_buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of elements.
  /// @return The size of the data that was actually copied. If the type is
  /// different from the dtype of the buffer, return -1 and exit.
  template <typename T> int copy_from_buffer(T *src_buff, UInt64 buff_size) {
    return _copy_from_buffer((void *)(src_buff), buff_size, sizeof(T),
                             type2value<T>());
  }

  /// @brief Copy the data corresponding to the index position of the NDBuffer
  /// object into the input buffer.\n The actual copied size is the size
  /// corresponding to the shape and dtype excluding the first axis.\n In many
  /// cases, the first index represents a batch, so it is mainly used to move
  /// data to each element in the batch.\n
  /// @param idx0 Index of first axis
  /// @param dst_buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of elements.
  /// @return The size of the data that was actually copied. If the type is
  /// different from the dtype of the buffer, return -1 and exit.
  template <typename T>
  int copy_to_buffer(int idx0, T *dst_buff, UInt64 buff_size) {
    return _copy_to_buffer(idx0, dst_buff, buff_size, sizeof(T),
                           type2value<T>());
  }

  /// @brief Copy data from the input buffer to the index position of the
  /// NDBuffer object.\n The actual copied size is the size corresponding to the
  /// shape and dtype excluding the first axis.\n In many cases, the first index
  /// represents a batch, so it is mainly used to move data to each element in
  /// the batch.\n
  /// @param idx0 Index of first axis
  /// @param src_buff Start address of the input buffer.
  /// @param buff_size The size of the buffer. Number of elements.
  /// @return The size of the data that was actually copied. If the type is
  /// different from the dtype of the buffer, return -1 and exit.
  template <typename T>
  int copy_from_buffer(int idx0, T *src_buff, UInt64 buff_size) {
    return _copy_from_buffer(idx0, src_buff, buff_size, sizeof(T),
                             type2value<T>());
  }

  /// @brief Returns the total number of elements in the buffer.\n
  UInt64 get_total_size() const;

  /// @brief Returns the total number of bytes in the buffer.That is, the total
  /// number of elements * sizeof(type).\n
  UInt64 get_byte_size() const;

  void *get_data_ptr() const;

  template <typename T> T *get_data_ptr() {
    return reinterpret_cast<T *>(get_data_ptr());
  }
  template <typename T> const T *get_data_ptr() const {
    return reinterpret_cast<T *>(get_data_ptr());
  }

  void *get_at_ptr(int idx0 = 0, int idx1 = 0, int idx2 = 0,
                   int idx3 = 0) const;

  template <typename T>
  T *get_at_ptr(int idx0 = 0, int idx1 = 0, int idx2 = 0, int idx3 = 0) {
    return reinterpret_cast<T *>(get_at_ptr(idx0, idx1, idx2, idx3));
  }

  template <typename T>
  const T *get_at_ptr(int idx0 = 0, int idx1 = 0, int idx2 = 0,
                      int idx3 = 0) const {
    return reinterpret_cast<T *>(get_at_ptr(idx0, idx1, idx2, idx3));
  }

  DType get_dtype() const;
  const Shape &get_shape() const;

  NDBuffer clone() const;

  /// @brief Returns a new NDBuffer handle with the given shape, sharing the
  /// same underlying data without copying (zero-copy).\n The total number of
  /// elements of new_shape must be equal to that of the current buffer.\n At
  /// most one axis may be -1; its size is then inferred from the remaining
  /// axes (numpy style).\n
  /// @param new_shape The new shape.
  /// @return A reshaped view of this buffer. If the element counts do not
  /// match or the shape is invalid, an empty NDBuffer is returned.
  NDBuffer reshape(const Shape &new_shape) const;

  /// @brief Returns a one-dimensional view of this buffer, sharing the same
  /// underlying data without copying (zero-copy).\n Equivalent to
  /// reshape(Shape(total_number_of_elements)).
  NDBuffer flatten() const;

  /// @brief Returns a zero-copy view of the element at the index position of
  /// the first axis.\n The shape of the view is the current shape excluding
  /// the first axis.\n In many cases, the first axis represents a batch, so it
  /// is mainly used to access each item in the batch without copying.\n
  /// @param idx0 Index of first axis
  /// @return A view of the selected item. If idx0 is out of range, an empty
  /// NDBuffer is returned.
  NDBuffer at(int idx0) const;

  /// @brief Wraps an external memory buffer as an NDBuffer without copying
  /// (zero-copy).\n The NDBuffer does NOT take ownership of the memory; the
  /// caller must keep the memory alive while the returned NDBuffer (or any
  /// view of it) is in use.\n reset() on the returned buffer detaches it from
  /// the external memory and allocates its own storage.\n
  /// @param buff Start address of the external buffer. Must cover shape *
  /// dtype element size bytes.
  /// @param _shape Shape of the buffer.
  /// @param _dtype Data type of the buffer.
  /// @return An NDBuffer viewing the external memory. If buff is null or the
  /// shape/dtype is invalid, an empty NDBuffer is returned.
  static NDBuffer wrap(void *buff, Shape _shape, DType _dtype = DTYPE_UINT8);

  /// @brief Returns a new NDBuffer converted to the given dtype, applying
  /// dst = src * alpha + beta to every element.\n The shape is preserved.\n
  /// @param new_dtype Target data type. FLOAT16 is not supported.
  /// @param alpha Scale factor applied to each element.
  /// @param beta Offset added to each element after scaling.
  /// @return The converted buffer. If the dtype is not supported, an empty
  /// NDBuffer is returned.
  NDBuffer astype(DType new_dtype, double alpha = 1.0, double beta = 0.0) const;

  /// @brief Returns a new NDBuffer with its axes permuted (numpy style).\n
  /// The dtype is preserved and the data is copied into the new layout.\n
  /// example. A [H, W, C] buffer with axes (2, 0, 1) becomes [C, H, W]; a
  /// [N, H, W, C] buffer with axes (0, 3, 1, 2) becomes [N, C, H, W].\n
  /// @param axes Permutation of the axis indexes 0 .. num_dim-1, carried in a
  /// Shape whose num_dim must equal the buffer's num_dim.
  /// @return The transposed buffer. If axes is not a valid permutation or the
  /// dtype is not supported, an empty NDBuffer is returned.
  NDBuffer transpose(const Shape &axes) const;

  /// @brief Returns a new NDBuffer with all axes reversed (numpy style
  /// transpose without arguments).\n example. [N, H, W, C] becomes
  /// [C, W, H, N].
  NDBuffer transpose() const;

  /// @brief Fused form of transpose: permutes the axes, converts to the
  /// given dtype and applies dst = src * alpha + beta in a single pass over
  /// the data.\n example. Model input preprocessing [H, W, C] uint8 =>
  /// [C, H, W] float32 scaled to [0, 1] is
  /// transpose(Shape(2, 0, 1), DTYPE_FLOAT32, 1.0 / 255).\n
  /// @param axes Permutation of the axis indexes 0 .. num_dim-1, carried in a
  /// Shape whose num_dim must equal the buffer's num_dim.
  /// @param new_dtype Target data type. FLOAT16 is not supported.
  /// @param alpha Scale factor applied to each element (e.g. 1/255 to map
  /// uint8 pixels to [0, 1]; mean/std standardization is alpha = 1/std,
  /// beta = -mean/std).
  /// @param beta Offset added after scaling.
  /// @return The transposed and converted buffer. If axes is not a valid
  /// permutation or a dtype is not supported, an empty NDBuffer is returned.
  NDBuffer transpose(const Shape &axes, DType new_dtype, double alpha = 1.0,
                     double beta = 0.0) const;

  /// @brief Returns a new NDBuffer with the order of elements reversed along
  /// the given axis.\n The shape and dtype are preserved.\n example. For a
  /// [H, W, C] image, flip(2) reverses the channel order (BGR to RGB).
  /// @param axis Index of the axis to reverse.
  /// @return The flipped buffer. If axis is out of range or the dtype is not
  /// supported, an empty NDBuffer is returned.
  NDBuffer flip(int axis) const;

  /// @brief Finds the minimum and maximum element values of the buffer.\n
  /// @param min_val Output for the minimum value.
  /// @param max_val Output for the maximum value.
  /// @return true on success. false if the buffer is empty or the dtype is
  /// not supported.
  bool minmax(double *min_val, double *max_val) const;

  /// @brief Returns a new NDBuffer of the same shape and dtype where each
  /// element is 1 if src > thres, otherwise 0.\n
  /// @param thres Threshold value.
  /// @return The binarized buffer. If the dtype is not supported, an empty
  /// NDBuffer is returned.
  NDBuffer threshold(double thres) const;

  void reset(Shape _shape, DType _dtype = DTYPE_UINT8);

  bool empty() const;

  static NDBuffer int64(long long value);

  static NDBuffer load_image(const wchar_t *image_path);

  /// @brief It takes multiple image paths and resizes them into a target
  /// shape, making it an NDBuffer and returning it.
  /// @param target_shape Target shape value to resize. It must be
  /// three-dimensional and have the form [height, width, channel]\n The current
  /// version only supports 3 channel or 1 channel images, so the value of the
  /// last dimension must be 3 or 1.\n
  /// @param image_paths Multiple image paths. Each image path must be separated
  /// by a newline.\n example. "C:/path/image1.png\nC:/path/image2.png\n"
  /// @param resize_method Indicates the interpolation method to use for resize
  /// @return The image loaded NDBuffer is returned.\n
  /// The shape of the buffer returned according to the input is as follows.\n
  /// [number_of_image, target_height, target_width, target_channel]
  /// If image loading fails, an empty NDBuffer is returned.
  static NDBuffer load_images(
      Shape target_shape, const wchar_t *image_paths,
      InterpolationType resize_method = InterpolationType::INTER_LINEAR);

  void _dbg_show();
  void _dbg_colormap_show();

  void to_numpy_uint8(unsigned char **vec, int *n);
  void to_numpy_int8(char **vec, int *n);
  void to_numpy_uint32(unsigned int **vec, int *n);
  void to_numpy_int32(int **vec, int *n);
  void to_numpy_uint64(unsigned long long **vec, int *n);
  void to_numpy_int64(long long **vec, int *n);
  void to_numpy_float32(float **vec, int *n);
  void to_numpy_float64(double **vec, int *n);

  static NDBuffer from_numpy_dim1_uint8(unsigned char *inarr1, int d1);
  static NDBuffer from_numpy_dim2_uint8(unsigned char *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_uint8(unsigned char *inarr3, int d1, int d2,
                                        int d3);
  static NDBuffer from_numpy_dim4_uint8(unsigned char *inarr4, int d1, int d2,
                                        int d3, int d4);

  static NDBuffer from_numpy_dim1_int8(char *inarr1, int d1);
  static NDBuffer from_numpy_dim2_int8(char *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_int8(char *inarr3, int d1, int d2, int d3);
  static NDBuffer from_numpy_dim4_int8(char *inarr4, int d1, int d2, int d3,
                                       int d4);

  static NDBuffer from_numpy_dim1_uint32(unsigned int *inarr1, int d1);
  static NDBuffer from_numpy_dim2_uint32(unsigned int *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_uint32(unsigned int *inarr3, int d1, int d2,
                                         int d3);
  static NDBuffer from_numpy_dim4_uint32(unsigned int *inarr4, int d1, int d2,
                                         int d3, int d4);

  static NDBuffer from_numpy_dim1_int32(int *inarr1, int d1);
  static NDBuffer from_numpy_dim2_int32(int *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_int32(int *inarr3, int d1, int d2, int d3);
  static NDBuffer from_numpy_dim4_int32(int *inarr4, int d1, int d2, int d3,
                                        int d4);

  static NDBuffer from_numpy_dim1_uint64(uint64_t *inarr1, int d1);
  static NDBuffer from_numpy_dim2_uint64(uint64_t *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_uint64(uint64_t *inarr3, int d1, int d2,
                                         int d3);
  static NDBuffer from_numpy_dim4_uint64(uint64_t *inarr4, int d1, int d2,
                                         int d3, int d4);

  static NDBuffer from_numpy_dim1_int64(int64_t *inarr1, int d1);
  static NDBuffer from_numpy_dim2_int64(int64_t *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_int64(int64_t *inarr3, int d1, int d2,
                                        int d3);
  static NDBuffer from_numpy_dim4_int64(int64_t *inarr4, int d1, int d2, int d3,
                                        int d4);

  static NDBuffer from_numpy_dim1_float32(float *inarr1, int d1);
  static NDBuffer from_numpy_dim2_float32(float *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_float32(float *inarr3, int d1, int d2,
                                          int d3);
  static NDBuffer from_numpy_dim4_float32(float *inarr4, int d1, int d2, int d3,
                                          int d4);

  static NDBuffer from_numpy_dim1_float64(double *inarr1, int d1);
  static NDBuffer from_numpy_dim2_float64(double *inarr2, int d1, int d2);
  static NDBuffer from_numpy_dim3_float64(double *inarr3, int d1, int d2,
                                          int d3);
  static NDBuffer from_numpy_dim4_float64(double *inarr4, int d1, int d2,
                                          int d3, int d4);

private:
  class NDBufferImpl;
  friend class NDBufferInternal;
  NDBufferImpl *pimpl;
  NDBuffer(NDBufferImpl *impl);
};

/// @brief Create a buffer to set the size threshold. The created buffer is
/// used as a function argument such as pred_map_threshold_by_size().
/// @param height_thres Height threshold
/// @param width_thres Width threshold
/// @param thres_cond threshold condition\n
///	   Case thres_cond == 0, it changes to the background area when the size
/// of the detected area satisfies either height_thres or width_thres. (OR
/// condition)\n
///    Case thres_cond == 1, it changes to background when the size of the
///    detected area satisfies both height_thres and width_thres. (AND
///    condition)\n
NRT NDBuffer make_size_thres(int height_thres, int width_thres, int thres_cond);

/// @brief Create a buffer to set the gray threshold. The created buffer is
/// used as a function argument such as pred_map_threshold_by_gray().
/// @param min_thres Minimum threshold
/// @param max_thres Maximum threshold\n
NRT NDBuffer make_gray_thres(int min_thres, int max_thres);

/// @brief Create a buffer to set the roi information. The created buffer is
/// used as a function argument such as set_roi() or set_roi_mask(). It must
/// be six-dimensional and have the form [original_height, original_width, x,
/// y, roi_height, roi_width]
/// @param original_height Original image's height
/// @param original_width Original image's width
/// @param x X value of roi area
/// @param y Y value of roi area
/// @param roi_height Height of roi area
/// @param roi_width Width of roi area\n
NRT NDBuffer make_roi_info(int original_height, int original_width, int x,
                           int y, int roi_height, int roi_width);

/// @brief Class to hold multiple NDBuffers
/// NDBuffers with different shapes and dtypes can have as elements
/// Data memory space is managed by reference counter. Automatically released
/// when the last reference is destroyed
class NRT NDBufferList {
public:
  NDBufferList();
  ~NDBufferList();

  NDBufferList(const NDBufferList &src);
  NDBufferList &operator=(const NDBufferList &rhs);

  UInt64 get_count() const;
  void append(const NDBuffer &ndbuffer);

  const NDBuffer &get_at(int idx1) const;
  NDBuffer &get_at(int idx1);

  NDBuffer *get_data_ptr();
  const NDBuffer *get_data_ptr() const;

  void resize(int size);
  void clear();

private:
  class NDBufferListImpl;
  NDBufferListImpl *pimpl;
};

inline int get_dtype_elemsize(DType d) {
  switch (d) {
  case DTYPE_NONE:
    return 0;
  case DTYPE_INT8:
    return 1;
  case DTYPE_UINT8:
    return 1;
  case DTYPE_INT16:
    return 2;
  case DTYPE_UINT16:
    return 2;
  case DTYPE_INT32:
    return 4;
  case DTYPE_UINT32:
    return 4;
  case DTYPE_INT64:
    return 8;
  case DTYPE_UINT64:
    return 8;
  case DTYPE_FLOAT16:
    return 2;
  case DTYPE_FLOAT32:
    return 4;
  case DTYPE_FLOAT64:
    return 8;
  }
  return 0;
}

/// @brief Represents the concrete device type of the Device class
enum DevType {
  /// Invalid device type value
  DEVICE_NONE = 0,
  /// Represents a cpu device
  DEVICE_CPU = 1,
  /// Represents a cuda-capable GPU device.
  DEVICE_CUDA_GPU = 2,
  /// Represents an OpenVINO device. (deprecated)
  DEVICE_OPEN_VINO = 3,
  /// Represents a DirectML GPU device.
  DEVICE_DIRECT_ML_GPU = 4,
  /// Represents an OpenVINO CPU device.
  DEVICE_OPEN_VINO_CPU = 6,
  /// Represents an OpenVINO GPU device.
  DEVICE_OPEN_VINO_GPU = 7,
  /// Represents an OpenVINO NPU device.
  DEVICE_OPEN_VINO_NPU = 8,
  /// Represents a DeepX NPU device. Not supported yet.
  DEVICE_DEEPX_NPU = 9,
};

/// @brief Device descriptor class
struct NRT Device {
  DevType devtype;
  int id = -1;

  static int get_num_devices(DevType type = DEVICE_CUDA_GPU);
  static Device get_device(int index, DevType type = DEVICE_CUDA_GPU);
  static std::vector<std::string>
  list_available_devices(DevType type = DEVICE_CUDA_GPU);

  static Status get_gpu_mem_info(int gid, UInt64 &free_mem, UInt64 &total_mem);

  /// @brief Returns the device name.
  const char *get_device_name();

private:
  // Internal helpers behind get_device(); they carry the per-process
  // device-type fixation. Not part of the public API.
  static Device get_gpu_device(int index, DevType type);
  static Device get_cpu_npu_device(int index, DevType type);
};

/// @brief Key Value Data Structure Classes
/// Used for data input and output.
/// Key is of type string and value is of type NDBuffer
/// Data memory space is managed by reference counter. Automatically released
/// when the last reference is destroyed
class NRT Dict {
public:
  Dict();
  ~Dict();

  Dict(const Dict &src);
  Dict &operator=(const Dict &rhs);

  Status put(const char *key, const NDBuffer &val);
  bool has_key(const char *key) const;
  const NDBuffer &get(const char *key) const;
  Status remove(const char *key);

  UInt64 get_count() const;
  void clear();

private:
  class DictImpl;
  DictImpl *pimpl;
};

enum PaddingOpt { PADD_BOTTOM_RIGHT = 0, PADD_CENTER = 1 };

NRT Status zero_padding(const NDBuffer &inputs, NDBuffer &outputs,
                        const Shape &target_shape,
                        PaddingOpt padd_opt = PADD_BOTTOM_RIGHT);

/// @brief Set ROI to NDBuffer Image
/// @param inputs Input image buffer
/// Can receive multiple images as input
///	The size and channel of each image must be the same, then shape should
/// be equal to [number_of_image, height, width, channel]
/// The size of each image must be same with roi_info[0] (original_height),
/// roi_info[1](original_width).
/// @param outputs Output ROI Results
/// The value of the first dimension axis of the shape is equal to the number of
/// input images, and the remaining values become the shape of [roi_height,
/// roi_width, channel].
/// @param roi_info  ROI information.
/// It must be six-dimensional and have the form [original_height,
/// original_width, x, y, roi_height, roi_width]
NRT Status set_roi(const NDBuffer &inputs, NDBuffer &outputs,
                   const NDBuffer &roi_info);

/// @brief Set mask to NDBuffer Image
/// @param inputs Input image buffer
/// Can receive multiple images as input
///	The size and channel of each image must be the same, then shape should
/// be equal to [number_of_image, height, width, channel]
/// @param outputs Output Masked Results
/// The value of the first dimension axis of the shape is equal to the number of
/// input images, and the remaining values become the shape of [mask_height,
/// mask_width, channel].
/// @param mask_info  Mask information.
/// It must be same size with the shape of input images and have the form
/// [mask_height, mask_width, 1]
NRT Status set_mask(const NDBuffer &inputs, NDBuffer &outputs,
                    const NDBuffer &mask_info);

/// @brief Set ROI and Mask to NDBuffer Image
/// @param inputs Input image buffer
/// Can receive multiple images as input
///	The size and channel of each image must be the same, then shape should
/// be equal to [number_of_image, height, width, channel]
/// The size of each image must be same with roi_info[0] (original_height),
/// roi_info[1](original_width).
/// @param outputs Output ROI and Masked Results
/// The value of the first dimension axis of the shape is equal to the number of
/// input images, and the remaining values become the shape specified by
/// target_shape.
/// @param roi_info  ROI information.
/// It must be six-dimensional and have the form [original_height,
/// original_width, x, y, roi_height, roi_width]
/// @param mask_info  Mask information.
/// It must be same size with the shape of input images and have the form
/// [mask_height, mask_width, 1]
NRT Status set_roi_mask(const NDBuffer &inputs, NDBuffer &outputs,
                        const NDBuffer &roi_info, const NDBuffer &mask_info);

/// @brief Resize NDBuffer Image
/// @param inputs Input image buffer
/// Can receive multiple images as input
///	The size and channel of each image must be the same, then shape should
/// be equal to [number_of_image, height, width, channel]
/// @param outputs Output Resize Results
/// The value of the first dimension axis of the shape is equal to the number of
/// input images, and the remaining values become the shape specified by
/// target_shape.
/// @param target_shape  Target shape value to resize. It must be
/// three-dimensional and have the form [height, width, channel]
/// @param interpol_ty Indicates the interpolation method to use for resize.
/// @param use_aa Apply the anti-aliasing prefilter on 8-bit bilinear/bicubic
/// downscales (torchvision antialias=True). Ignored otherwise.
NRT Status resize(const NDBuffer &inputs, NDBuffer &outputs,
                  const Shape &target_shape,
                  InterpolationType interpol_ty = INTER_LINEAR,
                  bool use_aa = false);

/// @brief Resize NDBuffer Image with scale_factor
/// @param inputs Input image buffer
/// Can receive multiple images as input
///	The size and channel of each image must be the same, then shape should
/// be equal to [number_of_image, height, width, channel]
/// @param outputs Resize Results
/// @param scale_factor  This value is multiplied by the height and width of the
/// input image to determine the shape of the output image.
/// @param interpol_ty Indicates the interpolation method to use for resize.
/// @param use_aa See resize(inputs, outputs, target_shape, ...).
NRT Status resize(const NDBuffer &inputs, NDBuffer &outputs, float scale_factor,
                  InterpolationType interpol_ty = INTER_LINEAR,
                  bool use_aa = false);

/// @brief Patch the original image to fit the model input value. This is only
/// used if the value of is_patch_mode () of the model object is true.
/// @param images The shape of the input must be [number_of_image, height,
/// width, channel] or [number_of_image, height, width]
/// @param target_shape Indicates patch size. Must be [patch_height,
/// patch_width, channel] or [patch_height, patch_width]
/// @param out_patches Output split into patches.
/// @param out_patch_info Output information to this variable about which
/// image's patch it came from and at what position (x, y).
NRT Status extract_patches_to_target_shape(const NDBuffer &images,
                                           const Shape &target_shape,
                                           NDBuffer &out_patches,
                                           NDBuffer &out_patch_info);

/// @brief Used to restore patches to their original image shape. This is only
/// used if the value of is_patch_mode () of the model object is true.
/// @param patches The shape of the input must be [number_of_patch, height,
/// width, channel] or [number_of_patch, height, width]
/// @param patch_info Data structure representing the image and location of a
/// patch. Use out_patch_info as a result of the extract_patches_to_target_shape
/// function.
/// @param out_image Output of results merged to the original image size.
/// @param refinement Refine result in smaller, individual predictions instead
/// of a large, encompassing prediction. default value is true.
NRT Status merge_patches_to_orginal_shape(const NDBuffer &patches,
                                          const NDBuffer &patch_info,
                                          NDBuffer &out_image,
                                          bool refinement = true);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// height width threshold.
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param bounding_rects  Outputs the bounding rect of the prediction map,
/// excluding the background area.\n The shape of bounding_rects is as follows :
/// [n, 6]\n
///	The six values in the second dimension are :\n
/// 0 : batch index(if four - dimensional batch image shape[n, height, width,
/// channel]) for the input image_buff\n 1 : Upper left x coordinate of
/// detection area rectangle\n 2 : Upper left y coordinate of detection area
/// rectangle\n 3 : Height of detection area rectangle\n 4 : Width of detection
/// area rectangle\n 5 : Class index of the detection area rectangle\n
/// @param size_thres Specifies the size threshold input. The shape must be  [3]
/// or [num_classes, 3], and the dtype of size_thres must be DTYPE_INT32.\n Each
/// of the three values of last axis is height_thres, width_thres and
/// thres_cond.\n The meaning of each value is as follows.\n height_thres :
/// Height threshold\n width_thres : Width threshold\n thres_cond\n
///    Case thres_cond == 0, \n
///    Only Blob areas with height greater than height_thres OR width greater
///    than width_thres are preserved.
///	   Case thres_cond == 1, \n
///    Only BLOB areas with height greater than height_thres AND width greater
///    than width_thres are preserved.
/// If the model has a threshold set, it can also be used as the value returned
/// by the get_size_threshold() method of the model object.\n
/// @param num_classes Represents the total number of classes represented in the
/// prediction map.
NRT Status pred_map_threshold_by_size(NDBuffer &pred_map,
                                      NDBuffer &bounding_rects,
                                      const NDBuffer &size_thres,
                                      int num_classes);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// average grayscale threshold.
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param img It is (an) original Image of the prediction to get grayscale
/// score.
/// @param bounding_rects  Outputs the bounding rect of the prediction map,
/// excluding the background area.\n The shape of bounding_rects is as follows :
/// [n, 6]\n
///	The six values in the second dimension are :\n
/// 0 : batch index(if four - dimensional batch image shape[n, height, width,
/// channel]) for the input image_buff\n 1 : Upper left x coordinate of
/// detection area rectangle\n 2 : Upper left y coordinate of detection area
/// rectangle\n 3 : Height of detection area rectangle\n 4 : Width of detection
/// area rectangle\n 5 : Class index of the detection area rectangle\n
/// @param gray_thres Specifies the average grayscale threshold input. The shape
/// must be  [2] or [num_classes, 2], and the dtype of gray_thres must be
/// DTYPE_INT32.\n Each of the two values of last axis is min_thres,
/// max_thres\n The meaning of each value is as follows.\n min_thres : Minimum
/// threshold\n max_thres : Maximum threshold\n If the model has a threshold
/// set, it can also be used as the value returned by the get_gray_threshold()
/// method of the model object.\n
/// @param num_classes Represents the total number of classes represented in the
/// prediction map.
NRT Status pred_map_threshold_by_gray(NDBuffer &pred_map, const NDBuffer &img,
                                      NDBuffer &bounding_rects,
                                      const NDBuffer &gray_thres,
                                      int num_classes);

/// @brief Filter the resulting area of the detection prediction map by the
/// height width threshold.
/// @param output_bcyxhw It is primarily a bounding boxes' map, which is the
/// result of execution of the detection model. The shape of bounding box is as
/// follows : [n, 6]\n
///	The six values in the second dimension are :\n
/// 0 : batch index(if four - dimensional batch image shape[n, height, width,
/// channel]) for the input image_buff\n 1 : Upper left x coordinate of
/// detection area rectangle\n 2 : Upper left y coordinate of detection area
/// rectangle\n 3 : Height of detection area rectangle\n 4 : Width of detection
/// area rectangle\n 5 : Class index of the detection area rectangle\n
/// @param h_ratio  It is height ratio which is 'resized_image_height /
/// original_image_height'.\n
/// @param w_ratio  It is width ratio which is 'resized_image_width /
/// original_image_width'.\n
/// @param size_thres Specifies the size threshold input. The shape must be  [1,
/// 3] or [num_classes, 3], and the dtype of size_thres must be DTYPE_INT32.\n
/// Each of the three values of last axis is height_thres, width_thres and
/// thres_cond.\n The meaning of each value is as follows.\n height_thres :
/// Height threshold\n width_thres : Width threshold\n thres_cond\n
///    Case thres_cond == 0, \n
///    Only Blob areas with height greater than height_thres OR width greater
///    than width_thres are preserved.
///	   Case thres_cond == 1, \n
///    Only BLOB areas with height greater than height_thres AND width greater
///    than width_thres are preserved.
/// If the model has a threshold set, it can also be used as the value returned
/// by the get_size_threshold() method of the model object.\n
/// @param num_classes Represents the total number of classes represented in the
/// prediction map.
NRT Status pred_box_threshold_by_size(NDBuffer &output_bcyxhw,
                                      const double h_ratio,
                                      const double w_ratio,
                                      const NDBuffer &size_thres,
                                      int num_classes);

/// @brief Apply threshold for classification probability vectors.\n
/// If the highest probability class has a lower probability than Threshold, the
/// result is returned as Unknown.
/// @param prob_map Probability vector resulting from classification prediction,
/// which has a shape of [batch_size, number_of_classes].
/// @param prob_thres Specifies the threshold value, which must be in the range
/// (0, 1).
/// @param result_classes Outputs thresholded classification results. The
/// result_classes is returned as shape of [batch_size, 1].\n
/// @param thres_mode Threshold mode. This is only used in classification model
/// now.\n If the highest probability class has a lower probability than
/// threshold, the result is returned as below. THRES_MODE_UNKNOWN(Default
/// value). The thresholded class set to -1 (unknown class). THRES_MODE_SECOND.
/// The thresholded class set to the class that has second highest probability.
NRT Status prob_map_threshold(const NDBuffer &prob_map, const float prob_thres,
                              NDBuffer &result_classes,
                              ThresholdMode thres_mode = THRES_MODE_UNKNOWN);

/// @brief Apply threshold for classification probability vectors.\n
/// This is a version that can set the probability threshold for each class.\n
/// If the highest probability class has a lower probability than Threshold, the
/// result is returned as Unknown.
/// @param prob_map Probability vector resulting from classification prediction,
/// which has a shape of [batch_size, number_of_classes].
/// @param prob_thres Specifies the threshold value for each class.\n
/// The shape and dtype should be [number_of_classes] and DTYPE_FLOAT32.\n
/// Each entry must be in the range (0, 1) float value and represents the
/// probability threshold for each class.\n If the model has a threshold set, it
/// can also be used as the value returned by the get_prob_threshold() method of
/// the model object.\n
/// @param result_classes Outputs thresholded classification results. The
/// result_classes is returned as shape of [batch_size, 1].\n
/// @param thres_mode Threshold mode. This is only used in classification model
/// now.\n If the highest probability class has a lower probability than
/// threshold, the result is returned as below. THRES_MODE_UNKNOWN(Default
/// value). The thresholded class set to -1 (unknown class). THRES_MODE_SECOND.
/// The thresholded class set to the class that has second highest probability.
NRT Status prob_map_threshold(const NDBuffer &prob_map,
                              const NDBuffer &prob_thres,
                              NDBuffer &result_classes,
                              ThresholdMode thres_mode = THRES_MODE_UNKNOWN);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// probability of pixel. If the pixel probability has a lower probability than
/// Threshold, the pred_map is returned as background(0).
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param prob_map  Probability vector resulting from segmentation prediction,
/// which has a shape of [batch_size, img_height, img_width, num_classes].
/// @param prob_thres Specifies the threshold value, which must be in the range
/// (0, 1).
NRT Status pred_map_threshold_by_pixel_prob(NDBuffer &pred_map,
                                            const NDBuffer &prob_map,
                                            const float prob_thres);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// probability of pixel. This is a version that can set the probability
/// threshold for each class.\n If the pixel probability has a lower probability
/// than Threshold, the pred_map is returned as background(0).
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param prob_map  Probability vector resulting from segmentation prediction,
/// which has a shape of [batch_size, img_height, img_width, num_classes].
/// @param prob_thres Specifies the threshold value for each class.\n
/// The shape and dtype should be [number_of_classes] and DTYPE_FLOAT32.\n
/// Each entry must be in the range (0, 1) float value and represents the
/// probability threshold for each class.\n If the model has a threshold set, it
/// can also be used as the value returned by the get_prob_threshold() method of
/// the model object.
NRT Status pred_map_threshold_by_pixel_prob(NDBuffer &pred_map,
                                            const NDBuffer &prob_map,
                                            const NDBuffer &prob_thres);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// mean of blob's probability. If the mean of blob's probability has a lower
/// probability than Threshold, the pred_map is returned as background(0).
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param prob_map  Probability vector resulting from segmentation prediction,
/// which has a shape of [batch_size, img_height, img_width, num_classes].
/// @param prob_thres Specifies the threshold value, which must be in the range
/// (0, 1).
NRT Status pred_map_threshold_by_blob_prob(NDBuffer &pred_map,
                                           NDBuffer &prob_map,
                                           const float prob_thres);

/// @brief Filter the resulting area of the segmentation prediction map by the
/// mean of blob's probability. This is a version that can set the probability
/// threshold for each class.\n If the mean of blob's probability has a lower
/// probability than Threshold, the pred_map is returned as background(0).
/// @param pred_map It is primarily a prediction map, which is the result of
/// execution of the segmentation model, or data that merges the result of the
/// prediction map of a patch into the original image size as input.
/// @param prob_map  Probability vector resulting from segmentation prediction,
/// which has a shape of [batch_size, img_height, img_width, num_classes].
/// @param prob_thres Specifies the threshold value for each class.\n
/// The shape and dtype should be [number_of_classes] and DTYPE_FLOAT32.\n
/// Each entry must be in the range (0, 1) float value and represents the
/// probability threshold for each class.\n If the model has a threshold set, it
/// can also be used as the value returned by the get_prob_threshold() method of
/// the model object.
NRT Status pred_map_threshold_by_blob_prob(NDBuffer &pred_map,
                                           NDBuffer &prob_map,
                                           const NDBuffer &prob_thres);

/// @brief The input image is output by applying a color map.\n
/// input_images must be an NDBuffer object that is a single image of a 3D shape
/// or multiple images of a 4D shape.\n In the current version, only 1 or 3
/// channel images of DTYPE_UINT8 type can be input.
NRT Status convert_to_colormap(const NDBuffer &input_images,
                               NDBuffer &output_images);

/// @brief Represents the type according to model input / output.
NRT enum ModelType : int {
  /// Default value. Represents an untyped model.
  NONE = 0,
  /// Model that performs Classification
  CLASSIFICATION = 1,
  /// Segmentation model that detects pixel area
  SEGMENTATION = 2,
  /// Object detection model to detect the box area
  DETECTION = 3,
  /// OCR model for character recognition
  OCR = 4,
  /// Anomaly Detection model (deprecated in v4.0)
  ANOMALY = 5,
  /// Rotation model
  ROTATION = 6,
  /// Anomaly Classification model
  ANOMALY_CLASSIFICATION = 7,
  /// Anomaly Segmentation model
  ANOMALY_SEGMENTATION = 8,
  /// Patched Classification model
  PATCHED_CLASSIFICATION = 9,
  /// Enhancement model
  ENHANCEMENT = 10,
  /// Oriented Object Detection model to detect the box area
  ORIENTED_OBJECT_DETECTION = 11,
  /// Foundation Text Recognition (FTR) model: zero-shot text line detection +
  /// recognition, results in Result::text_lines
  FOUNDATION_TEXT_RECOGNITION = 12,
};

NRT Status extract_patches_to_target_shape(
    const NDBuffer &images, const Shape &target_shape, NDBuffer &out_patches,
    NDBuffer &out_patch_info, ModelType model_type, float overlap_ratio);

enum PredictorFlag {
  PREDICTOR_NONE = 0,
  PREDICTOR_GRAY_VALUE = (1 << 1),
};

/// @brief Model class\n
/// This class requires a trained model file to instantiate.
class NRT Model {
public:
  /// @brief Flag indicating the model's input / output.
  typedef int ModelIOFlag;
  enum {
    /// Indicates Basic input / output of model
    MODELIO_DEFAULT = 0,
    /// Indicates image input. In the current version, all models use image
    /// input, so the value is set by default.
    MODELIO_IN_IMAGE = 1 << 0,
    /// Indicates class prediction.
    MODELIO_OUT_PRED = 1 << 16,
    /// Indicates probability output per class.
    MODELIO_OUT_PROB = 1 << 17,
    /// Indicates class activation map. Valid only for classification model.
    MODELIO_OUT_CAM = 1 << 18,
    /// Indicates anomaly score. Valid only for anomaly detection model.
    MODELIO_OUT_ANOMALY_SCORE = 1 << 19,
    /// Indicates rotation degree. Valid only for OCR model with rotation.
    MODELIO_OUT_ROTATION_DEGREE = 1 << 20,
    /// Indicates per-pixel anomaly score map output. Valid only for anomaly
    /// segmentation; off by default, request explicitly to receive it.
    MODELIO_OUT_SCOREMAP = 1 << 23,
  };
  Model();
  /// @brief Constructor
  /// @param modelpath The path of the model file.
  /// @param output_opt Specifies the value to use for input and output of the
  /// model.\n In most cases, you can use the MODELIO_DEFAULT value.\n In models
  /// such as classification and segmentation detection, MODELIO_IN_IMAGE and
  /// MODELIO_OUT_PRED flags are set automatically by default. And if necessary,
  /// use flags by oring flags as needed. example. (MODELIO_OUT_PROB |
  /// MODELIO_OUT_CAM)
  Model(const wchar_t *modelpath, ModelIOFlag output_opt = MODELIO_DEFAULT);
  Model(const wchar_t *modelpath, bool threshold_flag,
        ModelIOFlag output_opt = MODELIO_DEFAULT);
  ~Model();

  Model(const Model &src);
  Model &operator=(const Model &rhs);

  /// @brief Returns the model type value
  ModelType get_model_type();
  const ModelType get_model_type() const;

  /// @brief Returns the model trained version
  const char *get_model_version();

  Status get_status();

  /// @brief Returns the number of inputs in this model
  int get_num_inputs() const;
  /// @brief Return the shape of the input corresponding to the index argument.
  /// @param input_index The index value in the range [0, num_inputs)
  Shape get_input_shape(int input_index) const;
  /// @brief Return the shape of the input corresponding to the index argument
  /// on the 'ROT + OCR' model.
  /// @param input_index The index value in the range [0, num_inputs)
  Shape get_rotocr_input_shape(int input_index) const;
  /// @brief Return the Data Type of the input corresponding to the index
  /// argument.
  /// @param input_index The index value in the range [0, num_inputs)
  DType get_input_dtype(int input_index) const;
  const char *get_input_name(int input_index) const;

  /// @brief Returns the interpolation method used in the training
  InterpolationType get_InterpolationType(int input_index);
  InterpolationType get_InterpolationType(int input_index) const;

  /// @brief Check if the corresponding input is in patch mode.\n
  /// If the patch mode value is true, the model training is done in patch
  /// units, so it must be divided into appropriate patches before entering the
  /// model.\n
  ///     In patch mode, the original image is trained after resizing according
  ///     to the scale factor value.\n
  ///     After checking scale_factor with get_scale_factor(), you must use the
  ///     resize function that receives scale_factor as input or resize it to
  ///     the following size.\n resize_height = int(original_height *
  ///     scale_factor)\n resize_width = int(original_width * scale_factor)\n
  ///     The execution procedure is as follows and refer to the example code
  ///     for details.\n nrt::resize() // with scale_factor\n
  ///     extract_patches_to_target_shape()\n
  ///     executor.execute()\n
  ///	    merge_patches_to_orginal_shape()\n
  /// If the patch mode value is false,  the patch separation process is not
  /// necessary.\n In this case, if the original image and the model input size
  /// are different, it must be resized to the model input size through the
  /// resize method.
  bool is_patch_mode(int input_index);
  bool is_patch_mode(int input_index) const;

  /// @brief Used when the return value of is_patch_mode () is true. In this
  /// case, you should scale it according to scale_factor before separating it
  /// into patches.
  float get_scale_factor();
  float get_scale_factor() const;

  /// @brief Returns the number of outputs in this model
  int get_num_outputs() const;
  /// @brief Return the shape of the output corresponding to the index argument.
  /// @param output_index The index value in the range [0, num_outputs)
  Shape get_output_shape(int output_index) const;
  /// @brief Return the Data Type of the output corresponding to the index
  /// argument.
  /// @param output_index The index value in the range [0, num_outputs)
  DType get_output_dtype(int output_index) const;

  const char *get_output_name(int output_index) const;

  /// @brief Return the ModelIOFlag of the output corresponding to the index
  /// argument.\n
  /// @param output_index The index value in the range [0, num_outputs)
  ModelIOFlag get_output_flag(int output_index) const;

  /// @brief Returns the number of classes the model outputs.
  int get_num_classes() const;

  /// @brief Returns the name of the class corresponding to each class index.
  /// @param class_index The index value in the range [0, num_classes)
  const char *get_class_name(int class_index) const;

  /// @brief The name of the model specified at the start of training
  const char *get_model_name() const;

  /// @brief Training type specified at the start of training\n
  /// The return value is one of the following strings :\n
  /// "PC" : Indicates that it has been trained by exploring favorable models
  /// priorities for general PCs with GPUs.\n
  ///     Some models are disadvantageous in terms of inference speed in
  ///     embedded device but may be advantageous in general GPU\n This value
  ///     tells how the model search priorities were set at the start of
  ///     training and is not information about the last selected model.\n
  /// "EMB" : Indicates that it has been trained by exploring favorable models
  /// priorities for the Embedded devices such as Nvidia Jetson\n
  ///     Some models are disadvantageous in terms of inference speed in general
  ///     GPU but may be advantageous in embedded device\n This value tells how
  ///     the model search priorities were set at the start of training and is
  ///     not information about the last selected model.
  const char *get_training_type() const;

  /// @brief Inference time range of model used in training\n
  /// This value represents the search range in training and is not information
  /// about the model finally selected.
  int get_training_inference_time_level();

  /// @brief Hyperparameter search range specified at the start of training\n
  /// It has one of {-1, 1, 2, 3}\n
  /// -1 indicates sample search and the rest indicates each search level.
  int get_training_search_space_level();

  /// @brief Returns the Threshold Mode specified in the model file.\n
  /// This value is only used in Classification model now.\n
  /// You can set thresholded output to UNKNOWN class with THRES_MODE_UNKNOWN.
  /// You can set thresholded output to SECOND highest probability class with
  /// THRES_MODE_SECOND. If no Threshold Mode is set for the model,
  /// ThresholdMode.THRES_MODE_UNKNOWN is returned.\n This returned
  /// ThresholdMode is used as input value to prob_map_threshold function.
  ThresholdMode get_threshold_mode();
  ThresholdMode get_threshold_mode() const;

  /// @brief Returns the Probability Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Probability Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// prob_map_threshold function.
  NDBuffer get_prob_threshold();
  NDBuffer get_prob_threshold() const;

  /// @brief Returns the Size Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Size Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// pred_map_threshold_by_size function.
  NDBuffer get_size_threshold();
  NDBuffer get_size_threshold() const;

  /// @brief Returns the Grayscale Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Grayscale Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// pred_map_threshold_by_size function.
  NDBuffer get_gray_threshold();
  NDBuffer get_gray_threshold() const;

  /// @brief Returns the static input size of preprocessing images.\n
  /// The values refer to [static_height, static_width].
  NDBuffer get_preprocessing_input_size();
  NDBuffer get_preprocessing_input_size() const;

  /// @brief Returns the ROI information.\n
  /// The values refer to [original_height, original_width, x, y, roi_height,
  /// roi_width].
  NDBuffer get_roi_info();
  NDBuffer get_roi_info() const;

  /// @brief Returns the Mask information.\n
  /// The shape should be [mask_height, mask_width, 1].
  NDBuffer get_mask_info();
  NDBuffer get_mask_info() const;

  /// @brief Retrieves the text rule\n
  /// @return A constant reference to the current text rule can be empty
  /// (std::nullopt) to indicate no value
  const Optional<TextRule> &get_text_rule();
  const Optional<TextRule> &get_text_rule() const;

  /// @brief Sets the text rule\n
  /// @param new_text_rule An optional TextRule to set; can be empty
  /// (std::nullopt) to indicate no value
  void set_text_rule(const Optional<TextRule> &new_text_rule);
  void set_text_rule(const Optional<TextRule> &new_text_rule) const;

  bool has_io_flag(const ModelIOFlag &flag) const;

  Status destroy();

  class ModelImpl;
  ModelImpl *get_internalptr() const { return pimpl; }

private:
  ModelImpl *pimpl;
};

NRT struct Preprocess {
  struct Roi {
    int x;
    int y;
    int width;
    int height;
  };
  int target_width;
  int target_height;

  NDBuffer mask;

  Roi roi;
};

NRT struct SizeThreshold {
  enum Conjunction { OR = 0, AND = 1 };
  int min;
  int max;
  Conjunction conjunction;
};

NRT struct Threshold {
  ThresholdMode mode;
  Optional<std::vector<float>> prob_threshold;
  Optional<std::vector<SizeThreshold>> size_threshold;
  Optional<std::vector<int>> grayscale_threshold;
  Optional<double> anomaly_threshold;
};

class NRT ModelV2 {
public:
  /// @brief Flag indicating the model's input / output.
  typedef int ModelIOFlag;
  enum {
    /// Indicates Basic input / output of model
    MODELIO_DEFAULT = 0,

    /// Indicates image input. In the current version, all models use image
    /// input, so the value is set by default.
    MODELIO_IN_IMAGE = 1 << 0,

    MODELIO_IN_IMAGE_BATCH = 1 << 1,
    /// Indicates class prediction.
    MODELIO_OUT_PRED = 1 << 16,
    /// Indicates probability output per class.
    MODELIO_OUT_PROB = 1 << 17,
    /// Indicates class activation map. Valid only for classification model.
    MODELIO_OUT_CAM = 1 << 18,
    /// Indicates anomaly score. Valid only for anomaly detection model.
    MODELIO_OUT_ANOMALY_SCORE = 1 << 19,
    /// Indicates rotation degree. Valid only for OCR model with rotation.
    MODELIO_OUT_ROTATION_DEGREE = 1 << 20,
    MODELIO_IN_IMAGE_V2 = 1 << 21,
    /// Enhanced Image
    MODELIO_OUT_IMAGE = 1 << 22,
    /// Indicates per-pixel anomaly score map output. Valid only for anomaly
    /// segmentation; off by default, request explicitly to receive it.
    MODELIO_OUT_SCOREMAP = 1 << 23,
  };
  ModelV2();
  /// @brief Constructor
  /// @param modelpath The path of the model file.
  /// @param output_opt Specifies the value to use for input and output of the
  /// model.\n In most cases, you can use the MODELIO_DEFAULT value.\n In models
  /// such as classification and segmentation detection, MODELIO_IN_IMAGE and
  /// MODELIO_OUT_PRED flags are set automatically by default. And if necessary,
  /// use flags by oring flags as needed. example. (MODELIO_OUT_PROB |
  /// MODELIO_OUT_CAM)
  ModelV2(const wchar_t *modelpath, ModelIOFlag output_opt = MODELIO_DEFAULT);

  ~ModelV2();

  ModelV2(const ModelV2 &src);
  ModelV2 &operator=(const ModelV2 &rhs);

  /// @brief Returns the model type value
  ModelType get_model_type();
  const ModelType get_model_type() const;

  /// @brief Returns the model trained version
  const std::string get_model_version();
  const std::string get_model_version() const;

  Status get_status();

  /// @brief Returns the number of inputs in this model
  int get_num_inputs() const;
  /// @brief Return the shape of the input corresponding to the index argument.
  /// @param input_index The index value in the range [0, num_inputs)
  Shape get_input_shape(int input_index) const;

  DType get_input_dtype(int input_index) const;

  /// @brief Returns the number of outputs in this model
  int get_num_outputs() const;
  ModelIOFlag get_output_flag(int output_index) const;
  /// @brief Return the shape of the output corresponding to the index argument.
  /// @param output_index The index value in the range [0, num_outputs)
  Shape get_output_shape(int output_index) const;
  /// @brief Return the Data Type of the output corresponding to the index
  /// argument.
  /// @param output_index The index value in the range [0, num_outputs)
  DType get_output_dtype(int output_index) const;

  /// @brief Returns the number of classes the model outputs.
  int get_num_classes() const;

  float get_scale_factor() const;

  /// @brief Returns the name of the class corresponding to each class index.
  /// @param class_index The index value in the range [0, num_classes)
  const std::string get_class_name(int class_index) const;

  /// @brief Returns the TextRule embedded in this model, if any. Valid only
  /// for OCR models.
  const Optional<TextRule> &get_text_rule() const;

  /// @brief The name of the model specified at the start of training
  const std::string get_model_name() const;

  /// @brief roi [6] int32 (original_h, original_w, x, y, height, width)
  const NDBuffer get_roi_info() const;
  /// @brief mask [roi_h, roi_w, 1] uint8, 255 = keep
  const NDBuffer get_mask_info() const;
  ThresholdMode get_threshold_mode() const;

  const NDBuffer get_prob_threshold() const;
  const NDBuffer get_size_threshold() const;
  const NDBuffer get_gray_threshold() const;

  bool is_patch_mode() const;

  void print_info() const;

  Status destroy();

  class ModelV2Impl;
  ModelV2Impl *get_internalptr() { return pimpl; }
  const ModelV2Impl *get_internalptr() const { return pimpl; }

private:
  friend class Executor;
  ModelV2Impl *pimpl;
};

NRT Status match_with_template(NDBufferList &list, const NDBuffer &image_sizes,
                               const NDBuffer &predicted_bboxes,
                               const Model &model);

NRT Status match_with_template(NDBufferList &list,
                               std::vector<std::pair<int, int>> image_sizes,
                               const NDBuffer &predicted_bboxes,
                               const Model &model);

/// @brief Configuration class for Executor\n
/// It can be used to specify configuration values in the Executor constructor.
class NRT ExecutorConfig {
public:
  ExecutorConfig();
  ~ExecutorConfig();
  ExecutorConfig(const ExecutorConfig &src);
  ExecutorConfig &operator=(const ExecutorConfig &rhs);

  /// @brief Specifies whether to use fp16(or Half Precision). The default
  /// value is false.\n When set to true, if the device can use FP16 in the
  /// executor, the internal float operation is set to FP16 to improve the
  /// operation speed. \n However, the initialization time can be increased up
  /// to several tens of minutes and there may be some impact on the inference
  /// result. \n The execution speed increases, but the inference results may be
  /// slightly different for some inputs. \n In addition, depending on the
  /// device, the Executor initialization time may increase to several tens of
  /// minutes.
  ExecutorConfig &set_fp16flag(bool flag);
  bool get_fp16flag() const;

  ExecutorConfig &set_workspace_size(unsigned long long workspace_size);
  unsigned long long get_workspace_size() const;

  /// @brief Sets the enhancement size parameters for the executor.
  /// @note This configuration is only applicable and effective when using
  /// Enhanced models. For other model types, this setting will be ignored.
  /// \n The input is a nested array representing three sets of size pairs.
  /// Each pair must follow the ordering of [width, height].
  /// Ensure the dimensions are compatible with the specific requirements
  /// of the Enhanced model being used.
  ExecutorConfig &set_enhancement_target_image_size(const NDBuffer &new_size);

  /// @brief Returns the enhancement size parameters.
  /// @note This value is only relevant and valid for Enhanced models.
  /// The internal pairs are ordered as [width, height].
  /// @return A reference to the 3x2 array containing the enhancement
  /// dimensions.
  const NDBuffer &get_enhancement_target_image_size();
  /// @brief Returns the enhancement size parameters (const version).
  /// @note This value is only relevant and valid for Enhanced models.
  /// The internal pairs are ordered as [width, height].
  /// @return A constant reference to the 3x2 array containing the enhancement
  /// dimensions.
  const NDBuffer &get_enhancement_target_image_size() const;

  ExecutorConfig &set_overlap_ratio(float overlap_ratio);
  float get_overlap_ratio();
  float get_overlap_ratio() const;

  ExecutorConfig &set_anomaly_sensitivity(float sensitivity);
  float get_anomaly_sensitivity();
  float get_anomaly_sensitivity() const;

private:
  class ExecutorConfigImpl;
  ExecutorConfigImpl *pimpl;
};

template <typename T> class FutureImpl;
enum FutureStatus { READY, TIMEOUT, DEFERRED };
class NRT ExecuteFuture {
public:
  ExecuteFuture();
  ExecuteFuture(long long _timeout_ms, bool _is_valid);

  ~ExecuteFuture();

  ExecuteFuture(const ExecuteFuture &src);
  ExecuteFuture &operator=(const ExecuteFuture &rhs);

  FutureStatus wait() const;
  Status get() const;

private:
  friend class Executor;
  friend class Predictor;
  int64_t timeout_ms;
  bool is_valid;

  FutureImpl<Status> *pimpl;
};
/// @brief Executor class\n
/// Execution class that performs the actual I / O of the model.
class NRT Executor {
public:
  Executor();
  /// @brief Constructor
  /// @param model The model object to execute.
  /// @param device The descriptor for the device on which the Executor will
  /// run.
  /// @param batch_size The batch size to use for one execution.
  /// @param config configuration values for executor creation.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Executor(const Model &model, Device device, int batch_size = 1,
           const ExecutorConfig &config = ExecutorConfig(),
           int context_cnt = 1);
  /// @brief Constructor\n
  /// This constructor can load saved Executor that was optimized for the
  /// device.\n Only the executor using the gpu device can be saved and
  /// loaded.\n The executor file has optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// @param model The model object to execute.
  /// @param device The descriptor for the device on which the Executor will
  /// run.
  /// @param executor_path The path of the saved executor file.\n
  /// The extension of the executor file should be '.nrex'.
  /// example. "C:/path/executor_file.nrex"
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Executor(const Model &model, Device device, const wchar_t *executor_path,
           int context_cnt = 1);
  /// @brief Constructor\n
  /// This constructor can load saved Executor that was optimized for the
  /// device.\n Only the executor using the gpu device can be saved and
  /// loaded.\n The executor file has optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// @param model The model object to execute.
  /// @param device The descriptor for the device on which the Executor will
  /// run.
  /// @param executor_engine_ptr The pointer of executor_engine, you can get
  /// executor_engine_ptr from save_executor()
  /// @param len The length of engine ptr
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Executor(const Model &model, Device device,
           const unsigned char *executor_engine_ptr, const size_t &len,
           int context_cnt = 1);

  Executor(const ModelV2 &model, Device device, int batch_size = 1,
           const ExecutorConfig &config = ExecutorConfig(),
           int context_cnt = 1);
  /// @brief Constructor\n
  /// This constructor can load saved Executor that was optimized for the
  /// device.\n Only the executor using the gpu device can be saved and
  /// loaded.\n The executor file has optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// @param model The model object to execute.
  /// @param device The descriptor for the device on which the Executor will
  /// run.
  /// @param executor_path The path of the saved executor file.\n
  /// The extension of the executor file should be '.nrex'.
  /// example. "C:/path/executor_file.nrex"
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Executor(const ModelV2 &model, Device device, const wchar_t *executor_path,
           int context_cnt = 1);
  /// @brief Constructor\n
  /// This constructor can load saved Executor that was optimized for the
  /// device.\n Only the executor using the gpu device can be saved and
  /// loaded.\n The executor file has optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// @param model The model object to execute.
  /// @param device The descriptor for the device on which the Executor will
  /// run.
  /// @param executor_engine_ptr The pointer of executor_engine, you can get
  /// executor_engine_ptr from save_executor()
  /// @param len The length of engine ptr
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Executor(const ModelV2 &model, Device device,
           const unsigned char *executor_engine_ptr, const size_t &len,
           int context_cnt = 1);
  ~Executor();

  Executor(const Executor &src);
  Executor &operator=(const Executor &rhs);

  /// @brief Perform prediction through executor.\n
  /// The execute function to use when there is only one model input (when the
  /// get_num_inputs return value of the Model object is 1).
  /// @param input Input data. The DType and Shape must be the same as the
  /// values checked by get_input_shape (0) and get_input_dtype (0) in the Model
  /// object.\n If the size of the original input and the input size of the
  /// model are different, the patching or resizing must be performed according
  /// to the value of the model's is_patch_mode() method.\n Check the
  /// is_patch_mode() method documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n
  /// and you can check which output values through get_output_shape,
  /// get_output_dtype, and get_output_flag.
  Status execute(const NDBuffer &input, NDBufferList &outputs);

  /// @brief Perform prediction through executor.\n
  /// The execute function to use when there is only one model input (when the
  /// get_num_inputs return value of the Model object is 1).
  /// @param input Input data. The DType and Shape must be the same as the
  /// values checked by get_input_shape (0) and get_input_dtype (0) in the Model
  /// object.\n If the size of the original input and the input size of the
  /// model are different, the patching or resizing must be performed according
  /// to the value of the model's is_patch_mode() method.\n Check the
  /// is_patch_mode() method documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n
  /// and you can check which output values through get_output_shape,
  /// get_output_dtype, and get_output_flag.
  ExecuteFuture execute_async(const NDBuffer input, NDBufferList &outputs,
                              long long timeout_ms);

  /// @brief Perform prediction through executor.\n
  /// @param inputs Input data. The number of NDBuffers in the NDBufferList is
  /// the same as the value checked by get_num_inputs on the model object.\n The
  /// type and shape of each NDBuffer can be checked with get_input_shape and
  /// get_input_dtype.\n When operating in batch units, the first axis of the
  /// shape of the input NDBuffer indicates the batch, and the rest must be the
  /// same as the shape that can be checked with get_input_shape. If the size of
  /// the original input and the input size of the model are different, the
  /// patching or resizing must be performed according to the value of the
  /// model's is_patch_mode() method.\n Check the is_patch_mode() method
  /// documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n and you can check which output values through
  /// get_output_shape, get_output_dtype, and get_output_flag.
  Status execute(const NDBufferList &inputs, NDBufferList &outputs);

  /// @brief Perform prediction through executor.\n
  /// @param inputs Input data. The number of NDBuffers in the NDBufferList is
  /// the same as the value checked by get_num_inputs on the model object.\n The
  /// type and shape of each NDBuffer can be checked with get_input_shape and
  /// get_input_dtype.\n When operating in batch units, the first axis of the
  /// shape of the input NDBuffer indicates the batch, and the rest must be the
  /// same as the shape that can be checked with get_input_shape. If the size of
  /// the original input and the input size of the model are different, the
  /// patching or resizing must be performed according to the value of the
  /// model's is_patch_mode() method.\n Check the is_patch_mode() method
  /// documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n and you can check which output values through
  /// get_output_shape, get_output_dtype, and get_output_flag.
  ExecuteFuture execute_async(const NDBufferList input, NDBufferList &outputs,
                              long long timeout_ms);

  /// @brief Save executor which is optimized for the device.\n
  /// Only the executor using the gpu device can be saved and loaded.\n
  /// The executor file will have optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// @param executor_path The path of the executor file.\n
  /// The extension of the executor file should be '.nrex'.
  /// example. "C:/path/executor_file.nrex"
  Status save_executor(const wchar_t *executor_path);
  /// @brief Save executor which is optimized for the device.\n
  /// Only the executor using the gpu device can be saved and loaded.\n
  /// The executor file will have optimized model, device and batch_size
  /// information.\n Please load the model and device that were saved when
  /// creating the executor.
  /// This function for saving Executor in memory to save other format.
  std::vector<unsigned char> save_executor();

  void set_anomaly_score(float anomaly_score);
  void set_anomaly_score_max(float anomaly_score_max);
  std::vector<float> get_anomaly_score();
  float get_overlap_ratio();

  Status get_status();
  Status destroy();

  class ExecutorImpl;
  ExecutorImpl *get_internalptr() const { return pimpl; }
  int64_t get_async_time() const { return async_threshold_time; }
  void benchmark(int height, int width);

private:
  friend class Predictor;
  friend class PredictorV2;
  friend class Flowchart;
  ExecutorImpl *pimpl;
  int64_t async_threshold_time;
};

class Input;
class Result;
class PredictorEngine;

class NRT PredictFuture {
public:
  PredictFuture();
  PredictFuture(long long _timeout_ms, bool _is_valid);

  ~PredictFuture();

  PredictFuture(const PredictFuture &src);
  PredictFuture &operator=(const PredictFuture &rhs);

  FutureStatus wait() const;
  Result get() const;

private:
  long long timeout_ms;
  bool is_valid;
  friend class Predictor;
  friend class PredictorV2;

  FutureImpl<Result> *pimpl;
};

/// @brief Predictor class\n
/// The high-level module class that includes the nrt::Model class and the
/// nrt::Executor class.
class NRT Predictor {
public:
  Predictor();
  /// @brief Constructor
  /// @param model_path The path of the model file.
  /// @param modelio_flag Specifies the value to use for input and output of the
  /// model.\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param batch_size The batch size to use for one execution.
  /// @param fp16_flag The flag to use fp16 option on the Predictor.
  /// @param threshold_flag The flag to use the threshold on the Predictor.
  /// @param dev_type The dev_type to use the select device type on the
  /// predictor.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Predictor(const wchar_t *model_path,
            Model::ModelIOFlag modelio_flag = Model::MODELIO_DEFAULT,
            int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
            bool threshold_flag = true, DevType type = DEVICE_CPU,
            int context_cnt = 1);
  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param predictor_path The path of the saved predictor file.\n
  /// Only the predictor using the gpu device can be saved and loaded.
  /// The extension of the predictor file should be '.nrpd'.
  /// example. "C:/path/predictor_file.nrpd"
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Predictor(int device_idx, const wchar_t *predictor_path,
            bool threshold_flag = true, int context_cnt = 1);

  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param predictor_engine_ptr A PredictorEngine object containing the
  /// Predictor engine data.
  /// @param len The length of the Predictor engine data.
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  Predictor(int device_idx, const unsigned char *predictor_engine_ptr,
            const size_t &len, bool threshold_flag = true, int context_cnt = 1);
  Predictor(const Predictor &src);
  Predictor &operator=(const Predictor &rhs);
  ~Predictor();

  /// @brief Returns the name of the model specified at the start of training.
  const char *get_model_name() const;

  /// @brief Returns the model type value of the predictor.
  const ModelType get_model_type() const;

  /// @brief Returns the model trained version
  const char *get_model_version();

  /// @brief Returns the number of classes.
  int get_num_classes() const;

  /// @brief Returns the name of the class corresponding to each class index.
  /// @param class_index The index value in the range [0, num_classes)
  const char *get_class_name(int class_index) const;

  /// @brief Check if the corresponding input is in patch mode.\n
  bool is_patch_mode(int input_index = 0);

  /// @brief Used when the return value of is_patch_mode () is true. In this
  /// case, you should scale it according to scale_factor before separating it
  /// into patches.
  float get_scale_factor();

  /// @brief Returns the Threshold Mode specified in the model file.\n
  /// This value is only used in Classification model now.\n
  /// You can set thresholded output to UNKNOWN class with THRES_MODE_UNKNOWN.
  /// You can set thresholded output to SECOND highest probability class with
  /// THRES_MODE_SECOND. If no Threshold Mode is set for the model,
  /// ThresholdMode.THRES_MODE_UNKNOWN is returned.\n This returned
  /// ThresholdMode is used as input value to prob_map_threshold function.
  ThresholdMode get_threshold_mode();

  /// @brief Returns the Probability Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Probability Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// prob_map_threshold function.
  NDBuffer get_prob_threshold();

  /// @brief Returns the Size Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Size Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// pred_map_threshold_by_size function.
  NDBuffer get_size_threshold();

  /// @brief Returns the static input size of preprocessing images.\n
  /// The values refer to [static_height, static_width].
  NDBuffer get_preprocessing_input_size();

  /// @brief Returns the ROI information.\n
  /// The values refer to [original_height, original_width, x, y, roi_height,
  /// roi_width].
  NDBuffer get_roi_info();

  /// @brief Returns the Mask information.\n
  /// The shape should be [mask_height, mask_width, 1].
  NDBuffer get_mask_info();

  /// @brief Returns the device type.
  const int get_device_type() const;

  /// @brief Returns the batch size.
  const int get_batch_size() const;

  void set_predictor_flag(unsigned int flags);

  void set_anomaly_score(float anomaly_score);
  void set_anomaly_score_max(float anomaly_score_max);
  std::vector<float> get_anomaly_score();

  /// @brief Save predictor which is optimized for the device.\n
  /// Only the predictor using the gpu device can be saved and loaded.\n
  /// The predictor file will have optimized model, device and batch_size
  /// information.\n Please load the same device that were saved when creating
  /// the predictor.
  /// @param predictor_path The path of the predictor file.\n
  /// The extension of the predictor file should be '.nrpd'.
  /// example. "C:/path/predictor_file.nrpd"
  Status save_predictor(const wchar_t *predictor_path);
  /// @brief Save predictor which is optimized for the device.\n
  /// Only the predictor using the gpu device can be saved and loaded.\n
  /// The predictor file will have optimized model, device and batch_size
  /// information.\n Please load the same device that were saved when creating
  /// the predictor.
  /// This function for saving Executor in memory to save other format.
  std::vector<unsigned char> save_predictor();

  Status execute(const NDBuffer &input, NDBufferList &outputs);
  Status execute(const NDBufferList &inputs, NDBufferList &outputs);

  ExecuteFuture execute_async(const NDBuffer input, NDBufferList &outputs,
                              long long timeout_ms);
  ExecuteFuture execute_async(const NDBufferList inputs, NDBufferList &outputs,
                              long long timeout_ms);

  /// @brief Perform prediction through executor.\n
  /// @param inputs Input data. The number of NDBuffers in the NDBufferList is
  /// the same as the value checked by get_num_inputs on the model object.\n The
  /// type and shape of each NDBuffer can be checked with get_input_shape and
  /// get_input_dtype.\n When operating in batch units, the first axis of the
  /// shape of the input NDBuffer indicates the batch, and the rest must be the
  /// same as the shape that can be checked with get_input_shape. If the size of
  /// the original input and the input size of the model are different, the
  /// patching or resizing must be performed according to the value of the
  /// model's is_patch_mode() method.\n Check the is_patch_mode() method
  /// documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n and you can check which output values through
  /// get_output_shape, get_output_dtype, and get_output_flag.

  PredictFuture predict_async(const Input input, long long timeout_ms);

  /// @brief Perform prediction through predictor.\n
  /// @param input Input data. The nrt::Input contains original input data.
  /// The predictor returns nrt::Result of the original input data.
  Result predict(const Input &input);

  Status get_status();
  Status destroy();

  friend class Input;
  friend class Flowchart;

private:
  void benchmark();

  int64_t async_processing_time;
  class PredictorImpl;
  PredictorImpl *pimpl;
};

/// @brief Input class\n
/// The high-level module class that includes the multiple original input.
class NRT Input {
public:
  Input();
  /// @brief Constructor\n
  /// @param image_paths Multiple image paths. Each image path must be separated
  /// by a newline("\n").\n
  /// @param channel_sz The descriptor for the images' channel size.
  Input(const wchar_t *image_paths, int channel_sz = 3);
  /// @brief Constructor\n
  /// @param addr The memory address of the input data.\n
  /// @param shape The descriptor for the input shape.
  /// The dimension of the shape must be 3 or 4.
  /// @param dtype The descriptor for the input data type.
  Input(void *addr, Shape shape, DType dtype);
  /// @brief Constructor\n
  /// @param ndbuff The multiple original input nrt::NDBuffer.\n
  /// The dimension of the ndbuff must be 3 or 4.
  Input(const NDBuffer &ndbuff);
  ~Input();

  Input(const Input &src);
  Input &operator=(const Input &rhs);

  /// @brief Add more input data with multiple image paths. \n
  /// @param image_paths Multiple image paths. Each image path must be separated
  /// by a newline("\n").\n
  /// @param channel_sz The descriptor for the images' channel size.
  Status extend(const wchar_t *image_paths, int channel_sz = 3);
  /// @brief Add more input data with memory address. \n
  /// @param addr The memory address of the input data.\n
  /// @param shape The descriptor for the input shape.
  /// The dimension of the shape must be 3 or 4.
  /// @param dtype The descriptor for the input data type.
  Status extend(void *addr, Shape shape, DType dtype);
  /// @brief Add more input data with nrt::NDBuffer. \n
  /// @param ndbuff The multiple original input nrt::NDBuffer.\n
  /// The dimension of the ndbuff must be 3 or 4.
  Status extend(const NDBuffer &ndbuff);

  UInt64 get_count() const;

  const std::vector<NDBuffer> &get_org_input_ndbuffs() const;
  const NDBuffer &get_org_input_ndbuff(int batch_idx) const;
  const Shape &get_org_input_shape(int batch_idx) const;
  const NDBuffer get_org_input_shapes() const;
  NDBuffer get_org_input_shapes();
  const NDBuffer &get_patch_info(int batch_idx) const;

  const NDBuffer get_input_ndbuff(const Model &model) const;
  NDBuffer get_input_ndbuff(const Model &model);
  const NDBuffer get_input_ndbuff(const Predictor &predictor) const;
  NDBuffer get_input_ndbuff(const Predictor &predictor);
  const void set_overlap_ratio(const float overlap_ratio = 0.0) const;
  void set_overlap_ratio(const float overlap_ratio = 0.0);
  const float get_overlap_ratio() const;
  float get_overlap_ratio();

  void clear();

private:
  class InputImpl;
  InputImpl *pimpl;
};

/// @brief Input class\n
/// The high-level module class that includes the multiple original input.
class NRT InputV2 {
public:
  InputV2();
  /// @brief Constructor\n
  /// @param image_paths Multiple image paths. Each image path must be separated
  /// by a newline("\n").\n
  /// @param channel_sz The descriptor for the images' channel size.
  InputV2(const wchar_t *image_paths, int channel_sz = 3);
  /// @brief Constructor\n
  /// @param addr The memory address of the input data.\n
  /// @param shape The descriptor for the input shape.
  /// The dimension of the shape must be 3 or 4.
  /// @param dtype The descriptor for the input data type.
  InputV2(void *addr, Shape shape, DType dtype);
  /// @brief Constructor\n
  /// @param ndbuff The multiple original input nrt::NDBuffer.\n
  /// The dimension of the ndbuff must be 3 or 4.
  InputV2(const NDBuffer &ndbuff);
  ~InputV2();

  InputV2(const InputV2 &src);
  InputV2 &operator=(const InputV2 &rhs);

  /// @brief Add more input data with multiple image paths. \n
  /// @param image_paths Multiple image paths. Each image path must be separated
  /// by a newline("\n").\n
  /// @param channel_sz The descriptor for the images' channel size.
  Status extend(const wchar_t *image_paths, int channel_sz = 3);
  /// @brief Add more input data with memory address. \n
  /// @param addr The memory address of the input data.\n
  /// @param shape The descriptor for the input shape.
  /// The dimension of the shape must be 3 or 4.
  /// @param dtype The descriptor for the input data type.
  Status extend(void *addr, Shape shape, DType dtype);
  /// @brief Add more input data with nrt::NDBuffer. \n
  /// @param ndbuff The multiple original input nrt::NDBuffer.\n
  /// The dimension of the ndbuff must be 3 or 4.
  Status extend(const NDBuffer &ndbuff);

  UInt64 get_count() const;

  Shape get_ndbuff_shape(int i) const;

  NDBufferList get_ndbuff_list(const ModelV2 &model) const;
  NDBufferList get_ndbuff_list() const;

  void clear();

private:
  class InputV2Impl;
  InputV2Impl *pimpl;
};

class NRT PredictorV2 {
public:
  PredictorV2();
  /// @brief Constructor
  /// @param model_path The path of the model file.
  /// @param modelio_flag Specifies the value to use for input and output of the
  /// model.\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param batch_size The batch size to use for one execution.
  /// @param fp16_flag The flag to use fp16 option on the Predictor.
  /// @param threshold_flag The flag to use the threshold on the Predictor.
  /// @param dev_type The dev_type to use the select device type on the
  /// predictor.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  PredictorV2(const wchar_t *model_path,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              const NDBuffer &enh_target = NDBuffer(), int context_cnt = 1);
  /// @brief Constructor
  /// @param model_path The path of the model file.
  /// @param modelio_flag Specifies the value to use for input and output of the
  /// model.\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param batch_size The batch size to use for one execution.
  /// @param fp16_flag The flag to use fp16 option on the Predictor.
  /// @param threshold_flag The flag to use the threshold on the Predictor.
  /// @param dev_type The dev_type to use the select device type on the
  /// predictor.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  PredictorV2(std::vector<unsigned char> &&model_data,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              const NDBuffer &enh_target = NDBuffer(), int context_cnt = 1);
  /// @brief Constructor taking a populated nrt::ExecutorConfig.\n
  /// The config carries the fp16 flag, the enhancement target size and the
  /// patch overlap ratio, so every per-model build option travels in one
  /// object.
  /// @param model_path The path of the model file.
  /// @param config The build options for the Predictor.
  /// @param modelio_flag Specifies the value to use for input and output of the
  /// model.
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param batch_size The batch size to use for one execution.
  /// @param threshold_flag The flag to use the threshold on the Predictor.
  /// @param type The dev_type to use the select device type on the predictor.
  /// @param context_cnt This variable stores the current count of active
  /// contexts.
  PredictorV2(const wchar_t *model_path, const ExecutorConfig &config,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              int context_cnt = 1);
  /// @brief Constructor taking a populated nrt::ExecutorConfig.\n
  /// @param model_data The model data.
  /// @param config The build options for the Predictor.
  /// @param modelio_flag Specifies the value to use for input and output of the
  /// model.
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param batch_size The batch size to use for one execution.
  /// @param threshold_flag The flag to use the threshold on the Predictor.
  /// @param type The dev_type to use the select device type on the predictor.
  /// @param context_cnt This variable stores the current count of active
  /// contexts.
  PredictorV2(std::vector<unsigned char> &&model_data,
              const ExecutorConfig &config,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              int context_cnt = 1);
  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param predictor_path The path of the saved predictor file.\n
  /// Only the predictor using the gpu device can be saved and loaded.
  /// The extension of the predictor file should be '.nrpd'.
  /// example. "C:/path/predictor_file.nrpd"
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  PredictorV2(int device_idx, const wchar_t *predictor_path,
              bool threshold_flag = true, int context_cnt = 1);

  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Predictor
  /// will run.
  /// @param predictor_engine_ptr A PredictorEngine object containing the
  /// Predictor engine data.
  /// @param len The length of the Predictor engine data.
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  /// @param context_cnt This variable stores the current count of active
  /// contexts. A higher context count indicates that an asynchronous or
  /// multi-threaded environment is more suitable.
  PredictorV2(int device_idx, const unsigned char *predictor_engine_ptr,
              const size_t &len, bool threshold_flag = true,
              int context_cnt = 1);
  PredictorV2(const PredictorV2 &src);
  PredictorV2 &operator=(const PredictorV2 &rhs);
  ~PredictorV2();

  /// @brief Returns the name of the model specified at the start of training.
  const std::string get_model_name() const;

  /// @brief Returns the model type value of the predictor.
  const ModelType get_model_type() const;

  /// @brief Returns the model trained version
  const std::string get_model_version();

  /// @brief Returns the number of classes.
  int get_num_classes() const;

  /// @brief Returns the name of the class corresponding to each class index.
  /// @param class_index The index value in the range [0, num_classes)
  const std::string get_class_name(int class_index) const;

  /// @brief Check if the corresponding input is in patch mode.\n
  bool is_patch_mode();

  /// @brief Used when the return value of is_patch_mode () is true. In this
  /// case, you should scale it according to scale_factor before separating it
  /// into patches.
  float get_scale_factor();

  /// @brief Returns the Threshold Mode specified in the model file.\n
  /// This value is only used in Classification model now.\n
  /// You can set thresholded output to UNKNOWN class with THRES_MODE_UNKNOWN.
  /// You can set thresholded output to SECOND highest probability class with
  /// THRES_MODE_SECOND. If no Threshold Mode is set for the model,
  /// ThresholdMode.THRES_MODE_UNKNOWN is returned.\n This returned
  /// ThresholdMode is used as input value to prob_map_threshold function.
  ThresholdMode get_threshold_mode();

  /// @brief Returns the Probability Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Probability Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// prob_map_threshold function.
  NDBuffer get_prob_threshold();

  /// @brief Returns the Size Threshold specified in the model file.\n
  /// This value is set in the UI or is the default.\n
  /// If no Size Threshold is set for the model, an empty NDBuffer is
  /// returned.\n This returned NDBuffer is used as input value to
  /// pred_map_threshold_by_size function.
  NDBuffer get_size_threshold();

  /// @brief Returns the static input size of preprocessing images.\n
  /// The values refer to [static_height, static_width].
  NDBuffer get_preprocessing_input_size();

  /// @brief Returns the ROI information.\n
  /// The values refer to [original_height, original_width, x, y, roi_height,
  /// roi_width].
  NDBuffer get_roi_info();

  /// @brief Returns the Mask information.\n
  /// The shape should be [mask_height, mask_width, 1].
  NDBuffer get_mask_info();

  /// @brief Returns the device type.
  const int get_device_type() const;

  /// @brief Returns the batch size.
  const int get_batch_size() const;

  void set_predictor_flag(unsigned int flags);

  void set_anomaly_sensitivity(float sensitivity);
  void set_anomaly_sensitivity_max(float sensitivity_max);
  std::vector<float> get_anomaly_sensitivity();

  /// @brief Returns the patch overlap ratio the executor was built with.\n
  /// Returns -1.0f when the predictor has no V2 executor.
  float get_overlap_ratio() const;

  /// @brief Returns the sensitivity value stored in the model metadata.\n
  /// Unlike get_anomaly_sensitivity(), which reflects the executor's runtime
  /// anomaly score, this returns the raw ModelMetadata::sensitivity baked into
  /// the model file.\n Returns 0.0f (the metadata default) when the predictor
  /// has no loaded model.
  float get_sensitivity() const;

  /// @brief Save predictor which is optimized for the device.\n
  /// Only the predictor using the gpu device can be saved and loaded.\n
  /// The predictor file will have optimized model, device and batch_size
  /// information.\n Please load the same device that were saved when creating
  /// the predictor.
  /// @param predictor_path The path of the predictor file.\n
  /// The extension of the predictor file should be '.nrpd'.
  /// example. "C:/path/predictor_file.nrpd"
  Status save_predictor(const wchar_t *predictor_path);
  /// @brief Save predictor which is optimized for the device.\n
  /// Only the predictor using the gpu device can be saved and loaded.\n
  /// The predictor file will have optimized model, device and batch_size
  /// information.\n Please load the same device that were saved when creating
  /// the predictor.
  /// This function for saving Executor in memory to save other format.
  std::vector<unsigned char> save_predictor();

  Status execute(const NDBuffer &input, NDBufferList &outputs);
  Status execute(const NDBufferList &inputs, NDBufferList &outputs);

  ExecuteFuture execute_async(const NDBuffer input, NDBufferList &outputs,
                              long long timeout_ms);
  ExecuteFuture execute_async(const NDBufferList inputs, NDBufferList &outputs,
                              long long timeout_ms);

  /// @brief Perform prediction through executor.\n
  /// @param inputs Input data. The number of NDBuffers in the NDBufferList is
  /// the same as the value checked by get_num_inputs on the model object.\n The
  /// type and shape of each NDBuffer can be checked with get_input_shape and
  /// get_input_dtype.\n When operating in batch units, the first axis of the
  /// shape of the input NDBuffer indicates the batch, and the rest must be the
  /// same as the shape that can be checked with get_input_shape. If the size of
  /// the original input and the input size of the model are different, the
  /// patching or resizing must be performed according to the value of the
  /// model's is_patch_mode() method.\n Check the is_patch_mode() method
  /// documentation for details.
  /// @param outputs Execution result output. If there are multiple output
  /// values, the order in NDBufferList is the same as the order found in the
  /// model object,\n and you can check which output values through
  /// get_output_shape, get_output_dtype, and get_output_flag.

  PredictFuture predict_async(const InputV2 input, long long timeout_ms);

  /// @brief Perform prediction through predictor.\n
  /// @param input Input data. The nrt::Input contains original input data.
  /// The predictor returns nrt::Result of the original input data.
  Result predict(const InputV2 &input);

  Status get_status();
  Status destroy();

  friend class InputV2;
  friend class Flowchart;

private:
  void benchmark();

  int64_t async_processing_time;
  class PredictorV2Impl;
  PredictorV2Impl *pimpl;
};

class PackedInfo;

class NRT ConverterV2 {
public:
  class Impl;
  class NRT Info {
  public:
    enum class Shape {
      None = 0,
      Original = 1,
      Box = 2,
      FittedBox = 3,
    };
    enum class Type {
      None = 0,
      Crop = 1,
      Mask = 2,
      Rotate = 3,
      Root = 4,
    };

  private:
    Type type;
    Shape shape;
    int width;
    int height;
    int padding;
    int degree;
    bool actual;
    bool inverted;
    bool mask_to_single_image;
    bool include_unlabeled;

    Info(Type _crop_type, Shape _crop_shape)
        : type(_crop_type), shape(_crop_shape), mask_to_single_image(false),
          include_unlabeled(false), actual(false), inverted(false), width(-1),
          height(-1), padding(-1), degree(0) {};

    Info(Type _crop_type, Shape _crop_shape, bool _mask_to_single_image,
         bool _include_unlabeled, bool _actual, bool _inverted, int _width,
         int _height, int _padding, int _degree)
        : type(_crop_type), shape(_crop_shape),
          mask_to_single_image(_mask_to_single_image),
          include_unlabeled(_include_unlabeled), actual(_actual),
          inverted(_inverted), width(_width), height(_height),
          padding(_padding), degree(_degree) {};

  public:
    Info() : Info(Type::None, Shape::None) {};
    Info(const Info &info)
        : type(info.type), shape(info.shape),
          mask_to_single_image(info.mask_to_single_image),
          include_unlabeled(info.include_unlabeled), actual(info.actual),
          inverted(info.inverted), width(info.width), height(info.height),
          padding(info.padding), degree(info.degree) {};
    static inline Info none() { return Info(Type::None, Shape::None); }
    static inline Info crop_equal(Shape shape, int width, int height,
                                  int degree) {
      Info info(Type::Crop, shape);
      info.width = width;
      info.height = height;
      info.degree = degree;
      return info;
    }
    static inline Info crop_actual(Shape shape, int padding, int degree) {
      Info info(Type::Crop, shape);
      info.actual = true;
      info.padding = padding;
      info.degree = degree;
      return info;
    }
    static inline Info mask(Shape shape, bool _mask_to_single_image,
                            bool _include_unlabeled) {
      Info info(Type::Mask, shape);
      info.inverted = false;
      info.mask_to_single_image = _mask_to_single_image;
      info.include_unlabeled = _include_unlabeled;
      return info;
    }
    static inline Info inverted_mask(Shape shape, bool _mask_to_single_image,
                                     bool _include_unlabeled) {
      Info info(Type::Mask, shape);
      info.inverted = true;
      info.mask_to_single_image = _mask_to_single_image;
      info.include_unlabeled = _include_unlabeled && _mask_to_single_image;
      return info;
    }
    static inline Info rotate() { return Info(Type::Rotate, Shape::None); }
    static inline Info root() { return Info(Type::Root, Shape::None); }
    inline bool is_inverted() const { return type != Type::Mask || inverted; }
    inline bool is_actual_crop() const { return type == Type::Crop && actual; }
    inline bool should_convert_to_single_image() const {
      return type == Type::Mask && mask_to_single_image;
    }
    inline bool should_pass_unlabeled_image() const {
      return type != Type::Mask || (include_unlabeled && mask_to_single_image);
    }

    inline Shape get_shape() const { return shape; }
    inline Type get_type() const { return type; }
    inline std::pair<int, int> get_resolution() const {
      return std::make_pair(width, height);
    }
    inline int get_padding() const { return padding >= 0 ? padding : 0; }
    inline int get_degree() const { return degree; }

    friend PackedInfo;
  };

  ConverterV2();
  ConverterV2(const Info &info);
  ConverterV2(const ConverterV2 &);
  ConverterV2(ConverterV2 &&) noexcept;
  InputV2 convert(const InputV2 &input, const Result &result,
                  const std::set<int> &obj_idx) const;
  void destroy();

  const Info &get_info() const;
  ~ConverterV2() { destroy(); };

private:
  Impl *pimpl;
};
class FlowchartResult;

class NRT FlowchartV2 {
public:
  class Impl;
  class NRT Visitor {
  protected:
    Impl &graph;
    std::vector<bool> visit_flag;

    virtual void apply_model(int node_idx, PredictorV2 &model) = 0;
    virtual void apply_class(int node_idx, int class_idx) = 0;
    virtual void apply_convert(int node_idx, const ConverterV2 &converter) = 0;

    virtual bool check_stop_condition() const = 0;

    virtual void collect_model(int cur_idx, PredictorV2 &model) {}
    virtual void collect_class(int cur_idx, int class_idx) {}
    virtual void collect_convert(int cur_idx, const ConverterV2 &converter) {}

  private:
    bool dirty;
    void visit(int cur_idx);

  public:
    Visitor(FlowchartV2 &fc) : graph(*fc.pimpl), dirty(false) {};
    virtual ~Visitor() {}
    int get_correct_idx_from_node_idx(int node_idx);
    void run();
    bool is_dirty() const { return dirty; }
  };
  class NRT Info {
  public:
    Info();
    Info(const Info &fc);
    Info(const std::vector<unsigned char> &data);
    Info(const wchar_t *flowchart_path);
    Info(Info &&fc) noexcept;

    void destroy();
    ~Info() { destroy(); }
    std::vector<unsigned char> save();
    void save(const wchar_t *flowchart_path);
    bool verify();

    void set_root(int root_idx);
    void add_model(const ModelV2 &model);
    void add_model(std::vector<unsigned char> &&model_byte);
    /// @brief Adds a node reusing an already added model.\n
    /// The duplicated node shares one executor with the source node, so it
    /// also shares every per-model option set on that model index.
    /// @param model_idx The index of the model to reuse, in add_model() order.
    void duplicate_model(int model_idx);
    /// @brief Sets the patch overlap ratio of one model node.\n
    /// Only meaningful for PATCHED_CLASSIFICATION models.\n
    /// Allowed values are 0.5, 0.25, 0.125 and 0. A negative value keeps the
    /// ratio baked into the model metadata.\n
    /// Nodes made with duplicate_model() share the ratio of their source.
    /// @param model_idx The index of the model node, in add_model() order.
    /// @param overlap_ratio The overlap ratio to build the model node with.
    void set_model_overlap_ratio(int model_idx, float overlap_ratio);
    void add_converter(const ConverterV2::Info &converter);
    void add_class(int class_idx, const std::string &name);
    void add_edge(int from, int to);

    class Impl;

  private:
    Impl *pimpl;

    friend FlowchartV2;
  };

  FlowchartV2();
  FlowchartV2(const wchar_t *flowchart_path,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              const NDBuffer &enh_target = NDBuffer(), int context_cnt = 1);
  FlowchartV2(Info &&info,
              ModelV2::ModelIOFlag modelio_flag = ModelV2::MODELIO_DEFAULT,
              int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
              bool threshold_flag = true, DevType type = DEVICE_CPU,
              const NDBuffer &enh_target = NDBuffer(), int context_cnt = 1);
  FlowchartV2(const std::vector<unsigned char> &engine_data, int device_idx = 0,
              bool threshold_flag = false, int context_cnt = 1);
  FlowchartV2(int device_idx, const wchar_t *engine_path,
              bool threshold_flag = false, int context_cnt = 1);
  FlowchartV2(const FlowchartV2 &fc);
  FlowchartV2(FlowchartV2 &&fc) noexcept;

  FlowchartV2 &operator=(const FlowchartV2 &rhs);

  void destroy();
  ~FlowchartV2() { destroy(); }

  FlowchartResult predict(InputV2 &input);
  void print();

  const PredictorV2 &get_model(int model_idx);
  int get_model_count();
  Status get_status() const;

  std::vector<unsigned char> save();
  Status save(const wchar_t *flowchart_path);

private:
  Impl *pimpl;
};

/// @brief Class class
/// The one of the nrt::Result element for the high-level module.
/// This class indicates the class of the image from the classification model.
class NRT Class {
public:
  Class();
  /// @brief Constructor\n
  /// @param class_idx The class index from the model.
  Class(int class_idx);
  ~Class();

  Class(const Class &src);
  Class &operator=(const Class &rhs);

  /// The index value of the class from the model.
  int idx;

  /// @brief Check the Class has the child result. (for nrt::Result from
  /// nrt::Flowchart)
  bool has_child() const;
  /// @brief Get the child result of the Class. (for nrt::Result from
  /// nrt::Flowchart)
  const Result &get_child_result() const;

  void set_child_result(const Result &result);

private:
  class ClassImpl;
  ClassImpl *pimpl;
};

/// @brief The class to hold multiple class index.\n
/// The one of the nrt::Result element for the high-level module.
class NRT ClassList {
public:
  ClassList();
  ~ClassList();

  ClassList(const ClassList &src);
  ClassList &operator=(const ClassList &rhs);

  UInt64 get_count() const;
  void append(const Class &cla);

  const Class &get(int batch_idx = 0) const;
  Class &get(int batch_idx = 0);

  bool empty() const;

  void reserve(int size);
  void resize(int size);
  void clear();

  void set_child_result(int batch_idx, const Result &result) const;

  friend class Result;
  friend class Predictor;

private:
  class ClassListImpl;
  ClassListImpl *pimpl;
};

/// @brief Class to hold multiple probability.\n
/// The one of the nrt::Result element for the high-level module.
/// It has each classes probability on the each batch index.
class NRT ProbsList {
public:
  ProbsList();
  ~ProbsList();

  ProbsList(const ProbsList &src);
  ProbsList &operator=(const ProbsList &rhs);

  UInt64 get_count() const;
  void append(const std::vector<float> probs);

  const std::vector<float> get(int batch_idx) const;
  std::vector<float> get(int batch_idx);
  const float get(int batch_idx, int class_idx) const;
  float get(int batch_idx, int class_idx);

  bool empty() const;

  void reserve(int size);
  void resize(int size);
  void clear();

  friend class Result;
  friend class Predictor;

private:
  class ProbsListImpl;
  ProbsListImpl *pimpl;
};

/// @brief Indicates the class activation map.\n
/// The one of the nrt::Result element for the high-level module.
/// It can be easily converted opencv Mat type.
/// On C++/C#, using get_height(), get_width() and using get_data_ptr().
/// On Python, using to_numpy() and reshape().
class NRT CAM {
public:
  CAM();
  ~CAM();

  CAM(const CAM &src);
  CAM &operator=(const CAM &rhs);

  int get_height() const;
  int get_width() const;
  void *get_data_ptr() const;
  UInt64 get_byte_size() const;

  void cam_to_numpy(unsigned char **vec, int *n);

  friend class CAMList;
  friend class Predictor;

private:
  class CAMImpl;
  CAMImpl *pimpl;
};

/// @brief Class to hold multiple CAM.\n
/// The one of the nrt::Result element for the high-level module.
class NRT CAMList {
public:
  CAMList();
  CAMList(const NDBuffer &cam_buff, const NDBuffer &org_shapes = NDBuffer());
  ~CAMList();

  CAMList(const CAMList &src);
  CAMList &operator=(const CAMList &rhs);

  UInt64 get_count() const;
  void append(const CAM &cam);
  void append(const int rows, const int cols, const void *data);

  const CAM &get(int batch_idx = 0) const;
  CAM &get(int batch_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

private:
  class CAMListImpl;
  CAMListImpl *pimpl;
};

/// @brief Used to restore patches CAM to their original image shape. This is
/// only used if the value of is_patch_mode () of the ModelType is Patched
/// Classification.
/// @param patches_feature The shape of the features must be [number_of_patch,
/// last_conv_feature_h, last_conv_feature_h, channel]
/// @param output_pred The shape of the input must be [number_of_patch]
/// @param patch_info Data structure representing the image and location of a
/// patch. Use out_patch_info as a result of the extract_patches_to_target_shape
/// function. This function requires non-overlapping input; otherwise, an
/// assertion error will occur.
/// @param cam_list List of CAM of results merged to the original image size.
Status NRT merge_patched_cam_to_original_shape(const NDBuffer &patches_feature,
                                               const NDBuffer &output_pred,
                                               const NDBuffer &patch_info,
                                               NDBufferList &cam_list);

/// @brief This function is utilized exclusively when ModelType returns Patched
/// Classification. It generates bounding boxes from patch results, ensuring
/// that only classified boxes are created, excluding the Background class.
/// @param output_pred The shape of the features must be [number_of_patch]
/// @param patch_info The shape of the input must be [number_of_patch, 10]
/// @param patch_info Data structure representing the image and location of a
/// patch. Use out_patch_info as a result of the extract_patches_to_target_shape
/// function. This function requires non-overlapping input; otherwise, an
/// assertion error will occur.
/// @param cam_list List of CAM of results merged to the original image size.
Status NRT merge_patched_res_to_bboxes(const NDBuffer &output_pred,
                                       const NDBuffer &patch_info,
                                       NDBuffer &bbox_res);

/// @brief Indicates the point.\n
/// The one of the nrt::Result element for the high-level module.
struct NRT Point {
  Point() {
    x = -1;
    y = -1;
  }
  Point(int _x, int _y) {
    x = _x;
    y = _y;
  }

  int x;
  int y;
};

/// @brief Class to hold multiple Point.\n
/// The one of the nrt::Result element for the high-level module.
class NRT Points {
public:
  Points();
  ~Points();

  Points(const Points &src);
  Points &operator=(const Points &rhs);

  UInt64 get_count() const;
  void append(const Point &point);

  const Point &get(int point_idx = 0) const;
  Point &get(int point_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  friend class PointsList;
  friend class Blob;

private:
  class PointsImpl;
  PointsImpl *pimpl;
};

/// @brief Class to hold multiple Points.\n
/// The one of the nrt::Result element for the high-level module.
class NRT PointsList {
public:
  PointsList();
  ~PointsList();

  PointsList(const PointsList &src);
  PointsList &operator=(const PointsList &rhs);

  UInt64 get_count() const;
  void append(const Points &points);

  const Points &get(int points_idx = 0) const;
  Points &get(int points_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  friend class Blob;

private:
  class PointsListImpl;
  PointsListImpl *pimpl;
};

/// @brief Indicates the rectangle.\n
/// The one of the nrt::Result element for the high-level module.
struct NRT Rect {
  Rect() {
    x = -1;
    y = -1;
    width = -1;
    height = -1;
  }
  Rect(int _x, int _y, int _width, int _height) {
    x = _x;
    y = _y;
    width = _width;
    height = _height;
  }

  int x;
  int y;
  int width;
  int height;
};

/// @brief Indicates the Blob.\n
/// The one of the nrt::Result element for the high-level module.
class NRT Blob {
public:
  Blob();
  ~Blob();

  Blob(const Blob &src);
  Blob(std::vector<nrt::Point> &contour,
       std::vector<std::vector<nrt::Point>> &holes, nrt::Rect &rect,
       float mean_prob, int class_idx);
  Blob &operator=(const Blob &rhs);

  int batch_idx;
  int class_idx;
  /// The straight bounding rectangle of the Blob.
  Rect rect;
  /// The area of the Blob.
  UInt64 area = -1;
  /// The average probability value of the Blob.
  float prob = -1;
  ///  The average grayscale value of the Blob.
  float gray = -1;

  /// Get the Points that indicate the main contour of the Blob.
  Points get_contour();
  Points get_contour() const;
  /// Get the PointsList that indicate the holes of the Blob.
  PointsList get_holes();

  /// Get the vertical central points.
  Points get_vertical_central_points();
  /// Get the skeleton points.
  Points get_skeleton_points();

  /// @brief Check the Blob has the child result. (for nrt::Result from
  /// nrt::Flowchart)
  bool has_child() const;
  /// @brief Get the child result of the Blob. (for nrt::Result from
  /// nrt::Flowchart)
  const Result &get_child_result() const;

  void set_child_result(const Result &result) const;

  friend class Predictor;
  friend class PredictorV2;
  friend class OIConverter;
  friend class Result;

private:
  class BlobImpl;
  BlobImpl *pimpl;
};

/// @brief Class to hold multiple Blob.\n
/// The one of the nrt::Result element for the high-level module.
class NRT BlobList {
public:
  BlobList();
  ~BlobList();

  BlobList(const BlobList &src);
  BlobList &operator=(const BlobList &rhs);

  UInt64 get_count() const;
  void append(const Blob &blob);

  const Blob &get(int blob_idx = 0) const;
  Blob &get(int blob_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  void set_child_result(int blob_idx, const Result &result) const;

private:
  class BlobListImpl;
  BlobListImpl *pimpl;
};

/// @brief Indicates the bounding box from the output of object detection and
/// OCR.\n The one of the nrt::Result element for the high-level module.
class NRT Bbox {
public:
  Bbox();
  Bbox(int batch_idx, int class_idx, int x, int y, int w, int h,
       float prob = 0);
  Bbox(int batch_idx, int class_idx, nrt::Rect rect, float prob = 0);
  ~Bbox();

  Bbox(const Bbox &src);
  Bbox &operator=(const Bbox &rhs);

  int batch_idx;
  int class_idx;
  nrt::Rect rect;
  float prob;

  bool has_child() const;
  const Result &get_child_result() const;

  void set_child_result(const Result &result) const;

private:
  class BboxImpl;
  BboxImpl *pimpl;
};

/// @brief Class to hold multiple Bbox.\n
/// The one of the nrt::Result element for the high-level module.
class NRT BboxList {
public:
  BboxList();
  ~BboxList();

  BboxList(const BboxList &src);
  BboxList &operator=(const BboxList &rhs);

  UInt64 get_count() const;
  void append(const Bbox &bbox);

  const Bbox &get(int bbox_idx = 0) const;
  Bbox &get(int bbox_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  void set_child_result(int bbox_idx, const Result &result) const;
  friend class Predictor;

private:
  class BboxListImpl;
  BboxListImpl *pimpl;
};

/// @brief Class that indicates the angle.\n
/// The one of the nrt::Result element for the high-level module.
class NRT Angle {
public:
  Angle();
  Angle(float degree);
  ~Angle();

  Angle(const Angle &src);
  Angle &operator=(const Angle &rhs);

  float degree;

  bool has_child() const;
  const Result &get_child_result() const;

  void set_child_result(const Result &result) const;

private:
  class AngleImpl;
  AngleImpl *pimpl;
};

/// @brief Class to hold multiple angles.\n
/// The one of the nrt::Result element for the high-level module.
class NRT AngleList {
public:
  AngleList();
  ~AngleList();

  AngleList(const AngleList &src);
  AngleList &operator=(const AngleList &rhs);

  UInt64 get_count() const;
  void append(const Angle angle);

  const Angle get(int batch_idx = 0) const;
  Angle get(int batch_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  void set_child_result(int batch_idx, const Result &result) const;

private:
  class AngleListImpl;
  AngleListImpl *pimpl;
};

/// @brief Image that indicates the next output image.\n
/// The one of the nrt::Result element for the high-level module.
/// It only used with Flowchart.
class NRT Image {
public:
  Image();
  Image(int batch_idx, int child_node_idx, NDBuffer img = NDBuffer());
  ~Image();

  Image(const Image &src);
  Image &operator=(const Image &rhs);

  int batch_idx;
  int child_node_idx;
  NDBuffer img;

  bool has_child() const;
  const NDBuffer &get_image() const;
  void set_child_result(const Result &result) const;
  const Result &get_child_result() const;

private:
  class ImageImpl;
  ImageImpl *pimpl;
};

/// @brief Class to hold multiple images.\n
/// The one of the nrt::Result element for the high-level module.
class NRT ImageList {
public:
  ImageList();
  ~ImageList();

  ImageList(const ImageList &src);
  ImageList &operator=(const ImageList &rhs);

  UInt64 get_count() const;
  void append(const Image &image) const;

  const Image &get(int idx = 0) const;
  Image &get(int idx = 0);

  const ImageList get_batch(int batch_idx = 0) const;
  ImageList get_batch(int batch_idx = 0);

  bool empty() const;

  void resize(int size);
  void clear();

  void set_child_result(int batch_idx, int child_node_idx,
                        const Result &result) const;

private:
  class ImageListImpl;
  ImageListImpl *pimpl;
};

/// @brief Indicates the bounding box from the output of object detection and
/// OCR.\n The one of the nrt::Result element for the high-level module.
class NRT TextBbox {
public:
  TextBbox();
  TextBbox(int batch_idx, int class_idx, int order_idx, bool condition_check,
           char res_char, int batch_result_idx, int x, int y, int w, int h);
  TextBbox(int batch_idx, int class_idx, int order_idx, bool condition_check,
           char res_char, int batch_result_idx, nrt::Rect rect);
  ~TextBbox();

  TextBbox(const TextBbox &src);
  TextBbox &operator=(const TextBbox &rhs);

  int batch_idx;
  int class_idx;
  int order_idx;
  bool condition_check;
  char res_char;
  int batch_result_idx;
  nrt::Rect rect;
};
/// @brief Text to hold multiple TextBbox.\n
/// The one of the nrt::Result element for the high-level module.
class NRT Text {
public:
  Text();
  ~Text();

  Text(const Text &src);
  Text &operator=(const Text &rhs);

  UInt64 get_count() const;
  const TextBbox &get_text_bbox(int idx) const;
  std::string get_string() const;

  int batch_idx;

  void set_result(const std::vector<TextBbox> &bboxes) const;

private:
  class TextImpl;
  TextImpl *pimpl;
};

/// @brief TextList to hold multiple Text.\n
/// The one of the nrt::Result element for the high-level module.
class NRT TextList {
public:
  TextList();
  ~TextList();

  TextList(const TextList &src);
  TextList &operator=(const TextList &rhs);

  const Text &get_text(int idx) const;
  const TextList get_text_from_batch(int batch_idx) const;
  UInt64 get_count() const;
  void append(const Text &ocr_text_res) const;

  bool empty() const;

  void clear() const;

private:
  class TextListImpl;
  TextListImpl *pimpl;
};

/// @brief One recognized character of a text line (FTR).\n
/// The one of the nrt::Result element for the high-level module.
class NRT TextChar {
public:
  TextChar();
  TextChar(const std::string &text, const Rect &rect, float score);

  /// The character, UTF-8 encoded.
  std::string text;
  /// The character box in original-image pixels.
  Rect rect;
  /// Recognition probability of the character (0 ~ 1).
  float score;
};

/// @brief One recognized text line (FTR).\n
/// The one of the nrt::Result element for the high-level module.
class NRT TextLine {
public:
  TextLine();

  int batch_idx;
  /// The line text (its characters joined), UTF-8 encoded.
  std::string text;
  /// The union of the character boxes in original-image pixels.
  Rect rect;
  /// Recognition probability of the line: mean of the character scores.
  float score;
  /// Text line detection score (0 ~ 1).
  float det_score;
  /// The characters in reading order.
  std::vector<TextChar> chars;
};

/// @brief Class to hold multiple TextLine in reading order.\n
/// The one of the nrt::Result element for the high-level module.
class NRT TextLineList {
public:
  TextLineList();
  ~TextLineList();

  TextLineList(const TextLineList &src);
  TextLineList &operator=(const TextLineList &rhs);

  UInt64 get_count() const;
  void append(const TextLine &line);

  const TextLine &get(int idx = 0) const;
  TextLine &get(int idx = 0);

  /// Lines of one batch index, in reading order.
  TextLineList get_batch(int batch_idx) const;

  bool empty() const;
  void clear();

private:
  class TextLineListImpl;
  TextLineListImpl *pimpl;
};

/// @brief Result Class\n
/// The one of the nrt::Result element for the high-level module.
class NRT Result {
public:
  Result();
  /// @brief Constructor\n
  /// @param init_status The initial status of the Result.
  Result(const Status &init_status);
  ~Result();

  Result(const Result &src);
  Result &operator=(const Result &rhs);

  Status get_status() const;
  void clear();

  Result get_batch_result(int batch_idx, int child_node_idx);

  /// The model type of the model which made the Result.
  ModelType model_type;

  /// The list of the nrt::Class. (Classification, Anomaly Classification,
  /// Anomaly Segmentation)
  ClassList classes;
  /// The list of the float value.
  /// [[batch0_class0, batch0_class1..], [batch1_class0, batch1_class1..], ..]
  /// (Classification)
  /// [[bbox0_class0, bbox0_class1..], [bbox1_class0, bbox1_class1..], ..]
  /// (Object Detection, OCR)
  /// [[batch0_anomalyscore], [batch1_anomalyscore], ..] (Anomaly
  /// Classification)
  ProbsList probs;
  /// The list of the nrt::Cam. (Classification, Anomaly Classification)
  CAMList cams;
  /// The list of the nrt::Blob. (Segmentation, Anomaly Segmentation)
  BlobList blobs;
  /// The list of the nrt::Bbox. (Object Detection, OCR)
  BboxList bboxes;
  /// The list of the nrt::Angle. (OCR with Rotation, Rotation)
  AngleList angles;
  /// The list of the nrt::Image. (Using mask_to_single_image, Segmentation,
  /// Anomaly Segmentation, Object Detection, Enhancement)
  ImageList images;
  /// The list of the nrt::Text. (Using text rule with OCR)
  TextList texts;
  /// The list of the nrt::TextLine. (FTR)
  TextLineList text_lines;

  friend class Predictor;
  friend class PredictorV2;

private:
  class ResultImpl;
  ResultImpl *pimpl;

  void set_status(Status status);
};

class NRT FlowchartResult {
public:
  struct Node {
    int32_t model_idx;
    int32_t result_idx;
    int32_t batch_size;
    bool operator<(const Node &rhs) const {
      return this->model_idx != rhs.model_idx
                 ? this->model_idx < rhs.model_idx
                 : this->result_idx < rhs.result_idx;
    }
    bool operator==(const Node &rhs) const {
      return this->model_idx == rhs.model_idx &&
             this->result_idx == rhs.result_idx;
    }
    bool operator!=(const Node &rhs) const { return !this->operator==(rhs); }
  };

  class NRT Visitor {
  public:
    Visitor(FlowchartResult &_graph) : dirty(false), graph(_graph) {}
    virtual ~Visitor() {}
    void run(Node root) {
      if (!dirty) {
        dirty = true;
        for (int i = 0; i < root.batch_size; i++) {
          start(i);
          visit(root, i, 0);
        }
      }
    }

  protected:
    virtual void classification(const Result &res, int model_idx,
                                int object_idx) {};
    virtual void patched_classification(const Result &res, int model_idx,
                                        int object_idx) {};
    virtual void segmentation(const Result &res, int model_idx,
                              int object_idx) {};
    virtual void detection(const Result &res, int model_idx, int object_idx) {};
    virtual void oriented_detection(const Result &res, int model_idx,
                                    int object_idx) {};
    virtual void rotation(const Result &res, int model_idx, int object_idx) {};
    virtual void enhancement(const Result &res, int model_idx, int object_idx) {
    };
    virtual void single_image(int batch_idx, int class_idx) {}

    virtual void start(int batch_idx) {};
    virtual void apply() {};
    virtual void collect() {};
    FlowchartResult &graph;

  private:
    bool dirty;
    void visit(Node cur_node, int parent_batch_idx, int parent_class_idx);
    static int get_object_count(const Result &result);
  };

  FlowchartResult(int model_size)
      : root({0, 0}), results(model_size, std::vector<Result>()), graph(),
        image_graph(), status(Status::STATUS_ERROR_UNKNOWN) {}
  FlowchartResult(const FlowchartResult &fc_r)
      : root(fc_r.root), results(fc_r.results), graph(fc_r.graph),
        image_graph(fc_r.image_graph), status(fc_r.status) {}
  const std::vector<Result> &get_result_by_model_idx(int model_idx) const;
  const Result &get_result(const Node &node) const {
    return get_result_by_model_idx(node.model_idx)[node.result_idx];
  }
  const std::multimap<std::pair<Node, int>, std::tuple<Node, int>> &
  get_graph() const {
    return graph;
  }
  const std::multimap<std::pair<Node, int>, std::tuple<Node, int, int>> &
  get_image_graph() const {
    return image_graph;
  }
  const Node &get_root() const { return root; }
  void set_status(Status _status) { status = _status; }
  Status get_status() const { return status; }

  void set_root(Node root_node) { root = root_node; }
  Node set_result(Result result, int model_idx) {
    if (model_idx >= 0 && model_idx < results.size()) {
      results[model_idx].push_back(result);
      return {model_idx, int(results[model_idx].size()) - 1};
    }
    return {model_idx, -1};
  }
  void set_edge(Node from, Node to, int object_idx, int target_batch_idx) {
    int model_size = results.size();
    if (from.model_idx < model_size && to.model_idx < model_size)
      graph.insert({{from, object_idx}, {to, target_batch_idx}});
  }

  void set_image_edge(Node from, Node to, int object_idx, int target_batch_idx,
                      int class_idx) {
    int model_size = results.size();
    if (from.model_idx < model_size && to.model_idx < model_size)
      image_graph.insert(
          {{from, object_idx}, {to, target_batch_idx, class_idx}});
  }

  void run(Visitor &visitor) { visitor.run(root); }

private:
  Status status;
  Node root;
  std::vector<std::vector<Result>> results;
  std::multimap<std::pair<Node, int>, std::tuple<Node, int>> graph;
  std::multimap<std::pair<Node, int>, std::tuple<Node, int, int>> image_graph;
};

/// @brief Indicates the shape of the converter
enum OIConvertShape {
  /// Use the exact same shape as it was labeled
  ORIGINAL = 0,
  /// Create labels into boxes
  BOX = 1,
  /// Create labels into boxes that tightly fit the object (boxes may be
  /// rotated)
  FITTED_BOX = 2,
};

/// @brief Indicates the type of the converter.
enum OIConvertType {
  /// Assign a crop size to convert labels of different sizes into equal sized
  /// images.
  CROP_EQUAL = 0,
  /// Crop labels in their actual size or add padding around and convert to
  /// images.
  CROP_ACTUAL = 1,
  /// Mask labels and convert the results into images.
  MASK = 2,
  /// Mask areas around each label and convert results into multiple images.
  INVERTED_MASK = 3,
};

/// @brief OIConverter class\n
/// This class convert the nrt::Result from nrt::Predictor to the nrt::Input.
/// It is used on Flowchart to connect each nrt::FlowchartNode.
class NRT OIConverter {
public:
  OIConverter();
  /// @brief Constructor\n
  /// @param shape The convert shape. OIConvertShape - ORIGINAL(0), BOX(1),
  /// FITTED_BOX(2)
  /// @param type The convert type. OIConvertType - CROP_EQUAL(0),
  /// CROP_ACTUAL(1), MASK(2), INVERTED_MASK(3)
  /// @param crop_equal_width The crop equal width value is used for creating
  /// new nrt::Input. If use other type, set -1.
  /// @param crop_equal_height The crop equal height value is used for
  /// creating new nrt::Input. If use other type, set -1.
  /// @param padding The padding value is used for creating new nrt::Input. If
  /// use other type, set -1.
  OIConverter(OIConvertShape shape, OIConvertType type, int crop_equal_width,
              int crop_equal_height, int padding,
              bool include_unlabeled = false,
              bool mask_to_single_image = false);
  OIConverter(const OIConverter &src);
  OIConverter &operator=(const OIConverter &rhs);
  ~OIConverter();

  /// @brief Perform convert nrt::Result to nrt::Input.
  /// @param input Pre input data that was used when you got the result.
  /// @param result Result data.
  /// @param class_indices Class indices that you want to convert.
  /// @param input_elem_idxs Pre input element index vector that will be
  /// filled
  /// @param input_class_indices Indices of classes for creating next Input.
  /// with the converted pre input data's index.
  Input convert(const Input &input, const Result &result,
                const std::set<int> &class_indices, const int child_node_idx,
                std::vector<int> &input_elem_idxs,
                std::vector<std::set<int>> &input_class_indices);

  /// @brief Returns the convert shape. OIConvertShape - ORIGINAL(0), BOX(1),
  /// FITTED_BOX(2)
  OIConvertShape get_convert_shape();
  /// @brief Returns the convert type. OIConvertType - CROP_EQUAL(0),
  /// CROP_ACTUAL(1), MASK(2), INVERTED_MASK(3)
  OIConvertType get_convert_type();
  /// @brief Returns the crop equal width value. Only used in CROP_EQUAL
  /// convert type.
  int get_crop_equal_width();
  /// @brief Returns the crop equal height value. Only used in CROP_EQUAL
  /// convert type.
  int get_crop_equal_height();
  /// @brief Returns the padding value.
  int get_padding();
  /// @brief Returns the include_unlabeled.
  bool get_include_unlabeled();
  /// @brief Returns the mask_to_single_image.
  bool get_mask_to_single_image();

  /// @brief Set the convert shape. OIConvertShape - ORIGINAL(0), BOX(1),
  /// FITTED_BOX(2)
  Status set_convert_shape(OIConvertShape convert_shape);
  /// @brief Set the convert type. OIConvertType - CROP_EQUAL(0),
  /// CROP_ACTUAL(1), MASK(2), INVERTED_MASK(3)
  Status set_convert_type(OIConvertType convert_type);
  /// @brief Set the crop equal width value. Only used in CROP_EQUAL convert
  /// type.
  Status set_crop_equal_width(int crop_equal_width);
  /// @brief Set the crop equal height value. Only used in CROP_EQUAL convert
  /// type.
  Status set_crop_equal_height(int crop_equal_height);
  /// @brief Set the padding value.
  Status set_padding(int padding);

  Status get_status();
  Status destroy();

  friend class Flowchart;

private:
  class OIConverterImpl;
  OIConverterImpl *pimpl;
};

/// @brief FlowchartNode class\n
/// This class used to build nrt::Flowchart.
class NRT FlowchartNode {
public:
  FlowchartNode();
  /// @brief Constructor\n
  /// @param init_status Initial status.\n
  FlowchartNode(Status init_status);
  /// @brief Constructor\n
  /// @param predictor Predictor to use on the node.\n
  FlowchartNode(const Predictor &predictor);
  FlowchartNode(const FlowchartNode &src);
  FlowchartNode &operator=(const FlowchartNode &rhs);
  bool operator==(const FlowchartNode &other) const;
  ~FlowchartNode();

  Predictor &get_predictor();
  OIConverter &get_oiconverter();

  bool has_child(int class_idx);
  FlowchartNode &get_child(int class_idx);
  std::vector<FlowchartNode> get_children();

  Input convert(const Input &input, const Result &result,
                const int child_node_idx, std::vector<int> &input_elem_idxs,
                std::vector<std::set<int>> &input_class_indices);
  Result predict(const Input &input, const int child_node_idx,
                 Result &pre_result, std::vector<int> &pre_input_elem_idx);

  Status get_status();
  Status destroy();

  friend class Flowchart;

private:
  Status delete_node();

  FlowchartNode *parent;
  std::shared_ptr<std::list<FlowchartNode>> children;

  class FlowchartNodeImpl;
  FlowchartNodeImpl *pimpl;
};

/// @brief Flowchart class\n
/// It can be built with code (create each nrt::FlowchartNode) or built with
/// GUI in Inference Center.
class NRT Flowchart {
public:
  Flowchart();
  /// @brief Constructor\n
  /// @param flowchart_path Path of the flowchart file.\n
  /// You can create flowchart file and export "Export complete flowchart for
  /// Runtime" in Inference Center.
  /// @param modelio_flag Specifies the value to use for input and output of
  /// the Flowchart.
  /// @param device_idx The descriptor for the device on which the Flowchart
  /// will run.
  /// @param batch_size The batch size to be used for the Flowchart.
  /// @param fp16_flag The flag to use fp16 option on the Flowchart.
  /// @param threshold_flag The flag to use the threshold on the Flowchart.
  /// @param dev_type The type of device utilized for model inference.
  Flowchart(const wchar_t *flowchart_path,
            Model::ModelIOFlag modelio_flag = Model::MODELIO_DEFAULT,
            int device_idx = 0, int batch_size = 1, bool fp16_flag = false,
            bool threshold_flag = true, DevType dev_type = DevType::DEVICE_CPU);
  /// @brief Constructor\n
  /// @param flowchart_path Path of the flowchart file.\n
  /// You can create flowchart file and export "Export complete flowchart for
  /// Runtime" in Inference Center.
  /// @param batch_sizes The batch sizes to be used for each FlowchartNode.
  /// It must be 1 dimension and int32 data type.
  /// @param modelio_flag Specifies the value to be used for input and output
  /// of the Flowchart.
  /// @param device_idx The descriptor for the device on which the Flowchart
  /// will run.
  /// @param fp16_flag The flag to be used fp16 option on the Flowchart.
  /// @param threshold_flag The flag to use the threshold on the Flowchart.
  Flowchart(const wchar_t *flowchart_path, NDBuffer batch_sizes,
            Model::ModelIOFlag modelio_flag = Model::MODELIO_DEFAULT,
            int device_idx = 0, bool fp16_flag = false,
            bool threshold_flag = true);
  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Flowchart
  /// will run.
  /// @param flowchart_engine_path Path of the flowchart engine file.\n
  /// You can create flowchart engine file using save_flowchart_engine().
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  Flowchart(int device_idx, const wchar_t *flowchart_engine_path,
            bool threshold_flag = true);

  /// @brief Constructor\n
  /// @param device_idx The descriptor for the device on which the Flowchart
  /// will run.
  /// @param flowchart_engine_ptr A pointer of FlowchartEngine byte data, its
  /// containing the flowchart, you can get this data from
  /// save_flowchart_engine()
  /// @param len A length of data of FlowchartEngine
  /// @param threshold_flag Flag indicating whether to apply a threshold.
  Flowchart(int device_idx, const unsigned char *flowchart_engine_ptr,
            const size_t &len, bool threshold_flag = true);
  Flowchart(const Flowchart &src);
  Flowchart &operator=(const Flowchart &rhs);
  ~Flowchart();

  void clear();

  /// @brief Create the root node of the Flowchart.
  /// @param root_predictor The root predictor.
  FlowchartNode &create_root(const Predictor &root_predictor);
  /// @brief Create the node of the Flowchart.
  /// @param parent_node The parent node of the nrt::FlowchartNode will be
  /// created now.
  /// @param parent_class_indices The class indices of the parent
  /// nrt::FlowchartNode that will connect to the nrt::FlowchartNode will be
  /// created now.
  /// @param predictor The predictor of the nrt::FlowchartNode will be created
  /// now.
  /// @param convert_shape The convert shape. OIConvertShape - ORIGINAL(0),
  /// BOX(1), FITTED_BOX(2)
  /// @param convert_type The convert type. OIConvertType - CROP_EQUAL(0),
  /// CROP_ACTUAL(1), MASK(2), INVERTED_MASK(3)
  /// @param crop_equal_width The crop equal width value is used for creating
  /// new nrt::Input. If use other type, set -1.
  /// @param crop_equal_height The crop equal height value is used for
  /// creating new nrt::Input. If use other type, set -1.
  /// @param padding The padding value is used for creating new nrt::Input. If
  /// use other type, set -1.
  FlowchartNode &
  create_node(FlowchartNode &parent_node, std::set<int> parent_class_indices,
              const Predictor &predictor,
              OIConvertShape convert_shape = OIConvertShape::BOX,
              OIConvertType convert_type = OIConvertType::CROP_ACTUAL,
              int convert_crop_equal_width = -1,
              int convert_crop_equal_height = -1, int convert_padding = 0,
              bool include_unlabeled = false,
              bool mask_to_single_image = false);

  /// @brief Get the node of the Flowchart.\n
  /// Only available in C++. Use FlowchartNode::get_child(class_idx) in C# and
  /// Python.
  /// @param depth Depth of the node to get.
  /// @param class_idx Class index of the each node.
  /// You must put class indices as many as the depth.
  /// You can check the node's information with print_flowchart(), and then
  /// use this method. ex) get_node(3, 1, 0, 2), get_node(2, 0, 0),
  /// get_node(4, 2, 1, 0, 1) ..
  FlowchartNode &get_node(const std::vector<std::set<int>> &class_indices = {});

  /// @brief Get the node of the Flowchart.\n
  /// Only available in C++. Use FlowchartNode::get_child(class_idx) in C# and
  /// Python.
  /// @param depth Depth of the node to get.
  /// @param class_idx Class index of the each node.
  /// You must put class indices as many as the depth.
  /// You can check the node's information with print_flowchart(), and then
  /// use this method. ex) get_node(3, 1, 0, 2), get_node(2, 0, 0),
  /// get_node(4, 2, 1, 0, 1) . WILL DEPRECATE SOON.
  FlowchartNode &get_node(int depth, ...);

  /// @brief Delete the node of the Flowchart.\n
  /// Only available in C++. Use FlowchartNode::delete_node() in C# and
  /// Python.
  /// @param depth Depth of the node to delete.
  /// @param class_indices Class indices of the each depth of node.
  Status delete_node(const std::vector<int> &class_indices);

  /// @brief Delete the node of the Flowchart.\n
  /// Only available in C++. Use FlowchartNode::delete_node() in C# and
  /// Python.
  /// @param depth Depth of the node to delete.
  /// @param class_idx Class index of the each node.
  /// WILL DEPRECATE SOON
  Status delete_node(int depth, ...);
  /// @brief Print Flowchart structure.
  /// [root] model_name
  ///		[(class_idx) class_name] model_name
  /// ...
  void print_flowchart();

  /// @brief Returns the batch size of the root predictor.
  const int get_root_batch_size() const;

  /// @brief Save flowchart engine file which is optimized for the device.\n
  /// Only the flowchart using the gpu device can be saved and loaded.\n
  /// The flowchart engine file will have optimized model, device and
  /// batch_size information.\n Please load the same device that were saved
  /// when creating the flowchart engine.
  /// @param flowchart_engine_path The path of the flowchart engine file.\n
  /// The extension of the flowchart engine file should be '.nrfe'.
  /// example. "C:/path/flowchart_engine_path.nrfe"
  Status save_flowchart_engine(const wchar_t *flowchart_engine_path);

  /// @brief Save flowchart engine file which is optimized for the device.\n
  /// Only the flowchart using the gpu device can be saved and loaded.\n
  /// The flowchart engine file will have optimized model, device and
  /// batch_size information.\n Please load the same device that were saved
  /// when creating the flowchart engine.
  /// @param flowchart_engine_path The path of the flowchart engine file.\n
  /// The extension of the flowchart engine file should be '.nrfe'.
  /// example. "C:/path/flowchart_engine_path.nrfe"
  std::vector<unsigned char> save_flowchart_engine();

  /// @brief Perform prediction through predictor.\n
  /// @param input Input data. The nrt::Input contains original input data.
  /// The flowchart returns nrt::Result of the original input data.
  /// You can get each nrt::FlowchartNode's nrt::Result from each nrt::Class,
  /// nrt::Blob, nrt::Bbox and nrt::Angle with get_child_result().
  Result predict(const Input &input);

  Status get_status();

private:
  class FlowchartImpl;
  FlowchartImpl *pimpl;
};

/// @brief Perform prediction through executor.\n
/// If the recent NRT API call fails and returns an error status, the string
/// for the cause of the error is returned.
NRT std::string get_last_error_msg();
NRT std::string get_version_str();

NRT int initialize_nrt(int initialize_param);
NRT void cleanup();

NRT enum PhotometricStereoFlag {
  ALBEDO = 1 << 0,             // 1 (0b0001)
  NORMAL = 1 << 1,             // 2 (0b0010)
  GRADIENT_X = 1 << 2,         // 4 (0b0100)
  GRADIENT_Y = 1 << 3,         // 8 (0b1000)
  GRADIENT_Z = 1 << 4,         // 16 (0b0001 0000)
  MEAN_CURVATURE = 1 << 5,     // 32 (0b0010 0000)
  ABSOLUTE_CURVATURE = 1 << 6, // 64 (0b0100 0000)
  DEPTH = 1 << 7               // 128 (0b1000 0000)
};
struct PhotometricStereoOutputParam {
  bool need_create = false;
  float contrast;
  float brightness;
};
struct PhotometricStereoHeightMapParam {
  bool need_create = false;
  int scaling_x;
  int scaling_y;
  int scaling_z;
  float contrast;
  float brightness;
};
NRT struct PhotometricStereoConfig {
  PhotometricStereoOutputParam albedo;
  PhotometricStereoOutputParam normal;
  PhotometricStereoOutputParam gradient_x;
  PhotometricStereoOutputParam gradient_y;
  PhotometricStereoOutputParam gradient_z;
  PhotometricStereoOutputParam mean_curvature;
  PhotometricStereoOutputParam absolute_curvature;
  PhotometricStereoHeightMapParam depth;
};

NRT struct PhotometricStereoResult {
  NDBuffer albedo;
  NDBuffer normal;
  NDBuffer gradient_x;
  NDBuffer gradient_y;
  NDBuffer gradient_z;
  NDBuffer mean_curvature;
  NDBuffer absolute_curvature;
  NDBuffer depth;
};
NRT PhotometricStereoResult create_photometric_stereo(
    const PhotometricStereoConfig &config, const NDBufferList &images,
    const std::vector<float> &slant, const std::vector<float> &tilt);

struct NRT ContourList {
  ContourList();
  ContourList(const ContourList &rhs) : pimpl(rhs.pimpl) {};
  ContourList(ContourList &&rhs) noexcept : pimpl(rhs.pimpl) {
    rhs.pimpl = nullptr;
  }
  ContourList &operator=(const ContourList &rhs) {
    pimpl = rhs.pimpl;
    return *this;
  }
  ~ContourList() {};

  struct ContourListImpl;
  std::shared_ptr<ContourListImpl> pimpl;
};

NRT Status get_contour_list_from_pred_map(const NDBuffer &pred_map,
                                          ContourList &contours,
                                          int num_classes);

NRT Status contour_list_threshold_by_blob_prob(ContourList &contours,
                                               const NDBuffer &prob_map,
                                               const NDBuffer &prob_thres,
                                               int num_classes);

NRT Status contour_list_threshold_by_size(ContourList &contours,
                                          const NDBuffer &size_thres,
                                          int num_classes,
                                          bool use_morphology = false);

NRT Status contour_list_threshold_by_gray(ContourList &contours,
                                          const NDBuffer &org_img,
                                          const NDBuffer &gray_thres,
                                          int num_classes);
NRT Status get_pred_map_from_contour_list(const ContourList &contours,
                                          NDBuffer &pred_map);
} // namespace nrt
