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


int main(int argc, char* argv[])
{

    if (argc != 2)
    {
        std::cerr << "Usage: " << std::endl
                  << "catpp <filename.nya>"
                  << std::endl;
        return 1;
    }

    // remove the old program first, so a failed compile can't leave a stale ./out behind
    std::filesystem::remove("out");
    std::filesystem::remove("out.o");
    std::filesystem::remove("out.asm");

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
        std::fstream file("out.asm", std::ios::out);
        file << generator.gen_prog();
    }

    if (system("nasm -felf64 out.asm") != 0) {
        std::cerr << "nasm failed, see out.asm nya" << std::endl;
        return 1;
    }
    if (system("ld -o out out.o") != 0) {
        std::cerr << "ld failed nya" << std::endl;
        return 1;
    }

    return 0;
}