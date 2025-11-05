// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_H_INCLUDED
#define CLIP_H_INCLUDED
#pragma once

#include <cassert>
#include <memory>
#include <string>
#include <vector>

namespace clip {

  // ======================================================================
  // Low-level API to lock the clipboard/pasteboard and modify it
  // ======================================================================

  // Clipboard format identifier.
  typedef size_t format;

#if CLIP_ENABLE_IMAGE
  class image;
  struct image_spec;
#endif // CLIP_ENABLE_IMAGE

#if CLIP_ENABLE_LIST_FORMATS
  struct format_info {
    format id = 0;
    std::string name;
    format_info(const format id,
                const std::string& name)
      : id(id),
        name(name) {
    }
  };
#endif // CLIP_ENABLE_LIST_FORMATS

  class lock {
  public:
    // You can give your current HWND as the "native_window_handle."
    // Windows clipboard functions use this handle to open/close
    // (lock/unlock) the clipboard. From the MSDN documentation we
    // need this handler so SetClipboardData() doesn't fail after a
    // EmptyClipboard() call. Anyway it looks to work just fine if we
    // call OpenClipboard() with a null HWND.
    lock(void* native_window_handle = nullptr);
    ~lock();

    // Returns true if we've locked the clipboard successfully in
    // lock() constructor.
    bool locked() const;

    // Clears the clipboard content. If you don't clear the content,
    // previous clipboard content (in unknown formats) could persist
    // after the unlock.
    bool clear();

    // Returns true if the clipboard can be converted to the given
    // format.
    bool is_convertible(format f) const;
    bool set_data(format f, const char* buf, size_t len);
    bool get_data(format f, char* buf, size_t len) const;
    size_t get_data_length(format f) const;

#if CLIP_ENABLE_IMAGE
    // For images
    bool set_image(const image& image);
    bool get_image(image& image) const;
    bool get_image_spec(image_spec& spec) const;
#endif // CLIP_ENABLE_IMAGE

#if CLIP_ENABLE_LIST_FORMATS
    // Returns the list of available formats (by name) in the
    // clipboard.
    std::vector<format_info> list_formats() const;
#endif // CLIP_ENABLE_LIST_FORMATS

  private:
    class impl;
    std::unique_ptr<impl> p;
  };

  format register_format(const std::string& name);

  // This format is when the clipboard has no content.
  format empty_format();

  // When the clipboard has UTF8 text.
  format text_format();

#if CLIP_ENABLE_IMAGE
  // When the clipboard has an image.
  format image_format();
#endif

  // Returns true if the clipboard has content of the given type.
  bool has(format f);

  // Clears the clipboard content.
  bool clear();

  // ======================================================================
  // Error handling
  // ======================================================================

  enum class ErrorCode {
    CannotLock,
#if CLIP_ENABLE_IMAGE
    ImageNotSupported,
#endif
  };

  typedef void (*error_handler)(ErrorCode code);

  void set_error_handler(error_handler f);
  error_handler get_error_handler();

  // ======================================================================
  // Text
  // ======================================================================

  // High-level API to put/get UTF8 text in/from the clipboard. These
  // functions returns false in case of error.
  bool set_text(const std::string& value);
  bool get_text(std::string& value);

  // ======================================================================
  // Image
  // ======================================================================

#if CLIP_ENABLE_IMAGE

  struct image_spec {
    unsigned long width = 0;
    unsigned long height = 0;
    unsigned long bits_per_pixel = 0;
    unsigned long bytes_per_row = 0;
    unsigned long red_mask = 0;
    unsigned long green_mask = 0;
    unsigned long blue_mask = 0;
    unsigned long alpha_mask = 0;
    unsigned long red_shift = 0;
    unsigned long green_shift = 0;
    unsigned long blue_shift = 0;
    unsigned long alpha_shift = 0;

    unsigned long required_data_size() const;
  };

  // The image data must contain straight RGB values
  // (non-premultiplied by alpha). The image retrieved from the
  // clipboard will be non-premultiplied too. Basically you will be
  // always dealing with straight alpha images.
  //
  // Details: Windows expects premultiplied images on its clipboard
  // content, so the library code make the proper conversion
  // automatically. macOS handles straight alpha directly, so there is
  // no conversion at all. Linux/X11 images are transferred in
  // image/png format which are specified in straight alpha.
  class image {
  public:
    image();
    image(const image_spec& spec);
    image(const void* data, const image_spec& spec);
    image(const image& image);
    image(image&& image);
    ~image();

    image& operator=(const image& image);
    image& operator=(image&& image);

    char* data() const { return m_data; }
    const image_spec& spec() const { return m_spec; }

    bool is_valid() const { return m_data != nullptr; }
    void reset();

  private:
    void copy_image(const image& image);
    void move_image(image&& image);

    bool m_own_data;
    char* m_data;
    image_spec m_spec;
  };

  // High-level API to set/get an image in/from the clipboard. These
  // functions returns false in case of error.
  bool set_image(const image& img);
  bool get_image(image& img);
  bool get_image_spec(image_spec& spec);

#endif // CLIP_ENABLE_IMAGE

  // ======================================================================
// Clipboard change listener

typedef void (*clipboard_change_callback)(void* context);

class listener {
public:
  listener(clipboard_change_callback callback, void* context = nullptr);
  ~listener();

  bool start();
  bool stop();

private:
  class impl;
  std::unique_ptr<impl> p;
};

// ======================================================================
// Encryption

#if CLIP_ENABLE_ENCRYPTION

class encryption {
public:
  static bool set_encryption_enabled(bool enabled);
  static bool is_encryption_enabled();
  
  static bool set_encryption_key(const std::string& key);
  static std::string get_encryption_key();
  
  static bool encrypt_text(const std::string& plaintext, std::string& ciphertext);
  static bool decrypt_text(const std::string& ciphertext, std::string& plaintext);
  
  static bool encrypt_data(const void* data, size_t data_size, std::vector<uint8_t>& encrypted_data);
  static bool decrypt_data(const void* encrypted_data, size_t encrypted_size, std::vector<uint8_t>& decrypted_data);
};

#endif // CLIP_ENABLE_ENCRYPTION

// ======================================================================
// History

class history {
public:
  // History record
  struct record {
    std::time_t timestamp;
    format data_format;
    std::vector<uint8_t> data;
    std::string text;
    
    // Check if this record contains text
    bool is_text() const { return !text.empty(); }
    
    // Check if this record contains binary data
    bool is_binary() const { return !data.empty(); }
    
    // Get the format name
    std::string format_name() const { return clip::format_name(data_format); }
  };
  
  // Maximum number of history records
  static const size_t max_history_size = 20;
  
  // Get the list of history records
  static std::vector<record> get_history();
  
  // Clear the history
  static void clear_history();
  
  // Restore a record from history to the clipboard
  static bool restore_record(const record& rec);
  
  // Remove a record from history
  static bool remove_record(const record& rec);
  
  // Remove a record from history by index
  static bool remove_record(size_t index);
  
private:
  // Add a new record to history
  static void add_record(const record& rec);
  
  // Friend class to allow access to add_record
  friend class clipboard;
};

// ======================================================================
// Platform-specific
  // ======================================================================

  // Only for X11: Sets the time (in milliseconds) that we must wait
  // for the selection/clipboard owner to receive the content. This
  // value is 1000 (one second) by default.
  void set_x11_wait_timeout(int msecs);
  int get_x11_wait_timeout();

} // namespace clip

#endif // CLIP_H_INCLUDED
