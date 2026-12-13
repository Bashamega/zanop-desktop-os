#include "../../shell/src/app_search.hpp"
#include <cstdio>
#include <cstring>
using namespace desktop_shell::app_search;
static int checks = 0, fails = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static Query typed(const char* s) { Query q; for (; *s; ++s) q.push(*s); return q; }

int main() {
    const char* ids[] = {"clock", "calc", "snake", "solitaire", "notes", "files", "settings", "terminal"};
    const char* labels[] = {"CLOCK", "CALCULATOR", "SNAKE", "SOLITAIRE", "NOTES", "FILES", "SETTINGS", "TERMINAL"};
    std::size_t hit[16];

    // Typing: letters in any case become lower case, others are refused.
    { Query q; CHECK(q.push('S')); CHECK(q.push('n')); CHECK(std::strcmp(q.text, "sn") == 0); CHECK(q.length == 2);
      CHECK(!q.push('1')); CHECK(!q.push('\n')); CHECK(!q.push('\b')); CHECK(q.length == 2);
      CHECK(q.push('-')); CHECK(q.push(' ')); CHECK(q.length == 4); }
    { Query q; CHECK(!q.push(' ')); CHECK(q.empty()); }          // no leading space
    { Query q = typed("ab"); CHECK(q.pop()); CHECK(q.pop()); CHECK(!q.pop()); CHECK(q.empty()); CHECK(q.text[0] == 0); }
    { Query q; for (int i = 0; i < 40; ++i) q.push('a'); CHECK(q.length == MAX_QUERY); CHECK(!q.push('a')); q.clear(); CHECK(q.empty()); }

    // Substring matching, case-insensitive.
    CHECK(contains("CALCULATOR", "calc"));
    CHECK(contains("CALCULATOR", "ATOR"));
    CHECK(contains("snake", ""));
    CHECK(!contains("snake", "snakes"));
    CHECK(!contains("snake", "x"));
    CHECK(!contains(nullptr, "a"));
    CHECK(contains(nullptr, ""));

    // Filtering the real app list.
    { Query q; CHECK(filter(ids, labels, 8, q, hit, 16) == 8); CHECK(hit[0] == 0 && hit[7] == 7); }
    { Query q = typed("s"); const std::size_t n = filter(ids, labels, 8, q, hit, 16);
      CHECK(n == 5);                                   // snake solitaire notes files settings
      CHECK(hit[0] == 2 && hit[1] == 3 && hit[4] == 6); }
    { Query q = typed("sn"); CHECK(filter(ids, labels, 8, q, hit, 16) == 1); CHECK(hit[0] == 2); }
    { Query q = typed("calc"); CHECK(filter(ids, labels, 8, q, hit, 16) == 1); CHECK(hit[0] == 1); }
    { Query q = typed("calculator"); CHECK(filter(ids, labels, 8, q, hit, 16) == 1); CHECK(hit[0] == 1); }   // label only
    { Query q = typed("TERM"); CHECK(filter(ids, labels, 8, q, hit, 16) == 1); CHECK(hit[0] == 7); }
    { Query q = typed("zzz"); CHECK(filter(ids, labels, 8, q, hit, 16) == 0); }
    { Query q = typed("e"); CHECK(filter(ids, labels, 8, q, hit, 2) == 2); }                                 // capacity respected
    { Query q = typed("no"); CHECK(filter(ids, nullptr, 8, q, hit, 16) == 1); CHECK(hit[0] == 4); }          // labels optional

    std::printf("app_search: %d checks, %d failures\n", checks, fails);
    return fails ? 1 : 0;
}
