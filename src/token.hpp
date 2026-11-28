#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace toyc {

    // 用来记录源代码位置
    struct SourcePos {
        std::size_t offset = 0;  // 相对于整个源代码开头的字节偏移量
        std::size_t line = 0;  // 当前行号
        std::size_t column = 0;  // 当前列号
    };

    // 保存编译过程中发现的错误
    struct Diagnostic {
        SourcePos pos;
        std::string message;
    };

    enum class Kind {
        End, Ident, Integer,
        Int, Void, Const, If, Else, While, Break, Continue, Return,
        LParen, RParen, LBrace, RBrace, Comma, Semicolon,
        Assign, Plus, Minus, Star, Slash, Percent, Bang,
        Less, Greater, LessEqual, GreaterEqual, Equal, NotEqual, And, Or,
    };

    struct Token {
        Kind kind;
        std::string_view text; // 原始文本，但实质上为引用，只记录指针和长度
        SourcePos pos;
    };

} // namespace toyc