// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip_history.h"
#include "clip_common.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <mutex>

namespace clip {
namespace history {

// Thread safety
static std::mutex g_history_mutex;

// History storage
static std::vector<std::unique_ptr<Record>> g_history;

// Helper function to get the history file path
static std::string get_history_path() {
    std::string path;

#if defined(WIN32)
    char* appdata = getenv("APPDATA");
    if (appdata) {
        path = std::string(appdata) + "/clip/history.dat";
    }
    else {
        path = "history.dat"; // Fallback
    }
#elif defined(__APPLE__)
    char* home = getenv("HOME");
    if (home) {
        path = std::string(home) + "/Library/Application Support/clip/history.dat";
    }
    else {
        path = "history.dat"; // Fallback
    }
#elif defined(__linux__)
    char* home = getenv("HOME");
    if (home) {
        path = std::string(home) + "/.config/clip/history.dat";
    }
    else {
        path = "history.dat"; // Fallback
    }
#else
    path = "history.dat"; // Default for other platforms
#endif

    // Create directory if it doesn't exist
    size_t last_slash = path.find_last_of("\\/");
    if (last_slash != std::string::npos) {
        std::string dir = path.substr(0, last_slash);
        create_directory(dir);
    }

    return path;
}

// Record implementation
Record::Record(const std::string& text)
    : text_(text) {
    metadata_.timestamp = std::chrono::system_clock::now();
    metadata_.type = DataType::TEXT;
    metadata_.size = text.size();
}

#if CLIP_ENABLE_IMAGE
Record::Record(const image& img)
    : image_(std::make_unique<image>(img)) {
    metadata_.timestamp = std::chrono::system_clock::now();
    metadata_.type = DataType::IMAGE;
    metadata_.size = img.is_valid() ? img.spec().required_data_size() : 0;
}
#endif

Record::Record(format f, const char* buf, size_t len, const std::string& format_name)
    : custom_format_(f),
      custom_data_(new char[len]),
      custom_data_size_(len),
      metadata_{std::chrono::system_clock::now(), DataType::CUSTOM, len, format_name} {
    std::copy(buf, buf + len, custom_data_.get());
}

Record::~Record() = default;

const std::string& Record::text() const {
    if (metadata_.type != DataType::TEXT) {
        throw std::runtime_error("Record is not a text type");
    }
    return text_;
}

#if CLIP_ENABLE_IMAGE
const image& Record::image_data() const {
    if (metadata_.type != DataType::IMAGE) {
        throw std::runtime_error("Record is not an image type");
    }
    if (!image_) {
        throw std::runtime_error("Image data is null");
    }
    return *image_;
}
#endif

format Record::custom_format() const {
    if (metadata_.type != DataType::CUSTOM) {
        throw std::runtime_error("Record is not a custom format type");
    }
    return custom_format_;
}

const char* Record::custom_data() const {
    if (metadata_.type != DataType::CUSTOM) {
        throw std::runtime_error("Record is not a custom format type");
    }
    return custom_data_.get();
}

size_t Record::custom_data_size() const {
    if (metadata_.type != DataType::CUSTOM) {
        throw std::runtime_error("Record is not a custom format type");
    }
    return custom_data_size_;
}

bool Record::restore() const {
    lock l;
    if (!l.locked()) {
        return false;
    }

    l.clear();

    switch (metadata_.type) {
        case DataType::TEXT: {
            return l.set_data(text_format(), text_.c_str(), text_.size());
        }
#if CLIP_ENABLE_IMAGE
        case DataType::IMAGE: {
            if (image_) {
                return l.set_image(*image_);
            }
            return false;
        }
#endif
        case DataType::CUSTOM: {
            if (custom_data_ && custom_data_size_ > 0) {
                return l.set_data(custom_format_, custom_data_.get(), custom_data_size_);
            }
            return false;
        }
        default:
            return false;
    }
}

// History functions
void add(const Record& record) {
    std::lock_guard<std::mutex> lock(g_history_mutex);

    // If history is full, remove the oldest record
    if (g_history.size() >= MAX_HISTORY_SIZE) {
        g_history.erase(g_history.begin());
    }

    // Add the new record
    g_history.push_back(std::make_unique<Record>(record));

    // Persist the history
    persist();
}

void add_text(const std::string& text) {
    add(Record(text));
}

#if CLIP_ENABLE_IMAGE
void add_image(const image& img) {
    add(Record(img));
}
#endif

void add_custom(format f, const char* buf, size_t len, const std::string& format_name) {
    add(Record(f, buf, len, format_name));
}

const Record& get(size_t index) {
    std::lock_guard<std::mutex> lock(g_history_mutex);

    if (index >= g_history.size()) {
        throw std::out_of_range("History index out of range");
    }

    return *g_history[index];
}

size_t count() {
    std::lock_guard<std::mutex> lock(g_history_mutex);
    return g_history.size();
}

void clear() {
    std::lock_guard<std::mutex> lock(g_history_mutex);
    g_history.clear();
    persist(); // Clear the persisted file
}

void remove(size_t index) {
    std::lock_guard<std::mutex> lock(g_history_mutex);

    if (index >= g_history.size()) {
        throw std::out_of_range("History index out of range");
    }

    g_history.erase(g_history.begin() + index);
    persist();
}

bool restore(size_t index) {
    try {
        return get(index).restore();
    } catch (const std::exception&) {
        return false;
    }
}

// Persistence implementation
void persist() {
    std::lock_guard<std::mutex> lock(g_history_mutex);

    std::string path = get_history_path();
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return; // Ignore persistence errors
    }

    // Write version
    uint32_t version = 1;
    file.write(reinterpret_cast<const char*>(&version), sizeof(version));

    // Write record count
    uint32_t record_count = static_cast<uint32_t>(g_history.size());
    file.write(reinterpret_cast<const char*>(&record_count), sizeof(record_count));

    // Write each record
    for (const auto& record : g_history) {
        // Write metadata
        auto timestamp = std::chrono::system_clock::to_time_t(record->metadata().timestamp);
        file.write(reinterpret_cast<const char*>(&timestamp), sizeof(timestamp));

        uint8_t type = static_cast<uint8_t>(record->metadata().type);
        file.write(reinterpret_cast<const char*>(&type), sizeof(type));

        uint64_t size = static_cast<uint64_t>(record->metadata().size);
        file.write(reinterpret_cast<const char*>(&size), sizeof(size));

        // Write custom format name if applicable
        uint32_t format_name_len = static_cast<uint32_t>(record->metadata().custom_format_name.size());
        file.write(reinterpret_cast<const char*>(&format_name_len), sizeof(format_name_len));
        if (format_name_len > 0) {
            file.write(record->metadata().custom_format_name.c_str(), format_name_len);
        }

        // Write data based on type
        switch (record->metadata().type) {
            case DataType::TEXT: {
                const std::string& text = record->text();
                uint64_t text_len = static_cast<uint64_t>(text.size());
                file.write(reinterpret_cast<const char*>(&text_len), sizeof(text_len));
                if (text_len > 0) {
                    file.write(text.c_str(), text_len);
                }
                break;
            }
#if CLIP_ENABLE_IMAGE
            case DataType::IMAGE: {
                const image& img = record->image_data();
                if (img.is_valid()) {
                    const image_spec& spec = img.spec();
                    
                    // Write image spec
                    file.write(reinterpret_cast<const char*>(&spec.width), sizeof(spec.width));
                    file.write(reinterpret_cast<const char*>(&spec.height), sizeof(spec.height));
                    file.write(reinterpret_cast<const char*>(&spec.bits_per_pixel), sizeof(spec.bits_per_pixel));
                    file.write(reinterpret_cast<const char*>(&spec.bytes_per_row), sizeof(spec.bytes_per_row));
                    file.write(reinterpret_cast<const char*>(&spec.red_mask), sizeof(spec.red_mask));
                    file.write(reinterpret_cast<const char*>(&spec.green_mask), sizeof(spec.green_mask));
                    file.write(reinterpret_cast<const char*>(&spec.blue_mask), sizeof(spec.blue_mask));
                    file.write(reinterpret_cast<const char*>(&spec.alpha_mask), sizeof(spec.alpha_mask));
                    file.write(reinterpret_cast<const char*>(&spec.red_shift), sizeof(spec.red_shift));
                    file.write(reinterpret_cast<const char*>(&spec.green_shift), sizeof(spec.green_shift));
                    file.write(reinterpret_cast<const char*>(&spec.blue_shift), sizeof(spec.blue_shift));
                    file.write(reinterpret_cast<const char*>(&spec.alpha_shift), sizeof(spec.alpha_shift));

                    // Write image data
                    file.write(img.data(), spec.required_data_size());
                }
                break;
            }
#endif
            case DataType::CUSTOM: {
                // Write format ID
                format f = record->custom_format();
                file.write(reinterpret_cast<const char*>(&f), sizeof(f));

                // Write custom data
                size_t data_size = record->custom_data_size();
                file.write(record->custom_data(), data_size);
                break;
            }
            default:
                break;
        }
    }
}

void load() {
    std::lock_guard<std::mutex> lock(g_history_mutex);

    std::string path = get_history_path();
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return; // No history file to load
    }

    // Clear existing history
    g_history.clear();

    // Read version
    uint32_t version = 0;
    file.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version != 1) {
        return; // Unsupported version
    }

    // Read record count
    uint32_t record_count = 0;
    file.read(reinterpret_cast<char*>(&record_count), sizeof(record_count));

    // Read each record
    for (uint32_t i = 0; i < record_count; ++i) {
        // Read metadata
        time_t timestamp_t = 0;
        file.read(reinterpret_cast<char*>(&timestamp_t), sizeof(timestamp_t));
        std::chrono::system_clock::time_point timestamp = std::chrono::system_clock::from_time_t(timestamp_t);

        uint8_t type_byte = 0;
        file.read(reinterpret_cast<char*>(&type_byte), sizeof(type_byte));
        DataType type = static_cast<DataType>(type_byte);

        uint64_t size = 0;
        file.read(reinterpret_cast<char*>(&size), sizeof(size));

        // Read custom format name
        uint32_t format_name_len = 0;
        file.read(reinterpret_cast<char*>(&format_name_len), sizeof(format_name_len));
        std::string format_name;
        if (format_name_len > 0) {
            format_name.resize(format_name_len);
            file.read(&format_name[0], format_name_len);
        }

        // Read data based on type
        switch (type) {
            case DataType::TEXT: {
                uint64_t text_len = 0;
                file.read(reinterpret_cast<char*>(&text_len), sizeof(text_len));
                std::string text;
                if (text_len > 0) {
                    text.resize(text_len);
                    file.read(&text[0], text_len);
                }
                g_history.push_back(std::make_unique<Record>(text));
                break;
            }
#if CLIP_ENABLE_IMAGE
            case DataType::IMAGE: {
                image_spec spec;
                
                // Read image spec
                file.read(reinterpret_cast<char*>(&spec.width), sizeof(spec.width));
                file.read(reinterpret_cast<char*>(&spec.height), sizeof(spec.height));
                file.read(reinterpret_cast<char*>(&spec.bits_per_pixel), sizeof(spec.bits_per_pixel));
                file.read(reinterpret_cast<char*>(&spec.bytes_per_row), sizeof(spec.bytes_per_row));
                file.read(reinterpret_cast<char*>(&spec.red_mask), sizeof(spec.red_mask));
                file.read(reinterpret_cast<char*>(&spec.green_mask), sizeof(spec.green_mask));
                file.read(reinterpret_cast<char*>(&spec.blue_mask), sizeof(spec.blue_mask));
                file.read(reinterpret_cast<char*>(&spec.alpha_mask), sizeof(spec.alpha_mask));
                file.read(reinterpret_cast<char*>(&spec.red_shift), sizeof(spec.red_shift));
                file.read(reinterpret_cast<char*>(&spec.green_shift), sizeof(spec.green_shift));
                file.read(reinterpret_cast<char*>(&spec.blue_shift), sizeof(spec.blue_shift));
                file.read(reinterpret_cast<char*>(&spec.alpha_shift), sizeof(spec.alpha_shift));

                // Read image data
                size_t data_size = spec.required_data_size();
                if (data_size > 0) {
                    char* data = new char[data_size];
                    file.read(data, data_size);
                    g_history.push_back(std::make_unique<Record>(image(data, spec)));
                    delete[] data;
                } else {
                    g_history.push_back(std::make_unique<Record>(image()));
                }
                break;
            }
#endif
            case DataType::CUSTOM: {
                // Read format ID
                format f = 0;
                file.read(reinterpret_cast<char*>(&f), sizeof(f));

                // Read custom data
                size_t data_size = static_cast<size_t>(size);
                char* data = new char[data_size];
                file.read(data, data_size);
                g_history.push_back(std::make_unique<Record>(f, data, data_size, format_name));
                delete[] data;
                break;
            }
            default:
                break;
        }
    }
}

// Iterator implementation
Iterator::Iterator(size_t index)
    : current_index_(index) {
}

bool Iterator::has_next() const {
    return current_index_ < count();
}

const Record& Iterator::next() {
    if (!has_next()) {
        throw std::out_of_range("No more history records");
    }
    return get(current_index_++);
}

// Auto-load history when the module is loaded
struct HistoryInitializer {
    HistoryInitializer() {
        load();
    }
    ~HistoryInitializer() {
        persist();
    }
};

static HistoryInitializer g_history_initializer;

} // namespace history
} // namespace clip