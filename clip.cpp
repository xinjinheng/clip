// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include "clip_lock_impl.h"
#include "clip_error.h"
#include "clip_log.h"

#include <vector>
#include <stdexcept>

namespace clip {

namespace {

// Deprecated error handling
void default_error_handler_deprecated(ErrorCodeDeprecated code) {
  static const char* err[] = {
    "Cannot lock clipboard",
    "Image format is not supported"
  };
  throw std::runtime_error(err[static_cast<int>(code)]);
}

error_handler_deprecated g_error_handler_deprecated = default_error_handler_deprecated;

} // anonymous namespace

// ======================================================================
// Deprecated error handling functions
// ======================================================================

void set_error_handler(error_handler_deprecated f) {
  CLIP_WARN("set_error_handler is deprecated. Use the set_error_handler function in clip_error.h instead.");
  g_error_handler_deprecated = f;
}

error_handler_deprecated get_error_handler() {
  CLIP_WARN("get_error_handler is deprecated. Use the get_error_handler function in clip_error.h instead.");
  return g_error_handler_deprecated;
}

lock::lock(void* native_window_handle)
  : p(new impl(native_window_handle)) {
  CLIP_DEBUG("lock::lock called with native_window_handle=" << native_window_handle);
}

lock::~lock() {
  CLIP_DEBUG("lock::~lock called");
}

bool lock::locked() const {
  return p->locked();
}

bool lock::clear() {
  CLIP_DEBUG("lock::clear called");
  return p->clear();
}

bool lock::is_convertible(format f) const {
  CLIP_DEBUG("lock::is_convertible called with format=" << f);
  return p->is_convertible(f);
}

bool lock::set_data(format f, const char* buf, size_t length) {
  CLIP_DEBUG("lock::set_data called with format=" << f << ", length=" << length);
  
  if (!buf) {
    CLIP_ERROR(ErrorCode::NullPointer, "Buffer pointer is null");
    return false;
  }
  
  return p->set_data(f, buf, length);
}

bool lock::get_data(format f, char* buf, size_t len) const {
  CLIP_DEBUG("lock::get_data called with format=" << f << ", len=" << len);
  
  if (!buf) {
    CLIP_ERROR(ErrorCode::NullPointer, "Buffer pointer is null");
    return false;
  }
  
  return p->get_data(f, buf, len);
}

size_t lock::get_data_length(format f) const {
  CLIP_DEBUG("lock::get_data_length called with format=" << f);
  return p->get_data_length(f);
}

#if CLIP_ENABLE_IMAGE

bool lock::set_image(const image& img) {
  CLIP_DEBUG("lock::set_image called");
  return p->set_image(img);
}

bool lock::get_image(image& img) const {
  CLIP_DEBUG("lock::get_image called");
  return p->get_image(img);
}

bool lock::get_image_spec(image_spec& spec) const {
  CLIP_DEBUG("lock::get_image_spec called");
  return p->get_image_spec(spec);
}

#endif // CLIP_ENABLE_IMAGE

#if CLIP_ENABLE_LIST_FORMATS

std::vector<format_info> lock::list_formats() const {
  CLIP_DEBUG("lock::list_formats called");
  return p->list_formats();
}

#endif // CLIP_ENABLE_LIST_FORMATS

format empty_format() { return 0; }
format text_format()  { return 1; }
#if CLIP_ENABLE_IMAGE
format image_format() { return 2; }
#endif

bool has(format f) {
  CLIP_DEBUG("has called with format=" << f);
  
  lock l;
  if (l.locked())
    return l.is_convertible(f);
  else {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }
}

bool clear() {
  CLIP_DEBUG("clear called");
  
  lock l;
  if (l.locked())
    return l.clear();
  else {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }
}

bool set_text(const std::string& value) {
  CLIP_DEBUG("set_text called with value length=" << value.size());
  
  lock l;
  if (l.locked()) {
    l.clear();
    return l.set_data(text_format(), value.c_str(), value.size());
  }
  else {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }
}

bool get_text(std::string& value) {
  CLIP_DEBUG("get_text called");
  
  lock l;
  if (!l.locked()) {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }

  format f = text_format();
  if (!l.is_convertible(f)) {
    CLIP_ERROR(ErrorCode::ClipboardFormatNotFound, "Text format not found in clipboard");
    return false;
  }

  size_t len = l.get_data_length(f);
  if (len > 0) {
    std::vector<char> buf(len);
    if (!l.get_data(f, &buf[0], len)) {
      CLIP_ERROR(ErrorCode::SystemCallTimeout, "Failed to get text data from clipboard");
      return false;
    }
    value = &buf[0];
  } else {
    value.clear();
  }
  
  return true;
}

#if CLIP_ENABLE_IMAGE

bool set_image(const image& img) {
  CLIP_DEBUG("set_image called");
  
  if (!img.is_valid()) {
    CLIP_ERROR(ErrorCode::ImageDataInvalid, "Invalid image data");
    return false;
  }
  
  lock l;
  if (l.locked()) {
    l.clear();
    return l.set_image(img);
  }
  else {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }
}

bool get_image(image& img) {
  CLIP_DEBUG("get_image called");
  
  lock l;
  if (!l.locked()) {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }

  format f = image_format();
  if (!l.is_convertible(f)) {
    CLIP_ERROR(ErrorCode::ClipboardFormatNotFound, "Image format not found in clipboard");
    return false;
  }

  return l.get_image(img);
}

bool get_image_spec(image_spec& spec) {
  CLIP_DEBUG("get_image_spec called");
  
  lock l;
  if (!l.locked()) {
    CLIP_ERROR(ErrorCode::CannotLock, "Failed to lock clipboard");
    return false;
  }

  format f = image_format();
  if (!l.is_convertible(f)) {
    CLIP_ERROR(ErrorCode::ClipboardFormatNotFound, "Image format not found in clipboard");
    return false;
  }

  return l.get_image_spec(spec);
}

#endif // CLIP_ENABLE_IMAGE



#ifdef HAVE_XCB_XLIB_H
static int g_x11_timeout = 1000;
void set_x11_wait_timeout(int msecs) {
  CLIP_DEBUG("set_x11_wait_timeout called with msecs=" << msecs);
  g_x11_timeout = msecs;
}
int get_x11_wait_timeout() {
  CLIP_DEBUG("get_x11_wait_timeout called");
  return g_x11_timeout;
}
#else
void set_x11_wait_timeout(int) {
  CLIP_WARN("set_x11_wait_timeout is not supported on this platform");
}
int get_x11_wait_timeout() {
  CLIP_WARN("get_x11_wait_timeout is not supported on this platform");
  return 1000;
}
#endif

} // namespace clip
