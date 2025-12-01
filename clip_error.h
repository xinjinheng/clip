// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_ERROR_H_INCLUDED
#define CLIP_ERROR_H_INCLUDED
#pragma once

#include <string>
#include <source_location>
#include <chrono>

namespace clip {

// ======================================================================
// Error codes
// ======================================================================

enum class ErrorCode {
  // Existing error codes
  CannotLock,
#if CLIP_ENABLE_IMAGE
  ImageNotSupported,
#endif

  // New error codes
  NullPointer,
  MemoryAllocationFailed,
  FormatConversionError,
  SystemCallTimeout,
  FileReadError,
  FileWriteError,
  FormatParsingError,
  ComInitializationFailed,
  XcbConnectionError,
  ImageDataInvalid,
  ClipboardFormatNotFound,
  OperationNotSupported,
  InvalidParameter,
};

// ======================================================================
// Error information
// ======================================================================

struct ErrorInfo {
  ErrorCode code; 
  std::string file; 
  int line; 
  std::string function; 
  std::string description; 
  std::chrono::system_clock::time_point timestamp;

  ErrorInfo(ErrorCode code,
             const std::source_location& loc = std::source_location::current(),
             const std::string& description = "");

  std::string to_string() const;
};

// ======================================================================
// Error handling functions
// ======================================================================

typedef void (*error_handler)(const ErrorInfo& info);

void set_error_handler(error_handler f);
error_handler get_error_handler();

const ErrorInfo* last_error();
void set_last_error(const ErrorInfo& info);
void clear_last_error();

// ======================================================================
// Error macros
// ======================================================================

#define CLIP_ERROR(code, desc) \
  do { \
    clip::ErrorInfo info(code, std::source_location::current(), desc); \
    clip::set_last_error(info); \
    if (auto handler = clip::get_error_handler()) \
      handler(info); \
  } while (false)

#define CLIP_CHECK_NULL(ptr, code) \
  do { \
    if (!(ptr)) { \
      CLIP_ERROR(code, "Null pointer access"); \
      return false; \
    } \
  } while (false)

#define CLIP_CHECK_MEMORY(ptr, code) \
  do { \
    if (!(ptr)) { \
      CLIP_ERROR(code, "Memory allocation failed"); \
      return false; \
    } \
  } while (false)

} // namespace clip

#endif // CLIP_ERROR_H_INCLUDED