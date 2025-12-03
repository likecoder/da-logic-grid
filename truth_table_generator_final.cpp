#include <iostream>
#include <vector>
#include <string>
#include <stack>
#include <map>
#include <set>
#include <algorithm>
#include <stdexcept>
#include <iomanip>
#include <sstream>

using namespace std;

// 词法分析器类
class Lexer {
public:
    enum TokenType {
        TOKEN_VARIABLE,    // 变量
        TOKEN_AND,         // 与运算: &, &&
        TOKEN_OR,          // 或运算: |, ||
        TOKEN_NOT,         // 非运算: !, ~
        TOKEN_XOR,         // 异或运算: ^
        TOKEN_IMPLIES,     // 蕴含运算: ->
        TOKEN_EQUIV,       // 等价运算: <->
        TOKEN_LPAREN,      // 左括号: (
        TOKEN_RPAREN,      // 右括号: )
        TOKEN_EOF          // 结束符
    };
    
    struct Token {
        TokenType type;
        string value;
        size_t position;
        
        Token() : type(TOKEN_EOF), position(0) {}
        Token(TokenType t, const string& v = "", size_t pos = 0)
            : type(t), value(v), position(pos) {}
    };
    
    Lexer(const string& expr) : expression(expr), pos(0) {}
    
    Token nextToken() {
        // 跳过空白字符
        while (pos < expression.size() && isspace(expression[pos])) {
            pos++;
        }
        
        // 检查是否到达表达式末尾
        if (pos >= expression.size()) {
            return Token(TOKEN_EOF);
        }
        
        char current = expression[pos];
        size_t startPos = pos;
        
        // 处理变量 (字母开头，后跟字母或数字)
        if (isalpha(current)) {
            pos++;
            while (pos < expression.size() && (isalpha(expression[pos]) || isdigit(expression[pos]))) {
                pos++;
            }
            return Token(TOKEN_VARIABLE, expression.substr(startPos, pos - startPos), startPos);
        }
        
        // 处理多字符运算符
        if (current == '-') {
            pos++;
            if (pos < expression.size() && expression[pos] == '>') {
                pos++;
                return Token(TOKEN_IMPLIES, "->", startPos);
            }
            throw runtime_error("Invalid syntax at position " + to_string(pos));
        }
        
        if (current == '<') {
            pos++;
            if (pos < expression.size() && expression[pos] == '-') {
                pos++;
                if (pos < expression.size() && expression[pos] == '>') {
                    pos++;
                    return Token(TOKEN_EQUIV, "<->", startPos);
                }
            }
            throw runtime_error("Invalid syntax at position " + to_string(pos));
        }
        
        if (current == '&') {
            pos++;
            if (pos < expression.size() && expression[pos] == '&') {
                pos++;
                return Token(TOKEN_AND, "&&", startPos);
            }
            return Token(TOKEN_AND, "&", startPos);
        }
        
        if (current == '|') {
            pos++;
            if (pos < expression.size() && expression[pos] == '|') {
                pos++;
                return Token(TOKEN_OR, "||", startPos);
            }
            return Token(TOKEN_OR, "|", startPos);
        }
        
        // 处理单字符运算符
        pos++;
        switch (current) {
            case '!':
                return Token(TOKEN_NOT, "!", startPos);
            case '~':
                return Token(TOKEN_NOT, "~", startPos);
            case '^':
                return Token(TOKEN_XOR, "^", startPos);
            case '(':
                return Token(TOKEN_LPAREN, "(", startPos);
            case ')':
                return Token(TOKEN_RPAREN, ")", startPos);
            default:
                throw runtime_error("Unexpected character '" + string(1, current) + "' at position " + to_string(startPos));
        }
    }
    
private:
    string expression;
    size_t pos;
};

// 语法解析器类
class Parser {
public:
    struct PostfixItem {
        enum Type { OPERATOR, OPERAND };
        Type type;
        string value;
        
        PostfixItem(Type t, const string& v) : type(t), value(v) {}
    };
    
    Parser(const string& expression) : originalExpression(expression), lexer(expression) {
        currentToken = lexer.nextToken();
    }
    
    // 中缀表达式转后缀表达式（调度场算法）
    vector<PostfixItem> infixToPostfix() {
        vector<PostfixItem> postfix;
        stack<Lexer::Token> opStack;
        
        while (currentToken.type != Lexer::TOKEN_EOF) {
            if (currentToken.type == Lexer::TOKEN_VARIABLE) {
                postfix.emplace_back(PostfixItem::OPERAND, currentToken.value);
                eat(Lexer::TOKEN_VARIABLE);
            } else if (currentToken.type == Lexer::TOKEN_LPAREN) {
                opStack.push(currentToken);
                eat(Lexer::TOKEN_LPAREN);
            } else if (currentToken.type == Lexer::TOKEN_RPAREN) {
                while (!opStack.empty() && opStack.top().type != Lexer::TOKEN_LPAREN) {
                    postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
                    opStack.pop();
                }
                if (opStack.empty()) {
                    throw runtime_error("Mismatched parentheses");
                }
                opStack.pop(); // 弹出左括号
                eat(Lexer::TOKEN_RPAREN);
            } else {
                // 处理运算符
                Lexer::TokenType currentOp = currentToken.type;
                while (!opStack.empty() && opStack.top().type != Lexer::TOKEN_LPAREN &&
                      ((getPrecedence(opStack.top().type) > getPrecedence(currentOp)) ||
                       (getPrecedence(opStack.top().type) == getPrecedence(currentOp) && !isRightAssociative(currentOp)))) {
                    postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
                    opStack.pop();
                }
                opStack.push(currentToken);
                eat(currentOp);
            }
        }
        
        // 弹出栈中剩余的运算符
        while (!opStack.empty()) {
            if (opStack.top().type == Lexer::TOKEN_LPAREN) {
                throw runtime_error("Mismatched parentheses");
            }
            postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
            opStack.pop();
        }
        
        return postfix;
    }
    
    // 提取表达式中的所有变量
    vector<string> extractVariables() {
        set<string> varsSet;
        Lexer tempLexer(originalExpression);
        Lexer::Token token = tempLexer.nextToken();
        
        while (token.type != Lexer::TOKEN_EOF) {
            if (token.type == Lexer::TOKEN_VARIABLE) {
                varsSet.insert(token.value);
            }
            token = tempLexer.nextToken();
        }
        
        return vector<string>(varsSet.begin(), varsSet.end());
    }
    
private:
    string originalExpression;
    Lexer lexer;
    Lexer::Token currentToken;
    
    // 匹配并消耗指定类型的token
    void eat(Lexer::TokenType expectedType) {
        if (currentToken.type == expectedType) {
            currentToken = lexer.nextToken();
        } else {
            throw runtime_error("Unexpected token at position " + to_string(currentToken.position));
        }
    }
    
    // 获取运算符优先级
    int getPrecedence(Lexer::TokenType op) const {
        switch (op) {
            case Lexer::TOKEN_NOT:     return 5;
            case Lexer::TOKEN_AND:     return 4;
            case Lexer::TOKEN_XOR:     return 3;
            case Lexer::TOKEN_OR:      return 2;
            case Lexer::TOKEN_IMPLIES: return 1;
            case Lexer::TOKEN_EQUIV:   return 0;
            default:                   return -1;
        }
    }
    
    // 判断运算符是否为右结合
    bool isRightAssociative(Lexer::TokenType op) const {
        return op == Lexer::TOKEN_NOT;
    }
};

// 逻辑求值器类
class Evaluator {
public:
    Evaluator(const vector<Parser::PostfixItem>& postfixExpr) : postfix(postfixExpr) {}
    
    // 计算后缀表达式的值
    bool evaluate(const map<string, bool>& variables) const {
        stack<bool> valueStack;
        
        for (const auto& item : postfix) {
            if (item.type == Parser::PostfixItem::OPERAND) {
                // 操作数：从变量映射中获取值
                auto it = variables.find(item.value);
                if (it == variables.end()) {
                    throw runtime_error("Undefined variable: " + item.value);
                }
                valueStack.push(it->second);
            } else {
                // 运算符：从栈中弹出操作数进行计算
                if (item.value == "!" || item.value == "~") {
                    // 单目运算符
                    if (valueStack.empty()) {
                        throw runtime_error("Not enough operands for NOT operation");
                    }
                    bool val = valueStack.top();
                    valueStack.pop();
                    valueStack.push(!val);
                } else {
                    // 双目运算符
                    if (valueStack.size() < 2) {
                        throw runtime_error("Not enough operands for binary operation");
                    }
                    bool b = valueStack.top();
                    valueStack.pop();
                    bool a = valueStack.top();
                    valueStack.pop();
                    
                    bool result;
                    if (item.value == "&" || item.value == "&&") {
                        result = a && b;
                    } else if (item.value == "|" || item.value == "||") {
                        result = a || b;
                    } else if (item.value == "^") {
                        result = a != b;
                    } else if (item.value == "->") {
                        result = !a || b; // 蕴含运算：前件为真且后件为假时才为假
                    } else if (item.value == "<->") {
                        result = a == b;  // 等价运算：两者相同时为真
                    } else {
                        throw runtime_error("Unknown operator: " + item.value);
                    }
                    
                    valueStack.push(result);
                }
            }
        }
        
        if (valueStack.size() != 1) {
            throw runtime_error("Invalid expression: too many operands");
        }
        
        return valueStack.top();
    }
    
private:
    const vector<Parser::PostfixItem>& postfix;
};

// 输出格式化器类
class OutputFormatter {
public:
    OutputFormatter(const vector<string>& vars,
                   const vector<map<string, bool>>& combinations,
                   const vector<bool>& results,
                   const string& expr)
        : variables(vars), truthCombinations(combinations), results(results), expression(expr) {}
    
    // 控制台输出对齐的真值表
    void printConsoleTable() const {
        // 计算每列的宽度
        vector<int> columnWidths;
        for (const auto& var : variables) {
            columnWidths.push_back(max(2, (int)var.length()));
        }
        columnWidths.push_back(max(8, (int)expression.length()));
        
        // 打印表头
        cout << "+";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            cout << string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) {
                cout << "+";
            }
        }
        cout << "+\