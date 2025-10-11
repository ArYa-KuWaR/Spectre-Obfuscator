#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <ctime>

struct ToolPaths {
    std::string clang;
    std::string opt;
    std::string plugin;
};

void print_usage() {
    std::cerr << "Usage: ./spectre-obfuscator --input <file> --output <file> [options]\n";
    std::cerr << "Options:\n";
    std::cerr << "  --str-encrypt      Enable String Encryption\n";
    std::cerr << "  --bcf              Enable Bogus Control Flow\n";
    std::cerr << "  --bogus-code       Enable Bogus Code Insertion\n";
    std::cerr << "  --cycles <N>       Number of obfuscation cycles (default: 1)\n";
    std::cerr << "  --platform <type>  Target platform: linux or windows (default: linux)\n";
}

bool run_command(const std::string& cmd) {
    std::cout << "[CMD] " << cmd << std::endl;
    int ret = system(cmd.c_str());
    return ret == 0;
}

std::string get_file_size(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return "Unknown";
    
    std::streamsize size = file.tellg();
    file.close();
    
    std::ostringstream oss;
    oss << size << " bytes (" << std::fixed << std::setprecision(2) << (size / 1024.0) << " KB)";
    return oss.str();
}

std::string get_md5_hash(const std::string& filename) {
    std::string cmd = "md5sum " + filename + " 2>/dev/null | awk '{print $1}'";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "Unknown";
    
    char buffer[128];
    std::string result = "";
    if (fgets(buffer, 128, pipe) != nullptr) {
        result = buffer;
        if (!result.empty() && result[result.length()-1] == '\n') {
            result.erase(result.length()-1);
        }
    }
    pclose(pipe);
    return result.empty() ? "Unknown" : result;
}

std::string get_file_platform(const std::string& filename) {
    std::string cmd = "file " + filename + " 2>/dev/null";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "Unknown";
    
    char buffer[256];
    std::string result = "";
    if (fgets(buffer, 256, pipe) != nullptr) {
        result = buffer;
    }
    pclose(pipe);
    
    if (result.find("ELF") != std::string::npos) {
        if (result.find("64-bit") != std::string::npos) return "Linux (ELF 64-bit)";
        return "Linux (ELF 32-bit)";
    } else if (result.find("PE32") != std::string::npos) {
        if (result.find("x86-64") != std::string::npos) return "Windows (PE 64-bit)";
        return "Windows (PE 32-bit)";
    }
    return "Unknown";
}

std::string get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S IST");
    return ss.str();
}

void generate_report(const std::string& tempFile, const std::string& reportFile, 
                     const std::string& inputFile, const std::string& outputFile,
                     const std::vector<std::string>& passes_used, int cycles, 
                     double compilationTime, const std::string& platform) {
    std::ifstream tempReport(tempFile);
    std::ofstream finalReport(reportFile);
    std::string line;

    finalReport << "=== Spectre Obfuscator Report ===\n";
    finalReport << "Generated: " << get_current_timestamp() << "\n\n";
    
    finalReport << "[Input/Output]\n";
    finalReport << "  Input File:  " << inputFile << "\n";
    finalReport << "  Output File: " << outputFile << "\n";
    finalReport << "  Platform:    " << get_file_platform(outputFile) << "\n\n";
    
    finalReport << "[File Attributes]\n";
    finalReport << "  Size:     " << get_file_size(outputFile) << "\n";
    finalReport << "  MD5 Hash: " << get_md5_hash(outputFile) << "\n\n";
    
    finalReport << "[Obfuscation Details]\n";
    finalReport << "  Cycles: " << cycles << "\n";
    finalReport << "  Time:   " << std::fixed << std::setprecision(2) << compilationTime << " seconds\n\n";
    
    finalReport << "[Passes Applied]\n";
    for(const auto& pass : passes_used) {
        finalReport << "  - " << pass << "\n";
    }
    finalReport << "\n[Statistics]\n";

    if (tempReport.is_open()) {
        while (getline(tempReport, line)) {
            if (line.rfind("REPORT:", 0) == 0) {
                std::string cleanLine = line.substr(7);
                finalReport << "  - " << cleanLine << "\n";
            }
        }
    }
    finalReport << "\n=================================\n";
    tempReport.close();
    finalReport.close();
    remove(tempFile.c_str());
}

int main(int argc, char *argv[]) {
    std::string inputFile, outputFile;
    std::string targetPlatform = "linux";
    bool enableStrEncrypt = false;
    bool enableBcf = false;
    bool enableBogusCode = false;
    int cycles = 1;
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
        } else if (arg == "--cycles") {
            if (i + 1 < argc) {
                cycles = std::stoi(argv[++i]);
                if (cycles < 1) cycles = 1;
            }
        } else if (arg == "--platform") {
            if (i + 1 < argc) {
                targetPlatform = argv[++i];
                if (targetPlatform != "linux" && targetPlatform != "windows") {
                    std::cerr << "Error: Platform must be 'linux' or 'windows'\n";
                    return 1;
                }
            }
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

    ToolPaths paths;
    
    if (targetPlatform == "windows") {
        paths.clang = "x86_64-w64-mingw32-g++";
    } else {
        paths.clang = home + "/llvm-project/build/bin/clang++";
    }
    
    paths.opt = home + "/llvm-project/build/bin/opt";
    paths.plugin = home + "/llvm-project/build/lib/LLVMMyObfuscator.so";

    std::cout << "=== Spectre Obfuscator ===" << std::endl;
    std::cout << "Target Platform: " << targetPlatform << std::endl;
    std::cout << "Obfuscation Cycles: " << cycles << std::endl;
    std::cout << "Starting obfuscation process...\n" << std::endl;

    auto startTime = std::chrono::high_resolution_clock::now();

    std::string llFile = outputFile + ".ll";
    std::string obfuscatedLlFile = outputFile + ".obf.ll";
    std::string tempReportFile = "temp_report.txt";

    std::stringstream cmd1;
    if (targetPlatform == "windows") {
        cmd1 << home << "/llvm-project/build/bin/clang++ -S -emit-llvm "
             << "--target=x86_64-w64-mingw32 " << inputFile << " -o " << llFile;
    } else {
        cmd1 << paths.clang << " -S -emit-llvm " << inputFile << " -o " << llFile;
    }
    
    if (!run_command(cmd1.str())) { 
        std::cerr << "Error during compilation to LLVM IR.\n"; 
        return 1; 
    }

    std::string passes;
    if (enableStrEncrypt) passes += "str-encrypt,";
    if (enableBcf) passes += "bcf,";
    if (enableBogusCode) passes += "bogus-code,";

    if (!passes.empty()) {
        passes.pop_back();
        
        std::string currentInput = llFile;
        std::string currentOutput;
        
        for (int cycle = 0; cycle < cycles; cycle++) {
            std::cout << "\n--- Running obfuscation cycle " << (cycle + 1) << "/" << cycles << " ---\n";
            
            if (cycle == cycles - 1) {
                currentOutput = obfuscatedLlFile;
            } else {
                currentOutput = outputFile + ".cycle" + std::to_string(cycle) + ".ll";
            }
            
            std::stringstream cycleCmd;
            cycleCmd << paths.opt << " -load-pass-plugin=" << paths.plugin 
                     << " -passes='" << passes << "' " << currentInput 
                     << " -S -o " << currentOutput << " 2>> " << tempReportFile;
            
            if (!run_command(cycleCmd.str())) { 
                std::cerr << "Error during obfuscation cycle " << (cycle + 1) << ".\n"; 
                return 1; 
            }
            
            if (cycle > 0) {
                remove(currentInput.c_str());
            }
            
            currentInput = currentOutput;
        }
    } else {
        std::cout << "No obfuscation passes enabled. Copying IR...\n";
        std::string copy_cmd = "cp " + llFile + " " + obfuscatedLlFile;
        run_command(copy_cmd);
    }

    std::cout << "\n--- Compiling to final executable ---\n";
    
    if (targetPlatform == "windows") {
        std::string objFile = outputFile + ".o";
        
        std::stringstream llcCmd;
        llcCmd << home << "/llvm-project/build/bin/llc -filetype=obj "
               << "--mtriple=x86_64-w64-mingw32 " << obfuscatedLlFile 
               << " -o " << objFile;
        
        if (!run_command(llcCmd.str())) {
            std::cerr << "Error converting IR to object file.\n";
            return 1;
        }
        
        std::stringstream linkCmd;
        linkCmd << "x86_64-w64-mingw32-g++ " << objFile << " -o " << outputFile 
                << " -static-libgcc -static-libstdc++";
        
        if (!run_command(linkCmd.str())) {
            std::cerr << "Error linking Windows executable.\n";
            return 1;
        }
        
        remove(objFile.c_str());
        std::cout << "Windows executable created successfully.\n";
        
    } else {
        std::stringstream cmd3;
        cmd3 << paths.clang << " " << obfuscatedLlFile << " -o " << outputFile;
        
        if (!run_command(cmd3.str())) { 
            std::cerr << "Error compiling obfuscated IR to executable.\n"; 
            return 1; 
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;

    std::cout << "\n--- Cleaning up intermediate files ---\n";
    remove(llFile.c_str());
    remove(obfuscatedLlFile.c_str());

    generate_report(tempReportFile, "report.txt", inputFile, outputFile, 
                    passes_used, cycles, elapsed.count(), targetPlatform);

    std::cout << "\n=================================\n";
    std::cout << "✓ Obfuscation complete!\n";
    std::cout << "  - Final executable: " << outputFile << "\n";
    std::cout << "  - Platform: " << targetPlatform << "\n";
    std::cout << "  - Obfuscation report: report.txt\n";
    std::cout << "  - Total time: " << std::fixed << std::setprecision(2) << elapsed.count() << " seconds\n";
    std::cout << "=================================\n";

    return 0;
}
