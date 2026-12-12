#pragma once
#include "tokenization.hpp"
#include <variant>

#include "arena.hpp"

struct NodeTermIntLit {
        Token int_lit;
    };
    struct NodeExpr;
    // struct NodeBinExprMulti {
    //     NodeExpr* lhs;  // left side expr
    //     NodeExpr* rhs;  // right
    // };
    struct NodeBinExprAdd {
        NodeExpr* lhs;  // left side expr
        NodeExpr* rhs;  // right
    };
    struct NodeTermIdent {
        Token ident;
    };
    struct NodeBinExpr {
        NodeBinExprAdd* add;
    };

    struct NodeTerm {
        std::variant<NodeTermIntLit* , NodeTermIdent*> meow;
    };

    struct NodeExpr {
        std::variant<NodeTerm*, NodeBinExpr*> meow;
    };

    struct NodeStmtExit {
        NodeExpr* expr;
    };

    struct NodeStmtLet {
        Token ident;
        NodeExpr* expr;
    };

    struct NodeStmt {
        std::variant<NodeStmtExit* , NodeStmtLet* > meow;
    };

    struct NodeProg {
        std::vector<NodeStmt> stmts;
    };


class Parser {
    public:
        inline explicit Parser(const std::vector<Token>& tokens)
            : m_tokens(std::move(tokens)),
            m_allocator(1024 * 1024 * 4) // 4mb
        {
        }

        std::optional<NodeTerm*> parse_term() {
            if (auto int_lit = try_consume(TokenType::int_lit)) {
                auto term_int_lit = m_allocator.alloc<NodeTermIntLit>();
                term_int_lit->int_lit = int_lit.value();
                auto term = m_allocator.alloc<NodeTerm>();
                term->meow = term_int_lit;
                return term;
            }
            else if (auto ident = try_consume(TokenType::ident)) {
                    auto expr_ident = m_allocator.alloc<NodeTermIdent>();
                    expr_ident->ident = ident.value();
                    auto term = m_allocator.alloc<NodeTerm>();
                    term->meow = expr_ident;
                    return term;
                }else {
                    return {};
                }

        }

        std::optional<NodeExpr*> parse_expr() {
            if (auto term = parse_term()) {
                if (try_consume(TokenType::plus).has_value()) { // the op is addition
                    auto bin_expr = m_allocator.alloc<NodeBinExpr>();
                    auto bin_expr_add = m_allocator.alloc<NodeBinExprAdd>();
                    auto lhs_expr = m_allocator.alloc<NodeExpr>();
                    lhs_expr->meow =  term.value();
                    bin_expr_add->lhs = lhs_expr;
                        if (auto rhs = parse_expr()) {
                            bin_expr_add->rhs = rhs.value();
                            bin_expr->add = bin_expr_add;
                            auto expr = m_allocator.alloc<NodeExpr>();
                            expr->meow = bin_expr;
                            return expr;
                        }else {
                            std::cerr << "Expected expwession" << std::endl; // add ts later
                            exit(1);
                        }

                }else {
                    auto expr = m_allocator.alloc<NodeExpr>();
                    expr->meow = term.value();
                    return expr;
                }
            }else {
                return {};
            }

        }

        std::optional<NodeStmt> parse_stmt() {
            if (peek().value().type == TokenType::exit
                    && peek(1).has_value()
                    && peek(1).value().type == TokenType::open_paren) {
                consume(); // consumes open paren
                consume(); // consumes expr
                auto stmt_exit = m_allocator.alloc<NodeStmtExit>();
                if (auto node_expr = parse_expr()) {
                    stmt_exit->expr = node_expr.value();
                }else {
                    std::cerr << "invalid expweshun nya" <<std::endl;
                    exit(1);
                }
                try_consume(TokenType::close_paren,"Expected ')' nya");
                try_consume(TokenType::semi,"Expected ';' nya");

                return NodeStmt {.meow = stmt_exit };
                    } else if (peek().has_value() && peek().value().type == TokenType::meow
                       && peek(1).has_value() && peek(1).value().type == TokenType::ident
                       && peek(2).has_value() && peek(2).value().type == TokenType::eq) {
                        consume();
                        auto stmt_meow = m_allocator.alloc<NodeStmtLet>();
                        stmt_meow->ident = consume();
                        consume();
                        if (auto expr = parse_expr()) {
                            stmt_meow->expr = expr.value();
                        } else {
                            std::cerr << "invalid expweshun nya" <<std::endl;
                            exit(1);
                        }
                        try_consume(TokenType::semi,"Expected ';' nya");
                        return NodeStmt { .meow = stmt_meow};
                    }
                    else {
                        return {};
                    }
        }

        std::optional<NodeProg> parse_prog() {
            NodeProg prog;
            while (peek().has_value()) {
                if (auto stmt = parse_stmt()) {
                    prog.stmts.push_back(stmt.value());
                } else {
                    std::cerr << "invalid statement nya" <<std::endl;
                    exit(1);
                }
            }
            return prog;
        }

    private:
    [[nodiscard]]std::optional<Token> peek(int offset = 0) const {
        if (m_index + offset >= m_tokens.size())
            return {};
        else {
            return m_tokens[m_index + offset];
        }
    }

    inline Token consume() {
        return m_tokens[m_index++];
    }

    inline Token try_consume(TokenType type, const std::string& err_msg) {
        if (peek().has_value() && peek().value().type == type) {
            return consume();
        }else {
            std::cerr << err_msg << std::endl;
        }
    }
    inline std::optional<Token> try_consume(TokenType type) {
        if (peek().has_value() && peek().value().type == type) {
            return consume();
        }else {
            return {};
        }
    }
        const std::vector<Token>& m_tokens;
        size_t m_index = 0;
        ArenaAllocator m_allocator;
};
