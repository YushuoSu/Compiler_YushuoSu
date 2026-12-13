#pragma once

#include "token.hpp"

#include <memory>
#include <variant>
#include <vector>

namespace toyc {

// 表达式节点
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;  // 此处使用智能指针

struct Number {};
struct Name {};
struct Call { std::vector<ExprPtr> arguments; };
struct Unary { ExprPtr operand; };  // 一元表达式
struct Binary { ExprPtr left, right; };  // 二元表达式

struct Expr {
    Token token; // Literal, name, callee, or operator, depending on the node.
    std::variant<Number, Name, Call, Unary, Binary> node;
};

// 语句节点
struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

// 语句块
struct Block {
    std::vector<StmtPtr> statements;  // 保留语句块中的所有语句
    SourcePos closingBrace;  // 记录右花括号的位置
};
struct Empty {};  // 空语句
struct ExprStmt { ExprPtr expression; };  // 表达式语句
struct Assign { Token name; ExprPtr value; };  // 赋值语句
struct Decl { Token name; bool isConst; ExprPtr initializer; };  // 声明语句（ToyC 只有 int 类型）
struct If { ExprPtr condition; StmtPtr thenBranch, elseBranch; };
struct While { ExprPtr condition; StmtPtr body; };
struct Break {};
struct Continue {};
struct Return { ExprPtr value; };

struct Stmt {
    SourcePos pos;
    std::variant<Block, Empty, ExprStmt, Assign, Decl, If, While, Break, Continue, Return> node;
};

struct Function {
    Token returnType;
    Token name;
    std::vector<Token> parameters;
    Block body;
};

struct Program {
    std::vector<Function> functions;
};

} // namespace toyc