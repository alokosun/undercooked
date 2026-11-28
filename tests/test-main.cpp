#include "base-TCP-test.cpp"
#include <iostream>
#include <fstream>

#ifdef _WIN32
    const std::string LOGFILE = "C:\\Users\\Grace\\Documents\\SKOOL\\CCN\\Testing Scripts\\test-output.log";
#else //linux
    const std::string LOGFILE = "/build/tests/test-output.log";
#endif

int main(int argc, char* argv[]) {
    //make logfile
    std::ofstream log_file(LOGFILE);
    if (!log_file) {
        return 1; // Failed to open file
    }
    // save original stream buffers for restoration later
    std::streambuf* original_cout = std::cout.rdbuf();
    std::streambuf* original_cerr = std::cerr.rdbuf();
    // redirect std::cout and std::cerr to logfile
    std::cout.rdbuf(log_file.rdbuf());
    std::cerr.rdbuf(log_file.rdbuf());

    base_TCP_test();
    std::cout << "Testing complete." << std::endl;

    //Restore original buffers
    std::cout.rdbuf(original_cout);
    std::cerr.rdbuf(original_cerr);
}