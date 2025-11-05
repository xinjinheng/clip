// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include <iostream>
#include <string>
#include <vector>
#include "clip.h"

int main() {
  std::cout << "Clipboard Encryption Example" << std::endl;
  
  // Check if encryption is enabled
  #if !CLIP_ENABLE_ENCRYPTION
  std::cerr << "Encryption is not enabled in this build!" << std::endl;
  return 1;
  #endif
  
  // Set encryption key (must be 32 bytes for AES-256)
  std::string key = "ThisIsASecretKeyForAES256Encryption";
  if (!clip::encryption::set_encryption_key(key)) {
    std::cerr << "Failed to set encryption key!" << std::endl;
    return 1;
  }
  
  // Enable encryption
  clip::encryption::set_encryption_enabled(true);
  
  // Test encrypting and decrypting text
  std::string plaintext = "Hello, World! This is a secret message.";
  std::string ciphertext;
  std::string decrypted_text;
  
  std::cout << "Plaintext: " << plaintext << std::endl;
  
  if (clip::encryption::encrypt_text(plaintext, ciphertext)) {
    std::cout << "Ciphertext length: " << ciphertext.size() << " bytes" << std::endl;
    
    if (clip::encryption::decrypt_text(ciphertext, decrypted_text)) {
      std::cout << "Decrypted text: " << decrypted_text << std::endl;
    } else {
      std::cerr << "Failed to decrypt text!" << std::endl;
    }
  } else {
    std::cerr << "Failed to encrypt text!" << std::endl;
  }
  
  // Test encrypting and decrypting binary data
  std::vector<uint8_t> binary_data = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  std::vector<uint8_t> encrypted_binary;
  std::vector<uint8_t> decrypted_binary;
  
  std::cout << "\nBinary data: ";
  for (auto byte : binary_data) {
    std::cout << std::hex << static_cast<int>(byte) << " ";
  }
  std::cout << std::dec << std::endl;
  
  if (clip::encryption::encrypt_data(binary_data.data(), binary_data.size(), encrypted_binary)) {
    std::cout << "Encrypted binary length: " << encrypted_binary.size() << " bytes" << std::endl;
    
    if (clip::encryption::decrypt_data(encrypted_binary.data(), encrypted_binary.size(), decrypted_binary)) {
      std::cout << "Decrypted binary: ";
      for (auto byte : decrypted_binary) {
        std::cout << std::hex << static_cast<int>(byte) << " ";
      }
      std::cout << std::dec << std::endl;
    } else {
      std::cerr << "Failed to decrypt binary data!" << std::endl;
    }
  } else {
    std::cerr << "Failed to encrypt binary data!" << std::endl;
  }
  
  // Disable encryption
  clip::encryption::set_encryption_enabled(false);
  
  return 0;
}