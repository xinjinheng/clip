// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include "clip_lock_impl.h"

#if CLIP_ENABLE_ENCRYPTION
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <vector>
#endif

#include <vector>
#include <stdexcept>

namespace clip {

namespace {

void default_error_handler(ErrorCode code) {
  static const char* err[] = {
    "Cannot lock clipboard",
    "Image format is not supported"
  };
  throw std::runtime_error(err[static_cast<int>(code)]);
}

} // anonymous namespace

error_handler g_error_handler = default_error_handler;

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

// listener implementation

listener::listener(clipboard_change_callback callback, void* context)
  : p(new impl(callback, context)) {
}

listener::~listener() = default;

bool listener::start() {
  return p->start();
}

bool listener::stop() {
  return p->stop();
}

#if CLIP_ENABLE_ENCRYPTION

// encryption implementation

namespace clip {

namespace {

bool g_encryption_enabled = false;
std::string g_encryption_key;

// AES-256 requires 32-byte key
const size_t AES_256_KEY_SIZE = 32;
const size_t AES_BLOCK_SIZE = 16;

// Pad the data to be a multiple of AES_BLOCK_SIZE
std::vector<uint8_t> pad(const std::vector<uint8_t>& data) {
  size_t padding = AES_BLOCK_SIZE - (data.size() % AES_BLOCK_SIZE);
  std::vector<uint8_t> padded_data = data;
  padded_data.insert(padded_data.end(), padding, padding);
  return padded_data;
}

// Unpad the data
std::vector<uint8_t> unpad(const std::vector<uint8_t>& data) {
  if (data.empty()) {
    return data;
  }
  
  size_t padding = data.back();
  if (padding > AES_BLOCK_SIZE || padding > data.size()) {
    return data;
  }
  
  return std::vector<uint8_t>(data.begin(), data.end() - padding);
}

} // anonymous namespace

bool encryption::set_encryption_enabled(bool enabled) {
  g_encryption_enabled = enabled;
  return true;
}

bool encryption::is_encryption_enabled() {
  return g_encryption_enabled;
}

bool encryption::set_encryption_key(const std::string& key) {
  // Ensure the key is exactly AES_256_KEY_SIZE bytes
  if (key.size() != AES_256_KEY_SIZE) {
    return false;
  }
  
  g_encryption_key = key;
  return true;
}

std::string encryption::get_encryption_key() {
  return g_encryption_key;
}

bool encryption::encrypt_text(const std::string& plaintext, std::string& ciphertext) {
  if (!g_encryption_enabled || g_encryption_key.empty()) {
    return false;
  }
  
  std::vector<uint8_t> data(plaintext.begin(), plaintext.end());
  std::vector<uint8_t> encrypted_data;
  
  if (!encrypt_data(data.data(), data.size(), encrypted_data)) {
    return false;
  }
  
  ciphertext.assign(encrypted_data.begin(), encrypted_data.end());
  return true;
}

bool encryption::decrypt_text(const std::string& ciphertext, std::string& plaintext) {
  if (!g_encryption_enabled || g_encryption_key.empty()) {
    return false;
  }
  
  std::vector<uint8_t> data(ciphertext.begin(), ciphertext.end());
  std::vector<uint8_t> decrypted_data;
  
  if (!decrypt_data(data.data(), data.size(), decrypted_data)) {
    return false;
  }
  
  plaintext.assign(decrypted_data.begin(), decrypted_data.end());
  return true;
}

bool encryption::encrypt_data(const void* data, size_t data_size, std::vector<uint8_t>& encrypted_data) {
  if (!g_encryption_enabled || g_encryption_key.empty() || !data || data_size == 0) {
    return false;
  }
  
  try {
    // Initialize OpenSSL
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
    
    // Create EVP context
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
      return false;
    }
    
    // Generate IV
    std::vector<uint8_t> iv(AES_BLOCK_SIZE);
    if (RAND_bytes(iv.data(), iv.size()) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    // Set up encryption
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, 
                           reinterpret_cast<const unsigned char*>(g_encryption_key.c_str()), 
                           iv.data()) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    // Pad the data
    std::vector<uint8_t> padded_data(data_size);
    memcpy(padded_data.data(), data, data_size);
    padded_data = pad(padded_data);
    
    // Allocate space for encrypted data
    encrypted_data.resize(iv.size() + padded_data.size() + AES_BLOCK_SIZE);
    size_t encrypted_size = 0;
    size_t final_size = 0;
    
    // Write IV first
    memcpy(encrypted_data.data(), iv.data(), iv.size());
    encrypted_size += iv.size();
    
    // Encrypt data
    if (EVP_EncryptUpdate(ctx, 
                          encrypted_data.data() + encrypted_size, 
                          reinterpret_cast<int*>(&final_size), 
                          padded_data.data(), 
                          padded_data.size()) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    encrypted_size += final_size;
    
    // Finalize encryption
    if (EVP_EncryptFinal_ex(ctx, 
                            encrypted_data.data() + encrypted_size, 
                            reinterpret_cast<int*>(&final_size)) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    encrypted_size += final_size;
    
    // Resize to actual size
    encrypted_data.resize(encrypted_size);
    
    // Clean up
    EVP_CIPHER_CTX_free(ctx);
    
    return true;
  } catch (const std::exception& e) {
    return false;
  }
}

bool encryption::decrypt_data(const void* encrypted_data, size_t encrypted_size, std::vector<uint8_t>& decrypted_data) {
  if (!g_encryption_enabled || g_encryption_key.empty() || !encrypted_data || encrypted_size < AES_BLOCK_SIZE) {
    return false;
  }
  
  try {
    // Initialize OpenSSL
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
    
    // Create EVP context
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
      return false;
    }
    
    // Extract IV
    std::vector<uint8_t> iv(AES_BLOCK_SIZE);
    memcpy(iv.data(), encrypted_data, iv.size());
    
    // Set up decryption
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, 
                           reinterpret_cast<const unsigned char*>(g_encryption_key.c_str()), 
                           iv.data()) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    // Allocate space for decrypted data
    decrypted_data.resize(encrypted_size - iv.size() + AES_BLOCK_SIZE);
    size_t decrypted_size = 0;
    size_t final_size = 0;
    
    // Decrypt data
    if (EVP_DecryptUpdate(ctx, 
                          decrypted_data.data(), 
                          reinterpret_cast<int*>(&final_size), 
                          reinterpret_cast<const unsigned char*>(encrypted_data) + iv.size(), 
                          encrypted_size - iv.size()) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    decrypted_size += final_size;
    
    // Finalize decryption
    if (EVP_DecryptFinal_ex(ctx, 
                            decrypted_data.data() + decrypted_size, 
                            reinterpret_cast<int*>(&final_size)) != 1) {
      EVP_CIPHER_CTX_free(ctx);
      return false;
    }
    
    decrypted_size += final_size;
    
    // Unpad the data
    decrypted_data = unpad(decrypted_data);
    
    // Clean up
    EVP_CIPHER_CTX_free(ctx);
    
    return true;
  } catch (const std::exception& e) {
    return false;
  }
}

} // namespace clip

#endif // CLIP_ENABLE_ENCRYPTION

#ifdef HAVE_XCB_XLIB_H
static int g_x11_timeout = 1000;
void set_x11_wait_timeout(int msecs) { g_x11_timeout = msecs; }
int get_x11_wait_timeout() { return g_x11_timeout; }
#else
void set_x11_wait_timeout(int) { }
int get_x11_wait_timeout() { return 1000; }
#endif

} // namespace clip
