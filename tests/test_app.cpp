// Tests for the whole order book app: small command scripts and their exact output.
#include <sstream>
#include <string>

#include "doctest/doctest.h"
#include "team/commands.h"
#include "team/order_book.h"

// Runs a script on a fresh book and returns everything it printed except STATS lines.
template <class Impl>
std::string run_script(const std::string& script, bool quiet = false) {
    std::ostringstream out;
    team::OrderBook<Impl> book(out, quiet);
    std::istringstream in(script);
    team::run_stream(book, in);
    std::istringstream lines(out.str());
    std::string result;
    for (std::string line; std::getline(lines, line);)
        if (line.rfind("STATS", 0) != 0) result += line + "\n";
    return result;
}

// Checks a script on both implementations.
void check_both(const std::string& script, const std::string& expected) {
    CHECK(run_script<team::MainImpl>(script) == expected);
    CHECK(run_script<team::AltImpl>(script) == expected);
}

TEST_CASE("sample script p1_demo") {
    const std::string script =
        "# comment\n"
        "SELL alice 1 100 50.30\nSELL bob 2 200 50.20\nSELL carol 3 150 50.20\n"
        "BUY dave 4 100 50.00\nBUY erin 5 300 50.10\nBUY frank 6 50 50.10\nBOOK\n"
        "BUY gina 7 400 50.20\nBOOK 3\nCANCEL 6\nCANCEL 6\nMARKET SELL alice 8 500\nBOOK\n"
        "MARKET BUY dave 9 1000\nBUY erin 5 10 49.00\nSELL bob 10 0 50.00\nFOO\n"
        "HISTORY alice\nHISTORY gina\nHISTORY dave 2\nHISTORY nobody\nSTATS\n";
    const std::string expected =
        "REST 1 100 50.30\nREST 2 200 50.20\nREST 3 150 50.20\nREST 4 100 50.00\n"
        "REST 5 300 50.10\nREST 6 50 50.10\n"
        "ASK 50.20 350 2\nASK 50.30 100 1\nBID 50.10 350 2\nBID 50.00 100 1\nEND\n"
        "TRADE 7 2 200 50.20\nTRADE 7 3 150 50.20\nREST 7 50 50.20\n"
        "ASK 50.30 100 1\nBID 50.20 50 1\nBID 50.10 350 2\nBID 50.00 100 1\nEND\n"
        "CANCELLED 6 50\nERROR unknown order 6\n"
        "TRADE 7 8 50 50.20\nTRADE 5 8 300 50.10\nTRADE 4 8 100 50.00\nUNFILLED 8 50\n"
        "ASK 50.30 100 1\nEND\n"
        "TRADE 9 1 100 50.30\nUNFILLED 9 900\n"
        "ERROR duplicate id 5\nERROR bad command\nERROR unknown command\n"
        "#1 PLACE 1 SELL 100 50.30\n#12 PLACE 8 SELL 500 MKT\n#12 FILL 8 50 50.20\n"
        "#12 FILL 8 300 50.10\n#12 FILL 8 100 50.00\n#12 UNFILLED 8 50\n#14 FILL 1 100 50.30\nEND\n"
        "#8 PLACE 7 BUY 400 50.20\n#8 FILL 7 200 50.20\n#8 FILL 7 150 50.20\n#12 FILL 7 50 50.20\nEND\n"
        "#14 FILL 9 100 50.30\n#14 UNFILLED 9 900\nEND\n"
        "END\n";
    check_both(script, expected);
}

TEST_CASE("prices are parsed to cents and printed with two decimals") {
    check_both("BUY a 1 10 50\nBUY a 2 10 50.1\nBUY a 3 10 50.10\nBUY a 4 10 0.05\nBOOK\n",
               "REST 1 10 50.00\nREST 2 10 50.10\nREST 3 10 50.10\nREST 4 10 0.05\n"
               "BID 50.10 20 2\nBID 50.00 10 1\nBID 0.05 10 1\nEND\n");
}

TEST_CASE("bad arguments print ERROR bad command") {
    check_both(
        "BUY a 1 10 50.123\nBUY a 1 10 -5\nBUY a 1 10 0\nBUY a 1 10 abc\nBUY a 1 10 50.\n"
        "BUY a 1 10\nBUY a 1 10 50 extra\nBUY a 0 10 50\nBUY a 1 -10 50\nBUY a x 10 50\n"
        "MARKET HOLD a 1 10\nMARKET BUY a 1\nCANCEL\nCANCEL x\nBOOK x\nHISTORY\nHISTORY a x\n"
        "STATS now\n",
       
            "ERROR bad command\nERROR bad command\nERROR bad command\nERROR bad command\n"
            "ERROR bad command\nERROR bad command\nERROR bad command\nERROR bad command\n"
            "ERROR bad command\nERROR bad command\nERROR bad command\nERROR bad command\n"
            "ERROR bad command\nERROR bad command\nERROR bad command\nERROR bad command\n"
            "ERROR bad command\nERROR bad command\n");
}

TEST_CASE("unknown commands") {
    check_both("buy a 1 10 50\nHELLO\nLIMIT a 1 10 50\n",
               "ERROR unknown command\nERROR unknown command\nERROR unknown command\n");
}

TEST_CASE("oldest order at a price fills first, at the resting price") {
    check_both(
        "BUY a 1 10 50\nBUY b 2 10 50\nBUY c 3 10 51\nSELL d 4 25 49\n",
        "REST 1 10 50.00\nREST 2 10 50.00\nREST 3 10 51.00\n"
        "TRADE 3 4 10 51.00\nTRADE 1 4 10 50.00\nTRADE 2 4 5 50.00\n");
}

TEST_CASE("a limit order stops at its price") {
    check_both("SELL a 1 10 50\nSELL a 2 10 52\nBUY b 3 30 51\nBOOK\n",
               "REST 1 10 50.00\nREST 2 10 52.00\nTRADE 3 1 10 50.00\nREST 3 20 51.00\n"
               "ASK 52.00 10 1\nBID 51.00 20 1\nEND\n");
}

TEST_CASE("market orders on an empty book and partial fills") {
    check_both("MARKET BUY a 1 10\nSELL b 2 5 10\nMARKET BUY a 3 10\nBOOK\n",
               "UNFILLED 1 10\nREST 2 5 10.00\nTRADE 3 2 5 10.00\nUNFILLED 3 5\nEND\n");
}

TEST_CASE("ids are unique across market, cancelled and filled orders") {
    check_both(
        "MARKET BUY a 1 10\nBUY a 1 10 5\nBUY a 2 10 5\nCANCEL 2\nSELL a 2 10 5\n"
        "SELL b 3 10 5\nBUY c 4 10 5\nCANCEL 3\nBUY c 3 1 1\n",
        "UNFILLED 1 10\nERROR duplicate id 1\nREST 2 10 5.00\nCANCELLED 2 10\n"
        "ERROR duplicate id 2\nREST 3 10 5.00\nTRADE 4 3 10 5.00\nERROR unknown order 3\n"
        "ERROR duplicate id 3\n");
}

TEST_CASE("cancel the first, middle, last and only order of a level") {
    check_both(
        "SELL a 1 10 5\nSELL a 2 20 5\nSELL a 3 30 5\nSELL a 4 40 5\n"
        "CANCEL 1\nCANCEL 3\nCANCEL 4\nBOOK\nCANCEL 2\nBOOK\nCANCEL 99\n",
        "REST 1 10 5.00\nREST 2 20 5.00\nREST 3 30 5.00\nREST 4 40 5.00\n"
        "CANCELLED 1 10\nCANCELLED 3 30\nCANCELLED 4 40\nASK 5.00 20 1\nEND\n"
        "CANCELLED 2 20\nEND\nERROR unknown order 99\n");
}

TEST_CASE("BOOK depth") {
    std::string script;
    for (int i = 1; i <= 7; ++i) script += "SELL a " + std::to_string(i) + " 1 " + std::to_string(10 + i) + "\n";
    for (int i = 1; i <= 7; ++i) script += "BUY b " + std::to_string(10 + i) + " 1 " + std::to_string(i) + "\n";
    std::string out = run_script<team::MainImpl>(script + "BOOK\nBOOK 2\nBOOK 0\n");
    std::string tail = out.substr(out.find("ASK"));
    CHECK(tail ==
          "ASK 11.00 1 1\nASK 12.00 1 1\nASK 13.00 1 1\nASK 14.00 1 1\nASK 15.00 1 1\n"
          "BID 7.00 1 1\nBID 6.00 1 1\nBID 5.00 1 1\nBID 4.00 1 1\nBID 3.00 1 1\nEND\n"
          "ASK 11.00 1 1\nASK 12.00 1 1\nBID 7.00 1 1\nBID 6.00 1 1\nEND\n"
          "END\n");
}

TEST_CASE("HISTORY numbers commands, skipping blank and comment lines") {
    check_both("\n# note\nBUY a 1 10 5\n\nFOO\n   \nSELL b 2 4 5\nCANCEL 1\nHISTORY a\nHISTORY a 1\nHISTORY a 0\n",
               "REST 1 10 5.00\nERROR unknown command\nTRADE 1 2 4 5.00\nCANCELLED 1 6\n"
               "#1 PLACE 1 BUY 10 5.00\n#3 FILL 1 4 5.00\n#4 CANCEL 1 6\nEND\n"
               "#4 CANCEL 1 6\nEND\n"
               "END\n");
}

TEST_CASE("--quiet prints only STATS") {
    std::ostringstream out;
    team::OrderBook<team::MainImpl> book(out, true);
    std::istringstream in("BUY a 1 10 5\nFOO\nBOOK\nHISTORY a\nSTATS\n");
    team::run_stream(book, in);
    std::istringstream lines(out.str());
    int count = 0;
    for (std::string line; std::getline(lines, line); ++count) CHECK(line.rfind("STATS ", 0) == 0);
    CHECK(count > 0);
}

TEST_CASE("--impl=main and --impl=alt print the same output on a random script") {
    // A small fixed-seed generator so the script is the same every run.
    unsigned long long state = 12345;
    auto next = [&state](long long range) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<long long>((state >> 33) % static_cast<unsigned long long>(range));
    };
    std::string script;
    long long id = 1;
    for (int i = 0; i < 5000; ++i) {
        long long r = next(100);
        std::string user = "u" + std::to_string(next(20));
        if (r < 30) script += "CANCEL " + std::to_string(1 + next(id)) + "\n";
        else if (r < 35) script += std::string("MARKET ") + (next(2) ? "BUY " : "SELL ") + user + " " +
                                   std::to_string(id++) + " " + std::to_string(1 + next(50)) + "\n";
        else if (r < 38) script += "BOOK " + std::to_string(next(8)) + "\n";
        else if (r < 41) script += "HISTORY " + user + " " + std::to_string(next(6)) + "\n";
        else script += std::string(next(2) ? "BUY " : "SELL ") + user + " " + std::to_string(id++) + " " +
                       std::to_string(1 + next(50)) + " " + std::to_string(90 + next(20)) + "." +
                       std::to_string(10 + next(90)) + "\n";
    }
    std::string main_out = run_script<team::MainImpl>(script);
    CHECK(main_out.size() > 1000);
    CHECK(main_out == run_script<team::AltImpl>(script));
}
