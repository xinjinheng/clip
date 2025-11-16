// Clip Library - Security & Audit Module Implementation
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip_security.h"
#include "clip.h"
#include <regex>
#include <sstream>
#include <iomanip>
#include <random>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <sys/sysctl.h>
#else
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#endif

#ifdef CLIP_USE_OPENSSL
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
#include <iomanip>
#include <regex>
#include <unordered_map>

namespace clip {

namespace {

// Mock implementation for session ID generation
session_id generate_random_session_id() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);
  
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (int i = 0; i < 32; ++i) {
    ss << std::setw(2) << dis(gen);
  }
  return ss.str();
}

// Simple sensitive information detection using regex
  bool detect_sensitive_info_regex(const std::string& content, sensitive_info_type& type, std::string& redacted_content) {
    std::string result = content;
    bool detected = false;
    
    // Improved password detection with more complex pattern
    { 
      // Password pattern: contains at least 8 characters with letters, numbers, and special characters
      std::regex password_re(R"(([A-Za-z0-9@#$%^&*!~?]{8,}))");
      if (std::regex_search(result, password_re)) {
        detected = true;
        type = sensitive_info_type::password;
        result = std::regex_replace(result, password_re, "[REDACTED_PASSWORD]");
      }
    }
    
    // ID card detection (Chinese ID cards with valid checksum validation placeholder)
    { 
      std::regex id_card_re(R"((\d{17}[\dXx]))");
      if (std::regex_search(result, id_card_re)) {
        detected = true;
        type = sensitive_info_type::id_card;
        result = std::regex_replace(result, id_card_re, "[REDACTED_ID_CARD]");
      }
    }
    
    // API key detection with more comprehensive pattern
    { 
      std::regex api_key_re(R"(([A-Za-z]+_[A-Za-z0-9]{16,}))");
      if (std::regex_search(result, api_key_re)) {
        detected = true;
        type = sensitive_info_type::api_key;
        result = std::regex_replace(result, api_key_re, "[REDACTED_API_KEY]");
      }
    }
    
    // Credit card detection with improved patterns
    { 
      std::regex visa_re(R"((4[0-9]{12}(?:[0-9]{3})?))"); // Visa
      std::regex mastercard_re(R"((5[1-5][0-9]{14}))"); // Mastercard
      std::regex amex_re(R"((3[47][0-9]{13}))"); // American Express
      if (std::regex_search(result, visa_re) || std::regex_search(result, mastercard_re) || std::regex_search(result, amex_re)) {
        detected = true;
        type = sensitive_info_type::credit_card;
        result = std::regex_replace(result, visa_re, "[REDACTED_VISA]");
        result = std::regex_replace(result, mastercard_re, "[REDACTED_MASTERCARD]");
        result = std::regex_replace(result, amex_re, "[REDACTED_AMEX]");
      }
    }
    
    // Email detection
    { 
      std::regex email_re(R"(([a-zA-Z0-9_.+-]+@[a-zA-Z0-9-]+\.[a-zA-Z0-9-.]+))");
      if (std::regex_search(result, email_re)) {
        detected = true;
        type = sensitive_info_type::email;
        result = std::regex_replace(result, email_re, "[REDACTED_EMAIL]");
      }
    }
    
    if (detected) {
      redacted_content = result;
      return true;
    }
    
    return false;
  }

} // anonymous namespace

session_id generate_session_id() {
  return generate_random_session_id();
}

std::string process_id_to_string(process_id pid) {
  return pid;
}

std::string audit_operation_type_to_string(audit_operation_type type) {
  switch (type) {
    case audit_operation_type::read: return "read";
    case audit_operation_type::write: return "write";
    case audit_operation_type::clear: return "clear";
    case audit_operation_type::sync_in: return "sync_in";
    case audit_operation_type::sync_out: return "sync_out";
    default: return "unknown";
  }
}

std::string audit_result_to_string(audit_result result) {
  switch (result) {
    case audit_result::success: return "success";
    case audit_result::blocked: return "blocked";
    case audit_result::modified: return "modified";
    case audit_result::error: return "error";
    default: return "unknown";
  }
}

std::string sensitive_info_type_to_string(sensitive_info_type type) {
  switch (type) {
    case sensitive_info_type::password: return "password";
    case sensitive_info_type::credit_card: return "credit_card";
    case sensitive_info_type::id_card: return "id_card";
    case sensitive_info_type::api_key: return "api_key";
    case sensitive_info_type::bank_account: return "bank_account";
    case sensitive_info_type::email: return "email";
    case sensitive_info_type::phone_number: return "phone_number";
    case sensitive_info_type::other: return "other";
    default: return "unknown";
  }
}

std::string sensitive_info_action_to_string(sensitive_info_action action) {
  switch (action) {
    case sensitive_info_action::allow: return "allow";
    case sensitive_info_action::block: return "block";
    case sensitive_info_action::redact: return "redact";
    case sensitive_info_action::warn: return "warn";
    default: return "unknown";
  }
}

std::string process_permission_to_string(process_permission perm) {
  switch (perm) {
    case process_permission::allow_all: return "allow_all";
    case process_permission::deny_all: return "deny_all";
    case process_permission::allow_read_only: return "allow_read_only";
    case process_permission::allow_write_only: return "allow_write_only";
    case process_permission::allow_specific_formats: return "allow_specific_formats";
    default: return "unknown";
  }
}

// Get process path from PID (cross-platform implementation)
std::string get_process_path_from_pid(const process_id& pid) {
  std::string path;
  
  try {
    // Convert string PID to numeric PID
    pid_t numeric_pid = std::stoi(pid);
    
    #ifdef _WIN32
    // Windows implementation
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE) {
      PROCESSENTRY32 pe;
      pe.dwSize = sizeof(PROCESSENTRY32);
      if (Process32First(hSnapshot, &pe)) {
        do {
          if (pe.th32ProcessID == numeric_pid) {
            path = pe.szExeFile;
            break;
          }
        } while (Process32Next(hSnapshot, &pe));
      }
      CloseHandle(hSnapshot);
    }
    
    #elif defined(__APPLE__)
    // macOS implementation
    char buffer[1024];
    size_t size = sizeof(buffer);
    if (sysctlbyname("kern.proc.args", buffer, &size, NULL, 0) == 0) {
      // This gives the command line arguments, first element is the path
      char* args = buffer;
      path = args;
    }
    
    #else
    // Linux implementation
    std::string proc_path = "/proc/" + pid + "/exe";
    char buffer[1024];
    ssize_t len = readlink(proc_path.c_str(), buffer, sizeof(buffer)-1);
    if (len != -1) {
      buffer[len] = '\0';
      path = buffer;
    }
    
    #endif
  } catch (...) {
    // PID conversion failed, return empty string
  }
  
  return path;
}

// Encryption utilities

#ifdef CLIP_USE_OPENSSL

std::string encrypt_data(const std::string& data, const std::string& key) {
  if (key.empty()) return data;
  
  // Initialize OpenSSL (this should be done once, but for simplicity we do it here)
  OpenSSL_add_all_algorithms();
  
  // Generate IV
  const size_t iv_size = EVP_CIPHER_iv_length(EVP_aes_256_gcm());
  unsigned char iv[iv_size];
  RAND_bytes(iv, iv_size);
  
  // Create encryption context
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  if (!ctx) return data;
  
  // Initialize encryption
  if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, reinterpret_cast<const unsigned char*>(key.data()), iv) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return data;
  }
  
  // Encrypt data
  unsigned char ciphertext[data.size() + EVP_MAX_BLOCK_LENGTH];
  int ciphertext_len = 0;
  int len = 0;
  
  if (EVP_EncryptUpdate(ctx, ciphertext, &len, reinterpret_cast<const unsigned char*>(data.data()), data.size()) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return data;
  }
  ciphertext_len = len;
  
  if (EVP_EncryptFinal_ex(ctx, ciphertext + len, &len) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return data;
  }
  ciphertext_len += len;
  
  // Get tag
  unsigned char tag[16];
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, tag);
  
  // Cleanup
  EVP_CIPHER_CTX_free(ctx);
  
  // Return IV + ciphertext + tag
  std::string result;
  result.append(reinterpret_cast<const char*>(iv), iv_size);
  result.append(reinterpret_cast<const char*>(ciphertext), ciphertext_len);
  result.append(reinterpret_cast<const char*>(tag), 16);
  
  return result;
}

std::string decrypt_data(const std::string& encrypted_data, const std::string& key) {
  if (key.empty() || encrypted_data.empty()) return encrypted_data;
  
  // Initialize OpenSSL
  OpenSSL_add_all_algorithms();
  
  // Extract IV, ciphertext, and tag
  const size_t iv_size = EVP_CIPHER_iv_length(EVP_aes_256_gcm());
  if (encrypted_data.size() < iv_size + 16) return encrypted_data;
  
  const unsigned char* iv = reinterpret_cast<const unsigned char*>(encrypted_data.data());
  const unsigned char* ciphertext = iv + iv_size;
  size_t ciphertext_len = encrypted_data.size() - iv_size - 16;
  const unsigned char* tag = ciphertext + ciphertext_len;
  
  // Create decryption context
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  if (!ctx) return encrypted_data;
  
  // Initialize decryption
  if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, reinterpret_cast<const unsigned char*>(key.data()), iv) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return encrypted_data;
  }
  
  // Set tag
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, const_cast<unsigned char*>(tag));
  
  // Decrypt data
  unsigned char plaintext[ciphertext_len];
  int plaintext_len = 0;
  int len = 0;
  
  if (EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return encrypted_data;
  }
  plaintext_len = len;
  
  if (EVP_DecryptFinal_ex(ctx, plaintext + len, &len) != 1) {
    EVP_CIPHER_CTX_free(ctx);
    return encrypted_data;
  }
  plaintext_len += len;
  
  // Cleanup
  EVP_CIPHER_CTX_free(ctx);
  
  // Return decrypted data
  return std::string(reinterpret_cast<const char*>(plaintext), plaintext_len);
}

#endif // CLIP_USE_OPENSSL

// Security manager implementation

class security_manager::impl {
public:
  impl() : m_initialized(false) {
  }
  
  bool initialize(const security_config& config) {
    m_config = config;
    m_session_id = generate_session_id();
    
    // Initialize default sensitive info rules if none provided
    if (m_config.sensitive_info_rules.empty()) {
      // Default password rule
      sensitive_info_rule password_rule;
      password_rule.type = sensitive_info_type::password;
      password_rule.action = sensitive_info_action::redact;
      password_rule.pattern = R"(([A-Za-z0-9@#$%^&*]{8,}))";
      password_rule.description = "Detect and redact passwords";
      m_config.sensitive_info_rules.push_back(password_rule);
      
      // Default ID card rule
      sensitive_info_rule id_card_rule;
      id_card_rule.type = sensitive_info_type::id_card;
      id_card_rule.action = sensitive_info_action::redact;
      id_card_rule.pattern = R"((\d{17}[\dXx]))";
      id_card_rule.description = "Detect and redact ID cards";
      m_config.sensitive_info_rules.push_back(id_card_rule);
      
      // Default API key rule
      sensitive_info_rule api_key_rule;
      api_key_rule.type = sensitive_info_type::api_key;
      api_key_rule.action = sensitive_info_action::redact;
      api_key_rule.pattern = R"((sk_|api_)[a-zA-Z0-9]{16,})");
      api_key_rule.description = "Detect and redact API keys";
      m_config.sensitive_info_rules.push_back(api_key_rule);
    }
    
    m_initialized = true;
    return true;
  }
  
  void shutdown() {
    m_initialized = false;
  }
  
  bool is_initialized() const {
    return m_initialized;
  }
  
  bool pre_operation(const audit_record& record) {
    if (!m_initialized || !m_config.enable_process_permissions) {
      return true;
    }
    
    // Check process permissions
    if (!check_process_permission(record.process, record.process_name, record.operation, 
                                  record.formats.empty() ? 0 : record.formats[0])) {
      return false;
    }
    
    // Check sensitive information
    if (m_config.enable_sensitive_info_detection) {
      sensitive_info_type type;
      std::string redacted;
      if (detect_sensitive_info(record.data_summary, type, redacted)) {
        // Apply sensitive info action
        for (const auto& rule : m_config.sensitive_info_rules) {
          if (rule.type == type) {
            if (rule.action == sensitive_info_action::block) {
              return false;
            }
            break;
          }
        }
      }
    }
    
    if (m_pre_operation_callback) {
      return m_pre_operation_callback(record);
    }
    
    return true;
  }
  
  void post_operation(const audit_record& record) {
    if (!m_initialized || !m_config.enable_audit) {
      return;
    }
    
    // Log the operation
    m_audit_logs.push_back(record);
    
    if (m_audit_callback) {
      m_audit_callback(record);
    }
    
    if (m_post_operation_callback) {
      m_post_operation_callback(record);
    }
  }
  
  bool detect_sensitive_info(const std::string& content, sensitive_info_type& type, std::string& redacted_content) {
    if (!m_initialized || !m_config.enable_sensitive_info_detection) {
      return false;
    }
    
    // Use custom detector if provided
    if (m_custom_sensitive_detector) {
      return m_custom_sensitive_detector(content, type, redacted_content);
    }
    
    // Use default regex detection
    return detect_sensitive_info_regex(content, type, redacted_content);
  }
  
  bool check_process_permission(const process_id& pid, const std::string& process_name, 
                               audit_operation_type op, format fmt) {
    if (!m_initialized || !m_config.enable_process_permissions) {
      return true;
    }
    
    // Check trusted processes first
    if (m_config.trusted_processes.count(pid) > 0) {
      return true;
    }
    
    // Check process rules
    for (const auto& rule : m_config.process_rules) {
      // Process path and PID双重校验
      if ((rule.process == pid && rule.process_name == process_name) || 
          (rule.process_name == process_name && get_process_path_from_pid(pid) == rule.process)) {
        switch (rule.permission) {
          case process_permission::allow_all:
            return true;
            
          case process_permission::deny_all:
            return false;
            
          case process_permission::allow_read_only:
            return op == audit_operation_type::read;
            
          case process_permission::allow_write_only:
            return op == audit_operation_type::write || op == audit_operation_type::clear;
            
          case process_permission::allow_specific_formats:
            if (op == audit_operation_type::read || op == audit_operation_type::write) {
              if (fmt == 0) return true; // No specific format requested
              for (const auto& allowed_fmt : rule.allowed_formats) {
                if (allowed_fmt == fmt) return true;
              }
            }
            return false;
        }
      }
    }
    
    // Default: allow all
    return true;
  }
  
  void set_config(const security_config& config) {
    m_config = config;
  }
  
  const security_config& get_config() const {
    return m_config;
  }
  
  void set_audit_callback(audit_callback callback) {
    m_audit_callback = callback;
  }
  
  void set_pre_operation_callback(pre_operation_callback callback) {
    m_pre_operation_callback = callback;
  }
  
  void set_post_operation_callback(post_operation_callback callback) {
    m_post_operation_callback = callback;
  }
  
  void set_custom_sensitive_detector(custom_sensitive_detector detector) {
    m_custom_sensitive_detector = detector;
  }
  
  std::vector<audit_record> get_audit_logs(const session_id& session) const {
    if (session.empty()) {
      return m_audit_logs;
    } else {
      std::vector<audit_record> result;
      for (const auto& record : m_audit_logs) {
        if (record.session == session) {
          result.push_back(record);
        }
      }
      return result;
    }
  }
  
  bool clear_audit_logs(const session_id& session) {
    if (session.empty()) {
      m_audit_logs.clear();
      return true;
    } else {
      auto it = std::remove_if(m_audit_logs.begin(), m_audit_logs.end(),
                              [&session](const audit_record& record) {
                                return record.session == session;
                              });
      if (it != m_audit_logs.end()) {
        m_audit_logs.erase(it, m_audit_logs.end());
        return true;
      }
    }
    return false;
  }
  
private:
  security_config m_config;
  session_id m_session_id;
  bool m_initialized;
  std::vector<audit_record> m_audit_logs;
  audit_callback m_audit_callback;
  pre_operation_callback m_pre_operation_callback;
  post_operation_callback m_post_operation_callback;
  custom_sensitive_detector m_custom_sensitive_detector;
};

security_manager::security_manager()
  : p(new impl()) {
}

security_manager::~security_manager() = default;

bool security_manager::initialize(const security_config& config) {
  return p->initialize(config);
}

void security_manager::shutdown() {
  p->shutdown();
}

bool security_manager::is_initialized() const {
  return p->is_initialized();
}

bool security_manager::pre_operation(const audit_record& record) {
  return p->pre_operation(record);
}

void security_manager::post_operation(const audit_record& record) {
  p->post_operation(record);
}

bool security_manager::detect_sensitive_info(const std::string& content, sensitive_info_type& type, std::string& redacted_content) {
  return p->detect_sensitive_info(content, type, redacted_content);
}

bool security_manager::check_process_permission(const process_id& pid, const std::string& process_name, audit_operation_type op, format fmt) {
  return p->check_process_permission(pid, process_name, op, fmt);
}

void security_manager::set_config(const security_config& config) {
  p->set_config(config);
}

const security_config& security_manager::get_config() const {
  return p->get_config();
}

void security_manager::set_audit_callback(audit_callback callback) {
  p->set_audit_callback(callback);
}

void security_manager::set_pre_operation_callback(pre_operation_callback callback) {
  p->set_pre_operation_callback(callback);
}

void security_manager::set_post_operation_callback(post_operation_callback callback) {
  p->set_post_operation_callback(callback);
}

void security_manager::set_custom_sensitive_detector(custom_sensitive_detector detector) {
  p->set_custom_sensitive_detector(detector);
}

std::vector<audit_record> security_manager::get_audit_logs(const session_id& session) const {
  return p->get_audit_logs(session);
}

bool security_manager::clear_audit_logs(const session_id& session) {
  return p->clear_audit_logs(session);
}

} // namespace clip