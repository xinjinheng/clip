// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include "clip_lock_impl.h"

#include <vector>
#include <stdexcept>
#include <cstdarg>
#include <cstdio>
#include <string>

namespace clip {

namespace { 

void default_error_handler(ErrorCode code) { 
  static const char* err[] = { 
    "Success",
    "Cannot lock clipboard", 
    "Invalid argument",
    "Null pointer exception",
    "Memory allocation failed",
    "Operation failed",
    "Format not supported",
    "Format conversion failed",
    "Invalid format",
#if CLIP_ENABLE_IMAGE
    "Image format is not supported",
    "Invalid image",
    "Image format error",
    "Image I/O error",
#endif
    "System call failed",
    "System call timeout",
    "COM initialization failed",
    "X11 error",
    "Windows error",
    "OSX error"
  }; 
  const char* error_msg = (static_cast<int>(code) < sizeof(err)/sizeof(err[0])) ? 
                          err[static_cast<int>(code)] : "Unknown error"; 
  throw std::runtime_error(error_msg); 
} 

// Logging variables
LogLevel g_log_level = LogLevel::Warn; // Default to warn level
std::string g_last_error; 

} // anonymous namespace 

error_handler g_error_handler = default_error_handler;

void set_log_level(LogLevel level) {
  g_log_level = level;
}

LogLevel get_log_level() {
  return g_log_level;
}

std::string last_error() {
  return g_last_error;
}

void log_debug(const char* file, int line, const char* format, ...) {
  if (g_log_level > LogLevel::Debug) return;
  
  va_list args;
  va_start(args, format);
  
  char buf[1024];
  int len = snprintf(buf, sizeof(buf), "[DEBUG] %s:%d: ", file, line);
  vsnprintf(buf + len, sizeof(buf) - len, format, args);
  
  va_end(args);
  fprintf(stderr, "%s\n", buf);
}

void log_info(const char* file, int line, const char* format, ...) {
  if (g_log_level > LogLevel::Info) return;
  
  va_list args;
  va_start(args, format);
  
  char buf[1024];
  int len = snprintf(buf, sizeof(buf), "[INFO] %s:%d: ", file, line);
  vsnprintf(buf + len, sizeof(buf) - len, format, args);
  
  va_end(args);
  fprintf(stderr, "%s\n", buf);
}

void log_warn(const char* file, int line, const char* format, ...) {
  if (g_log_level > LogLevel::Warn) return;
  
  va_list args;
  va_start(args, format);
  
  char buf[1024];
  int len = snprintf(buf, sizeof(buf), "[WARN] %s:%d: ", file, line);
  vsnprintf(buf + len, sizeof(buf) - len, format, args);
  
  va_end(args);
  fprintf(stderr, "%s\n", buf);
}

void log_error(const char* file, int line, const char* format, ...) {
  if (g_log_level > LogLevel::Error) return;
  
  va_list args;
  va_start(args, format);
  
  char buf[1024];
  int len = snprintf(buf, sizeof(buf), "[ERROR] %s:%d: ", file, line);
  vsnprintf(buf + len, sizeof(buf) - len, format, args);
  
  va_end(args);
  fprintf(stderr, "%s\n", buf);
  
  // Store the last error
  g_last_error = buf;
}

lock::lock(void* native_window_handle)
  : p(new impl(native_window_handle)) {
}

lock::~lock() = default;

bool lock::locked() const {
  return p->locked();
}

bool lock::clear() {
  return p->clear();
}

bool lock::is_convertible(format f) const {
  return p->is_convertible(f);
}

bool lock::set_data(format f, const char* buf, size_t length) {
  return p->set_data(f, buf, length);
}

bool lock::get_data(format f, char* buf, size_t len) const {
  return p->get_data(f, buf, len);
}

size_t lock::get_data_length(format f) const {
  return p->get_data_length(f);
}

#if CLIP_ENABLE_IMAGE

bool lock::set_image(const image& img) {
  return p->set_image(img);
}

bool lock::get_image(image& img) const {
  return p->get_image(img);
}

bool lock::get_image_spec(image_spec& spec) const {
  return p->get_image_spec(spec);
}

#endif // CLIP_ENABLE_IMAGE

#if CLIP_ENABLE_LIST_FORMATS

std::vector<format_info> lock::list_formats() const {
  return p->list_formats();
}

#endif // CLIP_ENABLE_LIST_FORMATS

format empty_format() { return 0; }
format text_format()  { return 1; }
#if CLIP_ENABLE_IMAGE
format image_format() { return 2; }
#endif

bool has(format f) {
  lock l;
  if (l.locked())
    return l.is_convertible(f);
  else
    return false;
}

bool clear() {
  lock l;
  if (l.locked())
    return l.clear();
  else
    return false;
}

bool set_text(const std::string& value) {
  lock l;
  if (l.locked()) {
    l.clear();
    return l.set_data(text_format(), value.c_str(), value.size());
  }
  else
    return false;
}

bool get_text(std::string& value) {
  lock l;
  if (!l.locked())
    return false;

  format f = text_format();
  if (!l.is_convertible(f))
    return false;

  size_t len = l.get_data_length(f);
  if (len > 0) {
    std::vector<char> buf(len);
    l.get_data(f, &buf[0], len);
    value = &buf[0];
    return true;
  }
  else {
    value.clear();
    return true;
  }
}

#if CLIP_ENABLE_IMAGE

bool set_image(const image& img) {
  lock l;
  if (l.locked()) {
    l.clear();
    return l.set_image(img);
  }
  else
    return false;
}

bool get_image(image& img) {
  lock l;
  if (!l.locked())
    return false;

  format f = image_format();
  if (!l.is_convertible(f))
    return false;

  return l.get_image(img);
}

bool get_image_spec(image_spec& spec) {
  lock l;
  if (!l.locked())
    return false;

  format f = image_format();
  if (!l.is_convertible(f))
    return false;

  return l.get_image_spec(spec);
}

#endif // CLIP_ENABLE_IMAGE

void set_error_handler(error_handler handler) {
  g_error_handler = handler;
}

error_handler get_error_handler() {
  return g_error_handler;
}

#ifdef HAVE_XCB_XLIB_H
static int g_x11_timeout = 1000;
void set_x11_wait_timeout(int msecs) { g_x11_timeout = msecs; }
int get_x11_wait_timeout() { return g_x11_timeout; }
#else
void set_x11_wait_timeout(int) { }
int get_x11_wait_timeout() { return 1000; }
#endif

} // namespace clip
