#pragma once
#include <cassert>

#include "tokenization.hpp"
#include <variant>

#include "arena.hpp"

    struct NodeExpr; // its a round structure, gotta get *around* it somehow asbdajsbduia
    struct NodeTerm;
    struct NodeStmt;

    struct NodeTermIntLit {
        Token int_lit;
    };
    struct NodeTermIdent {
        Token ident;
    };
    struct NodeTermParen {
        NodeExpr* expr;
    };
    struct NodeTermNot {   // !term
        NodeTerm* term;
    };
    struct NodeTermNeg {   // -term
        NodeTerm* term;
    };
    struct NodeTermCall {  // name(arg, arg, ...)
        Token name;
        std::vector<NodeExpr*> args;
    };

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
    struct NodeBinExprCmp {  // == != < > <= >=, op says which one
        TokenType op;
        NodeExpr* lhs;
        NodeExpr* rhs;
    };
    struct NodeBinExprAnd {
        NodeExpr* lhs;
        NodeExpr* rhs;
    };
    struct NodeBinExprOr {
        NodeExpr* lhs;
        NodeExpr* rhs;
    };

    struct NodeBinExpr {
        std::variant<NodeBinExprAdd* ,NodeBinExprMult* , NodeBinExprSub* , NodeBinExprDiv*,
                     NodeBinExprCmp*, NodeBinExprAnd*, NodeBinExprOr*> meow;
    };

    struct NodeTerm {
        std::variant<NodeTermIntLit* , NodeTermIdent*, NodeTermParen*, NodeTermNot*, NodeTermNeg*, NodeTermCall*> meow;
    };

    struct NodeExpr {
        std::variant<NodeTerm*, NodeBinExpr*> meow;
    };

    struct NodeStmtExit {
        NodeExpr* expr;
    };
    struct NodeStmtLet {     // meow x = expr;
        Token ident;
        NodeExpr* expr;
    };
    struct NodeStmtAssign {  // x = expr;
        Token ident;
        NodeExpr* expr;
    };
    struct NodeScope {       // { stmts }
        std::vector<NodeStmt> stmts;
    };
    struct NodeStmtIf {      // meoif (cond) {..} meolse {..} / meolse meoif ...
        NodeExpr* cond;
        NodeScope* then;
        NodeStmt* els = nullptr;  // a NodeScope or another NodeStmtIf, or nothing
    };
    struct NodeStmtWhile {   // miaw (cond) {..}
        NodeExpr* cond;
        NodeScope* body;
    };
    struct NodeStmtFor {     // fur (init; cond; step) {..}, every part optional
        NodeStmt* init = nullptr;
        NodeExpr* cond = nullptr;
        NodeStmtAssign* step = nullptr;
        NodeScope* body;
    };
    struct NodeStmtCall {    // name(args);  result is thrown away
        NodeTermCall* call;
    };
    struct NodeStmtReturn {  // wetuwn expr;  or  wetuwn;
        NodeExpr* expr = nullptr;
    };
    struct NodeStmtPwint {   // pwint(expr); or pwint("stwing");
        std::variant<NodeExpr*, Token> meow;
    };

    struct NodeStmt {
        std::variant<NodeStmtExit* , NodeStmtLet*, NodeStmtAssign*, NodeScope*,
                     NodeStmtIf*, NodeStmtWhile*, NodeStmtFor*, NodeStmtPwint*,
                     NodeStmtCall*, NodeStmtReturn*> meow;
    };

    struct NodeFunc {        // purr name(a, b) { ... }
        Token name;
        std::vector<Token> params;
        NodeScope* body;
    };

    struct NodeProg {
        std::vector<NodeStmt> stmts;   // the main program, top to bottom
        std::vector<NodeFunc*> funcs;  // purr functions, can be anywhere at the top level
    };


class Parser {
    public:
        inline explicit Parser(const std::vector<Token>& tokens)
            : m_tokens(tokens),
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
            else if (peek().has_value() && peek().value().type == TokenType::ident
                     && peek(1).has_value() && peek(1).value().type == TokenType::open_paren) {
                auto term = m_allocator.alloc<NodeTerm>();
                term->meow = parse_call();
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
            else if (try_consume(TokenType::bang)) {
                auto inner = parse_term();
                if (!inner.has_value()) {
                    std::cerr << "Expected expwession after '!' nya" << std::endl;
                    exit(1);
                }
                auto term_not = m_allocator.alloc<NodeTermNot>();
                term_not->term = inner.value();
                auto term = m_allocator.alloc<NodeTerm>();
                term->meow = term_not;
                return term;
            }
            else if (try_consume(TokenType::sub)) { // negative numbers: -5, -x
                auto inner = parse_term();
                if (!inner.has_value()) {
                    std::cerr << "Expected expwession after '-' nya" << std::endl;
                    exit(1);
                }
                auto term_neg = m_allocator.alloc<NodeTermNeg>();
                term_neg->term = inner.value();
                auto term = m_allocator.alloc<NodeTerm>();
                term->meow = term_neg;
                return term;
            }
            else {
                    return {};
                }
        }

        std::optional<NodeExpr*> parse_expr(int min_lvl = 0) {
            DepthGuard guard(m_depth); // way-too-deep nesting would overflow the compiler's own stack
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
                expr_lhs2->meow = expr_lhs->meow;

                if (op.type == TokenType::plus) {
                    auto add = m_allocator.alloc<NodeBinExprAdd>();
                    add->lhs = expr_lhs2;
                    add->rhs = expr_rhs.value();
                    expr->meow = add;
                }
                else if (op.type == TokenType::sub) {
                    auto sub = m_allocator.alloc<NodeBinExprSub>();
                    sub->lhs = expr_lhs2;
                    sub->rhs = expr_rhs.value();
                    expr->meow = sub;
                }
                else if (op.type == TokenType::mult) {
                    auto mult = m_allocator.alloc<NodeBinExprMult>();
                    mult->lhs = expr_lhs2;
                    mult->rhs = expr_rhs.value();
                    expr->meow = mult;
                } else if (op.type == TokenType::div) {
                    auto div = m_allocator.alloc<NodeBinExprDiv>();
                    div->lhs = expr_lhs2;
                    div->rhs = expr_rhs.value();
                    expr->meow = div;
                }
                else if (op.type == TokenType::eq_eq || op.type == TokenType::bang_eq
                      || op.type == TokenType::lt || op.type == TokenType::gt
                      || op.type == TokenType::lt_eq || op.type == TokenType::gt_eq) {
                    auto cmp = m_allocator.alloc<NodeBinExprCmp>();
                    cmp->op = op.type;
                    cmp->lhs = expr_lhs2;
                    cmp->rhs = expr_rhs.value();
                    expr->meow = cmp;
                }
                else if (op.type == TokenType::and_and) {
                    auto and_ = m_allocator.alloc<NodeBinExprAnd>();
                    and_->lhs = expr_lhs2;
                    and_->rhs = expr_rhs.value();
                    expr->meow = and_;
                }
                else if (op.type == TokenType::or_or) {
                    auto or_ = m_allocator.alloc<NodeBinExprOr>();
                    or_->lhs = expr_lhs2;
                    or_->rhs = expr_rhs.value();
                    expr->meow = or_;
                }else{
                    assert(false);
                }
                expr_lhs->meow = expr;
            }
            return expr_lhs;
        }

        // name(arg, arg, ...)  -- assumes peek is ident and peek(1) is '('
        NodeTermCall* parse_call() {
            auto call = m_allocator.alloc<NodeTermCall>();
            call->name = consume();
            consume(); // '('
            if (!try_consume(TokenType::close_paren)) {
                while (true) {
                    auto arg = parse_expr();
                    if (!arg.has_value()) {
                        std::cerr << "Expected awgument in call to " << call->name.value.value() << " nya" << std::endl;
                        exit(1);
                    }
                    call->args.push_back(arg.value());
                    if (try_consume(TokenType::comma)) {
                        continue;
                    }
                    try_consume(TokenType::close_paren, "Expected ')' or ',' in call nya");
                    break;
                }
            }
            return call;
        }

        // purr name(a, b) { ... }
        NodeFunc* parse_func() {
            consume(); // purr
            auto func = m_allocator.alloc<NodeFunc>();
            func->name = try_consume(TokenType::ident, "Expected function name after purr nya");
            try_consume(TokenType::open_paren, "Expected '(' after function name nya");
            if (!try_consume(TokenType::close_paren)) {
                while (true) {
                    func->params.push_back(try_consume(TokenType::ident, "Expected pawametew name nya"));
                    if (try_consume(TokenType::comma)) {
                        continue;
                    }
                    try_consume(TokenType::close_paren, "Expected ')' or ',' after pawametew nya");
                    break;
                }
            }
            func->body = expect_scope("purr " + func->name.value.value() + "(...)");
            return func;
        }

        // { stmt stmt ... }
        std::optional<NodeScope*> parse_scope() {
            if (!try_consume(TokenType::open_curly).has_value()) {
                return {};
            }
            DepthGuard guard(m_depth);
            auto scope = m_allocator.alloc<NodeScope>();
            while (auto stmt = parse_stmt()) {
                scope->stmts.push_back(stmt.value());
            }
            try_consume(TokenType::close_curly, "Expected '}' nya");
            return scope;
        }

        // x = expr   (no ';' here, fur's step has none)
        NodeStmtAssign* parse_assign() {
            auto stmt_assign = m_allocator.alloc<NodeStmtAssign>();
            stmt_assign->ident = consume();
            consume(); // '='
            if (auto expr = parse_expr()) {
                stmt_assign->expr = expr.value();
            } else {
                std::cerr << "invalid expweshun nya" << std::endl;
                exit(1);
            }
            return stmt_assign;
        }

        // (cond) -- used by meoif and miaw
        NodeExpr* parse_paren_cond(const std::string& keyword) {
            try_consume(TokenType::open_paren, "Expected '(' after " + keyword + " nya");
            auto cond = parse_expr();
            if (!cond.has_value()) {
                std::cerr << "Expected condition after " << keyword << " nya" << std::endl;
                exit(1);
            }
            try_consume(TokenType::close_paren, "Expected ')' nya");
            return cond.value();
        }

        NodeScope* expect_scope(const std::string& after) {
            auto scope = parse_scope();
            if (!scope.has_value()) {
                std::cerr << "Expected '{' after " << after << " nya" << std::endl;
                exit(1);
            }
            return scope.value();
        }

        std::optional<NodeStmt> parse_stmt() {
            if (!peek().has_value()) {
                return {};
            }
            if (peek().value().type == TokenType::exit
                    && peek(1).has_value()
                    && peek(1).value().type == TokenType::open_paren) {
                consume(); // consumes exit
                consume(); // consumes open paren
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
                    else if (peek().value().type == TokenType::ident
                             && peek(1).has_value() && peek(1).value().type == TokenType::open_paren) {
                        auto stmt_call = m_allocator.alloc<NodeStmtCall>();
                        stmt_call->call = parse_call();
                        try_consume(TokenType::semi,"Expected ';' nya");
                        return NodeStmt { .meow = stmt_call };
                    }
                    else if (try_consume(TokenType::wetuwn)) {
                        auto stmt_return = m_allocator.alloc<NodeStmtReturn>();
                        if (!try_consume(TokenType::semi)) {
                            auto expr = parse_expr();
                            if (!expr.has_value()) {
                                std::cerr << "invalid expweshun aftew wetuwn nya" << std::endl;
                                exit(1);
                            }
                            stmt_return->expr = expr.value();
                            try_consume(TokenType::semi,"Expected ';' nya");
                        }
                        return NodeStmt { .meow = stmt_return };
                    }
                    else if (peek().value().type == TokenType::purr) {
                        std::cerr << "purr functions can only be defined at the top level, not inside {} nya" << std::endl;
                        exit(1);
                    }
                    else if (is_assign_start()) {
                        auto stmt_assign = parse_assign();
                        try_consume(TokenType::semi,"Expected ';' nya");
                        return NodeStmt { .meow = stmt_assign };
                    }
                    else if (peek().value().type == TokenType::open_curly) {
                        return NodeStmt { .meow = parse_scope().value() };
                    }
                    else if (try_consume(TokenType::meoif)) {
                        auto stmt_if = m_allocator.alloc<NodeStmtIf>();
                        stmt_if->cond = parse_paren_cond("meoif");
                        stmt_if->then = expect_scope("meoif (...)");
                        if (try_consume(TokenType::meolse)) {
                            auto els = m_allocator.alloc<NodeStmt>();
                            if (peek().has_value() && peek().value().type == TokenType::meoif) {
                                *els = parse_stmt().value(); // meolse meoif ... chains
                            } else {
                                els->meow = expect_scope("meolse");
                            }
                            stmt_if->els = els;
                        }
                        return NodeStmt { .meow = stmt_if };
                    }
                    else if (try_consume(TokenType::miaw)) {
                        auto stmt_while = m_allocator.alloc<NodeStmtWhile>();
                        stmt_while->cond = parse_paren_cond("miaw");
                        stmt_while->body = expect_scope("miaw (...)");
                        return NodeStmt { .meow = stmt_while };
                    }
                    else if (try_consume(TokenType::fur)) {
                        try_consume(TokenType::open_paren, "Expected '(' after fur nya");
                        auto stmt_for = m_allocator.alloc<NodeStmtFor>();
                        // init: meow i = 0;  or  i = 0;  or just ;
                        if (!try_consume(TokenType::semi)) {
                            std::optional<NodeStmt> init_stmt;
                            if (peek().has_value() && (peek().value().type == TokenType::meow || is_assign_start())) {
                                init_stmt = parse_stmt(); // eats the ';' too
                            }
                            if (!init_stmt.has_value()) {
                                std::cerr << "fur's fiwst pawt must be like 'meow i = 0' nya" << std::endl;
                                exit(1);
                            }
                            auto init = m_allocator.alloc<NodeStmt>();
                            *init = init_stmt.value();
                            stmt_for->init = init;
                        }
                        // cond (empty = loop forever)
                        if (peek().has_value() && peek().value().type != TokenType::semi) {
                            auto cond = parse_expr();
                            if (!cond.has_value()) {
                                std::cerr << "Expected fur condition nya" << std::endl;
                                exit(1);
                            }
                            stmt_for->cond = cond.value();
                        }
                        try_consume(TokenType::semi, "Expected ';' after fur condition nya");
                        // step: i = i + 1
                        if (peek().has_value() && peek().value().type != TokenType::close_paren) {
                            if (!is_assign_start()) {
                                std::cerr << "fur's step must be like 'i = i + 1' nya" << std::endl;
                                exit(1);
                            }
                            stmt_for->step = parse_assign();
                        }
                        try_consume(TokenType::close_paren, "Expected ')' nya");
                        stmt_for->body = expect_scope("fur (...)");
                        return NodeStmt { .meow = stmt_for };
                    }
                    else if (try_consume(TokenType::pwint)) {
                        try_consume(TokenType::open_paren, "Expected '(' after pwint nya");
                        auto stmt_pwint = m_allocator.alloc<NodeStmtPwint>();
                        if (auto str = try_consume(TokenType::string_lit)) {
                            stmt_pwint->meow = str.value();
                        } else if (auto expr = parse_expr()) {
                            stmt_pwint->meow = expr.value();
                        } else {
                            std::cerr << "pwint wants a stwing or an expwession nya" << std::endl;
                            exit(1);
                        }
                        try_consume(TokenType::close_paren, "Expected ')' nya");
                        try_consume(TokenType::semi, "Expected ';' nya");
                        return NodeStmt { .meow = stmt_pwint };
                    }
                    else {
                        return {};
                    }
        }

        std::optional<NodeProg> parse_prog() {
            NodeProg prog;
            while (peek().has_value()) {
                if (peek().value().type == TokenType::purr) {
                    prog.funcs.push_back(parse_func());
                }
                else if (auto stmt = parse_stmt()) {
                    prog.stmts.push_back(stmt.value());
                } else {
                    std::cerr << "invalid statement nya" <<std::endl;
                    exit(1);
                }
            }
            return prog;
        }

    private:
    struct DepthGuard {
        size_t& depth;
        explicit DepthGuard(size_t& d) : depth(d) {
            if (++depth > 1000) {
                std::cerr << "Code is nested too deep (ovew 1000 levels) nya" << std::endl;
                exit(1);
            }
        }
        ~DepthGuard() { depth--; }
    };

    [[nodiscard]]std::optional<Token> peek(size_t offset = 0) const {
        if (m_index + offset >= m_tokens.size())
            return {};
        else {
            return m_tokens[m_index + offset];
        }
    }

    [[nodiscard]]bool is_assign_start() const { // ident '='
        return peek().has_value() && peek().value().type == TokenType::ident
            && peek(1).has_value() && peek(1).value().type == TokenType::eq;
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
        size_t m_depth = 0;
        ArenaAllocator m_allocator;
};
