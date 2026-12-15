#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <optional>
#include <vector>
#include <filesystem>

#include "./tokenization.hpp"
#include "./parser.hpp"
#include "./generation.hpp"
#include "./arena.hpp"


// wraps a path in single quotes for system(), so spaces and quotes in names are safe
std::string shell_quote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    return out + "'";
}

int main(int argc, char* argv[])
{

    if (argc != 2)
    {
        std::cerr << "Usage: " << std::endl
                  << "catpp <filename.nya>   (builds ./filename)"
                  << std::endl;
        return 1;
    }

    // hello.nya -> ./hello (plus hello.asm and hello.o), in the current folder
    const std::string name = std::filesystem::path(argv[1]).stem().string();
    if (name.empty()) {
        std::cerr << "Can't name the pwogwam after " << argv[1] << " nya" << std::endl;
        return 1;
    }
    const std::string exe_path = "./" + name;
    const std::string asm_path = name + ".asm";
    const std::string obj_path = name + ".o";

    std::error_code ec;
    // a source file with no .nya ending would be overwritten by its own program
    if (std::filesystem::exists(exe_path) && std::filesystem::equivalent(exe_path, argv[1], ec)) {
        std::cerr << "The pwogwam would ovewwrite " << argv[1] << ", give it a .nya ending nya" << std::endl;
        return 1;
    }
    // don't let "catpp catpp.nya" next to the compiler overwrite the compiler itself
    if (std::filesystem::exists(exe_path)
        && std::filesystem::equivalent(exe_path, "/proc/self/exe", ec)) {
        std::cerr << "That would ovewwrite catpp itself, rename " << argv[1] << " nya" << std::endl;
        return 1;
    }

    std::string contents;
    {
        std::stringstream ss;
        std::fstream input(argv[1], std::ios::in);
        if (!input.is_open()) {
            std::cerr << "Can't open " << argv[1] << " nya" << std::endl;
            return 1;
        }
        ss << input.rdbuf();
        contents = ss.str();
    }

    // remove the old program first, so a failed compile can't leave a stale one behind
    std::filesystem::remove(exe_path, ec);
    std::filesystem::remove(obj_path, ec);
    std::filesystem::remove(asm_path, ec);

    Tokenizer tokenizer(std::move(contents));
    std::vector<Token> tokens = tokenizer.tokenize();
    Parser parser(std::move(tokens));
    std::optional<NodeProg> prog = parser.parse_prog();

    if (!prog.has_value()) {
        std::cerr << "Invalid program nyah" << std::endl;
        exit(1);
    }

    Generator generator(prog.value());
     {
        std::fstream file(asm_path, std::ios::out);
        file << generator.gen_prog();
    }

    if (system(("nasm -felf64 " + shell_quote(asm_path) + " -o " + shell_quote(obj_path)).c_str()) != 0) {
        std::cerr << "nasm failed, see " << asm_path << " nya" << std::endl;
        return 1;
    }
    if (system(("ld -o " + shell_quote(exe_path) + " " + shell_quote(obj_path)).c_str()) != 0) {
        std::cerr << "ld failed nya" << std::endl;
        return 1;
    }

    return 0;
}
