// Clip Library - Comprehensive Example
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include <iostream>
#include <string>

int main() {
  // Initialize all modules
  
  // 1. Synchronization module
  std::cout << "=== Initializing Synchronization Module ===\n";
  clip::device_id my_device_id = clip::generate_device_id();
  clip::sync_manager sync_mgr(my_device_id);
  sync_mgr.set_conflict_strategy(clip::conflict_strategy::latest_modification);
  sync_mgr.set_device_priority(100); // High priority for this device
  
  // Set data received callback
  sync_mgr.set_data_received_callback([](const clip::sync_data& data) {
    std::cout << "Received clipboard data from device: " << data.source_device << std::endl;
    std::cout << "Data type: " << data.type << std::endl;
    std::cout << "Number of formats: " << data.formats.size() << std::endl;
  });
  
  if (sync_mgr.start()) {
    std::cout << "✓ Synchronization service started\n";
  } else {
    std::cout << "✗ Failed to start synchronization service\n";
  }
  
  // 2. AI processing module
  std::cout << "\n=== Initializing AI Processing Module ===\n";
  clip::ai_processor ai_proc;
  clip::ai_config ai_cfg;
  ai_cfg.auto_translate_text = false;
  ai_cfg.auto_process_images = true;
  ai_cfg.auto_highlight_code = true;
  ai_cfg.max_memory_usage = 50 * 1024 * 1024; // 50MB
  ai_cfg.max_processing_time_ms = 500;
  
  if (ai_proc.initialize(ai_cfg)) {
    std::cout << "✓ AI processor initialized\n";
  } else {
    std::cout << "✗ Failed to initialize AI processor\n";
  }
  
  // 3. Security & Audit module
  std::cout << "\n=== Initializing Security & Audit Module ===\n";
  clip::security_manager sec_mgr;
  clip::security_config sec_cfg;
  sec_cfg.enable_audit = true;
  sec_cfg.encrypt_audit_logs = true;
  sec_cfg.enable_sensitive_info_detection = true;
  sec_cfg.enable_process_permissions = true;
  
  if (sec_mgr.initialize(sec_cfg)) {
    std::cout << "✓ Security manager initialized\n";
  } else {
    std::cout << "✗ Failed to initialize security manager\n";
  }
  
  // Set audit callback
  sec_mgr.set_audit_callback([](const clip::audit_record& record) {
    std::cout << "Audit: " << clip::audit_operation_type_to_string(record.operation) 
              << " - " << clip::audit_result_to_string(record.result) 
              << " (" << record.process_name << ")\n";
  });
  
  // Test 1: Basic clipboard operations with security audit
  std::cout << "\n=== Test 1: Basic Clipboard Operations ===\n";
  
  // Set text to clipboard
  std::string test_text = "Hello, Clipboard!";
  if (clip::set_text(test_text)) {
    std::cout << "✓ Set clipboard text: " << test_text << std::endl;
    
    // Get text from clipboard
    std::string get_text;
    if (clip::get_text(get_text)) {
      std::cout << "✓ Got clipboard text: " << get_text << std::endl;
    } else {
      std::cout << "✗ Failed to get clipboard text\n";
    }
  } else {
    std::cout << "✗ Failed to set clipboard text\n";
  }
  
  // Test 2: AI processing
  std::cout << "\n=== Test 2: AI Processing ===\n";
  
  // Test code syntax highlighting
  std::string code_text = "int main() {\n  std::cout << \"Hello\";\n  return 0;\n}";
  clip::set_text(code_text);
  
  clip::ai_processing_result ai_result = ai_proc.process_clipboard_content();
  if (ai_result.success) {
    std::cout << "✓ AI processing completed\n";
    std::cout << "Processing type: " << (ai_result.processing_type == clip::ai_processing_type::code_syntax_highlight ? "code_syntax_highlight" : "none") << std::endl;
    std::cout << "Processed content: " << ai_result.processed_content << std::endl;
  } else {
    std::cout << "✗ AI processing failed: " << ai_result.error_message << std::endl;
  }
  
  // Test 3: Sensitive information detection
  std::cout << "\n=== Test 3: Sensitive Information Detection ===\n";
  
  std::string sensitive_text = "My password is: MySecurePass123 and my API key is: sk_test_1234567890abcdef";
  clip::sensitive_info_type sens_type;
  std::string redacted_text;
  
  if (sec_mgr.detect_sensitive_info(sensitive_text, sens_type, redacted_text)) {
    std::cout << "✓ Sensitive information detected: " << clip::sensitive_info_type_to_string(sens_type) << std::endl;
    std::cout << "Original: " << sensitive_text << std::endl;
    std::cout << "Redacted: " << redacted_text << std::endl;
  } else {
    std::cout << "✗ No sensitive information detected\n";
  }
  
  // Test 4: Synchronization
  std::cout << "\n=== Test 4: Synchronization ===\n";
  
  // Send current clipboard data
  if (sync_mgr.send_clipboard_data()) {
    std::cout << "✓ Clipboard data sent for synchronization\n";
  } else {
    std::cout << "✗ Failed to send clipboard data\n";
  }
  
  // Get connected devices
  auto devices = sync_mgr.get_connected_devices();
  std::cout << "Connected devices: " << devices.size() << std::endl;
  for (const auto& device : devices) {
    std::cout << "  - " << device << std::endl;
  }
  
  // Test 5: Audit logs
  std::cout << "\n=== Test 5: Audit Logs ===\n";
  
  auto logs = sec_mgr.get_audit_logs();
  std::cout << "Total audit records: " << logs.size() << std::endl;
  for (size_t i = 0; i < std::min(logs.size(), (size_t)5); ++i) {
    const auto& log = logs[i];
    std::cout << "  Log " << i+1 << ": " << clip::audit_operation_type_to_string(log.operation) 
              << " - " << log.data_summary << std::endl;
  }
  
  // Cleanup
  sync_mgr.stop();
  ai_proc.shutdown();
  sec_mgr.shutdown();
  
  std::cout << "\n=== All tests completed ===\n";
  
  return 0;
}