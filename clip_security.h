// Clip Library - Security & Audit Module
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_SECURITY_H_INCLUDED
#define CLIP_SECURITY_H_INCLUDED
#pragma once

#include "clip.h"
#include <string>
#include <vector>
#include <chrono>
#include <functional>
#include <unordered_set>

namespace clip {

// ======================================================================
// Audit Types
// ======================================================================

typedef std::string process_id;
typedef std::string session_id;

enum class audit_operation_type {
  read,
  write,
  clear,
  sync_in,
  sync_out
};

enum class audit_result {
  success,
  blocked,
  modified,
  error
};

struct audit_record {
  session_id session;
  std::chrono::system_clock::time_point timestamp;
  process_id process;
  std::string process_name;
  audit_operation_type operation;
  std::vector<format> formats;
  std::string data_summary;
  audit_result result;
  std::string details;
};

// ======================================================================
// Sensitive Information Types
// ======================================================================

enum class sensitive_info_type {
  password,
  credit_card,
  id_card,
  api_key,
  bank_account,
  email,
  phone_number,
  other
};

enum class sensitive_info_action {
  allow,
  block,
  redact,
  warn
};

struct sensitive_info_rule {
  sensitive_info_type type;
  sensitive_info_action action;
  std::string pattern;
  std::string description;
};

// ======================================================================
// Process Permission Types
// ======================================================================

enum class process_permission {
  allow_all,
  deny_all,
  allow_read_only,
  allow_write_only,
  allow_specific_formats
};

struct process_rule {
  process_id process;
  std::string process_name;
  process_permission permission;
  std::vector<format> allowed_formats;
  std::string description;
};

// ======================================================================
// Security Configuration
// ======================================================================

struct security_config {
  bool enable_audit = true;
  bool encrypt_audit_logs = true;
  bool enable_sensitive_info_detection = true;
  bool enable_process_permissions = true;
  std::string audit_log_path;
  std::string encryption_key;
  std::vector<sensitive_info_rule> sensitive_info_rules;
  std::vector<process_rule> process_rules;
  std::unordered_set<process_id> trusted_processes;
};

// ======================================================================
// Audit Callback Types
// ======================================================================
typedef std::function<void(const audit_record&)> audit_callback;
typedef std::function<bool(const audit_record&)> pre_operation_callback;
typedef std::function<void(const audit_record&)> post_operation_callback;

typedef std::function<bool(const std::string& content, sensitive_info_type& type, std::string& redacted_content)> custom_sensitive_detector;

// ======================================================================
// Security Manager
// ======================================================================

class security_manager {
public:
  security_manager();
  ~security_manager();

  // Initialize security system
  bool initialize(const security_config& config = security_config());
  
  // Shutdown security system
  void shutdown();
  
  // Check if security system is initialized
  bool is_initialized() const;
  
  // Process pre-operation (return false to block)
  bool pre_operation(const audit_record& record);
  
  // Process post-operation
  void post_operation(const audit_record& record);
  
  // Detect sensitive information
  bool detect_sensitive_info(const std::string& content, sensitive_info_type& type, std::string& redacted_content);
  
  // Check process permissions
  bool check_process_permission(const process_id& pid, const std::string& process_name, audit_operation_type op, format fmt = 0);
  
  // Set configuration
  void set_config(const security_config& config);
  
  // Get configuration
  const security_config& get_config() const;
  
  // Register callbacks
  void set_audit_callback(audit_callback callback);
  void set_pre_operation_callback(pre_operation_callback callback);
  void set_post_operation_callback(post_operation_callback callback);
  
  // Register custom sensitive detector
  void set_custom_sensitive_detector(custom_sensitive_detector detector);
  
  // Get audit logs
  std::vector<audit_record> get_audit_logs(const session_id& session = "") const;
  
  // Clear audit logs
  bool clear_audit_logs(const session_id& session = "");

private:
  class impl;
  std::unique_ptr<impl> p;
};

// ======================================================================
// Utility Functions
// ======================================================================

session_id generate_session_id();
std::string process_id_to_string(process_id pid);
std::string audit_operation_type_to_string(audit_operation_type type);
std::string audit_result_to_string(audit_result result);
std::string sensitive_info_type_to_string(sensitive_info_type type);
std::string sensitive_info_action_to_string(sensitive_info_action action);
std::string process_permission_to_string(process_permission perm);

} // namespace clip

#endif // CLIP_SECURITY_H_INCLUDED