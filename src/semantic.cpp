#include "semantic.hpp"

#include <charconv>
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <utility>


// 语义分析基本上是边模拟边找错的一个过程


namespace toyc {
namespace {

enum class Type { Int, Void, Error };
using Constant = std::optional<std::int32_t>;  // 可存值或表示没有值

// 表达式语义信息
struct ExprInfo {
    Type type;
    Constant constant = std::nullopt;
};

// 变量语义信息
struct Variable {
    bool isConst;
    Constant constant = std::nullopt;
};

// 函数签名，记录一个函数基本信息
struct Signature {
    Type result;  // 返回值类型
    std::size_t arity;  // 参数数量
};

// 获取 32 位有符号整数的取值范围
constexpr auto intMin = std::numeric_limits<std::int32_t>::min();
constexpr auto intMax = std::numeric_limits<std::int32_t>::max();

// 先用64位整数接收，看溢出不溢出
Constant intValue(std::int64_t value) {
    if (value < intMin || value > intMax) return std::nullopt;
    return static_cast<std::int32_t>(value);
}

// 字符串转整型
std::optional<std::int64_t> magnitude(std::string_view digits) {
    std::int64_t value = 0;
    const auto result = std::from_chars(digits.data(), digits.data() + digits.size(), value);
    if (result.ec != std::errc{} || result.ptr != digits.data() + digits.size()) return std::nullopt;
    return value;
}

// 表示一条语句执行结束后，程序可能去往哪里，由于可能有多种去向，所以通过位运算记录
using Exits = unsigned;
constexpr Exits next = 1, returned = 2, broke = 4, continued = 8;

class Checker {
public:
    std::vector<Diagnostic> run(const Program& program, SourcePos eof) {
        // 登记内置函数 getint 与 putint，这两个函数类似于输入输出
        functions_.emplace("getint", Signature{Type::Int, 0});
        functions_.emplace("putint", Signature{Type::Void, 1});

        // 检查是否有main函数
        bool hasMain = false;
        for (const auto& function : program.functions) {
            if (function.name.text == "main") {
                hasMain = true;
                if (function.returnType.kind != Kind::Int || !function.parameters.empty()) {
                    report(function.name.pos, "main must return int and take no parameters");
                }
            }
            // 每个函数都要 check
            checkFunction(function);
        }
        if (!hasMain) report(eof, "missing int main()");
        return std::move(diagnostics_);
    }

private:
    void report(SourcePos pos, std::string message) {
        diagnostics_.push_back({pos, std::move(message)});
    }
    void nameError(const Token& name, const char* message) {
        report(name.pos, std::string(message) + " '" + std::string(name.text) + "'");
    }

    // 从内向外查找变量
    Variable* findVariable(std::string_view name) {
        // 用反向迭代器反向遍历
        for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
            const auto found = scope->find(name);
            if (found != scope->end()) return &found->second;  // 当前作用域找到了，直接返回
        }
        return nullptr;
    }

    // 声明变量
    // scopes_.back() 为最内层作用域，变量应该被声明在它所属的当前作用域中，而最内层作用域就是程序当前所在的作用域
    // emplace 返回对应元素的迭代器与是否成功插入
    Variable* declare(const Token& name, bool isConst) {
        auto [entry, inserted] = scopes_.back().emplace(name.text, Variable{isConst});
        if (inserted) return &entry->second;
        nameError(name, "duplicate declaration of");  // 重定义
        return nullptr;
    }

    void checkFunction(const Function& fn) {
        returnType_ = fn.returnType.kind == Kind::Int ? Type::Int : Type::Void;
        // 在检查函数体之前，就先将当前函数加入函数符号表，这样就允许递归
        if (!functions_.emplace(fn.name.text, Signature{returnType_, fn.parameters.size()}).second) {
            nameError(fn.name, "duplicate function");  // 重定义
        }
        scopes_.emplace_back();  // 在作用域栈中添加一个新的空符号表
        for (const auto& parameter : fn.parameters) declare(parameter, false);
        const Exits exits = checkBlock(fn.body, true);  // 返回函数体可能具有的控制流出口
        // 判断一个 int 函数是否可能直接执行到右花括号而没有返回值
        if (returnType_ == Type::Int && (exits & next)) {
            report(fn.body.closingBrace, "int function can reach its closing brace without returning");
        }
        scopes_.pop_back();
    }

    Exits checkBlock(const Block& block, bool reachable) {
        Exits exits = next;
        // 下面这个循环中不可达的语句也会被检查，因为也要汇报是否有语义错误
        for (const auto& statement : block.statements) {
            const Exits current = check(*statement, reachable && (exits & next));  // 检查语句并取得它的出口，不断往后走
            // Unreachable statements are checked, but cannot add exits to this block.
            if (exits & next) exits = (exits & ~next) | current;  // 去掉刚才next（即已到达的），并添加current的
        }
        return exits;
    }

    // visit 可以根据 stmt.node 的内容，调用对应的 lambda 函数
    Exits check(const Stmt& stmt, bool reachable) {
        return std::visit([&](const auto& node) { return statement(node, stmt.pos, reachable); }, stmt.node);
    }

    // 所有statement函数都是通过check调用的，也是返回出口不断往后走
    Exits statement(const Block& node, SourcePos, bool reachable) {
        scopes_.emplace_back();
        const Exits exits = checkBlock(node, reachable);
        scopes_.pop_back();
        return exits;
    }
    Exits statement(const Empty&, SourcePos, bool) { return next; }
    Exits statement(const ExprStmt& node, SourcePos, bool reachable) {
        check(*node.expression, reachable);
        return next;
    }
    Exits statement(const Assign& node, SourcePos, bool reachable) {
        const auto* variable = findVariable(node.name.text);
        if (!variable) nameError(node.name, "not a declared variable:");
        else if (variable->isConst) nameError(node.name, "assignment to const");
        requireInt(*node.value, reachable);
        return next;
    }
    Exits statement(const Decl& node, SourcePos, bool reachable) {
        auto* variable = declare(node.name, node.isConst);
        if (node.initializer) {
            const auto initial = requireInt(*node.initializer, reachable);
            if (variable && variable->isConst) variable->constant = initial.constant;
        }
        return next;
    }
    Exits statement(const If& node, SourcePos, bool reachable) {
        const auto value = requireInt(*node.condition, reachable).constant;
        const Exits onTrue = check(*node.thenBranch, reachable && (!value || *value != 0));  // 	条件的值未知或者条件值为真
        const Exits onFalse = node.elseBranch
            ? check(*node.elseBranch, reachable && (!value || *value == 0)) : next;
        return value ? (*value ? onTrue : onFalse) : onTrue | onFalse;  // 条件值未知的话两条路径都有可能
    }
    Exits statement(const While& node, SourcePos, bool reachable) {
        const auto value = requireInt(*node.condition, reachable).constant;
        ++loopDepth_;
        const Exits body = check(*node.body, reachable && (!value || *value != 0));
        --loopDepth_;
        if (value && *value == 0) return next;
        return (body & returned) | ((!value || (body & broke)) ? next : 0);
    }
    Exits statement(const Break&, SourcePos pos, bool) {
        if (loopDepth_ != 0) return broke;
        report(pos, "break outside a loop");
        return next;
    }
    Exits statement(const Continue&, SourcePos pos, bool) {
        if (loopDepth_ != 0) return continued;
        report(pos, "continue outside a loop");
        return next;
    }
    Exits statement(const Return& node, SourcePos pos, bool reachable) {
        if (returnType_ == Type::Int && !node.value) report(pos, "missing int return value");
        if (node.value) {
            const auto value = check(*node.value, reachable);
            if (returnType_ == Type::Void) report(pos, "void function cannot return a value");
            else if (value.type == Type::Void) report(pos, "return value must have type int");
        }
        return returned;
    }

    ExprInfo check(const Expr& expr, bool reachable) {
        return std::visit([&](const auto& node) { return expression(node, expr.token, reachable); }, expr.node);
    }

    // 这个函数用于检查某个表达式是否可以作为整数使用
    ExprInfo requireInt(const Expr& expr, bool reachable) {
        const auto info = check(expr, reachable);
        if (info.type != Type::Void) return info;
        report(expr.token.pos, "void value used where an int is needed");
        return {Type::Error};
    }
    ExprInfo expression(const Number&, const Token& token, bool) {
        const auto value = magnitude(token.text);
        if (value && *value <= intMax) return {Type::Int, intValue(*value)};
        report(token.pos, "int literal is out of range");
        return {Type::Error};
    }
    ExprInfo expression(const Name&, const Token& token, bool) {
        if (const auto* variable = findVariable(token.text)) return {Type::Int, variable->constant};
        if (functions_.count(token.text)) nameError(token, "function is not an int value:");
        else nameError(token, "undeclared name");
        return {Type::Error};
    }
    ExprInfo expression(const Call& call, const Token& callee, bool reachable) {
        const auto fn = functions_.find(callee.text);
        const bool isFunction = fn != functions_.end() && !findVariable(callee.text);  // 函数存在且当前作用域不存在同名变量
        if (!isFunction) nameError(callee, "not a declared function:");
        bool badArguments = false;
        if (isFunction && fn->second.arity != call.arguments.size()) {
            nameError(callee, "wrong number of arguments for");
            badArguments = true;
        }
        for (const auto& arg : call.arguments) {
            const auto type = check(*arg, reachable).type;
            if (isFunction && !badArguments && type == Type::Void) {
                nameError(callee, "arguments must be int in call to");  // 参数只能是 int 类型
                badArguments = true;
            }
        }
        return {isFunction && !badArguments ? fn->second.result : Type::Error};
    }
    ExprInfo expression(const Unary& node, const Token& op, bool reachable) {
        // INT_MIN is written as unary minus applied to magnitude 2147483648.
        // 特殊处理-2147483648
        if (op.kind == Kind::Minus && std::holds_alternative<Number>(node.operand->node) &&
            magnitude(node.operand->token.text) == -static_cast<std::int64_t>(intMin)) {
            return {Type::Int, intMin};
        }
        const auto operand = requireInt(*node.operand, reachable);
        if (operand.type == Type::Error || !operand.constant) return operand;  // 如果已经有语义错误或无法确定具体数值就返回操作数的语义信息
        const auto value = static_cast<std::int64_t>(*operand.constant);
        if (op.kind == Kind::Minus) return {Type::Int, intValue(-value)};
        if (op.kind == Kind::Bang) return {Type::Int, intValue(!value)};
        return operand;
    }

    ExprInfo expression(const Binary& node, const Token& op, bool reachable) {
        const auto left = requireInt(*node.left, reachable);
        // 是否短路
        const bool shortCircuit = left.constant &&
            ((op.kind == Kind::And && *left.constant == 0) ||
             (op.kind == Kind::Or && *left.constant != 0));
        const auto right = requireInt(*node.right, reachable && !shortCircuit);
        if (left.type == Type::Error || right.type == Type::Error) return {Type::Error};
        if (shortCircuit) return { Type::Int, intValue(op.kind == Kind::Or) };  // 按序处理，不是仅处理Or
        if ((op.kind == Kind::Slash || op.kind == Kind::Percent) && right.constant == 0) {
            if (reachable) report(op.pos, "division or remainder by zero");
            return {reachable ? Type::Error : Type::Int};
        }
        if (!left.constant || !right.constant) return {Type::Int};

        const std::int64_t l = *left.constant, r = *right.constant;
        switch (op.kind) {
        case Kind::Plus: return {Type::Int, intValue(l + r)};
        case Kind::Minus: return {Type::Int, intValue(l - r)};
        case Kind::Star: return {Type::Int, intValue(l * r)};
        case Kind::Slash: return {Type::Int, intValue(l / r)};
        case Kind::Percent:
            return {Type::Int, l == intMin && r == -1 ? std::nullopt : intValue(l % r)};
        case Kind::Less: return {Type::Int, intValue(l < r)};
        case Kind::Greater: return {Type::Int, intValue(l > r)};
        case Kind::LessEqual: return {Type::Int, intValue(l <= r)};
        case Kind::GreaterEqual: return {Type::Int, intValue(l >= r)};
        case Kind::Equal: return {Type::Int, intValue(l == r)};
        case Kind::NotEqual: return {Type::Int, intValue(l != r)};
        case Kind::And: return {Type::Int, intValue(l && r)};
        case Kind::Or: return {Type::Int, intValue(l || r)};
        default: return {Type::Error};
        }
    }

    std::unordered_map<std::string_view, Signature> functions_;  // 	函数符号表
    std::vector<std::unordered_map<std::string_view, Variable>> scopes_;  // 	变量作用域栈
    std::vector<Diagnostic> diagnostics_;  // 保存语义错误
    Type returnType_ = Type::Void;  // 	当前函数的返回类型
    unsigned loopDepth_ = 0;  // 	当前循环嵌套深度
};

} // namespace

std::vector<Diagnostic> checkSemantics(const Program& program, SourcePos endOfFile) {
    return Checker().run(program, endOfFile);
}

} // namespace toyc