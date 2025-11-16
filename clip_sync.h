// Clip Library - Synchronization Module
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_SYNC_H_INCLUDED
#define CLIP_SYNC_H_INCLUDED
#pragma once

#include "clip.h"
#include <string>
#include <vector>
#include <chrono>
#include <functional>

namespace clip {

// ======================================================================
// Synchronization Types
// ======================================================================

typedef std::string device_id;
typedef std::chrono::system_clock::time_point timestamp;

struct sync_data {
  device_id source_device;
  timestamp mod_time;
  std::vector<std::string> format_names;
  std::vector<std::vector<char>> data;
  std::string type;
  int priority;
};

// ======================================================================
// Conflict Resolution Strategies
// ======================================================================

enum class device_trust_level {
  untrusted,
  trusted,
  verified
};

enum class conflict_strategy {
  latest_modification,
  device_priority,
  manual_selection
};

struct conflict_resolution_result {
  bool resolved;
  sync_data winning_data;
  std::vector<sync_data> conflicting_data;
};

// ======================================================================
// Synchronization Callback Types
// ======================================================================
typedef std::function<void(const sync_data&)> data_received_callback;
typedef std::function<conflict_resolution_result(const std::vector<sync_data>&)> manual_conflict_resolver;

// ======================================================================
// Synchronization Manager
// ======================================================================

class sync_manager {
public:
  sync_manager(const device_id& id);
  ~sync_manager();

  // Start synchronization service
  bool start();
  
  // Stop synchronization service  
  void stop();
  
  // Set conflict resolution strategy
  void set_conflict_strategy(conflict_strategy strategy);
  
  // Set device priority (used with device_priority strategy)
  void set_device_priority(int priority);
  
  // Register manual conflict resolver (used with manual_selection strategy)
  void set_manual_conflict_resolver(manual_conflict_resolver resolver);
  
  // Register data received callback
  void set_data_received_callback(data_received_callback callback);
  
  // Send current clipboard data to all devices
  bool send_clipboard_data();
  
  // Receive data from other devices
  bool receive_data(const sync_data& data);
  
  // Get list of connected devices
  std::vector<device_id> get_connected_devices() const;
  
  // Device trust management
  device_trust_level get_device_trust_level(const device_id& device) const;
  void set_device_trust_level(const device_id& device, device_trust_level level);

private:
  class impl;
  std::unique_ptr<impl> p;
};

// ======================================================================
// Utility Functions
// ======================================================================

timestamp current_timestamp();
std::string timestamp_to_string(const timestamp& ts);
timestamp string_to_timestamp(const std::string& s);
device_id generate_device_id();

} // namespace clip

#endif // CLIP_SYNC_H_INCLUDED