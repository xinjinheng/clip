// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include <iostream>
#include <string>
#include "clip.h"

void clipboard_change_callback(void* context) {
  std::cout << "Clipboard content changed!" << std::endl;
  
  // Try to get text from clipboard
  std::string text;
  if (clip::get_text(text)) {
    std::cout << "Text content: " << text << std::endl;
  }
  
  // Try to get image from clipboard
  #if CLIP_ENABLE_IMAGE
  clip::image img;
  if (clip::get_image(img)) {
    std::cout << "Image content: " << img.spec().width << "x" << img.spec().height << " pixels" << std::endl;
  }
  #endif
}

int main() {
  std::cout << "Clipboard Listener Example" << std::endl;
  std::cout << "Press Ctrl+C to exit." << std::endl;
  
  // Create a clipboard listener
  clip::listener listener(clipboard_change_callback);
  
  // Start the listener
  if (!listener.start()) {
    std::cerr << "Failed to start clipboard listener!" << std::endl;
    return 1;
  }
  
  // Wait for user to press Ctrl+C
  while (true) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
  
  // Stop the listener
  listener.stop();
  
  return 0;
}