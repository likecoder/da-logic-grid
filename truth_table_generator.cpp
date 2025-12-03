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

// 词法分析器类
class Lexer {
private:
    std::string expression;
    size_t pos;
    
    // 检查当前字符是否为字母
    bool isAlpha(char c) const {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }
    
    // 检查当前字符是否为数字
    bool isDigit(char c) const {
        return c >= '0' && c <= '9';
    }
    
    // 检查当前字符是否为空白符
    bool isWhitespace(char c) const {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }
    
public:
    // 令牌类型枚举
    enum TokenType {
        TOKEN_VARIABLE,    // 变量 (如 A, B, x, y)
        TOKEN_AND,         // 与运算符 (&, &&, ∧)
        TOKEN_OR,          // 或运算符 (|, ||, ∨)
        TOKEN_NOT,         // 非运算符 (!, ~, ¬)
        TOKEN_XOR,         // 异或运算符 (^, ⊕)
        TOKEN_IMPLIES,     // 蕴含运算符 (->, →)
        TOKEN_EQUIV,       // 等价运算符 (<->, ↔, ≡)
        TOKEN_LPAREN,      // 左括号 (
        TOKEN_RPAREN,      // 右括号 )
        TOKEN_EOF          // 表达式结束
    };
    
    // 令牌结构体
    struct Token {
        TokenType type;
        std::string value;
        size_t position;
        
        Token() : type(TOKEN_EOF), position(0) {} // 默认构造函数
        Token(TokenType t, const std::string& v = "", size_t pos = 0)
            : type(t), value(v), position(pos) {}
    
    // 构造函数
    Lexer(const std::string& expr) : expression(expr), pos(0) {}
    
    // 复制构造函数
    Lexer(const Lexer& other) : expression(other.expression), pos(other.pos) {}
    
    // 获取原始表达式
    const std::string& getExpression() const {
        return expression;
    }
    
    // 获取下一个令牌
    Token nextToken() {
        // 跳过空白符
        while (pos < expression.size() && isWhitespace(expression[pos])) {
            pos++;
        }
        
        if (pos >= expression.size()) {
            return Token(TOKEN_EOF);
        }
        
        char current = expression[pos];
        size_t startPos = pos;
        
        // 处理变量 (字母开头，可包含字母数字)
        if (isAlpha(current)) {
            pos++;
            while (pos < expression.size() && (isAlpha(expression[pos]) || isDigit(expression[pos]))) {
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
            throw std::runtime_error("Invalid syntax at position " + std::to_string(pos));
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
            throw std::runtime_error("Invalid syntax at position " + std::to_string(pos));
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
        
        // 处理单字符运算符和括号
        pos++;
        switch (current) {
            case '!': return Token(TOKEN_NOT, "!", startPos);
            case '~': return Token(TOKEN_NOT, "~", startPos);
            case '^': return Token(TOKEN_XOR, "^", startPos);
            case '(': return Token(TOKEN_LPAREN, "(", startPos);
            case ')': return Token(TOKEN_RPAREN, ")", startPos);
            case static_cast<char>(0xE2): // 处理Unicode字符的第一个字节
                pos++;
                if (pos < expression.size()) {
                    char second = expression[pos];
                    pos++;
                    if (pos < expression.size()) {
                        char third = expression[pos];
                        pos++;
                        // 检查完整的Unicode序列
                        if (second == 0x88 && third == 0xA7) { // ∧
                            return Token(TOKEN_AND, "∧", startPos);
                        } else if (second == 0x88 && third == 0xA8) { // ∨
                            return Token(TOKEN_OR, "∨", startPos);
                        } else if (second == 0x88 && third == 0xAC) { // ¬
                            return Token(TOKEN_NOT, "¬", startPos);
                        } else if (second == 0x8A && third == 0x95) { // ⊕
                            return Token(TOKEN_XOR, "⊕", startPos);
                        } else if (second == 0x86 && third == 0x92) { // →
                            return Token(TOKEN_IMPLIES, "→", startPos);
                        } else if (second == 0x86 && third == 0x94) { // ↔
                            return Token(TOKEN_EQUIV, "↔", startPos);
                        } else if (second == 0x89 && third == 0xA1) { // ≡
                            return Token(TOKEN_EQUIV, "≡", startPos);
                        }
                    }
                }
                throw std::runtime_error("Invalid Unicode character at position " + 
                                       std::to_string(startPos));
            default:
                throw std::runtime_error("Unexpected character '" + std::string(1, current) + 
                                       "' at position " + std::to_string(startPos));
        }
    }
};

// 语法解析器类
class Parser {
private:
    Lexer lexer;
    Lexer::Token currentToken;
    
    // 检查当前令牌类型并获取下一个令牌
    void eat(Lexer::TokenType expectedType) {
        if (currentToken.type == expectedType) {
            currentToken = lexer.nextToken();
        } else {
            throw std::runtime_error("Unexpected token at position " + 
                                   std::to_string(currentToken.position) + 
                                   ": expected " + tokenTypeToString(expectedType) + 
                                   ", got " + tokenTypeToString(currentToken.type));
        }
    }
    
    // 获取运算符优先级
    int getPrecedence(Lexer::TokenType op) const {
        switch (op) {
            case Lexer::TOKEN_NOT: return 5;
            case Lexer::TOKEN_AND: return 4;
            case Lexer::TOKEN_XOR: return 3;
            case Lexer::TOKEN_OR: return 2;
            case Lexer::TOKEN_IMPLIES: return 1;
            case Lexer::TOKEN_EQUIV: return 0;
            default: return -1;
        }
    }
    
    // 检查运算符是否为右结合
    bool isRightAssociative(Lexer::TokenType op) const {
        return op == Lexer::TOKEN_NOT;
    }
    
    // 令牌类型转字符串
    std::string tokenTypeToString(Lexer::TokenType type) const {
        switch (type) {
            case Lexer::TOKEN_VARIABLE: return "variable";
            case Lexer::TOKEN_AND: return "AND";
            case Lexer::TOKEN_OR: return "OR";
            case Lexer::TOKEN_NOT: return "NOT";
            case Lexer::TOKEN_XOR: return "XOR";
            case Lexer::TOKEN_IMPLIES: return "IMPLIES";
            case Lexer::TOKEN_EQUIV: return "EQUIV";
            case Lexer::TOKEN_LPAREN: return "LPAREN";
            case Lexer::TOKEN_RPAREN: return "RPAREN";
            case Lexer::TOKEN_EOF: return "EOF";
            default: return "UNKNOWN";
        }
    }
    
public:
    // 后缀表达式项
    struct PostfixItem {
        enum Type { OPERATOR, OPERAND };
        Type type;
        std::string value;
        
        PostfixItem(Type t, const std::string& v) : type(t), value(v) {}
    };
    
    // 构造函数
    Parser(const std::string& expression) : lexer(expression) {
        currentToken = lexer.nextToken();
    }
    
    // 调度场算法 - 中缀转后缀
    std::vector<PostfixItem> infixToPostfix() {
        std::vector<PostfixItem> postfix;
        std::stack<Lexer::Token> opStack;
        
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
                    throw std::runtime_error("Mismatched parentheses: missing '('");
                }
                opStack.pop(); // 弹出左括号
                eat(Lexer::TOKEN_RPAREN);
            } else if (isOperator(currentToken.type)) {
                Lexer::TokenType currentOp = currentToken.type;
                while (!opStack.empty() && opStack.top().type != Lexer::TOKEN_LPAREN && 
                      ((getPrecedence(opStack.top().type) > getPrecedence(currentOp)) || 
                       (getPrecedence(opStack.top().type) == getPrecedence(currentOp) && 
                        !isRightAssociative(currentOp)))) {
                    postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
                    opStack.pop();
                }
                opStack.push(currentToken);
                eat(currentOp);
            } else {
                throw std::runtime_error("Unexpected token at position " + 
                                       std::to_string(currentToken.position));
            }
        }
        
        // 弹出栈中剩余的运算符
        while (!opStack.empty()) {
            if (opStack.top().type == Lexer::TOKEN_LPAREN) {
                throw std::runtime_error("Mismatched parentheses: missing ')'");
            }
            postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
            opStack.pop();
        }
        
        return postfix;
    }
    
    // 检查是否为运算符
    bool isOperator(Lexer::TokenType type) const {
        return type == Lexer::TOKEN_AND || type == Lexer::TOKEN_OR || 
               type == Lexer::TOKEN_NOT || type == Lexer::TOKEN_XOR || 
               type == Lexer::TOKEN_IMPLIES || type == Lexer::TOKEN_EQUIV;
    }
    
    // 从表达式中提取所有变量
    std::vector<std::string> extractVariables() {
        std::set<std::string> varsSet;
        Lexer tempLexer(lexer); // 使用复制构造函数
        Lexer::Token token = tempLexer.nextToken();
        
        while (token.type != Lexer::TOKEN_EOF) {
            if (token.type == Lexer::TOKEN_VARIABLE) {
                varsSet.insert(token.value);
            }
            token = tempLexer.nextToken();
        }
        
        return std::vector<std::string>(varsSet.begin(), varsSet.end());
    }
};

// 逻辑求值器类
class Evaluator {
private:
    const std::vector<Parser::PostfixItem>& postfix;
    
    // 逻辑与运算
    bool andOp(bool a, bool b) const {
        return a && b;
    }
    
    // 逻辑或运算
    bool orOp(bool a, bool b) const {
        return a || b;
    }
    
    // 逻辑非运算
    bool notOp(bool a) const {
        return !a;
    }
    
    // 逻辑异或运算
    bool xorOp(bool a, bool b) const {
        return a != b;
    }
    
    // 逻辑蕴含运算: A→B 等价于 ¬A∨B
    bool impliesOp(bool a, bool b) const {
        return !a || b;
    }
    
    // 逻辑等价运算: A↔B 等价于 (A→B)∧(B→A)
    bool equivOp(bool a, bool b) const {
        return a == b;
    }
    
public:
    // 构造函数
    Evaluator(const std::vector<Parser::PostfixItem>& postfixExpr) : postfix(postfixExpr) {}
    
    // 计算后缀表达式的值
    bool evaluate(const std::map<std::string, bool>& variables) const {
        std::stack<bool> valueStack;
        
        for (const auto& item : postfix) {
            if (item.type == Parser::PostfixItem::OPERAND) {
                auto it = variables.find(item.value);
                if (it == variables.end()) {
                    throw std::runtime_error("Undefined variable: " + item.value);
                }
                valueStack.push(it->second);
            } else if (item.type == Parser::PostfixItem::OPERATOR) {
                if (item.value == "!" || item.value == "~" || item.value == "¬") {
                    // 一元运算符
                    if (valueStack.empty()) {
                        throw std::runtime_error("Not enough operands for NOT operator");
                    }
                    bool val = valueStack.top();
                    valueStack.pop();
                    valueStack.push(notOp(val));
                } else {
                    // 二元运算符
                    if (valueStack.size() < 2) {
                        throw std::runtime_error("Not enough operands for binary operator");
                    }
                    bool b = valueStack.top();
                    valueStack.pop();
                    bool a = valueStack.top();
                    valueStack.pop();
                    
                    bool result;
                    if (item.value == "&" || item.value == "&&" || item.value == "∧") {
                        result = andOp(a, b);
                    } else if (item.value == "|" || item.value == "||" || item.value == "∨") {
                        result = orOp(a, b);
                    } else if (item.value == "^" || item.value == "⊕") {
                        result = xorOp(a, b);
                    } else if (item.value == "->" || item.value == "→") {
                        result = impliesOp(a, b);
                    } else if (item.value == "<->" || item.value == "↔" || item.value == "≡") {
                        result = equivOp(a, b);
                    } else {
                        throw std::runtime_error("Unknown operator: " + item.value);
                    }
                    valueStack.push(result);
                }
            }
        }
        
        if (valueStack.size() != 1) {
            throw std::runtime_error("Invalid expression: too many operands");
        }
        
        return valueStack.top();
    }
};

// 输出格式化器类
class OutputFormatter {
private:
    const std::vector<std::string>& variables;
    const std::vector<std::map<std::string, bool>>& truthCombinations;
    const std::vector<bool>& results;
    const std::string& expression;
    
    // 获取字符串的显示长度(考虑中文字符)
    int getDisplayLength(const std::string& s) const {
        int length = 0;
        for (char c : s) {
            if (c < 0) { // 中文字符
                length += 2;
            } else { // 英文字符
                length += 1;
            }
        }
        return length;
    }
    
public:
    // 构造函数
    OutputFormatter(const std::vector<std::string>& vars,
                   const std::vector<std::map<std::string, bool>>& combinations,
                   const std::vector<bool>& results,
                   const std::string& expr)
        : variables(vars), truthCombinations(combinations), results(results), expression(expr) {}
    
    // 打印控制台表格
    void printConsoleTable() const {
        // 计算列宽
        std::vector<int> columnWidths;
        for (const auto& var : variables) {
            columnWidths.push_back(std::max(2, getDisplayLength(var)));
        }
        columnWidths.push_back(std::max(8, getDisplayLength(expression)));
        
        // 打印表头
        std::cout << "┌";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) {
                std::cout << "┬";
            }
        }
        std::cout << "┐\n";
        
        // 打印变量名
        std::cout << "│";
        for (size_t i = 0; i < variables.size(); i++) {
            std::cout << std::setw(columnWidths[i]) << variables[i] << "│";
        }
        std::cout << std::setw(columnWidths.back()) << expression << "│\n";
        
        // 打印分隔线
        std::cout << "├";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) {
                std::cout << "┼";
            }
        }
        std::cout << "┤\n";
        
        // 打印真值表内容
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            std::cout << "│";
            for (size_t j = 0; j < variables.size(); j++) {
                bool value = truthCombinations[i].at(variables[j]);
                std::cout << std::setw(columnWidths[j]) << (value ? "T" : "F") << "│";
            }
            std::cout << std::setw(columnWidths.back()) << (results[i] ? "T" : "F") << "│\n";
        }
        
        // 打印表尾
        std::cout << "└";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) {
                std::cout << "┴";
            }
        }
        std::cout << "┘\n";
    }
    
    // 生成CSV格式
    std::string generateCSV() const {
        std::ostringstream oss;
        
        // 表头
        for (size_t i = 0; i < variables.size(); i++) {
            if (i > 0) oss << ",";
            oss << '"' << variables[i] << '"';
        }
        oss << "," << '"' << expression << '"' << '\n';
        
        // 内容
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            for (size_t j = 0; j < variables.size(); j++) {
                if (j > 0) oss << ",";
                oss << (truthCombinations[i].at(variables[j]) ? "T" : "F");
            }
            oss << "," << (results[i] ? "T" : "F") << '\n';
        }
        
        return oss.str();
    }
    
    // 生成LaTeX表格代码
    std::string generateLaTeX() const {
        std::ostringstream oss;
        
        oss << "\\begin{table}[h!]\\centering\\n";
        oss << "\\begin{tabular}{" << std::string(variables.size(), 'c') << "|c}\\\\hline\\n";
        
        // 表头
        for (size_t i = 0; i < variables.size(); i++) {
            if (i > 0) oss << " & ";
            oss << variables[i];
        }
        oss << " & $" << expression << "$ \\\\hline\\n";
        
        // 内容
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            for (size_t j = 0; j < variables.size(); j++) {
                if (j > 0) oss << " & ";
                oss << (truthCombinations[i].at(variables[j]) ? "T" : "F");
            }
            oss << " & " << (results[i] ? "T" : "F") << " \\\\hline\\n";
        }
        
        oss << "\\end{tabular}\\n";
        oss << "\\caption{Truth Table for $" << expression << "$}\\n";
        oss << "\\label{tab:truth_table}\\n";
        oss << "\\end{table}" << std::endl;
        
        return oss.str();
    }
};

// 真值表生成器类
class TruthTableGenerator {
private:
    std::string expression;
    std::vector<std::string> variables;
    std::vector<Parser::PostfixItem> postfixExpression;
    std::vector<std::map<std::string, bool>> truthCombinations;
    std::vector<bool> results;
    
    // 生成所有真值组合
    void generateTruthCombinations() {
        int n = variables.size();
        int total = 1 << n; // 2^n种组合
        
        for (int i = 0; i < total; i++) {
            std::map<std::string, bool> combination;
            for (int j = 0; j < n; j++) {
                // 从高位到低位生成真值
                bool value = (i >> (n - 1 - j)) & 1;
                combination[variables[j]] = value;
            }
            truthCombinations.push_back(combination);
        }
    }
    
    // 计算所有真值组合的结果
    void evaluateAllCombinations() {
        Evaluator evaluator(postfixExpression);
        for (const auto& combination : truthCombinations) {
            bool result = evaluator.evaluate(combination);
            results.push_back(result);
        }
    }
    
public:
    // 表达式类型枚举
    enum ExpressionType {
        TAUTOLOGY,    // 重言式
        CONTRADICTION,// 矛盾式
        CONTINGENCY   // 偶真式
    };
    
    // 构造函数
    TruthTableGenerator(const std::string& expr) : expression(expr) {
        try {
            Parser parser(expression);
            variables = parser.extractVariables();
            postfixExpression = parser.infixToPostfix();
        } catch (const std::exception& e) {
            throw std::runtime_error("Expression parsing failed: " + std::string(e.what()));
        }
    }
    
    // 生成真值表
    void generate() {
        generateTruthCombinations();
        evaluateAllCombinations();
    }
    
    // 获取变量列表
    const std::vector<std::string>& getVariables() const {
        return variables;
    }
    
    // 获取真值组合
    const std::vector<std::map<std::string, bool>>& getTruthCombinations() const {
        return truthCombinations;
    }
    
    // 获取计算结果
    const std::vector<bool>& getResults() const {
        return results;
    }
    
    // 获取原始表达式
    const std::string& getExpression() const {
        return expression;
    }
    
    // 判断表达式类型
    ExpressionType getExpressionType() const {
        bool allTrue = true;
        bool allFalse = true;
        
        for (bool result : results) {
            if (!result) allTrue = false;
            if (result) allFalse = false;
        }
        
        if (allTrue) return TAUTOLOGY;
        if (allFalse) return CONTRADICTION;
        return CONTINGENCY;
    }
    
    // 获取表达式类型名称
    std::string getExpressionTypeName(ExpressionType type) const {
        switch (type) {
            case TAUTOLOGY: return "重言式(Tautology)";
            case CONTRADICTION: return "矛盾式(Contradiction)";
            case CONTINGENCY: return "偶真式(Contingency)";
            default: return "未知类型";
        }
    }
    
    // 生成主析取范式(DNF)
    std::string generateDNF() const {
        std::vector<std::string> minterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (results[i]) {
                const auto& combination = truthCombinations[i];
                std::vector<std::string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    if (value) {
                        literals.push_back(var);
                    } else {
                        literals.push_back("¬" + var);
                    }
                }
                
                if (literals.empty()) {
                    minterms.push_back("T");
                } else {
                    std::string minterm = "(";
                    for (size_t j = 0; j < literals.size(); j++) {
                        if (j > 0) minterm += " ∧ ";
                        minterm += literals[j];
                    }
                    minterm += ")";
                    minterms.push_back(minterm);
                }
            }
        }
        
        if (minterms.empty()) {
            return "F";
        } else if (minterms.size() == 1) {
            return minterms[0];
        } else {
            std::string dnf = minterms[0];
            for (size_t i = 1; i < minterms.size(); i++) {
                dnf += " ∨ " + minterms[i];
            }
            return dnf;
        }
    }
    
    // 生成主合取范式(CNF)
    std::string generateCNF() const {
        std::vector<std::string> maxterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (!results[i]) {
                const auto& combination = truthCombinations[i];
                std::vector<std::string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    if (!value) {
                        literals.push_back(var);
                    } else {
                        literals.push_back("¬" + var);
                    }
                }
                
                if (literals.empty()) {
                    maxterms.push_back("F");
                } else {
                    std::string maxterm = "(";
                    for (size_t j = 0; j < literals.size(); j++) {
                        if (j > 0) maxterm += " ∨ ";
                        maxterm += literals[j];
                    }
                    maxterm += ")";
                    maxterms.push_back(maxterm);
                }
            }
        }
        
        if (maxterms.empty()) {
            return "T";
        } else if (maxterms.size() == 1) {
            return maxterms[0];
        } else {
            std::string cnf = maxterms[0];
            for (size_t i = 1; i < maxterms.size(); i++) {
                cnf += " ∧ " + maxterms[i];
            }
            return cnf;
        }
    }
};

// 主函数
int main() {
    try {
        std::string expression;
        std::cout << "=== 真值表生成器 ===" << std::endl;
        std::cout << "支持的运算符:" << std::endl;
        std::cout << "  与: &, &&, ∧" << std::endl;
        std::cout << "  或: |, ||, ∨" << std::endl;
        std::cout << "  非: !, ~, ¬" << std::endl;
        std::cout << "  异或: ^, ⊕" << std::endl;
        std::cout << "  蕴含: ->, →" << std::endl;
        std::cout << "  等价: <->, ↔, ≡" << std::endl;
        std::cout << "请输入布尔逻辑表达式: ";
        std::getline(std::cin, expression);
        
        // 创建真值表生成器并生成结果
        TruthTableGenerator generator(expression);
        generator.generate();
        
        // 输出结果
        std::cout << "\n=== 真值表 ===" << std::endl;
        OutputFormatter formatter(generator.getVariables(),
                                 generator.getTruthCombinations(),
                                 generator.getResults(),
                                 generator.getExpression());
        formatter.printConsoleTable();
        
        // 输出表达式类型
        TruthTableGenerator::ExpressionType exprType = generator.getExpressionType();
        std::cout << "\n=== 表达式分析 ===" << std::endl;
        std::cout << "表达式类型: " << generator.getExpressionTypeName(exprType) << std::endl;
        
        // 输出范式
        std::cout << "\n=== 逻辑范式 ===" << std::endl;
        std::cout << "主析取范式(DNF): " << generator.generateDNF() << std::endl;
        std::cout << "主合取范式(CNF): " << generator.generateCNF() << std::endl;
        
        // 询问是否生成其他格式
        char choice;
        std::cout << "\n=== 输出格式选项 ===" << std::endl;
        std::cout << "是否生成CSV文件? (y/n): ";
        std::cin >> choice;
        if (choice == 'y' || choice == 'Y') {
            std::string csv = formatter.generateCSV();
            std::cout << "\n--- CSV格式 ---" << std::endl;
            std::cout << csv << std::endl;
        }
        
        std::cout << "是否生成LaTeX代码? (y/n): ";
        std::cin >> choice;
        if (choice == 'y' || choice == 'Y') {
            std::string latex = formatter.generateLaTeX();
            std::cout << "\n--- LaTeX代码 ---" << std::endl;
            std::cout << latex << std::endl;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}