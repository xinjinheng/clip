// Clip Library - History Tests
// Copyright (c) 2015-2024 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"
#include "test.h"
#include <iostream>
#include <string>

using namespace clip;

test_case("history_basic") {
    // Clear history
    history::clear();

    // Add test text
    history::add_text("Test text 1");
    history::add_text("Test text 2");

    // Check count
    expect_equal(history::count(), 2);

    // Get first record
    const history::Record& record1 = history::get(0);
    expect_equal(record1.metadata().type, history::DataType::TEXT);
    expect_equal(record1.text(), "Test text 1");

    // Get second record
    const history::Record& record2 = history::get(1);
    expect_equal(record2.metadata().type, history::DataType::TEXT);
    expect_equal(record2.text(), "Test text 2");
}

test_case("history_capacity") {
    // Clear history
    history::clear();

    // Add 101 records to test capacity
    for (size_t i = 0; i < history::MAX_HISTORY_SIZE + 1; ++i) {
        history::add_text(std::string("Test ") + std::to_string(i));
    }

    // Check that only 100 records are stored
    expect_equal(history::count(), history::MAX_HISTORY_SIZE);

    // Verify the oldest record was removed
    const history::Record& record = history::get(0);
    expect_equal(record.text(), "Test 1");
}

test_case("history_remove") {
    // Clear history
    history::clear();

    // Add test records
    history::add_text("A");
    history::add_text("B");
    history::add_text("C");

    expect_equal(history::count(), 3);

    // Remove the middle record
    history::remove(1);

    expect_equal(history::count(), 2);
    expect_equal(history::get(0).text(), "A");
    expect_equal(history::get(1).text(), "C");
}

test_case("history_restore") {
    // Clear history
    history::clear();

    // Add test text
    history::add_text("Restore test");

    // Restore the record
    expect_true(history::restore(0));

    // Verify restoration
    std::string restored_text;
    expect_true(get_text(restored_text));
    expect_equal(restored_text, "Restore test");
}

test_case("history_auto_add") {
    // Clear history
    history::clear();

    // Use set_text which should auto-add to history
    expect_true(set_text("Auto add test"));

    // Check that the text was added to history
    expect_equal(history::count(), 1);
    expect_equal(history::get(0).text(), "Auto add test");
}

// Add more tests as needed...

int main() {
    int result = test_runner::run_all_tests();
    return result;
}