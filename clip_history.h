// Clip Library
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifndef CLIP_HISTORY_H_INCLUDED
#define CLIP_HISTORY_H_INCLUDED
#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <mutex>

#include "clip.h"

namespace clip {
namespace history {

// Maximum number of history records to store
constexpr size_t MAX_HISTORY_SIZE = 100;

// Data type for history records
enum class DataType {
    TEXT,
    IMAGE,
    CUSTOM
};

// Metadata for each history record
struct RecordMetadata {
    std::chrono::system_clock::time_point timestamp;
    DataType type;
    size_t size;
    std::string custom_format_name; // Only for custom formats
};

// History record class
class Record {
public:
    Record() = default;
    Record(const std::string& text);
    Record(const image& img);
    Record(format f, const char* buf, size_t len, const std::string& format_name);
    ~Record();

    // Getters
    const RecordMetadata& metadata() const { return metadata_; }
    const std::string& text() const; // Only valid for TEXT type
    const image& image_data() const; // Only valid for IMAGE type
    format custom_format() const; // Only valid for CUSTOM type
    const char* custom_data() const; // Only valid for CUSTOM type
    size_t custom_data_size() const; // Only valid for CUSTOM type

    // Restore this record to the clipboard
    bool restore() const;

private:
    RecordMetadata metadata_;

    // Data storage (only one is valid at a time)
    std::string text_;
    std::unique_ptr<image> image_;
    format custom_format_ = 0;
    std::unique_ptr<char[]> custom_data_;
    size_t custom_data_size_ = 0;
};

// Add a record to the history
void add(const Record& record);

// Add text directly to history
void add_text(const std::string& text);

// Add image directly to history
void add_image(const image& img);

// Add custom format data directly to history
void add_custom(format f, const char* buf, size_t len, const std::string& format_name);

// Get a history record by index
const Record& get(size_t index);

// Get the number of history records
size_t count();

// Clear all history records
void clear();

// Remove a history record by index
void remove(size_t index);

// Restore a history record to the clipboard
bool restore(size_t index);

// Persist history to disk
void persist();

// Load history from disk
void load();

// Iterator for history records
class Iterator {
public:
    Iterator(size_t index = 0);
    bool has_next() const;
    const Record& next();

private:
    size_t current_index_;
};

} // namespace history
} // namespace clip

#endif // CLIP_HISTORY_H_INCLUDED