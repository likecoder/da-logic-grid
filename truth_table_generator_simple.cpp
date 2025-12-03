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
    
    bool isAlpha(char c) const { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
    bool isDigit(char c) const { return c >= '0' && c <= '9'; }
    bool isWhitespace(char c) const { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
    
public:
    enum TokenType {
        TOKEN_VARIABLE, TOKEN_AND, TOKEN_OR, TOKEN_NOT, TOKEN_XOR,
        TOKEN_IMPLIES, TOKEN_EQUIV, TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_EOF
    };
    
    struct Token {
        TokenType type;
        std::string value;
        size_t position;
        
        Token() : type(TOKEN_EOF), position(0) {}
        Token(TokenType t, const std::string& v = "", size_t pos = 0)
            : type(t), value(v), position(pos) {}
    };
    
    Lexer(const std::string& expr) : expression(expr), pos(0) {}
    Lexer(const Lexer& other) : expression(other.expression), pos(other.pos) {}
    
    Token nextToken() {
        while (pos < expression.size() && isWhitespace(expression[pos])) pos++;
        if (pos >= expression.size()) return Token(TOKEN_EOF);
        
        char current = expression[pos];
        size_t startPos = pos;
        
        if (isAlpha(current)) {
            pos++;
            while (pos < expression.size() && (isAlpha(expression[pos]) || isDigit(expression[pos]))) pos++;
            return Token(TOKEN_VARIABLE, expression.substr(startPos, pos - startPos), startPos);
        }
        
        if (current == '-') {
            pos++;
            if (pos < expression.size() && expression[pos] == '>') { pos++; return Token(TOKEN_IMPLIES, "->", startPos); }
            throw std::runtime_error("Invalid syntax at position " + std::to_string(pos));
        }
        
        if (current == '<') {
            pos++;
            if (pos < expression.size() && expression[pos] == '-') {
                pos++;
                if (pos < expression.size() && expression[pos] == '>') { pos++; return Token(TOKEN_EQUIV, "<->", startPos); }
            }
            throw std::runtime_error("Invalid syntax at position " + std::to_string(pos));
        }
        
        if (current == '&') { pos++; if (pos < expression.size() && expression[pos] == '&') { pos++; return Token(TOKEN_AND, "&&", startPos); } return Token(TOKEN_AND, "&", startPos); }
        if (current == '|') { pos++; if (pos < expression.size() && expression[pos] == '|') { pos++; return Token(TOKEN_OR, "||", startPos); } return Token(TOKEN_OR, "|", startPos); }
        
        pos++;
        switch (current) {
            case '!': return Token(TOKEN_NOT, "!", startPos);
            case '~': return Token(TOKEN_NOT, "~", startPos);
            case '^': return Token(TOKEN_XOR, "^", startPos);
            case '(': return Token(TOKEN_LPAREN, "(", startPos);
            case ')': return Token(TOKEN_RPAREN, ")", startPos);
            default:
                throw std::runtime_error("Unexpected character '" + std::string(1, current) + "' at position " + std::to_string(startPos));
        }
    }
};

// 语法解析器类
class Parser {
private:
    Lexer lexer;
    Lexer::Token currentToken;
    
    void eat(Lexer::TokenType expectedType) {
        if (currentToken.type == expectedType) currentToken = lexer.nextToken();
        else throw std::runtime_error("Unexpected token at position " + std::to_string(currentToken.position));
    }
    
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
    
    bool isRightAssociative(Lexer::TokenType op) const { return op == Lexer::TOKEN_NOT; }
    
public:
    struct PostfixItem {
        enum Type { OPERATOR, OPERAND };
        Type type;
        std::string value;
        PostfixItem(Type t, const std::string& v) : type(t), value(v) {}
    };
    
    Parser(const std::string& expression) : lexer(expression) { currentToken = lexer.nextToken(); }
    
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
                if (opStack.empty()) throw std::runtime_error("Mismatched parentheses");
                opStack.pop();
                eat(Lexer::TOKEN_RPAREN);
            } else {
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
        
        while (!opStack.empty()) {
            if (opStack.top().type == Lexer::TOKEN_LPAREN) throw std::runtime_error("Mismatched parentheses");
            postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
            opStack.pop();
        }
        
        return postfix;
    }
    
    std::vector<std::string> extractVariables() {
        std::set<std::string> varsSet;
        Lexer tempLexer(lexer);
        Lexer::Token token = tempLexer.nextToken();
        
        while (token.type != Lexer::TOKEN_EOF) {
            if (token.type == Lexer::TOKEN_VARIABLE) varsSet.insert(token.value);
            token = tempLexer.nextToken();
        }
        
        return std::vector<std::string>(varsSet.begin(), varsSet.end());
    }
};

// 逻辑求值器类
class Evaluator {
private:
    const std::vector<Parser::PostfixItem>& postfix;
    
    bool andOp(bool a, bool b) const { return a && b; }
    bool orOp(bool a, bool b) const { return a || b; }
    bool notOp(bool a) const { return !a; }
    bool xorOp(bool a, bool b) const { return a != b; }
    bool impliesOp(bool a, bool b) const { return !a || b; }
    bool equivOp(bool a, bool b) const { return a == b; }
    
public:
    Evaluator(const std::vector<Parser::PostfixItem>& postfixExpr) : postfix(postfixExpr) {}
    
    bool evaluate(const std::map<std::string, bool>& variables) const {
        std::stack<bool> valueStack;
        
        for (const auto& item : postfix) {
            if (item.type == Parser::PostfixItem::OPERAND) {
                auto it = variables.find(item.value);
                if (it == variables.end()) throw std::runtime_error("Undefined variable: " + item.value);
                valueStack.push(it->second);
            } else {
                if (item.value == "!" || item.value == "~") {
                    if (valueStack.empty()) throw std::runtime_error("Not enough operands for NOT");
                    bool val = valueStack.top(); valueStack.pop();
                    valueStack.push(notOp(val));
                } else {
                    if (valueStack.size() < 2) throw std::runtime_error("Not enough operands");
                    bool b = valueStack.top(); valueStack.pop();
                    bool a = valueStack.top(); valueStack.pop();
                    
                    bool result;
                    if (item.value == "&" || item.value == "&&") result = andOp(a, b);
                    else if (item.value == "|" || item.value == "||") result = orOp(a, b);
                    else if (item.value == "^") result = xorOp(a, b);
                    else if (item.value == "->") result = impliesOp(a, b);
                    else if (item.value == "<->") result = equivOp(a, b);
                    else throw std::runtime_error("Unknown operator: " + item.value);
                    
                    valueStack.push(result);
                }
            }
        }
        
        if (valueStack.size() != 1) throw std::runtime_error("Invalid expression");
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
    
public:
    OutputFormatter(const std::vector<std::string>& vars,
                   const std::vector<std::map<std::string, bool>>& combinations,
                   const std::vector<bool>& results,
                   const std::string& expr)
        : variables(vars), truthCombinations(combinations), results(results), expression(expr) {}
    
    void printConsoleTable() const {
        std::vector<int> columnWidths;
        for (const auto& var : variables) columnWidths.push_back(std::max(2, (int)var.length()));
        columnWidths.push_back(std::max(8, (int)expression.length()));
        
        std::cout << "┌";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) std::cout << "┬";
        }
        std::cout << "┐\n";
        
        std::cout << "│";
        for (size_t i = 0; i < variables.size(); i++) {
            std::cout << std::setw(columnWidths[i]) << variables[i] << "│";
        }
        std::cout << std::setw(columnWidths.back()) << expression << "│\n";
        
        std::cout << "├";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) std::cout << "┼";
        }
        std::cout << "┤\n";
        
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            std::cout << "│";
            for (size_t j = 0; j < variables.size(); j++) {
                bool value = truthCombinations[i].at(variables[j]);
                std::cout << std::setw(columnWidths[j]) << (value ? "T" : "F") << "│";
            }
            std::cout << std::setw(columnWidths.back()) << (results[i] ? "T" : "F") << "│\n";
        }
        
        std::cout << "└";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            std::cout << std::string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) std::cout << "┴";
        }
        std::cout << "┘\n";
    }
    
    std::string generateCSV() const {
        std::ostringstream oss;
        for (size_t i = 0; i < variables.size(); i++) { if (i > 0) oss << ","; oss << '"' << variables[i] << '"'; }
        oss << "," << '"' << expression << '"' << '\n';
        
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            for (size_t j = 0; j < variables.size(); j++) { if (j > 0) oss << ","; oss << (truthCombinations[i].at(variables[j]) ? "T" : "F"); }
            oss << "," << (results[i] ? "T" : "F") << '\n';
        }
        return oss.str();
    }
    
    std::string generateLaTeX() const {
        std::ostringstream oss;
        oss << "\\begin{table}[h!]\\centering\\n";
        oss << "\\begin{tabular}{" << std::string(variables.size(), 'c') << "|c}\\\\hline\\n";
        
        for (size_t i = 0; i < variables.size(); i++) { if (i > 0) oss << " & "; oss << variables[i]; }
        oss << " & $" << expression << "$ \\\\hline\\n";
        
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            for (size_t j = 0; j < variables.size(); j++) { if (j > 0) oss << " & "; oss << (truthCombinations[i].at(variables[j]) ? "T" : "F"); }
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
    
    void generateTruthCombinations() {
        int n = variables.size();
        int total = 1 << n;
        
        for (int i = 0; i < total; i++) {
            std::map<std::string, bool> combination;
            for (int j = 0; j < n; j++) {
                bool value = (i >> (n - 1 - j)) & 1;
                combination[variables[j]] = value;
            }
            truthCombinations.push_back(combination);
        }
    }
    
    void evaluateAllCombinations() {
        Evaluator evaluator(postfixExpression);
        for (const auto& combination : truthCombinations) {
            results.push_back(evaluator.evaluate(combination));
        }
    }
    
public:
    enum ExpressionType { TAUTOLOGY, CONTRADICTION, CONTINGENCY };
    
    TruthTableGenerator(const std::string& expr) : expression(expr) {
        Parser parser(expression);
        variables = parser.extractVariables();
        postfixExpression = parser.infixToPostfix();
    }
    
    void generate() {
        generateTruthCombinations();
        evaluateAllCombinations();
    }
    
    const std::vector<std::string>& getVariables() const { return variables; }
    const std::vector<std::map<std::string, bool>>& getTruthCombinations() const { return truthCombinations; }
    const std::vector<bool>& getResults() const { return results; }
    const std::string& getExpression() const { return expression; }
    
    ExpressionType getExpressionType() const {
        bool allTrue = true, allFalse = true;
        for (bool result : results) { if (!result) allTrue = false; if (result) allFalse = false; }
        if (allTrue) return TAUTOLOGY;
        if (allFalse) return CONTRADICTION;
        return CONTINGENCY;
    }
    
    std::string getExpressionTypeName(ExpressionType type) const {
        switch (type) {
            case TAUTOLOGY: return "重言式(Tautology)";
            case CONTRADICTION: return "矛盾式(Contradiction)";
            case CONTINGENCY: return "偶真式(Contingency)";
            default: return "未知类型";
        }
    }
    
    std::string generateDNF() const {
        std::vector<std::string> minterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (results[i]) {
                const auto& combination = truthCombinations[i];
                std::vector<std::string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    literals.push_back(value ? var : "!" + var);
                }
                
                if (literals.empty()) minterms.push_back("T");
                else {
                    std::string minterm = "(";
                    for (size_t j = 0; j < literals.size(); j++) {
                        if (j > 0) minterm += " & ";
                        minterm += literals[j];
                    }
                    minterm += ")";
                    minterms.push_back(minterm);
                }
            }
        }
        
        if (minterms.empty()) return "F";
        else if (minterms.size() == 1) return minterms[0];
        else {
            std::string dnf = minterms[0];
            for (size_t i = 1; i < minterms.size(); i++) dnf += " | " + minterms[i];
            return dnf;
        }
    }
    
    std::string generateCNF() const {
        std::vector<std::string> maxterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (!results[i]) {
                const auto& combination = truthCombinations[i];
                std::vector<std::string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    literals.push_back(!value ? var : "!" + var);
                }
                
                if (literals.empty()) maxterms.push_back("F");
                else {
                    std::string maxterm = "(";
                    for (size_t j = 0; j < literals.size(); j++) {
                        if (j > 0) maxterm += " | ";
                        maxterm += literals[j];
                    }
                    maxterm += ")";
                    maxterms.push_back(maxterm);
                }
            }
        }
        
        if (maxterms.empty()) return "T";
        else if (maxterms.size() == 1) return maxterms[0];
        else {
            std::string cnf = maxterms[0];
            for (size_t i = 1; i < maxterms.size(); i++) cnf += " & " + maxterms[i];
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
        std::cout << "  与: &, &&" << std::endl;
        std::cout << "  或: |, ||" << std::endl;
        std::cout << "  非: !, ~" << std::endl;
        std::cout << "  异或: ^" << std::endl;
        std::cout << "  蕴含: ->" << std::endl;
        std::cout << "  等价: <->" << std::endl;
        std::cout << "请输入布尔逻辑表达式: ";
        std::getline(std::cin, expression);
        
        TruthTableGenerator generator(expression);
        generator.generate();
        
        std::cout << "\n=== 真值表 ===" << std::endl;
        OutputFormatter formatter(generator.getVariables(), generator.getTruthCombinations(), generator.getResults(), generator.getExpression());
        formatter.printConsoleTable();
        
        TruthTableGenerator::ExpressionType exprType = generator.getExpressionType();
        std::cout << "\n=== 表达式分析 ===" << std::endl;
        std::cout << "表达式类型: " << generator.getExpressionTypeName(exprType) << std::endl;
        
        std::cout << "\n=== 逻辑范式 ===" << std::endl;
        std::cout << "主析取范式(DNF): " << generator.generateDNF() << std::endl;
        std::cout << "主合取范式(CNF): " << generator.generateCNF() << std::endl;
        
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