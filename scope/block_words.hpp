#pragma once

// Block words counted on one line of an end_keyword language, plus what the line has shown so far.
struct BlockWords {
    int opens = 0;
    int ends = 0;
    bool has_line_opener = false;
    bool is_merged = false;
    bool is_first_word = true;
    char last_symbol = ' ';
};
