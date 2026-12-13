#pragma once
// Type-to-search for the Start menu and the APPS menu. Pure logic with no
// standard headers and no hardware access (like clipboard.hpp), tested on the
// host in tests/shell/test_app_search.cpp. The menus own the drawing; this
// only decides what was typed and which apps still match.
namespace std { using size_t = decltype(sizeof(0)); }

namespace desktop_shell {
namespace app_search {

constexpr std::size_t MAX_QUERY = 20;

inline char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

// What a key adds to the query: letters (as lower case), '-' and a space in
// the middle. Digits are not accepted, because in the Start menu they pick the
// numbered row. Returns 0 for any other key.
inline char accepted(char key, bool query_empty) {
    const char c = lower(key);
    if (c >= 'a' && c <= 'z') return c;
    if (c == '-') return c;
    if (c == ' ' && !query_empty) return c;
    return 0;
}

struct Query {
    char text[MAX_QUERY + 1] = {0};
    std::size_t length = 0;

    void clear() { length = 0; text[0] = '\0'; }
    bool empty() const { return length == 0; }
    bool push(char key) {
        const char c = accepted(key, length == 0);
        if (c == 0 || length >= MAX_QUERY) return false;
        text[length++] = c;
        text[length] = '\0';
        return true;
    }
    bool pop() {
        if (length == 0) return false;
        text[--length] = '\0';
        return true;
    }
};

// Case-insensitive "needle occurs in hay". An empty needle matches everything.
inline bool contains(const char* hay, const char* needle) {
    if (needle == nullptr || *needle == '\0') return true;
    if (hay == nullptr) return false;
    for (; *hay; ++hay) {
        const char* h = hay;
        const char* n = needle;
        while (*h && *n && lower(*h) == lower(*n)) { ++h; ++n; }
        if (*n == '\0') return true;
    }
    return false;
}

// An app matches when the query is in its id ("calc") or its label
// ("CALCULATOR").
inline bool matches(const char* id, const char* label, const Query& query) {
    return contains(id, query.text) || contains(label, query.text);
}

// Writes the indexes of the apps that match, in their original order, into
// `out` (room for `capacity`); returns how many. `labels` may be null.
inline std::size_t filter(const char* const* ids, const char* const* labels,
                          std::size_t count, const Query& query,
                          std::size_t* out, std::size_t capacity) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < count && n < capacity; ++i) {
        if (matches(ids[i], labels ? labels[i] : nullptr, query)) out[n++] = i;
    }
    return n;
}

} // namespace app_search
} // namespace desktop_shell
