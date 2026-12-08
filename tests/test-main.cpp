#include "base-TCP-test.cpp"
#include "resolve-hostname.cpp"
#include "map-test.cpp"

#include <iostream>
#include <fstream>

#ifdef _WIN32
    const std::string LOGFILE = "C:\\Users\\Grace\\Documents\\SKOOL\\CCN\\Testing Scripts\\test-output.log";
#else //linux
    const std::string LOGFILE = "/build/tests/test-output.log";
#endif

std::string HOSTNAME = "rpi-imposter";

int main(int argc, char* argv[]) {
    bool log = true;
    bool pos = false;
    std::streambuf* original_cout;
    std::streambuf* original_cerr;

    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            if (std::string(argv[i]) == "no-log" || std::string(argv[i]) == "console")  {
                log = false;
                if (i == 1) pos = true;
            }
        }
    }

    if (log) {
        //make logfile
        std::ofstream log_file(LOGFILE);
        if (!log_file) {
            return 1; // Failed to open file
        }
        // save original stream buffers for restoration later
        original_cout = std::cout.rdbuf();
        original_cerr = std::cerr.rdbuf();
        // redirect std::cout and std::cerr to logfile
        std::cout.rdbuf(log_file.rdbuf());
        std::cerr.rdbuf(log_file.rdbuf());
    }

    if (argc > 1 && !pos) {
        std::string argument = std::string(argv[1]);

        if (argument == "help") {
            std::cout << "Options: base-TCP, hostname-resolve. Use argument console or no-log to print output to console." << std::endl;
        } else if (argument == "base-TCP") {
            base_TCP_test();
        } else if (argument == "hostname-resolve") {
            test_resolve_hostname(HOSTNAME);
        } else if (argument == "map-test") {
            map_test();
        } else {
            std::cout << "Option unknown. Run help for list of options" << std::endl;
        }
    } else {
        std::cout << "Base TCP test" << std::endl;
        base_TCP_test();

        std::cout << "Hostname Resolution test with " << HOSTNAME << std::endl;
        test_resolve_hostname(HOSTNAME);
    }
    std::cout << "Testing complete." << std::endl;

    //Restore original buffers
    if (log) {
        std::cout.rdbuf(original_cout);
        std::cerr.rdbuf(original_cerr);
        std::cout << "Output in " << LOGFILE << std::endl;
    }
}