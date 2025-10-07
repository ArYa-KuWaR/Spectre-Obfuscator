#include <iostream>
#include <string>
#include <vector>
#include <cstdlib> // Required for getenv() and system()
#include <sstream> // Required for string stream

// --- Configuration ---
// This struct holds all the paths to our tools.
struct ToolPaths {
    std::string clang;
    std::string opt;
    std::string plugin;
};

// --- Helper Functions ---
void print_usage() {
    std::cerr << "Usage: ./llvm-obfuscator --input <file> --output <file> [options]\n";
    std::cerr << "Options:\n";
    std::cerr << "  --str-encrypt   Enable String Encryption\n";
    std::cerr << "  --bcf           Enable Bogus Control Flow\n";
}

// A simple helper to run commands and check for errors
bool run_command(const std::string& cmd) {
    std::cout << "[CMD] " << cmd << std::endl;
    int ret = system(cmd.c_str());
    return ret == 0;
}


int main(int argc, char *argv[]) {
    // --- Argument Parsing ---
    std::string inputFile, outputFile;
    bool enableStrEncrypt = false;
    bool enableBcf = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--input") {
            if (i + 1 < argc) inputFile = argv[++i];
        } else if (arg == "--output") {
            if (i + 1 < argc) outputFile = argv[++i];
        } else if (arg == "--str-encrypt") {
            enableStrEncrypt = true;
        } else if (arg == "--bcf") {
            enableBcf = true;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            print_usage();
            return 1;
        }
    }

    if (inputFile.empty() || outputFile.empty()) {
        std::cerr << "Error: Input and output files must be specified.\n";
        print_usage();
        return 1;
    }

    // --- Tool Path Setup ---
    const char* home_dir = getenv("HOME");
    if (!home_dir) {
        std::cerr << "Error: HOME environment variable not set.\n";
        return 1;
    }
    std::string home(home_dir);

    ToolPaths paths = {
        home + "/llvm-project/build/bin/clang++",
        home + "/llvm-project/build/bin/opt",
        home + "/llvm-project/build/lib/LLVMMyObfuscator.so"
    };

    // --- Command Construction & Execution ---
    std::cout << "Starting obfuscation process...\n";
    
    std::string llFile = outputFile + ".ll";
    std::string obfuscatedLlFile = outputFile + ".obf.ll";

    // Step 1: Compile C++ to LLVM IR
    std::stringstream cmd1;
    cmd1 << paths.clang << " -S -emit-llvm " << inputFile << " -o " << llFile;
    if (!run_command(cmd1.str())) {
        std::cerr << "Error during compilation to LLVM IR.\n";
        return 1;
    }

    // Step 2: Run obfuscation passes with 'opt'
    std::string passes;
    if (enableStrEncrypt) passes += "str-encrypt,";
    if (enableBcf) passes += "bcf,";

    std::stringstream cmd2;
    if (!passes.empty()) {
        passes.pop_back(); // Remove trailing comma
        cmd2 << paths.opt << " -load-pass-plugin=" << paths.plugin 
             << " -passes='" << passes << "' " << llFile 
             << " -S -o " << obfuscatedLlFile;
        if (!run_command(cmd2.str())) {
            std::cerr << "Error during obfuscation.\n";
            return 1;
        }
    } else {
        // If no passes, just copy the file
        std::string copy_cmd = "cp " + llFile + " " + obfuscatedLlFile;
        run_command(copy_cmd);
    }

    // Step 3: Compile obfuscated IR to an executable
    std::stringstream cmd3;
    cmd3 << paths.clang << " " << obfuscatedLlFile << " -o " << outputFile;
    if (!run_command(cmd3.str())) {
        std::cerr << "Error compiling obfuscated IR to executable.\n";
        return 1;
    }

    // Step 4: Clean up intermediate files
    std::cout << "Cleaning up intermediate files...\n";
    remove(llFile.c_str());
    remove(obfuscatedLlFile.c_str());

    std::cout << "Obfuscation complete! Final executable is at: " << outputFile << std::endl;

    return 0;
}
