#pragma once
#include "../../compositor/src/window.hpp"

namespace desktop_shell {
compositor::Window make_start_menu();
// Type-to-search in the Start menu. The query is cleared by start_menu_reset()
// (call it when the menu opens); the menu must be rebuilt with
// make_start_menu() after any of these returns true.
void start_menu_reset();
bool start_menu_type(char key);        // a letter or '-' or a space; false if ignored
bool start_menu_backspace();
bool start_menu_searching();           // something has been typed
const char* start_menu_first_match();  // what Enter opens, or nullptr
// Maps a typed digit ('1'-'9') to the app on that row of the (filtered) list, or nullptr.
const char* app_for_key(char key);
const char* app_for_pointer(std::size_t x, std::size_t y);
void register_start_menu_hot();
// Screen rectangle the Start menu covers when open.
void start_menu_bounds(std::size_t& x, std::size_t& y, std::size_t& w, std::size_t& h);
}