// Order book app. Reads commands from standard input.
//
//   ./build/app [--quiet] [--impl=main|alt] < commands.txt
//
// --quiet        print nothing except STATS lines
// --impl=main    the team's hand-built structures (default)
// --impl=alt     the STL versions they replace

#include <iostream>
#include <string>

#include "team/commands.h"
#include "team/order_book.h"

template <class Impl>
void run(bool quiet) {
    team::OrderBook<Impl> book(std::cout, quiet);
    team::run_stream(book, std::cin);
}

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    bool quiet = false;
    std::string impl = "main";
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--quiet") quiet = true;
        else if (arg == "--impl=main") impl = "main";
        else if (arg == "--impl=alt") impl = "alt";
        else {
            std::cerr << "usage: app [--quiet] [--impl=main|alt] < commands.txt\n";
            return 2;
        }
    }
    if (impl == "main") run<team::MainImpl>(quiet);
    else run<team::AltImpl>(quiet);
    return 0;
}
