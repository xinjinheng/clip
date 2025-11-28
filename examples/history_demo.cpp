// Clip Library - History Demo
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include <iostream>
#include <string>

int main() {
    std::cout << "Clipboard History Demo" << std::endl;
    std::cout << "======================" << std::endl;

    // Add some test text to clipboard and history
    std::cout << "Adding test text to clipboard..." << std::endl;
    clip::set_text("Test text 1");
    clip::set_text("Test text 2");
    clip::set_text("Test text 3");

    // Get history count
    std::cout << "History count: " << clip::history::count() << std::endl;

    // Iterate through history
    std::cout << "History records:" << std::endl;
    clip::history::Iterator it;
    while (it.has_next()) {
        const clip::history::Record& record = it.next();
        switch (record.metadata().type) {
            case clip::history::DataType::TEXT:
                std::cout << "  Text: " << record.text() << std::endl;
                break;
#if CLIP_ENABLE_IMAGE
            case clip::history::DataType::IMAGE:
                std::cout << "  Image: " << record.image_data().spec().width << "x" << record.image_data().spec().height << std::endl;
                break;
#endif
            case clip::history::DataType::CUSTOM:
                std::cout << "  Custom format: " << record.metadata().custom_format_name << std::endl;
                break;
        }
    }

    // Restore the first record
    if (clip::history::count() > 0) {
        std::cout << "Restoring first record..." << std::endl;
        clip::history::restore(0);

        // Verify restoration
        std::string restored_text;
        if (clip::get_text(restored_text)) {
            std::cout << "Restored text: " << restored_text << std::endl;
        }
    }

    return 0;
}