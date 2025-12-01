// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_LOG_H_INCLUDED
#define CLIP_LOG_H_INCLUDED
#pragma once

#include <string>
#include <source_location>

namespace clip {

// ======================================================================
// Log levels
// ======================================================================

enum class LogLevel {
  DEBUG,
  INFO,
  WARN,
  ERROR,
};

// ======================================================================
// Logging functions
// ======================================================================

using log_handler = void (*)(LogLevel level,
                               const std::string& message,
                               const std::source_location& loc);

void set_log_handler(log_handler handler);
log_handler get_log_handler();

void set_log_level(LogLevel level);
LogLevel get_log_level();

void log_message(LogLevel level,
                  const std::string& message,
                  const std::source_location& loc = std::source_location::current());

// ======================================================================
// Log macros
// ======================================================================

#if !defined(CLIP_LOG_LEVEL)
#define CLIP_LOG_LEVEL clip::LogLevel::INFO
#endif

#define CLIP_LOG(level, message) \
  do { \
    if (level >= clip::get_log_level()) { \
      clip::log_message(level, message); \
    } \
  } while (false)

#define CLIP_DEBUG(message) CLIP_LOG(clip::LogLevel::DEBUG, message)
#define CLIP_INFO(message)  CLIP_LOG(clip::LogLevel::INFO, message)
#define CLIP_WARN(message)  CLIP_LOG(clip::LogLevel::WARN, message)
#define CLIP_ERROR(message) CLIP_LOG(clip::LogLevel::ERROR, message)

} // namespace clip

#endif // CLIP_LOG_H_INCLUDED