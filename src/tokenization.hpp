#pragma once

#include <algorithm>
#include <cctype>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

enum class TokenType {
    exit,
    int_lit,
    string_lit,
    semi,
    open_paren, close_paren,
    open_curly, close_curly,
    ident,
    meow,       // variable declaration
    meoif,      // if
    meolse,     // else
    miaw,       // while
    fur,        // for
    pwint,      // print
    purr,       // function definition
    wetuwn,     // return
    comma,
    eq,
    plus,
    sub,
    mult,
    div,
    eq_eq,      // ==
    bang_eq,    // !=
    lt,         // <
    gt,         // >
    lt_eq,      // <=
    gt_eq,      // >=
    and_and,    // &&
    or_or,      // ||
    bang        // !
};

// precedence, low -> high (same order as C)
inline std::optional<int> bin_lvl(TokenType type) { //this also doubles as an "is_bin_op" check
    switch (type) {
        case TokenType::or_or:
            return 0;
        case TokenType::and_and:
            return 1;
        case TokenType::eq_eq:
        case TokenType::bang_eq:
            return 2;
        case TokenType::lt:
        case TokenType::gt:
        case TokenType::lt_eq:
        case TokenType::gt_eq:
            return 3;
        case TokenType::plus:
        case TokenType::sub:
            return 4;
        case TokenType::mult:
        case TokenType::div:
            return 5;
        default:
            return {};
    }
}


struct Token {
    TokenType type;
    std::optional<std::string> value;
};

class Tokenizer {
    public:
    inline explicit Tokenizer(std::string src)
        : m_src(std::move(src))
        {
        }

    inline std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        std::string buf;
        if (starts_with("\xEF\xBB\xBF")) { // UTF-8 BOM some Windows editors add
            m_index = 3;
        }
        while (peek().has_value()) {
            if (is_alpha(peek().value()) || peek().value() == '_') {
                buf.push_back(consume());
                while (peek().has_value() && (is_alpha(peek().value()) || is_digit(peek().value()) || peek().value() == '_')) {
                    buf.push_back(consume());
                }
                if (buf == "exit") { //exit keywork detected
                    tokens.push_back({.type = TokenType::exit});
                }
                else if (buf == "meow") {
                    tokens.push_back({.type = TokenType::meow});
                }
                else if (buf == "meoif") {
                    tokens.push_back({.type = TokenType::meoif});
                }
                else if (buf == "meolse") {
                    tokens.push_back({.type = TokenType::meolse});
                }
                else if (buf == "miaw") {
                    tokens.push_back({.type = TokenType::miaw});
                }
                else if (buf == "fur") {
                    tokens.push_back({.type = TokenType::fur});
                }
                else if (buf == "pwint") {
                    tokens.push_back({.type = TokenType::pwint});
                }
                else if (buf == "purr") {
                    tokens.push_back({.type = TokenType::purr});
                }
                else if (buf == "wetuwn") {
                    tokens.push_back({.type = TokenType::wetuwn});
                }
                else {
                    tokens.push_back({.type = TokenType::ident, .value = buf});
                }
                buf.clear();
            }
            else if (is_digit(peek().value())) {
                buf.push_back(consume());
                while (peek().has_value() && is_digit(peek().value())) {
                    buf.push_back(consume());
                }
                // must fit in a signed 64-bit int (nasm would silently chop it)
                std::string digits = buf.substr(std::min(buf.find_first_not_of('0'), buf.length() - 1));
                if (digits.length() > 19 || (digits.length() == 19 && digits > "9223372036854775807")) {
                    std::cerr << "Number " << buf << " is too big (max 9223372036854775807) nya" << std::endl;
                    exit(1);
                }
                tokens.push_back({.type = TokenType::int_lit, .value = buf});
                buf.clear();
            }
            else if (starts_with("(=^.^=)")) { // comment, runs to the end of the line
                while (peek().has_value() && peek().value() != '\n') {
                    consume();
                }
            }
            else if (peek().value() == '"') {
                consume(); // opening "
                while (true) {
                    if (!peek().has_value() || peek().value() == '\n') {
                        std::cerr << "Unclosed stwing, expected '\"' nya" << std::endl;
                        exit(1);
                    }
                    char c = consume();
                    if (c == '"') {
                        break;
                    }
                    if (c == '\\') { // only \" and \\ (the cat bubble is one line)
                        if (peek().has_value() && (peek().value() == '"' || peek().value() == '\\')) {
                            buf.push_back(consume());
                        } else {
                            std::cerr << "Unknown escape in stwing (only \\\" and \\\\ work) nya" << std::endl;
                            exit(1);
                        }
                    } else {
                        buf.push_back(c);
                    }
                }
                tokens.push_back({.type = TokenType::string_lit, .value = buf});
                buf.clear();
            }
            else if (peek().value()=='(') {
                consume();
                tokens.push_back({.type = TokenType::open_paren});
            }
            else if (peek().value()==')') {
                consume();
                tokens.push_back({.type = TokenType::close_paren});
            }
            else if (peek().value()=='{') {
                consume();
                tokens.push_back({.type = TokenType::open_curly});
            }
            else if (peek().value()=='}') {
                consume();
                tokens.push_back({.type = TokenType::close_curly});
            }
            else if (peek().value()==',') {
                consume();
                tokens.push_back({.type = TokenType::comma});
            }
            else if (peek().value()==';') {
                consume();
                tokens.push_back({.type = TokenType::semi});
            }
            else if (starts_with("==")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::eq_eq});
            }
            else if (starts_with("!=")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::bang_eq});
            }
            else if (starts_with("<=")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::lt_eq});
            }
            else if (starts_with(">=")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::gt_eq});
            }
            else if (starts_with("&&")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::and_and});
            }
            else if (starts_with("||")) {
                consume(); consume();
                tokens.push_back({.type = TokenType::or_or});
            }
            else if (peek().value() == '<') {
                consume();
                tokens.push_back({.type = TokenType::lt});
            }
            else if (peek().value() == '>') {
                consume();
                tokens.push_back({.type = TokenType::gt});
            }
            else if (peek().value() == '!') {
                consume();
                tokens.push_back({.type = TokenType::bang});
            }
            else if (peek().value() == '=') {
                consume();
                tokens.push_back({.type = TokenType::eq});
            }
            else if (peek().value() == '+') {
                consume();
                tokens.push_back({.type = TokenType::plus});
            }else if (peek().value() == '-') {
                consume();
                tokens.push_back({.type = TokenType::sub});
            }
            else if (peek().value() == '*') {
                consume();
                tokens.push_back({.type = TokenType::mult});
            }
            else if (peek().value() == '/') {
                consume();
                tokens.push_back({.type = TokenType::div});
            }
            else if (std::isspace(static_cast<unsigned char>(peek().value()))) {
                consume();
            }else {
                    std::cerr<<"Unknown chawactew: '" << peek().value() << "'" <<std::endl;
                    exit(1);
                }
        }
        m_index = 0; // reset
        return tokens;
    }

    private:
        [[nodiscard]]std::optional<char> peek(size_t offset = 0) const {
            if (m_index + offset >= m_src.length())
                return {};
            else {
                return m_src[m_index + offset];
            }
        }

        // ASCII only, and safe for bytes >= 128 (std::isalpha(char) isn't)
        static bool is_alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
        static bool is_digit(char c) { return c >= '0' && c <= '9'; }

        [[nodiscard]]bool starts_with(const std::string& s) const {
            return m_src.compare(m_index, s.length(), s) == 0;
        }

        inline char consume() {
            return m_src[m_index++];
        }

        const std::string m_src;
        size_t m_index = 0;
};
