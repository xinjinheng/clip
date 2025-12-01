// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip_error.h"
#include <stdexcept>
#include <mutex>

namespace clip {

namespace {

error_handler g_error_handler = nullptr;
ErrorInfo* g_last_error = nullptr;
std::mutex g_error_mutex;

std::string error_code_to_string(ErrorCode code) {
  switch (code) {
    case ErrorCode::CannotLock: return "Cannot lock clipboard"; 
    case ErrorCode::ImageNotSupported: return "Image format is not supported"; 
    case ErrorCode::NullPointer: return "Null pointer access"; 
    case ErrorCode::MemoryAllocationFailed: return "Memory allocation failed"; 
    case ErrorCode::FormatConversionError: return "Format conversion error"; 
    case ErrorCode::SystemCallTimeout: return "System call timeout"; 
    case ErrorCode::FileReadError: return "File read error"; 
    case ErrorCode::FileWriteError: return "File write error"; 
    case ErrorCode::FormatParsingError: return "Format parsing error"; 
    case ErrorCode::ComInitializationFailed: return "COM initialization failed"; 
    case ErrorCode::XcbConnectionError: return "XCB connection error"; 
    case ErrorCode::ImageDataInvalid: return "Image data invalid"; 
    case ErrorCode::ClipboardFormatNotFound: return "Clipboard format not found"; 
    case ErrorCode::OperationNotSupported: return "Operation not supported"; 
    case ErrorCode::InvalidParameter: return "Invalid parameter"; 
    default: return "Unknown error"; 
  }
}

void default_error_handler(const ErrorInfo& info) {
  throw std::runtime_error(info.to_string());
}

} // anonymous namespace

// ======================================================================
// ErrorInfo implementation
// ======================================================================

ErrorInfo::ErrorInfo(ErrorCode code,
                       const std::source_location& loc,
                       const std::string& description)
  : code(code)
  , file(loc.file_name())
  , line(loc.line())
  , function(loc.function_name())
  , description(description.empty() ? error_code_to_string(code) : description)
  , timestamp(std::chrono::system_clock::now()) {
}

std::string ErrorInfo::to_string() const {
  std::time_t time = std::chrono::system_clock::to_time_t(timestamp);
  char time_str[26];
  ctime_s(time_str, sizeof(time_str), &time);
  time_str[24] = ' ';
  time_str[25] = '\0';
  
  return std::string(time_str) + "[Error] " + description + 
         " (" + file + ":" + std::to_string(line) + ", " + function + ")";
}

// ======================================================================
// Error handling functions implementation
// ======================================================================

void set_error_handler(error_handler f) {
  std::lock_guard<std::mutex> lock(g_error_mutex);
  g_error_handler = f;
}

error_handler get_error_handler() {
  std::lock_guard<std::mutex> lock(g_error_mutex);
  return g_error_handler ? g_error_handler : default_error_handler;
}

const ErrorInfo* last_error() {
  std::lock_guard<std::mutex> lock(g_error_mutex);
  return g_last_error;
}

void set_last_error(const ErrorInfo& info) {
  std::lock_guard<std::mutex> lock(g_error_mutex);
  delete g_last_error;
  g_last_error = new ErrorInfo(info);
  
  // 当设置错误时，自动记录错误日志
  CLIP_ERROR(info.description());
}

void clear_last_error() {
  std::lock_guard<std::mutex> lock(g_error_mutex);
  delete g_last_error;
  g_last_error = nullptr;
}

} // namespace clip