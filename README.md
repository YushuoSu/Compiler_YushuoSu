

\# CompilerSystemApt



\## 项目介绍



基于 C++17 实现的 ToyC 编译器，目前已完成词法分析模块。



\## 实现原理



采用手写词法分析器，从左向右扫描源代码，

通过关键字表和符号表识别词法单元，

支持最长匹配、注释处理、非法字符报告和错误恢复。



\## 编译方法



cmake -S . -B build

cmake --build build



\## 运行方法



./compiler -token < input.c



\## 文件说明



\- token.hpp：词法单元及错误诊断的数据结构

\- lexer.hpp：词法分析接口

\- lexer.cpp：词法分析器实现

\- main.cpp：输入输出及程序入口



