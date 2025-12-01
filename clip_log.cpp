// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip_log.h"
#include <iostream>
#include <mutex>

namespace clip {

namespace {

log_handler g_log_handler = nullptr;
LogLevel g_log_level = LogLevel::INFO;
std::mutex g_log_mutex;

std::string log_level_to_string(LogLevel level) {
  switch (level) {
    case LogLevel::DEBUG: return "DEBUG"; 
    case LogLevel::INFO: return "INFO"; 
    case LogLevel::WARN: return "WARN"; 
    case LogLevel::ERROR: return "ERROR"; 
    default: return "UNKNOWN"; 
  }
}

#include <chrono>
#include <ctime>
#include <source_location>

void default_log_handler(LogLevel level, const std::string& message, const std::source_location& loc) {
  // 格式化日志信息，包含时间戳和源代码位置
  std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  char time_str[26];
  ctime_s(time_str, sizeof(time_str), &now);
  time_str[24] = ' '; // 移除换行符
  time_str[25] = '\0';
  
  std::cerr << time_str << "[" << log_level_to_string(level) << "] " << message 
            << " (" << loc.file_name() << ":" << loc.line() << ", " << loc.function_name() << ")" << std::endl;
}

void log_message(LogLevel level, const std::string& message, const std::source_location& loc = std::source_location::current()) {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  
  auto handler = g_log_handler ? g_log_handler : default_log_handler;
  if (level >= g_log_level) {
    handler(level, message, loc);
  }
}

} // anonymous namespace

// ======================================================================
// Logging functions implementation
// ======================================================================

void set_log_handler(log_handler f) {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  g_log_handler = f;
}

log_handler get_log_handler() {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  return g_log_handler;
}

void set_log_level(LogLevel level) {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  g_log_level = level;
}

LogLevel get_log_level() {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  return g_log_level;
}

} // namespace clip