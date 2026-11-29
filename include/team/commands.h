#pragma once

// Reads command lines, checks their arguments, and calls the order book.
// Parsing and running are separate so the benchmark can parse a whole workload
// before it starts the clock.

#include <istream>
#include <string>
#include <vector>

namespace team {

struct Command {
    enum Type { SKIP, LIMIT, MARKET, CANCEL, BOOK, HISTORY, STATS, UNKNOWN, BAD };
    Type type = SKIP;
    std::string user;
    long long id = 0;
    bool buy = false;
    long long qty = 0;
    long long price = 0;  // cents
    long long n = -1;     // BOOK depth or HISTORY count, -1 when not given
};

// Splits a line on spaces and tabs.
inline std::vector<std::string> split_words(const std::string& line) {
    std::vector<std::string> words;
    std::string word;
    for (char c : line) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!word.empty()) words.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    }
    if (!word.empty()) words.push_back(word);
    return words;
}

// A whole number with only digits (no sign), at most 18 of them.
inline bool parse_count(const std::string& s, long long& out) {
    if (s.empty() || s.size() > 18) return false;
    long long v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10 + (c - '0');
    }
    out = v;
    return true;
}

inline bool parse_positive(const std::string& s, long long& out) {
    return parse_count(s, out) && out > 0;
}

// "50", "50.1" and "50.10" all become 5010 cents. More than two decimals is invalid.
inline bool parse_price(const std::string& s, long long& cents) {
    std::size_t dot = s.find('.');
    std::string whole = s.substr(0, dot);
    std::string frac = dot == std::string::npos ? "" : s.substr(dot + 1);
    if (dot != std::string::npos && (frac.empty() || frac.size() > 2)) return false;
    long long dollars = 0, part = 0;
    if (whole.size() > 15 || !parse_count(whole, dollars)) return false;
    if (!frac.empty() && !parse_count(frac, part)) return false;
    if (frac.size() == 1) part *= 10;
    cents = dollars * 100 + part;
    return cents > 0;
}

inline Command parse_command(const std::string& line) {
    Command c;
    std::vector<std::string> w = split_words(line);
    if (w.empty() || w[0][0] == '#') return c;  // SKIP
    const std::string& name = w[0];
    bool ok = false;
    if (name == "BUY" || name == "SELL") {
        c.type = Command::LIMIT;
        c.buy = name == "BUY";
        ok = w.size() == 5 && parse_positive(w[2], c.id) && parse_positive(w[3], c.qty) &&
             parse_price(w[4], c.price);
        if (ok) c.user = w[1];
    } else if (name == "MARKET") {
        c.type = Command::MARKET;
        ok = w.size() == 5 && (w[1] == "BUY" || w[1] == "SELL") && parse_positive(w[3], c.id) &&
             parse_positive(w[4], c.qty);
        if (ok) {
            c.buy = w[1] == "BUY";
            c.user = w[2];
        }
    } else if (name == "CANCEL") {
        c.type = Command::CANCEL;
        ok = w.size() == 2 && parse_positive(w[1], c.id);
    } else if (name == "BOOK") {
        c.type = Command::BOOK;
        c.n = 5;
        ok = w.size() == 1 || (w.size() == 2 && parse_count(w[1], c.n));
    } else if (name == "HISTORY") {
        c.type = Command::HISTORY;
        ok = w.size() == 2 || (w.size() == 3 && parse_count(w[2], c.n));
        if (ok) c.user = w[1];
    } else if (name == "STATS") {
        c.type = Command::STATS;
        ok = w.size() == 1;
    } else {
        c.type = Command::UNKNOWN;
        return c;
    }
    if (!ok) c.type = Command::BAD;
    return c;
}

template <class Book>
void run_command(Book& book, const Command& c) {
    if (c.type == Command::SKIP) return;
    book.next_command();
    switch (c.type) {
        case Command::LIMIT: book.limit(c.user, c.id, c.buy, c.qty, c.price); break;
        case Command::MARKET: book.market(c.user, c.id, c.buy, c.qty); break;
        case Command::CANCEL: book.cancel(c.id); break;
        case Command::BOOK: book.book(static_cast<std::size_t>(c.n)); break;
        case Command::HISTORY: book.history(c.user, c.n); break;
        case Command::STATS: book.stats(); break;
        case Command::UNKNOWN: book.error("unknown command"); break;
        default: book.error("bad command"); break;
    }
}

// Runs every line of `in` on the book.
template <class Book>
void run_stream(Book& book, std::istream& in) {
    std::string line;
    while (std::getline(in, line)) run_command(book, parse_command(line));
}

}  // namespace team
