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

class Lexer {
public:
    enum TokenType { TOKEN_VARIABLE, TOKEN_AND, TOKEN_OR, TOKEN_NOT, TOKEN_XOR, TOKEN_IMPLIES, TOKEN_EQUIV, TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_EOF };
    
    struct Token {
        TokenType type;
        string value;
        size_t position;
        Token() : type(TOKEN_EOF), position(0) {}
        Token(TokenType t, const string& v = "", size_t pos = 0) : type(t), value(v), position(pos) {}
    };
    
    Lexer(const string& expr) : expression(expr), pos(0) {}
    Lexer(const Lexer& other) : expression(other.expression), pos(other.pos) {}
    
    Token nextToken() {
        while (pos < expression.size() && isspace(expression[pos])) pos++;
        if (pos >= expression.size()) return Token(TOKEN_EOF);
        
        char current = expression[pos];
        size_t startPos = pos;
        
        if (isalpha(current)) {
            pos++;
            while (pos < expression.size() && (isalpha(expression[pos]) || isdigit(expression[pos]))) pos++;
            return Token(TOKEN_VARIABLE, expression.substr(startPos, pos - startPos), startPos);
        }
        
        if (current == '-') {
            pos++;
            if (pos < expression.size() && expression[pos] == '>') { pos++; return Token(TOKEN_IMPLIES, "->", startPos); }
            throw runtime_error("Invalid syntax at position " + to_string(pos));
        }
        
        if (current == '<') {
            pos++;
            if (pos < expression.size() && expression[pos] == '-') {
                pos++;
                if (pos < expression.size() && expression[pos] == '>') { pos++; return Token(TOKEN_EQUIV, "<->", startPos); }
            }
            throw runtime_error("Invalid syntax at position " + to_string(pos));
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
            default: throw runtime_error("Unexpected character '" + string(1, current) + "' at position " + to_string(startPos));
        }
    }
    
private:
    string expression;
    size_t pos;
};

class Parser {
public:
    struct PostfixItem {
        enum Type { OPERATOR, OPERAND };
        Type type;
        string value;
        PostfixItem(Type t, const string& v) : type(t), value(v) {}
    };
    
    Parser(const string& expression) : originalExpression(expression), lexer(expression) { currentToken = lexer.nextToken(); }
    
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
                if (opStack.empty()) throw runtime_error("Mismatched parentheses");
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
            if (opStack.top().type == Lexer::TOKEN_LPAREN) throw runtime_error("Mismatched parentheses");
            postfix.emplace_back(PostfixItem::OPERATOR, opStack.top().value);
            opStack.pop();
        }
        
        return postfix;
    }
    
    vector<string> extractVariables() {
        set<string> varsSet;
        // 使用原始表达式创建新的Lexer实例，确保从开头开始分析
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
    
    void eat(Lexer::TokenType expectedType) {
        if (currentToken.type == expectedType) currentToken = lexer.nextToken();
        else throw runtime_error("Unexpected token at position " + to_string(currentToken.position));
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
};

class Evaluator {
public:
    Evaluator(const vector<Parser::PostfixItem>& postfixExpr) : postfix(postfixExpr) {}
    
    bool evaluate(const map<string, bool>& variables) const {
        stack<bool> valueStack;
        
        for (const auto& item : postfix) {
            if (item.type == Parser::PostfixItem::OPERAND) {
                auto it = variables.find(item.value);
                if (it == variables.end()) throw runtime_error("Undefined variable: " + item.value);
                valueStack.push(it->second);
            } else {
                if (item.value == "!" || item.value == "~") {
                    if (valueStack.empty()) throw runtime_error("Not enough operands for NOT");
                    bool val = valueStack.top(); valueStack.pop();
                    valueStack.push(!val);
                } else {
                    if (valueStack.size() < 2) throw runtime_error("Not enough operands");
                    bool b = valueStack.top(); valueStack.pop();
                    bool a = valueStack.top(); valueStack.pop();
                    
                    bool result;
                    if (item.value == "&" || item.value == "&&") result = a && b;
                    else if (item.value == "|" || item.value == "||") result = a || b;
                    else if (item.value == "^") result = a != b;
                    else if (item.value == "->") result = !a || b;
                    else if (item.value == "<->") result = a == b;
                    else throw runtime_error("Unknown operator: " + item.value);
                    
                    valueStack.push(result);
                }
            }
        }
        
        if (valueStack.size() != 1) throw runtime_error("Invalid expression");
        return valueStack.top();
    }
    
private:
    const vector<Parser::PostfixItem>& postfix;
};

class TruthTableGenerator {
public:
    enum ExpressionType { TAUTOLOGY, CONTRADICTION, CONTINGENCY };
    
    TruthTableGenerator(const string& expr) : expression(expr) {
        Parser parser(expression);
        variables = parser.extractVariables();
        postfixExpression = parser.infixToPostfix();
    }
    
    void generate() {
        int n = variables.size();
        int total = 1 << n;
        
        for (int i = 0; i < total; i++) {
            map<string, bool> combination;
            for (int j = 0; j < n; j++) {
                bool value = (i >> (n - 1 - j)) & 1;
                combination[variables[j]] = value;
            }
            truthCombinations.push_back(combination);
        }
        
        Evaluator evaluator(postfixExpression);
        for (const auto& combination : truthCombinations) {
            results.push_back(evaluator.evaluate(combination));
        }
    }
    
    void printTruthTable() const {
        vector<int> columnWidths;
        for (const auto& var : variables) columnWidths.push_back(max(2, (int)var.length()));
        columnWidths.push_back(max(8, (int)expression.length()));
        
        cout << "┌";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            cout << string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) cout << "┬";
        }
        cout << "┐\n";
        
        cout << "│";
        for (size_t i = 0; i < variables.size(); i++) {
            cout << setw(columnWidths[i]) << variables[i] << "│";
        }
        cout << setw(columnWidths.back()) << expression << "│\n";
        
        cout << "├";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            cout << string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) cout << "┼";
        }
        cout << "┤\n";
        
        for (size_t i = 0; i < truthCombinations.size(); i++) {
            cout << "│";
            for (size_t j = 0; j < variables.size(); j++) {
                bool value = truthCombinations[i].at(variables[j]);
                cout << setw(columnWidths[j]) << (value ? "T" : "F") << "│";
            }
            cout << setw(columnWidths.back()) << (results[i] ? "T" : "F") << "│\n";
        }
        
        cout << "└";
        for (size_t i = 0; i < columnWidths.size(); i++) {
            cout << string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) cout << "┴";
        }
        cout << "┘\n";
    }
    
    ExpressionType getExpressionType() const {
        bool allTrue = true, allFalse = true;
        for (bool result : results) { if (!result) allTrue = false; if (result) allFalse = false; }
        if (allTrue) return TAUTOLOGY;
        if (allFalse) return CONTRADICTION;
        return CONTINGENCY;
    }
    
    string getExpressionTypeName(ExpressionType type) const {
        switch (type) {
            case TAUTOLOGY: return "Tautology";
            case CONTRADICTION: return "Contradiction";
            case CONTINGENCY: return "Contingency";
            default: return "Unknown";
        }
    }
    
    string generateDNF() const {
        vector<string> minterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (results[i]) {
                const auto& combination = truthCombinations[i];
                vector<string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    literals.push_back(value ? var : "!" + var);
                }
                
                if (literals.empty()) minterms.push_back("T");
                else {
                    string minterm = "(";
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
            string dnf = minterms[0];
            for (size_t i = 1; i < minterms.size(); i++) dnf += " | " + minterms[i];
            return dnf;
        }
    }
    
    string generateCNF() const {
        vector<string> maxterms;
        
        for (size_t i = 0; i < results.size(); i++) {
            if (!results[i]) {
                const auto& combination = truthCombinations[i];
                vector<string> literals;
                
                for (const auto& var : variables) {
                    bool value = combination.at(var);
                    literals.push_back(!value ? var : "!" + var);
                }
                
                if (literals.empty()) maxterms.push_back("F");
                else {
                    string maxterm = "(";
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
            string cnf = maxterms[0];
            for (size_t i = 1; i < maxterms.size(); i++) cnf += " & " + maxterms[i];
            return cnf;
        }
    }
    
    const vector<string>& getVariables() const { return variables; }
    const vector<map<string, bool>>& getTruthCombinations() const { return truthCombinations; }
    const vector<bool>& getResults() const { return results; }
    const string& getExpression() const { return expression; }
    
private:
    string expression;
    vector<string> variables;
    vector<Parser::PostfixItem> postfixExpression;
    vector<map<string, bool>> truthCombinations;
    vector<bool> results;
};

int main() {
    try {
        string expression = "A -> B";
        cout << "Testing expression: " << expression << endl;
        
        TruthTableGenerator generator(expression);
        generator.generate();
        
        cout << "\nTruth Table:" << endl;
        generator.printTruthTable();
        
        TruthTableGenerator::ExpressionType exprType = generator.getExpressionType();
        cout << "\nExpression Type: " << generator.getExpressionTypeName(exprType) << endl;
        
        cout << "\nDNF: " << generator.generateDNF() << endl;
        cout << "CNF: " << generator.generateCNF() << endl;
        
        return 0;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
}