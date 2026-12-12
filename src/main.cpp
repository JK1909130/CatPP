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

    std::string contents;
    {
        std::stringstream ss;
        std::fstream input(argv[1], std::ios::in);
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

    system("nasm -felf64 out.asm");
    system("ld -o out out.o");

    return 0;
}