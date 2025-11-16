// Clip Library - AI Module
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_AI_H_INCLUDED
#define CLIP_AI_H_INCLUDED
#pragma once

#include "clip.h"
#include <string>
#include <vector>
#include <functional>

namespace clip {

// ======================================================================
// AI Processing Types
// ======================================================================

enum class ai_processing_type {
  none,
  text_translation,
  image_to_table,
  code_syntax_highlight
};

enum class ai_language {
  auto_detect,
  english,
  chinese_simplified,
  chinese_traditional,
  spanish,
  french,
  german,
  japanese,
  korean
};

enum class ai_table_format {
  csv,
  excel,
  json
};

enum class ai_code_language {
  auto_detect,
  c_cpp,
  java,
  python,
  javascript,
  typescript,
  html,
  css,
  go,
  rust
};

struct ai_processing_result {
  bool success;
  std::string processed_content;
  std::string original_content;
  ai_processing_type processing_type;
  std::string error_message;
};

// ======================================================================
// AI Configuration
// ======================================================================

struct ai_config {
  ai_language default_translation_language = ai_language::english;
  ai_table_format default_table_format = ai_table_format::csv;
  ai_code_language default_code_language = ai_code_language::auto_detect;
  bool auto_process_images = true;
  bool auto_translate_text = false;
  bool auto_highlight_code = true;
  size_t max_memory_usage = 50 * 1024 * 1024; // 50MB
  size_t max_processing_time_ms = 500;
};

// ======================================================================
// AI Processor
// ======================================================================

class ai_processor {
public:
  ai_processor();
  ~ai_processor();

  // Initialize AI model
  bool initialize(const ai_config& config = ai_config());
  
  // Shutdown AI model
  void shutdown();
  
  // Check if AI model is initialized
  bool is_initialized() const;
  
  // Process clipboard content automatically based on configuration
  ai_processing_result process_clipboard_content();
  
  // Process text content with specified type
  ai_processing_result process_text(const std::string& text, ai_processing_type type);
  
  // Process image content with specified type
  ai_processing_result process_image(const image& img, ai_processing_type type);
  
  // Set AI configuration
  void set_config(const ai_config& config);
  
  // Get current AI configuration
  const ai_config& get_config() const;

private:
  class impl;
  std::unique_ptr<impl> p;
};

// ======================================================================
// Utility Functions
// ======================================================================

std::string ai_language_to_string(ai_language lang);
ai_language string_to_ai_language(const std::string& s);
std::string ai_table_format_to_string(ai_table_format fmt);
ai_table_format string_to_ai_table_format(const std::string& s);
std::string ai_code_language_to_string(ai_code_language lang);
ai_code_language string_to_ai_code_language(const std::string& s);

} // namespace clip

#endif // CLIP_AI_H_INCLUDED