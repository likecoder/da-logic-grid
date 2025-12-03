#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <stdexcept>
#include <iomanip>
#include <sstream>

using namespace std;

// 简单的表达式求值器
class SimpleEvaluator {
private:
    string expr;
    map<string, bool> values;
    
    // 查找下一个运算符的位置
    size_t findNextOperator(size_t start) const {
        size_t pos = string::npos;
        int parenCount = 0;
        
        for (size_t i = start; i < expr.size(); ++i) {
            if (expr[i] == '(') parenCount++;
            else if (expr[i] == ')') parenCount--;
            else if (parenCount == 0) {
                if (expr[i] == '!' || expr[i] == '~') {
                    if (i == start || expr[i-1] == '(' || isOperator(expr[i-1])) {
                        if (pos == string::npos) pos = i;
                    }
                } else if (isOperator(expr[i])) {
                    if (pos == string::npos) pos = i;
                }
            }
        }
        return pos;
    }
    
    // 判断是否为运算符
    bool isOperator(char c) const {
        return c == '&' || c == '|' || c == '^' || c == '-' || c == '<';
    }
    
    // 获取运算符优先级
    int getPriority(char op) const {
        switch (op) {
            case '!': case '~': return 3;
            case '&': return 2;
            case '|': case '^': return 1;
            case '-': case '<': return 0;
            default: return -1;
        }
    }
    
    // 计算两个值的运算结果
    bool compute(bool a, bool b, char op) const {
        switch (op) {
            case '&': return a && b;
            case '|': return a || b;
            case '^': return a != b;
            case '-': return !a || b; // 蕴含
            case '<': return a == b;  // 等价
            default: throw runtime_error("Unknown operator");
        }
    }
    
    // 计算单目运算结果
    bool compute(bool a, char op) const {
        switch (op) {
            case '!': case '~': return !a;
            default: throw runtime_error("Unknown unary operator");
        }
    }
    
    // 计算子表达式
    bool evaluateSubexpr(size_t start, size_t end) {
        string subexpr = expr.substr(start, end - start);
        
        // 处理括号
        if (subexpr[0] == '(' && subexpr.back() == ')') {
            return evaluateSubexpr(start + 1, end - 1);
        }
        
        // 查找运算符
        size_t opPos = findNextOperator(start);
        
        if (opPos == string::npos) {
            // 没有运算符，是变量或常量
            string var = expr.substr(start, end - start);
            if (var == "T" || var == "1") return true;
            if (var == "F" || var == "0") return false;
            return values.at(var);
        }
        
        char op = expr[opPos];
        
        // 处理单目运算符
        if (op == '!' || op == '~') {
            bool right = evaluateSubexpr(opPos + 1, end);
            return compute(right, op);
        }
        
        // 处理蕴含和等价
        if (op == '-' && opPos + 1 < expr.size() && expr[opPos + 1] == '>') {
            bool left = evaluateSubexpr(start, opPos);
            bool right = evaluateSubexpr(opPos + 2, end);
            return compute(left, right, '-');
        }
        
        if (op == '<' && opPos + 2 < expr.size() && expr[opPos + 1] == '-' && expr[opPos + 2] == '>') {
            bool left = evaluateSubexpr(start, opPos);
            bool right = evaluateSubexpr(opPos + 3, end);
            return compute(left, right, '<');
        }
        
        // 处理双目运算符
        bool left = evaluateSubexpr(start, opPos);
        bool right = evaluateSubexpr(opPos + 1, end);
        return compute(left, right, op);
    }
    
public:
    SimpleEvaluator(const string& expression, const map<string, bool>& varValues)
        : expr(expression), values(varValues) {}
    
    bool evaluate() {
        return evaluateSubexpr(0, expr.size());
    }
};

// 真值表生成器
class TruthTableGenerator {
private:
    string expression;
    vector<string> variables;
    vector<map<string, bool>> truthCombinations;
    vector<bool> results;
    
    // 解析表达式中的变量
    void parseVariables() {
        set<string> varSet;
        string currentVar;
        
        for (char c : expression) {
            if (isalpha(c)) {
                currentVar += c;
            } else {
                if (!currentVar.empty()) {
                    varSet.insert(currentVar);
                    currentVar.clear();
                }
            }
        }
        if (!currentVar.empty()) {
            varSet.insert(currentVar);
        }
        
        variables.assign(varSet.begin(), varSet.end());
        sort(variables.begin(), variables.end());
    }
    
    // 生成所有真值组合
    void generateTruthCombinations() {
        int n = variables.size();
        int total = 1 << n;
        
        for (int i = 0; i < total; ++i) {
            map<string, bool> combination;
            for (int j = 0; j < n; ++j) {
                bool value = (i >> (n - 1 - j)) & 1;
                combination[variables[j]] = value;
            }
            truthCombinations.push_back(combination);
        }
    }
    
public:
    TruthTableGenerator(const string& expr) : expression(expr) {
        parseVariables();
        generateTruthCombinations();
    }
    
    void evaluateAll() {
        results.clear();
        for (const auto& combo : truthCombinations) {
            SimpleEvaluator evaluator(expression, combo);
            results.push_back(evaluator.evaluate());
        }
    }
    
    void printTable() const {
        if (variables.empty()) {
            cout << "No variables found in expression." << endl;
            return;
        }
        
        // 计算列宽
        vector<int> columnWidths;
        for (const auto& var : variables) {
            columnWidths.push_back(max(2, (int)var.length()));
        }
        columnWidths.push_back(max(8, (int)expression.length()));
        
        // 打印表头
        cout << "+";
        for (size_t i = 0; i < columnWidths.size(); ++i) {
            cout << string(columnWidths[i], '-');
            if (i < columnWidths.size() - 1) {
                cout << "+";
            }
        }
        cout << "+\