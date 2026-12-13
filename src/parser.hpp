#pragma once
#include <cassert>

#include "tokenization.hpp"
#include <variant>

#include "arena.hpp"

struct NodeTermIntLit {
        Token int_lit;
    };

    struct NodeExpr; // its a round structure, gotta get *around* it somehow asbdajsbduia

    struct NodeBinExprDiv {
        NodeExpr* lhs;  // left side expr
        NodeExpr* rhs;  // right
    };
    struct NodeBinExprMult {
        NodeExpr* lhs;  // left side expr
        NodeExpr* rhs;  // right
    };
    struct NodeBinExprAdd {
        NodeExpr* lhs;  // left side expr
        NodeExpr* rhs;  // right
    };
    struct NodeBinExprSub {
        NodeExpr* lhs;  // left side expr
        NodeExpr* rhs;  // right
    };
    struct NodeTermIdent {
        Token ident;
    };

    struct NodeBinExpr {
        std::variant<NodeBinExprAdd* ,NodeBinExprMult* , NodeBinExprSub* , NodeBinExprDiv*  > meow;
    };


    struct NodeTermParen {
        NodeExpr* expr;
    };
    struct NodeStmtExit {
        NodeExpr* expr;
    };
    struct NodeTerm {
        std::variant<NodeTermIntLit* , NodeTermIdent*, NodeTermParen*> meow;
    };

    struct NodeExpr {
        std::variant<NodeTerm*, NodeBinExpr*> meow;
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
                }
            else if (auto open_paren = try_consume(TokenType::open_paren)) {
                auto expr = parse_expr();
                if (!expr.has_value()) {
                    std::cerr << "Expected expwession" << std::endl;
                    exit(1);
                }
                try_consume(TokenType::close_paren, "Expected ')'");
                auto term_paren = m_allocator.alloc<NodeTermParen>();
                term_paren->expr = expr.value();
                auto term = m_allocator.alloc<NodeTerm>();
                term->meow = term_paren;
                return term;
            }
            else {
                    return {};
                }
        }

        std::optional<NodeExpr*> parse_expr(int min_lvl = 0) {
            std::optional<NodeTerm* > term_lhs = parse_term();
            if (!term_lhs.has_value()) { // we HAVE a term
                return{};
            }
            auto expr_lhs = m_allocator.alloc<NodeExpr>();
            expr_lhs->meow = term_lhs.value();
            while (true) {
                std::optional<Token> curr_tokn = peek();             // in the case where we have just a single
                std::optional<int> lvl;
                if (curr_tokn.has_value()) {                        // expr and not operation
                  lvl = bin_lvl(curr_tokn->type);
                  if (!lvl.has_value() || lvl < min_lvl) {
                    break;
                  }
                } else {
                    break;
                }
                Token op = consume();
                int next_min_lvl = lvl.value() +1;
                auto expr_rhs = parse_expr(next_min_lvl);
                if (!expr_rhs.has_value()) {
                    std::cerr << "Unpawsable expwession " << std::endl;
                    exit(1);
                }
                auto expr = m_allocator.alloc<NodeBinExpr>();
                auto expr_lhs2 = m_allocator.alloc<NodeExpr>();

                if (op.type == TokenType::plus) {
                    auto add = m_allocator.alloc<NodeBinExprAdd>();
                    expr_lhs2->meow = expr_lhs->meow;
                    add->lhs = expr_lhs2;
                    add->rhs = expr_rhs.value();
                    expr->meow = add;
                }
                else if (op.type == TokenType::sub) {
                    auto sub = m_allocator.alloc<NodeBinExprSub>();
                    expr_lhs2->meow = expr_lhs->meow;
                    sub->lhs = expr_lhs2;
                    sub->rhs = expr_rhs.value();
                    expr->meow = sub;
                }
                else if (op.type == TokenType::mult) {
                    auto mult = m_allocator.alloc<NodeBinExprMult>();
                    expr_lhs2->meow = expr_lhs->meow;
                    mult->lhs = expr_lhs2;
                    mult->rhs = expr_rhs.value();
                    expr->meow = mult;
                } else if (op.type == TokenType::div) {
                    auto div = m_allocator.alloc<NodeBinExprDiv>();
                    expr_lhs2->meow = expr_lhs->meow;
                    div->lhs = expr_lhs2;
                    div->rhs = expr_rhs.value();
                    expr->meow = div;
                }else{
                    assert(false);
                }
                expr_lhs->meow = expr;
            }
            return expr_lhs;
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
            exit(1);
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
