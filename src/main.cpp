
#include "lexer.hpp"
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
    // 检查命令行参数
    if (argc != 2 || std::string_view(argv[1]) != "-token") {
        std::cerr << "Usage: compiler -token\n";
        return 2;
    }

    // 从标准输入读取 ToyC 源代码
    std::ios::sync_with_stdio(false);
    const std::string source{
        std::istreambuf_iterator<char>(std::cin), {}  // 创建一个迭代器，从标准输入流中逐个读取 char，从而不会丢掉空白字符
    };

    // 执行词法分析
    const auto result = toyc::lex(source);

    // 输出词法错误
    if (!result.diagnostics.empty()) {
        std::cout << "reject\n";

        for (const auto& error : result.diagnostics) {
            std::cout << error.pos.line << ' '
                << error.message << '\n';
        }

        std::cout << '\n';
    }

    // 按照实验要求输出 Token
    std::size_t index = 0;

    for (const auto& token : result.tokens) {
        if (token.kind == toyc::Kind::End)
            break;

        std::cout << index++ << ':';

        if (token.kind == toyc::Kind::Ident)
            std::cout << "Ident";
        else if (token.kind == toyc::Kind::Integer)
            std::cout << "IntConst";
        else
            std::cout << '\'' << token.text << '\'';

        std::cout << ":\"" << token.text << "\"\n";
    }

    return 0;
}
