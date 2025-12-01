// Clip Library
// Copyright (c) 2015-2022 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include "clip_error.h"
#include "clip_log.h"

namespace clip {

unsigned long image_spec::required_data_size() const
{
  unsigned long n = (bytes_per_row * height);

  // For 24bpp we add some extra space to access the last pixel (3
  // bytes) as an uint32_t
  if (bits_per_pixel == 24) {
    if ((n % 4) > 0)
      n += 4 - (n % 4);
    else
      ++n;
  }

  return n;
}

image::image()
  : m_own_data(false),
    m_data(nullptr)
{
}

image::image(const image_spec& spec)
  : m_own_data(true),
    m_data(nullptr),
    m_spec(spec) {
  CLIP_DEBUG("image::image called with spec width=" << spec.width << ", height=" << spec.height << ", bpp=" << spec.bits_per_pixel);
  
  std::size_t n = spec.required_data_size();
  m_data = new (std::nothrow) char[n];
  if (!m_data) {
    CLIP_ERROR(ErrorCode::MemoryAllocationFailed, "Failed to allocate memory for image data");
    m_own_data = false;
  }
}
}

image::image(const void* data, const image_spec& spec)
  : m_own_data(false),
    m_data((char*)data),
    m_spec(spec) {
  CLIP_DEBUG("image::image called with data pointer=" << data << ", spec width=" << spec.width << ", height=" << spec.height << ", bpp=" << spec.bits_per_pixel);
  
  if (!data) {
    CLIP_ERROR(ErrorCode::NullPointer, "Image data pointer is null");
    m_data = nullptr;
  }
}

image::image(const image& image)
  : m_own_data(false),
    m_data(nullptr),
    m_spec(image.m_spec) {
  copy_image(image);
}

image::image(image&& image)
  : m_own_data(false),
    m_data(nullptr) {
  move_image(std::move(image));
}

image::~image() {
  reset();
}

image& image::operator=(const image& image) {
  copy_image(image);
  return *this;
}

image& image::operator=(image&& image) {
  move_image(std::move(image));
  return *this;
}

void image::reset() {
  if (m_own_data) {
    delete[] m_data;
    m_own_data = false;
    m_data = nullptr;
  }
}

void image::copy_image(const image& image) {
  CLIP_DEBUG("image::copy_image called");
  
  reset();

  m_spec = image.spec();
  std::size_t n = m_spec.required_data_size();

  m_own_data = true;
  m_data = new (std::nothrow) char[n];
  if (!m_data) {
    CLIP_ERROR(ErrorCode::MemoryAllocationFailed, "Failed to allocate memory for image copy");
    m_own_data = false;
    return;
  }
  
  if (image.data()) {
    std::copy(image.data(),
              image.data()+n,
              m_data);
  } else {
    CLIP_WARN("Copying image with null data pointer");
    std::memset(m_data, 0, n);
  }
}

void image::move_image(image&& image) {
  std::swap(m_own_data, image.m_own_data);
  std::swap(m_data, image.m_data);
  std::swap(m_spec, image.m_spec);
}

bool image::is_valid() const {
  if (!m_data) {
    CLIP_DEBUG("image::is_valid called: m_data is null");
    return false;
  }
  
  if (m_spec.width == 0 || m_spec.height == 0) {
    CLIP_DEBUG("image::is_valid called: width or height is zero");
    return false;
  }
  
  if (m_spec.bits_per_pixel != 24 && m_spec.bits_per_pixel != 32) {
    CLIP_DEBUG("image::is_valid called: bits_per_pixel is not 24 or 32");
    return false;
  }
  
  if (m_spec.bytes_per_row == 0) {
    CLIP_DEBUG("image::is_valid called: bytes_per_row is zero");
    return false;
  }
  
  std::size_t required_size = m_spec.required_data_size();
  if (required_size == 0) {
    CLIP_DEBUG("image::is_valid called: required_data_size is zero");
    return false;
  }
  
  CLIP_DEBUG("image::is_valid called: image is valid");
  return true;
}

} // namespace clip
