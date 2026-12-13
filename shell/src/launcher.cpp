#include "launcher.hpp"
#include "../../compositor/src/surface.hpp"
#include "desktop.hpp"
#include "fx.hpp"
#include "app_search.hpp"
#include "menubar.hpp"
#include "../../../zanop-kernel/src/apps/apps.hpp"

namespace desktop_shell {

namespace {

// What has been typed into the open Start menu. Reset every time it opens.
app_search::Query g_query;
constexpr std::size_t MAX_APPS = 16;

// The apps still shown: all of them with an empty query, otherwise the ones
// whose id or label contains it. Returns how many names were written to `out`.
std::size_t visible_apps(const char** out) {
    std::size_t count = 0;
    const char* const* names = desktop_apps(count);
    const char* labels[MAX_APPS];
    std::size_t hit[MAX_APPS];
    if (count > MAX_APPS) count = MAX_APPS;
    for (std::size_t i = 0; i < count; ++i) labels[i] = menubar::app_label(names[i]);
    const std::size_t n = app_search::filter(names, labels, count, g_query, hit, MAX_APPS);
    for (std::size_t i = 0; i < n; ++i) out[i] = names[hit[i]];
    return n;
}

} // namespace

void start_menu_reset() { g_query.clear(); }
bool start_menu_type(char key) { return g_query.push(key); }
bool start_menu_backspace() { return g_query.pop(); }
bool start_menu_searching() { return !g_query.empty(); }

const char* start_menu_first_match() {
    const char* names[MAX_APPS];
    return visible_apps(names) > 0 ? names[0] : nullptr;
}

compositor::Window make_start_menu() {
    std::size_t x = 24;
    std::size_t y = 6;
    std::size_t width = 32;
    std::size_t height = 12;
    if (surface::graphics_available()) {
        const std::size_t screen_width = surface::pixel_width();
        const std::size_t screen_height = surface::pixel_height();
        width = screen_width > 560 ? 520 : (screen_width > 40 ? screen_width - 40 : screen_width);
        height = screen_height > 460 ? 400 : (screen_height > 96 ? screen_height - 96 : screen_height);
        x = (screen_width - width) / 2;
        y = (screen_height - height) / 2;
    }
    compositor::Window win("Start Menu", x, y, width, height);

    std::size_t line = 0;
    win.set_body_line(line++, "SELECT AN APP");
    char search[40];
    if (g_query.empty()) {
        const char* hint = "TYPE TO SEARCH";
        std::size_t k = 0;
        while (hint[k]) { search[k] = hint[k]; ++k; }
        search[k] = '\0';
    } else {
        const char* prefix = "SEARCH: ";
        std::size_t k = 0;
        while (prefix[k]) { search[k] = prefix[k]; ++k; }
        for (std::size_t i = 0; i < g_query.length && k < sizeof(search) - 2; ++i)
            search[k++] = static_cast<char>(g_query.text[i] >= 'a' && g_query.text[i] <= 'z'
                                            ? g_query.text[i] - 'a' + 'A' : g_query.text[i]);
        search[k++] = '_';
        search[k] = '\0';
    }
    win.set_body_line(line++, search);

    char buf[40];
    // Read the app list live: the Setup/installer entry disappears once the
    // OS is installed, and the Start menu must shrink with it rather than
    // still offering a re-format.
    const char* app_names[MAX_APPS];
    const std::size_t app_count = visible_apps(app_names);
    if (app_count == 0) win.set_body_line(line++, "NO APPS MATCH");
    for (std::size_t index = 0; index < app_count; ++index) {
        const char* name = app_names[index];
        // manual itoa -- no snprintf guaranteed under -nostdlib
        buf[0] = static_cast<char>('1' + index);
        buf[1] = ' ';
        buf[2] = ' ';
        std::size_t j = 3;
        while (*name && j < sizeof(buf) - 1) buf[j++] = *name++;
        buf[j] = '\0';
        win.set_body_line(line++, buf);
    }
    line++;
    win.set_body_line(line++, g_query.empty() ? "ESC - CLOSE" : "ENTER - OPEN   ESC - CLEAR");

    return win;
}

const char* app_for_key(char key) {
    const char* names[MAX_APPS];
    const std::size_t count = visible_apps(names);
    if (key < '1' || key > static_cast<char>('1' + count - 1)) return nullptr;
    return names[static_cast<std::size_t>(key - '1')];
}

void start_menu_bounds(std::size_t& x, std::size_t& y, std::size_t& w, std::size_t& h) {
    const std::size_t screen_width = surface::pixel_width();
    const std::size_t screen_height = surface::pixel_height();
    w = screen_width > 560 ? 520 : (screen_width > 40 ? screen_width - 40 : screen_width);
    h = screen_height > 460 ? 400 : (screen_height > 96 ? screen_height - 96 : screen_height);
    x = (screen_width - w) / 2;
    y = (screen_height - h) / 2;
}

// Registers the Start menu's app rows (the same boxes app_for_pointer() hits).
void register_start_menu_hot() {
    if (!surface::graphics_available()) return;
    const std::size_t screen_width = surface::pixel_width();
    const std::size_t screen_height = surface::pixel_height();
    const std::size_t width = screen_width > 560 ? 520
        : (screen_width > 40 ? screen_width - 40 : screen_width);
    const std::size_t height = screen_height > 460 ? 400
        : (screen_height > 96 ? screen_height - 96 : screen_height);
    const std::size_t menu_x = (screen_width - width) / 2;
    const std::size_t menu_y = (screen_height - height) / 2;
    if (width < 36) return;
    const char* shown[MAX_APPS];
    const std::size_t count = visible_apps(shown);
    for (std::size_t index = 0; index < count; ++index)
        fx::add(menu_x + 18, menu_y + 76 + (index + 2) * 31 - 6, width - 36, 28);
}

const char* app_for_pointer(std::size_t x, std::size_t y) {
    if (!surface::graphics_available()) return nullptr;
    const std::size_t screen_width = surface::pixel_width();
    const std::size_t screen_height = surface::pixel_height();
    const std::size_t width = screen_width > 560 ? 520
        : (screen_width > 40 ? screen_width - 40 : screen_width);
    const std::size_t height = screen_height > 460 ? 400
        : (screen_height > 96 ? screen_height - 96 : screen_height);
    const std::size_t menu_x = (screen_width - width) / 2;
    const std::size_t menu_y = (screen_height - height) / 2;
    if (x < menu_x + 18 || x >= menu_x + width - 18) return nullptr;

    const char* names[MAX_APPS];
    const std::size_t count = visible_apps(names);
    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t row_y = menu_y + 76 + (index + 2) * 31;
        if (y >= row_y - 6 && y < row_y + 22) return names[index];
    }
    return nullptr;
}

} // namespace desktop_shell