// Clip Library - Synchronization Module Implementation
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip_sync.h"
#include "clip.h"
#include <random>
#include <sstream>
#include <iomanip>

namespace clip {

namespace {

// Mock implementation for device ID generation
device_id generate_random_device_id() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);
  
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (int i = 0; i < 16; ++i) {
    ss << std::setw(2) << dis(gen);
    if (i == 3 || i == 5 || i == 7 || i == 9) {
      ss << '-';
    }
  }
  return ss.str();
}

} // anonymous namespace

timestamp current_timestamp() {
  return std::chrono::system_clock::now();
}

std::string timestamp_to_string(const timestamp& ts) {
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(ts.time_since_epoch()).count();
  return std::to_string(ms);
}

timestamp string_to_timestamp(const std::string& s) {
  auto ms = std::stoll(s);
  return timestamp(std::chrono::milliseconds(ms));
}

device_id generate_device_id() {
  return generate_random_device_id();
}

// Sync manager implementation

class sync_manager::impl {
public:
  impl(const device_id& id) : m_device_id(id), 
                              m_strategy(conflict_strategy::latest_modification),
                              m_device_priority(0),
                              m_running(false) {}
  
  bool start() {
    // Mock implementation: in real scenario, this would start network services
    m_running = true;
    return true;
  }
  
  void stop() {
    m_running = false;
  }
  
  void set_conflict_strategy(conflict_strategy strategy) {
    m_strategy = strategy;
  }
  
  void set_device_priority(int priority) {
    m_device_priority = priority;
  }
  
  void set_manual_conflict_resolver(manual_conflict_resolver resolver) {
    m_manual_resolver = resolver;
  }
  
  void set_data_received_callback(data_received_callback callback) {
    m_data_received_callback = callback;
  }
  
  bool send_clipboard_data() {
    if (!m_running) return false;
    
    // Collect current clipboard data
    sync_data data;
    data.source_device = m_device_id;
    data.mod_time = current_timestamp();
    data.priority = m_device_priority;
    
    lock l;
    if (l.locked()) {
      #if CLIP_ENABLE_LIST_FORMATS
      auto formats = l.list_formats();
      for (const auto& fmt_info : formats) {
        if (fmt_info.id != empty_format()) {
          size_t len = l.get_data_length(fmt_info.id);
          if (len > 0) {
            std::vector<char> buf(len);
            if (l.get_data(fmt_info.id, buf.data(), len)) {
              data.format_names.push_back(fmt_info.name);
              data.data.push_back(std::move(buf));
            }
          }
        }
      }
      #endif
      
      if (l.is_convertible(text_format())) {
        data.type = "text";
      } else if (l.is_convertible(image_format())) {
        data.type = "image";
      } else {
        data.type = "custom";
      }
      
      // Mock: in real scenario, this would send data over network
      return true;
    }
    
    return false;
  }
  
  bool receive_data(const sync_data& data) {
    if (!m_running) return false;
    
    // Conflict resolution
    std::vector<sync_data> conflicting_data;
    conflicting_data.push_back(data);
    
    conflict_resolution_result result;
    
    switch (m_strategy) {
      case conflict_strategy::latest_modification:
        result = resolve_by_latest_modification(conflicting_data);
        break;
        
      case conflict_strategy::device_priority:
        result = resolve_by_device_priority(conflicting_data);
        break;
        
      case conflict_strategy::manual_selection:
        if (m_manual_resolver) {
          result = m_manual_resolver(conflicting_data);
        } else {
          // Fallback to latest modification if no manual resolver
          result = resolve_by_latest_modification(conflicting_data);
        }
        break;
    }
    
    if (result.resolved) {
      // Update local clipboard with winning data
      lock l;
      if (l.locked()) {
        l.clear();
        
        for (size_t i = 0; i < result.winning_data.format_names.size(); ++i) {
          format fmt = register_format(result.winning_data.format_names[i]);
          l.set_data(fmt, 
                    result.winning_data.data[i].data(), 
                    result.winning_data.data[i].size());
        }
        
        if (m_data_received_callback) {
          m_data_received_callback(result.winning_data);
        }
        
        return true;
      }
    }
    
    return false;
  }
  
  std::vector<device_id> get_connected_devices() const {
    // Mock implementation: return empty list
    return {};
  }
  
  device_trust_level get_device_trust_level(const device_id& device) const {
    // Mock implementation: return trusted by default
    return device_trust_level::trusted;
  }
  
  void set_device_trust_level(const device_id& device, device_trust_level level) {
    // Mock implementation: do nothing
  }
  
private:
  conflict_resolution_result resolve_by_latest_modification(const std::vector<sync_data>& data_list) {
    conflict_resolution_result result;
    if (data_list.empty()) {
      result.resolved = false;
      return result;
    }

    // Find the latest modification time
    auto latest_it = std::max_element(data_list.begin(), data_list.end(),
      [](const sync_data& a, const sync_data& b) {
        return a.mod_time < b.mod_time;
      });

    result.winning_data = *latest_it;
    result.resolved = true;

    // Check if there are multiple data with the same latest timestamp
    auto latest_time = latest_it->mod_time;
    int count = 0;
    for (const auto& data : data_list) {
      if (data.mod_time == latest_time) {
        count++;
      }
    }

    if (count > 1) {
      // If multiple data have the same timestamp, use device ID as tiebreaker
      for (const auto& data : data_list) {
        if (data.mod_time == latest_time && data.source_device < result.winning_data.source_device) {
          result.winning_data = data;
        }
      }
    }

    // Collect all conflicting data except the winner
    for (const auto& data : data_list) {
      if (data.source_device != result.winning_data.source_device ||
          data.mod_time != result.winning_data.mod_time) {
        result.conflicting_data.push_back(data);
      }
    }

    return result;
  }
  
  conflict_resolution_result resolve_by_device_priority(const std::vector<sync_data>& data_list) {
    conflict_resolution_result result;
    if (data_list.empty()) {
      result.resolved = false;
      return result;
    }
    
    // Find the data with the highest priority
    auto it = std::max_element(data_list.begin(), data_list.end(),
                              [](const sync_data& a, const sync_data& b) {
                                if (a.priority == b.priority) {
                                  // Use device ID as tiebreaker for same priority
                                  return a.source_device < b.source_device;
                                }
                                return a.priority < b.priority;
                              });
    
    result.winning_data = *it;
    result.resolved = true;
    
    // Collect all conflicting data except the winner
    for (const auto& data : data_list) {
      if (data.priority != result.winning_data.priority || data.source_device != result.winning_data.source_device) {
        result.conflicting_data.push_back(data);
      }
    }
    return result;
  }
  
  device_id m_device_id;
  conflict_strategy m_strategy;
  int m_device_priority;
  manual_conflict_resolver m_manual_resolver;
  data_received_callback m_data_received_callback;
  bool m_running;
};

sync_manager::sync_manager(const device_id& id)
  : p(new impl(id)) {
}

sync_manager::~sync_manager() = default;

bool sync_manager::start() {
  return p->start();
}

void sync_manager::stop() {
  p->stop();
}

void sync_manager::set_conflict_strategy(conflict_strategy strategy) {
  p->set_conflict_strategy(strategy);
}

void sync_manager::set_device_priority(int priority) {
  p->set_device_priority(priority);
}

void sync_manager::set_manual_conflict_resolver(manual_conflict_resolver resolver) {
  p->set_manual_conflict_resolver(resolver);
}

void sync_manager::set_data_received_callback(data_received_callback callback) {
  p->set_data_received_callback(callback);
}

bool sync_manager::send_clipboard_data() {
  return p->send_clipboard_data();
}

bool sync_manager::receive_data(const sync_data& data) {
  return p->receive_data(data);
}

std::vector<device_id> sync_manager::get_connected_devices() const {
  return p->get_connected_devices();
}

} // namespace clip