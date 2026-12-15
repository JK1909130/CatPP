#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "parser.hpp"

class Generator {
public:
    inline explicit Generator(NodeProg prog)
        : m_prog(std::move(prog)) {
    }

    void gen_term(const NodeTerm* term) {
        struct TermVisitor {
            Generator* gen;
            void operator()(const NodeTermIntLit* term_int_lit) const {
                gen->m_output << "    mov rax, " << term_int_lit->int_lit.value.value()<<"\n";
                gen->push("rax");
            }
            void operator()(const NodeTermIdent* term_ident) const {
                const Var& var = gen->lookup_var(term_ident->ident.value.value());
                std::stringstream offset;
                offset << "QWORD [rsp + " << gen->var_offset(var) << "]"; // YOU WOULDNT HAVE GEUSSED TS
                gen->push(offset.str());
            }
            void operator()(const NodeTermParen* term_paren) const {
                gen->gen_expr(term_paren->expr);
            }
            void operator()(const NodeTermNot* term_not) const { // 0 -> 1, anything else -> 0
                gen->gen_term(term_not->term);
                gen->pop("rax");
                gen->m_output << "    test rax, rax\n";
                gen->m_output << "    sete al\n";
                gen->m_output << "    movzx rax, al\n";
                gen->push("rax");
            }
            void operator()(const NodeTermCall* term_call) const {
                gen->gen_call(term_call);
            }
            void operator()(const NodeTermNeg* term_neg) const {
                gen->gen_term(term_neg->term);
                gen->pop("rax");
                gen->m_output << "    neg rax\n";
                gen->push("rax");
            }
        };
        TermVisitor visitor{.gen = this};
        std::visit(visitor, term->meow);
    }

    void gen_bin_expr(const NodeBinExpr* bin_expr) {
        struct BinExprVisitor {
          Generator* gen;
            void operator()(const NodeBinExprAdd* add) const {
                gen->gen_expr(add->lhs);  // left side first, like Java/Python
                gen->gen_expr(add->rhs);
                gen->pop("rbx");          // rhs
                gen->pop("rax");          // lhs
                gen->m_output << "    add rax, rbx\n";
                gen->push("rax");
            }
            void operator()(const NodeBinExprSub* sub) const {
                gen->gen_expr(sub->lhs);  // left side first, like Java/Python
                gen->gen_expr(sub->rhs);
                gen->pop("rbx");          // rhs
                gen->pop("rax");          // lhs
                gen->m_output << "    sub rax, rbx\n";
                gen->push("rax");
            }
            void operator()(const NodeBinExprMult* mult) const {
                gen->gen_expr(mult->lhs);  // left side first, like Java/Python
                gen->gen_expr(mult->rhs);
                gen->pop("rbx");          // rhs
                gen->pop("rax");          // lhs
                gen->m_output << "    imul rax, rbx\n"; // signed, and leaves rdx alone
                gen->push("rax");
            }
            void operator()(const NodeBinExprDiv* div) const {
                gen->gen_expr(div->lhs);  // left side first, like Java/Python
                gen->gen_expr(div->rhs);
                gen->pop("rbx");          // rhs
                gen->pop("rax");          // lhs
                gen->m_output << "    cqo\n";       // sign-extend rax into rdx:rax, div uses both
                gen->m_output << "    idiv rbx\n";
                gen->push("rax");
            }
            void operator()(const NodeBinExprCmp* cmp) const { // result is 1 or 0
                gen->gen_expr(cmp->lhs);  // left side first, like Java/Python
                gen->gen_expr(cmp->rhs);
                gen->pop("rbx");          // rhs
                gen->pop("rax");          // lhs
                gen->m_output << "    cmp rax, rbx\n";
                gen->m_output << "    " << set_instr(cmp->op) << " al\n";
                gen->m_output << "    movzx rax, al\n";
                gen->push("rax");
            }
            void operator()(const NodeBinExprAnd* and_) const { // short-circuits like C
                std::string false_lbl = gen->create_label();
                std::string end_lbl = gen->create_label();
                gen->gen_expr(and_->lhs);
                gen->pop("rax");
                gen->m_output << "    test rax, rax\n";
                gen->m_output << "    jz " << false_lbl << "\n";
                gen->gen_expr(and_->rhs);
                gen->pop("rax");
                gen->m_output << "    test rax, rax\n";
                gen->m_output << "    jz " << false_lbl << "\n";
                gen->m_output << "    mov rax, 1\n";
                gen->m_output << "    jmp " << end_lbl << "\n";
                gen->m_output << false_lbl << ":\n";
                gen->m_output << "    mov rax, 0\n";
                gen->m_output << end_lbl << ":\n";
                gen->push("rax");
            }
            void operator()(const NodeBinExprOr* or_) const {
                std::string true_lbl = gen->create_label();
                std::string end_lbl = gen->create_label();
                gen->gen_expr(or_->lhs);
                gen->pop("rax");
                gen->m_output << "    test rax, rax\n";
                gen->m_output << "    jnz " << true_lbl << "\n";
                gen->gen_expr(or_->rhs);
                gen->pop("rax");
                gen->m_output << "    test rax, rax\n";
                gen->m_output << "    jnz " << true_lbl << "\n";
                gen->m_output << "    mov rax, 0\n";
                gen->m_output << "    jmp " << end_lbl << "\n";
                gen->m_output << true_lbl << ":\n";
                gen->m_output << "    mov rax, 1\n";
                gen->m_output << end_lbl << ":\n";
                gen->push("rax");
            }

            static std::string set_instr(TokenType op) {
                switch (op) {
                    case TokenType::eq_eq:   return "sete";
                    case TokenType::bang_eq: return "setne";
                    case TokenType::lt:      return "setl";
                    case TokenType::gt:      return "setg";
                    case TokenType::lt_eq:   return "setle";
                    case TokenType::gt_eq:   return "setge";
                    default: assert(false); return "";
                }
            }
        };
        BinExprVisitor visitor{.gen = this};
        std::visit(visitor, bin_expr->meow);
    }

    void gen_expr(const NodeExpr* expr) {
        struct ExprVisitor {
            Generator* gen;
            void operator()(const NodeTerm* term) const
            {
                gen->gen_term(term);
            }
            void operator()(const NodeBinExpr* bin_expr) const
            {
                gen->gen_bin_expr(bin_expr);
            }
        };

        ExprVisitor visitor{.gen = this};
        std::visit(visitor, expr->meow);
    }

    // evaluates cond, jumps to false_lbl if it's 0
    void gen_cond_jump(const NodeExpr* cond, const std::string& false_lbl) {
        gen_expr(cond);
        pop("rax");
        m_output << "    test rax, rax\n";
        m_output << "    jz " << false_lbl << "\n";
    }

    void gen_scope(const NodeScope* scope) {
        begin_scope();
        for (const NodeStmt& stmt : scope->stmts) {
            gen_stmt(stmt);
        }
        end_scope();
    }

    // args are pushed left to right, then call; the callee leaves its result in rax
    void gen_call(const NodeTermCall* call) {
        const std::string& name = call->name.value.value();
        if (!m_funcs.contains(name)) {
            std::cerr << "Unmeowed function: " << name << std::endl;
            exit(1);
        }
        const NodeFunc* func = m_funcs.at(name);
        if (func->params.size() != call->args.size()) {
            std::cerr << "Function " << name << " wants " << func->params.size()
                      << " awgument(s) but got " << call->args.size() << " nya" << std::endl;
            exit(1);
        }
        for (const NodeExpr* arg : call->args) {
            gen_expr(arg);
        }
        m_output << "    call catpp_fn_" << name << "\n";
        if (!call->args.empty()) {
            m_output << "    add rsp, " << call->args.size() * 8 << "\n"; // drop the args
            m_stack_size -= call->args.size();
        }
        push("rax");
    }

    // stack frame inside a function, rbp points at the saved rbp:
    //   [rbp + 16 + 8*k] = args, last arg closest   [rbp + 8] = return address
    // the args get copied into normal stack vars, so the rest of the
    // generator (rsp-relative vars, scopes) works unchanged
    void gen_func(const NodeFunc* func) {
        m_vars.clear();
        m_scopes.clear();
        m_stack_size = 0;
        m_in_function = true;

        size_t n = func->params.size();
        m_output << "\ncatpp_fn_" << func->name.value.value() << ":\n";
        m_output << "    push rbp\n";
        m_output << "    mov rbp, rsp\n";
        for (size_t i = 0; i < n; i++) {
            const std::string& param = func->params[i].value.value();
            for (const Var& var : m_vars) {
                if (var.name == param) {
                    std::cerr << "Dupwicate pawametew " << param << " in " << func->name.value.value() << std::endl;
                    exit(1);
                }
            }
            std::stringstream arg;
            arg << "QWORD [rbp + " << 16 + (n - 1 - i) * 8 << "]";
            push(arg.str());
            m_vars.push_back(Var {.name = param, .stack_loc = m_stack_size - 1});
        }
        // body shares the params' scope, so 'meow a' with a param named a is a redeclaration (like C)
        for (const NodeStmt& stmt : func->body->stmts) {
            gen_stmt(stmt);
        }
        m_output << "    mov rax, 0\n"; // fell off the end -> returns 0
        gen_func_epilogue();
    }

    void gen_func_epilogue() {
        m_output << "    mov rsp, rbp\n"; // throws away every local at once
        m_output << "    pop rbp\n";
        m_output << "    ret\n";
    }

    void gen_assign(const NodeStmtAssign* stmt_assign) {
        const Var& var = lookup_var(stmt_assign->ident.value.value());
        gen_expr(stmt_assign->expr);
        pop("rax");
        m_output << "    mov QWORD [rsp + " << var_offset(var) << "], rax\n";
    }

    void gen_stmt(const NodeStmt& stmt) {
        struct StmtVisitor { // cant believe im doing ts
            Generator* gen;
            void operator()(const NodeStmtExit* stmt_exit) const
            {
                gen->gen_expr(stmt_exit->expr);
                gen->m_output << "    mov rax, 60\n";
                gen->pop("rdi");
                gen->m_output << "    syscall\n";
            }
            void operator()(const NodeStmtLet* stmt_meow) const
            {
                const std::string& name = stmt_meow->ident.value.value();
                // only the current scope counts, inner scopes may shadow outer vars
                for (size_t i = gen->current_scope_start(); i < gen->m_vars.size(); i++) {
                    if (gen->m_vars[i].name == name) {
                        std::cerr << "Wedeclawation of vawiable: " << name << std::endl;
                        exit(1);
                    }
                }
                gen->gen_expr(stmt_meow->expr); // value is pushed, that slot becomes the var
                gen->m_vars.push_back(Var {.name = name, .stack_loc = gen->m_stack_size - 1});
            }
            void operator()(const NodeStmtAssign* stmt_assign) const
            {
                gen->gen_assign(stmt_assign);
            }
            void operator()(const NodeScope* scope) const
            {
                gen->gen_scope(scope);
            }
            void operator()(const NodeStmtIf* stmt_if) const
            {
                std::string else_lbl = gen->create_label();
                std::string end_lbl = gen->create_label();
                gen->gen_cond_jump(stmt_if->cond, else_lbl);
                gen->gen_scope(stmt_if->then);
                gen->m_output << "    jmp " << end_lbl << "\n";
                gen->m_output << else_lbl << ":\n";
                if (stmt_if->els != nullptr) {
                    gen->gen_stmt(*stmt_if->els);
                }
                gen->m_output << end_lbl << ":\n";
            }
            void operator()(const NodeStmtWhile* stmt_while) const
            {
                std::string start_lbl = gen->create_label();
                std::string end_lbl = gen->create_label();
                gen->m_output << start_lbl << ":\n";
                gen->gen_cond_jump(stmt_while->cond, end_lbl);
                gen->gen_scope(stmt_while->body);
                gen->m_output << "    jmp " << start_lbl << "\n";
                gen->m_output << end_lbl << ":\n";
            }
            void operator()(const NodeStmtFor* stmt_for) const
            {
                // the init var (meow i = 0) lives in its own scope around the loop
                gen->begin_scope();
                if (stmt_for->init != nullptr) {
                    gen->gen_stmt(*stmt_for->init);
                }
                std::string start_lbl = gen->create_label();
                std::string end_lbl = gen->create_label();
                gen->m_output << start_lbl << ":\n";
                if (stmt_for->cond != nullptr) {
                    gen->gen_cond_jump(stmt_for->cond, end_lbl);
                }
                gen->gen_scope(stmt_for->body);
                if (stmt_for->step != nullptr) {
                    gen->gen_assign(stmt_for->step);
                }
                gen->m_output << "    jmp " << start_lbl << "\n";
                gen->m_output << end_lbl << ":\n";
                gen->end_scope();
            }
            void operator()(const NodeStmtCall* stmt_call) const
            {
                gen->gen_call(stmt_call->call);
                gen->pop("rax"); // result not used
            }
            void operator()(const NodeStmtReturn* stmt_return) const
            {
                if (stmt_return->expr != nullptr) {
                    gen->gen_expr(stmt_return->expr);
                    gen->pop("rax");
                } else {
                    gen->m_output << "    mov rax, 0\n";
                }
                if (gen->m_in_function) {
                    gen->gen_func_epilogue();
                } else { // wetuwn in the main program ends it, like return in C's main
                    gen->m_output << "    mov rdi, rax\n";
                    gen->m_output << "    mov rax, 60\n";
                    gen->m_output << "    syscall\n";
                }
            }
            void operator()(const NodeStmtPwint* stmt_pwint) const
            {
                gen->m_uses_pwint = true;
                if (std::holds_alternative<NodeExpr*>(stmt_pwint->meow)) {
                    gen->gen_expr(std::get<NodeExpr*>(stmt_pwint->meow));
                    gen->pop("rax");
                    gen->m_output << "    call catpp_pwint_int\n";
                } else {
                    const std::string& str = std::get<Token>(stmt_pwint->meow).value.value();
                    if (str.length() > 2000) {
                        std::cerr << "Stwing too long for one cat (max 2000 bytes) nya" << std::endl;
                        exit(1);
                    }
                    std::string lbl = gen->add_string(str);
                    gen->m_output << "    mov rsi, " << lbl << "\n";
                    gen->m_output << "    mov rdx, " << str.length() << "\n";
                    gen->m_output << "    mov r9, " << display_width(str) << "\n";
                    gen->m_output << "    call catpp_cat_say\n";
                }
            }
        };

        StmtVisitor visitor{.gen = this};
        std::visit(visitor, stmt.meow);
    }

    [[nodiscard]]std::string gen_prog() {
        // know every function up front, so they can be called before they're defined
        for (const NodeFunc* func : m_prog.funcs) {
            const std::string& name = func->name.value.value();
            if (m_funcs.contains(name)) {
                std::cerr << "Function " << name << " is defined twice nya" << std::endl;
                exit(1);
            }
            m_funcs.insert({name, func});
        }

        m_output << "section .text\nglobal _start\n_start:\n"; //default fucking header

        for (const NodeStmt& stmt : m_prog.stmts) {
           gen_stmt(stmt);
        }

        m_output << "    mov rax, 60\n"; //default exit(0)
        m_output << "    mov rdi, 0\n";
        m_output << "    syscall\n";

        for (const NodeFunc* func : m_prog.funcs) {
            gen_func(func);
        }

        if (m_uses_pwint) {
            m_output << pwint_runtime << cat_art_data();
        }
        if (!m_data.str().empty()) {
            m_output << "\nsection .data\n" << m_data.str();
        }
        return m_output.str();
    }
private:

    void push(const std::string& reg) {
        m_output << "    push " << reg << "\n";
        m_stack_size++;
    }

    void pop(const std::string& reg) {
        m_output << "    pop " << reg << "\n";
        m_stack_size--;
    }

    struct Var {
        std::string name;
        size_t stack_loc;
    };

    // newest first, so an inner scope's var wins over an outer one
    const Var& lookup_var(const std::string& name) const {
        for (auto it = m_vars.rbegin(); it != m_vars.rend(); ++it) {
            if (it->name == name) {
                return *it;
            }
        }
        std::cerr << "Unmeowed identifier: " << name << std::endl;
        exit(1);
    }

    [[nodiscard]] size_t var_offset(const Var& var) const {
        return (m_stack_size - var.stack_loc - 1) * 8;
    }

    [[nodiscard]] size_t current_scope_start() const {
        return m_scopes.empty() ? 0 : m_scopes.back();
    }

    void begin_scope() {
        m_scopes.push_back(m_vars.size());
    }

    // drops every var declared in this scope off the stack
    void end_scope() {
        size_t pop_count = m_vars.size() - m_scopes.back();
        if (pop_count > 0) {
            m_output << "    add rsp, " << pop_count * 8 << "\n";
            m_stack_size -= pop_count;
        }
        m_vars.erase(m_vars.begin() + static_cast<long>(m_scopes.back()), m_vars.end());
        m_scopes.pop_back();
    }

    // how many terminal columns a UTF-8 string takes, so the bubble lines up
    // even with Chinese/Japanese/Korean text or emoji (2 columns each)
    static size_t display_width(const std::string& s) {
        size_t width = 0;
        for (size_t i = 0; i < s.length();) {
            auto c = static_cast<unsigned char>(s[i]);
            uint32_t cp;
            size_t len;
            if (c < 0x80)              { cp = c;        len = 1; }
            else if ((c >> 5) == 0x6)  { cp = c & 0x1F; len = 2; }
            else if ((c >> 4) == 0xE)  { cp = c & 0x0F; len = 3; }
            else if ((c >> 3) == 0x1E) { cp = c & 0x07; len = 4; }
            else                       { cp = '?';      len = 1; } // broken byte
            for (size_t k = 1; k < len && i + k < s.length(); k++) {
                cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
            }
            i += len;
            if (cp >= 0x300 && cp <= 0x36F) continue;          // combining accents
            bool wide = (cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF)
                     || (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF)
                     || (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFF60)
                     || (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F300 && cp <= 0x1FAFF)
                     || (cp >= 0x20000 && cp <= 0x3FFFD);
            width += wide ? 2 : 1;
        }
        return width;
    }

    std::string create_label() {
        return "label" + std::to_string(m_label_count++);
    }

    // puts a string literal in .data, returns its label
    std::string add_string(const std::string& str) {
        std::string lbl = "catpp_str" + std::to_string(m_string_count++);
        m_data << lbl << ": db ";
        if (str.empty()) {
            m_data << "0"; // nasm wants at least one byte, length stays 0
        }
        for (size_t i = 0; i < str.length(); i++) {
            if (i > 0) m_data << ",";
            m_data << static_cast<int>(static_cast<unsigned char>(str[i]));
        }
        m_data << "\n";
        return lbl;
    }

    // the smug cat, converted from a photo (tools/photo_to_ascii.py), one line per row
    static constexpr const char* cat_art = R"CAT(
                                           \____/
                                       \\\:::---:|
                                    \\...:::::..:
  _//                          ____. ...:----:..|
      //__________________.:.:::     ..:::::::.:|
                                      .....   =%|
                               /---\\     .  :%%|
                              /      \_      *%%|
                           _//         -     -%%%
  =*+=.                      .-=+****=:/      *%%|
 -%%%%%#*+-:.               -%%%%*%%%%#=        #|
 .*%%%%%%%%%-               +%%%%%%%%*=          |
 / :=+**+=--                :=--===:. \

                                                  |
                                        ..       :|
..           .---:----=++=.         ..:-+=::     :%
-.           /-#%#*#*%@#+.             =+---:..  :%|
..              :*%@@#-               =*--:::.   +%%
...            .:-+#*-::..  .   ....-**-:.:.     *%%|
  ..:.:::--=--==+*#%%#*+====+====+*##+-..         .*%|
   ..-==+*###%%%%@%%%%%%%%%%%%%%%%#*=-::..         /-|
::----=++**###%%#################*+=--:.             /|
)CAT";
    static constexpr size_t cat_mouth_row = 21; // the bubble's text line sits level with this row

    // asm helpers, only emitted when the program uses pwint
    //   catpp_pwint_int: rax = number  -> turns it into text, then cat_say
    //   catpp_cat_say:   rsi = text, rdx = bytes, r9 = columns -> cat with the bubble beside its mouth
    static constexpr const char* pwint_runtime = R"ASM(
%macro catpp_copy 1              ; append a block of cat art to the output buffer
    mov rsi, %1
    mov rcx, %1_len
    rep movsb
%endmacro

catpp_pwint_int:
    mov rdi, catpp_numbuf + 31   ; fill digits from the back
    xor rcx, rcx                 ; length
    xor r8, r8                   ; 1 if negative
    test rax, rax
    jns .digits
    neg rax
    mov r8, 1
.digits:
    mov rbx, 10
.next_digit:
    xor rdx, rdx
    div rbx
    add dl, '0'
    mov [rdi], dl
    dec rdi
    inc rcx
    test rax, rax
    jnz .next_digit
    test r8, r8
    jz .done
    mov byte [rdi], '-'
    dec rdi
    inc rcx
.done:
    lea rsi, [rdi + 1]
    mov rdx, rcx
    mov r9, rcx                  ; digits are 1 column each
    jmp catpp_cat_say

; rsi = text, rdx = length in bytes (max 2000), r9 = width in terminal columns
catpp_cat_say:
    mov r10, rsi
    mov r11, rdx
    mov rdi, catpp_outbuf
    catpp_copy catpp_cat_above   ; cat rows above the bubble
    catpp_copy catpp_cat_row1    ; cat row, then  ______
    mov byte [rdi], ' '
    inc rdi
    mov rcx, r9
    add rcx, 2
    mov al, '_'
    rep stosb
    mov byte [rdi], 10
    inc rdi
    catpp_copy catpp_cat_row2    ; mouth row, then  < text >
    mov byte [rdi], '<'
    mov byte [rdi + 1], ' '
    add rdi, 2
    mov rsi, r10
    mov rcx, r11
    rep movsb
    mov byte [rdi], ' '
    mov byte [rdi + 1], '>'
    mov byte [rdi + 2], 10
    add rdi, 3
    catpp_copy catpp_cat_row3    ; cat row, then  ------
    mov byte [rdi], ' '
    inc rdi
    mov rcx, r9
    add rcx, 2
    mov al, '-'
    rep stosb
    mov byte [rdi], 10
    inc rdi
    catpp_copy catpp_cat_below   ; rest of the cat
    mov rdx, rdi                 ; write(1, outbuf, len)
    sub rdx, catpp_outbuf
    mov rax, 1
    mov rdi, 1
    mov rsi, catpp_outbuf
    syscall
    ret

section .bss
catpp_numbuf: resb 32
catpp_outbuf: resb 8192
)ASM";

    // splits the cat into: rows above the bubble, the 3 rows beside it (padded
    // so the bubble lines up), rows below; emitted as raw bytes in .rodata
    static std::string cat_art_data() {
        std::vector<std::string> rows;
        std::stringstream art(std::string(cat_art).substr(1)); // skip the leading newline
        for (std::string row; std::getline(art, row);) {
            rows.push_back(row);
        }
        size_t width = 0;
        for (const auto& row : rows) width = std::max(width, row.length());
        std::string above, below;
        std::string beside[3];
        for (size_t i = 0; i < rows.size(); i++) {
            if (i + 1 < cat_mouth_row)      above += rows[i] + "\n";
            else if (i <= cat_mouth_row + 1) beside[i + 1 - cat_mouth_row] = rows[i] + std::string(width + 1 - rows[i].length(), ' ');
            else                            below += rows[i] + "\n";
        }
        auto bytes = [](const std::string& label, const std::string& str) {
            std::stringstream out;
            out << label << ":";
            for (size_t i = 0; i < str.length(); i++) {
                out << (i % 32 == 0 ? "\n    db " : ",") << static_cast<int>(static_cast<unsigned char>(str[i]));
            }
            out << "\n" << label << "_len equ $ - " << label << "\n";
            return out.str();
        };
        return "\nsection .rodata\n" + bytes("catpp_cat_above", above) + bytes("catpp_cat_row1", beside[0])
             + bytes("catpp_cat_row2", beside[1]) + bytes("catpp_cat_row3", beside[2]) + bytes("catpp_cat_below", below);
    }

    const NodeProg m_prog;
    std::stringstream m_output;
    std::stringstream m_data;
    size_t m_stack_size = 0;
    std::vector<Var> m_vars{};
    std::vector<size_t> m_scopes{};
    size_t m_label_count = 0;
    size_t m_string_count = 0;
    bool m_uses_pwint = false;
    bool m_in_function = false;
    std::unordered_map<std::string, const NodeFunc*> m_funcs{};
};
