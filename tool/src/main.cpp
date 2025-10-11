#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <sstream>
#include <fstream>

struct ToolPaths {
    std::string clang;
    std::string opt;
    std::string plugin;
};

void print_usage() {
    std::cerr << "Usage: ./spectre-obfuscator --input <file> --output <file> [options]\n";
    std::cerr << "Options:\n";
    std::cerr << "  --str-encrypt   Enable String Encryption\n";
    std::cerr << "  --bcf           Enable Bogus Control Flow\n";
    std::cerr << "  --bogus-code    Enable Bogus Code Insertion\n";
}

bool run_command(const std::string& cmd) {
    std::cout << "[CMD] " << cmd << std::endl;
    int ret = system(cmd.c_str());
    return ret == 0;
}

void generate_report(const std::string& tempFile, const std::string& outputFile, const std::vector<std::string>& passes_used) {
    std::ifstream tempReport(tempFile);
    std::ofstream finalReport(outputFile);
    std::string line;

    finalReport << "--- Obfuscation Report ---\n\n";
    finalReport << "Passes Enabled:\n";
    for(const auto& pass : passes_used) {
        finalReport << "  - " << pass << "\n";
    }
    finalReport << "\nDetails:\n";

    if (tempReport.is_open()) {
        while (getline(tempReport, line)) {
            if (line.rfind("REPORT:", 0) == 0) {
                std::string cleanLine = line.substr(7);
                finalReport << "  - " << cleanLine << "\n";
            }
        }
    }
    finalReport << "\n--- End of Report ---\n";
    tempReport.close();
    finalReport.close();
    remove(tempFile.c_str());
}

int main(int argc, char *argv[]) {
    std::string inputFile, outputFile;
    bool enableStrEncrypt = false;
    bool enableBcf = false;
    bool enableBogusCode = false;
    std::vector<std::string> passes_used;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--input") {
            if (i + 1 < argc) inputFile = argv[++i];
        } else if (arg == "--output") {
            if (i + 1 < argc) outputFile = argv[++i];
        } else if (arg == "--str-encrypt") {
            enableStrEncrypt = true;
            passes_used.push_back("str-encrypt");
        } else if (arg == "--bcf") {
            enableBcf = true;
            passes_used.push_back("bcf");
        } else if (arg == "--bogus-code") {
            enableBogusCode = true;
            passes_used.push_back("bogus-code");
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

    std::cout << "Starting obfuscation process...\n";

    std::string llFile = outputFile + ".ll";
    std::string obfuscatedLlFile = outputFile + ".obf.ll";
    std::string tempReportFile = "temp_report.txt";

    // Step 1: Compile to LLVM IR
    std::stringstream cmd1;
    cmd1 << paths.clang << " -S -emit-llvm " << inputFile << " -o " << llFile;
    if (!run_command(cmd1.str())) { 
        std::cerr << "Error during compilation to LLVM IR.\n"; 
        return 1; 
    }

    // Step 2: Apply obfuscation passes
    std::string passes;
    if (enableStrEncrypt) passes += "str-encrypt,";
    if (enableBcf) passes += "bcf,";
    if (enableBogusCode) passes += "bogus-code,";

    std::stringstream cmd2;
    if (!passes.empty()) {
        passes.pop_back();
        cmd2 << paths.opt << " -load-pass-plugin=" << paths.plugin 
             << " -passes='" << passes << "' " << llFile 
             << " -S -o " << obfuscatedLlFile << " 2> " << tempReportFile;
        if (!run_command(cmd2.str())) { 
            std::cerr << "Error during obfuscation.\n"; 
            return 1; 
        }
    } else {
        std::string copy_cmd = "cp " + llFile + " " + obfuscatedLlFile;
        run_command(copy_cmd);
    }

    // Step 3: Compile obfuscated IR to executable
    std::stringstream cmd3;
    cmd3 << paths.clang << " " << obfuscatedLlFile << " -o " << outputFile;
    if (!run_command(cmd3.str())) { 
        std::cerr << "Error compiling obfuscated IR to executable.\n"; 
        return 1; 
    }

    // Step 4: Cleanup
    std::cout << "Cleaning up intermediate files...\n";
    remove(llFile.c_str());
    remove(obfuscatedLlFile.c_str());

    // Step 5: Generate report
    generate_report(tempReportFile, "report.txt", passes_used);

    std::cout << "\nObfuscation complete!\n";
    std::cout << "  - Final executable: " << outputFile << "\n";
    std::cout << "  - Obfuscation report: report.txt\n";

    return 0;
}
