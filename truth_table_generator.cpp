#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <unordered_map>
#include <algorithm>
#include <set>
#include <sstream>
#include <iomanip>

using namespace std;

// 词法分析器类
class Lexer {
public:
    enum TokenType {
        VARIABLE, OPERATOR, LPAREN, RPAREN, END
    };

    struct Token {
        TokenType type;
        string value;
        Token(TokenType t, string v) : type(t), value(v) {}
    };

    Lexer(const string& expr) : expression(expr), currentPos(0) {
        // 运算符映射
        operatorSet.insert('!');
        operatorSet.insert('&');
        operatorSet.insert('|');
        operatorSet.insert('^');
        operatorSet.insert('>');
        operatorSet.insert('=');
    }

    Token getNextToken() {
        skipWhitespace();
        if (currentPos >= expression.size()) {
            return Token(END, "");
        }

        char c = expression[currentPos];
        if (isalpha(c) || isdigit(c)) {
            return getVariableToken();
        } else if (c == '(') {
            currentPos++;
            return Token(LPAREN, "(");
        } else if (c == ')') {
            currentPos++;
            return Token(RPAREN, ")");
        } else if (operatorSet.count(c)) {
            return getOperatorToken();
        }

        throw invalid_argument("无效的字符: " + string(1, c));
    }

private:
    string expression;
    size_t currentPos;
    set<char> operatorSet;

    void skipWhitespace() {
        while (currentPos < expression.size() && isspace(expression[currentPos])) {
            currentPos++;
        }
    }

    Token getVariableToken() {
        size_t start = currentPos;
        while (currentPos < expression.size() && (isalpha(expression[currentPos]) || isdigit(expression[currentPos]) || expression[currentPos] == '_')) {
            currentPos++;
        }
        return Token(VARIABLE, expression.substr(start, currentPos - start));
    }

    Token getOperatorToken() {
        char c = expression[currentPos];
        if (c == '=' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '=') {
            currentPos += 2;
            return Token(OPERATOR, "==");
        } else if (c == '>' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '>') {
            currentPos += 2;
            return Token(OPERATOR, ">>");
        } else if (c == '>' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '=') {
            currentPos += 2;
            return Token(OPERATOR, ">=");
        } else if (c == '!' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '=') {
            currentPos += 2;
            return Token(OPERATOR, "!=");
        } else if (c == '&' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '&') {
            currentPos += 2;
            return Token(OPERATOR, "&&");
        } else if (c == '|' && currentPos + 1 < expression.size() && expression[currentPos + 1] == '|') {
            currentPos += 2;
            return Token(OPERATOR, "||");
        } else if (c == '!' || c == '&' || c == '|' || c == '^' || c == '>') {
            currentPos++;
            return Token(OPERATOR, string(1, c));
        }

        throw invalid_argument("无效的运算符: " + string(1, c));
    }
};

// 语法解析器类（调度场算法）
class Parser {
public:
    Parser(const string& expr) : lexer(expr) {
        // 运算符优先级和结合性
        // 优先级：高->低
        operatorPrecedence["!"] = 4;
        operatorPrecedence["&"] = 3;
        operatorPrecedence["&&"] = 3;
        operatorPrecedence["|"] = 2;
        operatorPrecedence["||"] = 2;
        operatorPrecedence["^"] = 2;
        operatorPrecedence[">"] = 1;
        operatorPrecedence["="] = 0;
        operatorPrecedence["=="] = 0;

        // 右结合性运算符
        rightAssociative.insert("!");
    }

    vector<string> parseToPostfix() {
        vector<string> postfix;
        stack<string> opStack;
        Lexer::Token token = lexer.getNextToken();

        while (token.type != Lexer::END) {
            if (token.type == Lexer::VARIABLE) {
                postfix.push_back(token.value);
                variables.insert(token.value);
            } else if (token.type == Lexer::OPERATOR) {
                while (!opStack.empty() && opStack.top() != "(" && 
                       ((!rightAssociative.count(token.value) && operatorPrecedence[opStack.top()] >= operatorPrecedence[token.value]) ||
                        (rightAssociative.count(token.value) && operatorPrecedence[opStack.top()] > operatorPrecedence[token.value]))) {
                    postfix.push_back(opStack.top());
                    opStack.pop();
                }
                opStack.push(token.value);
            } else if (token.type == Lexer::LPAREN) {
                opStack.push("(");
            } else if (token.type == Lexer::RPAREN) {
                while (!opStack.empty() && opStack.top() != "(") {
                    postfix.push_back(opStack.top());
                    opStack.pop();
                }
                if (opStack.empty()) {
                    throw invalid_argument("括号不匹配");
                }
                opStack.pop(); // 弹出左括号
            }

            token = lexer.getNextToken();
        }

        while (!opStack.empty()) {
            if (opStack.top() == "(") {
                throw invalid_argument("括号不匹配");
            }
            postfix.push_back(opStack.top());
            opStack.pop();
        }

        // 将变量转换为排序后的向量
        sortedVariables.assign(variables.begin(), variables.end());
        sort(sortedVariables.begin(), sortedVariables.end());

        return postfix;
    }

    vector<string> getVariables() const {
        return sortedVariables;
    }

private:
    Lexer lexer;
    unordered_map<string, int> operatorPrecedence;
    set<string> rightAssociative;
    set<string> variables;
    vector<string> sortedVariables;
};

// 逻辑求值器类
class Evaluator {
public:
    Evaluator(const vector<string>& postfixExpr, const vector<string>& vars) : postfix(postfixExpr), variables(vars) {}

    bool evaluate(const unordered_map<string, bool>& values) const {
        stack<bool> operandStack;

        for (const string& token : postfix) {
            if (isOperator(token)) {
                if (token == "!") {
                    if (operandStack.empty()) {
                        throw invalid_argument("表达式错误: 逻辑非运算符缺少操作数");
                    }
                    bool operand = operandStack.top();
                    operandStack.pop();
                    operandStack.push(!operand);
                } else {
                    if (operandStack.size() < 2) {
                        throw invalid_argument("表达式错误: 二元运算符缺少操作数");
                    }
                    bool operand2 = operandStack.top();
                    operandStack.pop();
                    bool operand1 = operandStack.top();
                    operandStack.pop();

                    if (token == "&") {
                        operandStack.push(operand1 && operand2);
                    } else if (token == "&&") {
                        operandStack.push(operand1 && operand2);
                    } else if (token == "|") {
                        operandStack.push(operand1 || operand2);
                    } else if (token == "||") {
                        operandStack.push(operand1 || operand2);
                    } else if (token == "^") {
                        operandStack.push(operand1 != operand2);
                    } else if (token == ">") {
                        operandStack.push(!operand1 || operand2);
                    } else if (token == "==") {
                        operandStack.push(operand1 == operand2);
                    } else {
                        throw invalid_argument("未知的运算符: " + token);
                    }
                }
            } else {
                if (values.find(token) == values.end()) {
                    throw invalid_argument("变量值未找到: " + token);
                }
                operandStack.push(values.at(token));
            }
        }

        if (operandStack.size() != 1) {
            throw invalid_argument("表达式错误: 操作数数量不正确");
        }

        return operandStack.top();
    }

    vector<unordered_map<string, bool>> generateAllCombinations() const {
        vector<unordered_map<string, bool>> combinations;
        int numVars = variables.size();

        for (int i = 0; i < (1 << numVars); ++i) {
            unordered_map<string, bool> values;
            for (int j = 0; j < numVars; ++j) {
                values[variables[j]] = (i & (1 << (numVars - 1 - j))) != 0;
            }
            combinations.push_back(values);
        }

        return combinations;
    }

private:
    vector<string> postfix;
    vector<string> variables;

    bool isOperator(const string& token) const {
        return token == "!" || token == "&" || token == "&&" || token == "|" || token == "||" || token == "^" || token == ">" || token == "==";
    }
};

// 逻辑分析器类
class LogicAnalyzer {
public:
    enum ExpressionType {
        TAUTOLOGY, // 重言式
        CONTRADICTION, // 矛盾式
        CONTINGENCY // 偶真式
    };

    LogicAnalyzer(const vector<string>& vars, const vector<pair<unordered_map<string, bool>, bool>>& results) : variables(vars), evaluationResults(results) {}

    ExpressionType analyzeExpressionType() const {
        bool allTrue = true;
        bool allFalse = true;

        for (const auto& result : evaluationResults) {
            if (result.second) {
                allFalse = false;
            } else {
                allTrue = false;
            }
        }

        if (allTrue) {
            return TAUTOLOGY;
        } else if (allFalse) {
            return CONTRADICTION;
        } else {
            return CONTINGENCY;
        }
    }

    string getPrincipalDisjunctiveNormalForm() const {
        vector<string> minterms;

        for (int i = 0; i < evaluationResults.size(); ++i) {
            if (evaluationResults[i].second) {
                string minterm = getMintermString(i);
                minterms.push_back(minterm);
            }
        }

        if (minterms.empty()) {
            return "⊥";
        }

        stringstream ss;
        for (size_t i = 0; i < minterms.size(); ++i) {
            if (i > 0) {
                ss << " ∨ ";
            }
            ss << minterms[i];
        }

        return ss.str();
    }

    string getPrincipalConjunctiveNormalForm() const {
        vector<string> maxterms;

        for (int i = 0; i < evaluationResults.size(); ++i) {
            if (!evaluationResults[i].second) {
                string maxterm = getMaxtermString(i);
                maxterms.push_back(maxterm);
            }
        }

        if (maxterms.empty()) {
            return "⊤";
        }

        stringstream ss;
        for (size_t i = 0; i < maxterms.size(); ++i) {
            if (i > 0) {
                ss << " ∧ ";
            }
            ss << maxterms[i];
        }

        return ss.str();
    }

    string getExpressionTypeString(ExpressionType type) const {
        switch (type) {
            case TAUTOLOGY:
                return "重言式";
            case CONTRADICTION:
                return "矛盾式";
            case CONTINGENCY:
                return "偶真式";
            default:
                return "未知类型";
        }
    }

private:
    vector<string> variables;
    vector<pair<unordered_map<string, bool>, bool>> evaluationResults;

    string getMintermString(int index) const {
        stringstream ss;
        ss << "(";
        for (int j = 0; j < variables.size(); ++j) {
            if (j > 0) {
                ss << " ∧ ";
            }
            bool value = (index & (1 << (variables.size() - 1 - j))) != 0;
            if (!value) {
                ss << "¬";
            }
            ss << variables[j];
        }
        ss << ")";
        return ss.str();
    }

    string getMaxtermString(int index) const {
        stringstream ss;
        ss << "(";
        for (int j = 0; j < variables.size(); ++j) {
            if (j > 0) {
                ss << " ∨ ";
            }
            bool value = (index & (1 << (variables.size() - 1 - j))) != 0;
            if (value) {
                ss << "¬";
            }
            ss << variables[j];
        }
        ss << ")";
        return ss.str();
    }
};

// 输出格式化器类
class OutputFormatter {
public:
    enum OutputFormat {
        TEXT, CSV, LATEX
    };

    OutputFormatter(const vector<string>& vars, const vector<pair<unordered_map<string, bool>, bool>>& results) : variables(vars), evaluationResults(results) {}

    string format(OutputFormat format) const {
        switch (format) {
            case TEXT:
                return formatAsText();
            case CSV:
                return formatAsCSV();
            case LATEX:
                return formatAsLaTeX();
            default:
                throw invalid_argument("未知的输出格式");
        }
    }

private:
    vector<string> variables;
    vector<pair<unordered_map<string, bool>, bool>> evaluationResults;

    string formatAsText() const {
        stringstream ss;

        // 计算每列的宽度
        vector<int> columnWidths;
        for (const string& var : variables) {
            columnWidths.push_back(var.size() + 2);
        }
        columnWidths.push_back(6); // 结果列宽度

        // 输出表头
        for (int i = 0; i < variables.size(); ++i) {
            ss << setw(columnWidths[i]) << variables[i];
        }
        ss << setw(columnWidths.back()) << "结果" << endl;

        // 输出分隔线
        for (int width : columnWidths) {
            ss << string(width, '-');
        }
        ss << endl;

        // 输出每行数据
        for (const auto& result : evaluationResults) {
            for (int i = 0; i < variables.size(); ++i) {
                string valueStr = result.first.at(variables[i]) ? "T" : "F";
                ss << setw(columnWidths[i]) << valueStr;
            }
            string resultStr = result.second ? "T" : "F";
            ss << setw(columnWidths.back()) << resultStr << endl;
        }

        return ss.str();
    }

    string formatAsCSV() const {
        stringstream ss;

        // 输出表头
        for (int i = 0; i < variables.size(); ++i) {
            if (i > 0) {
                ss << ",";
            }
            ss << variables[i];
        }
        ss << ",结果" << endl;

        // 输出每行数据
        for (const auto& result : evaluationResults) {
            for (int i = 0; i < variables.size(); ++i) {
                if (i > 0) {
                    ss << ",";
                }
                ss << (result.first.at(variables[i]) ? "T" : "F");
            }
            ss << "," << (result.second ? "T" : "F") << endl;
        }

        return ss.str();
    }

    string formatAsLaTeX() const {
        stringstream ss;

        ss << "\\begin{table}[h]" << endl;
        ss << "\\centering" << endl;
        ss << "\\begin{tabular}{" << string(variables.size(), 'c') << "|c}" << endl;
        ss << "\\hline" << endl;

        // 输出表头
        for (int i = 0; i < variables.size(); ++i) {
            if (i > 0) {
                ss << " & ";
            }
            ss << variables[i];
        }
        ss << " & 结果 \\\\" << endl;
        ss << "\\hline" << endl;

        // 输出每行数据
        for (const auto& result : evaluationResults) {
            for (int i = 0; i < variables.size(); ++i) {
                if (i > 0) {
                    ss << " & ";
                }
                ss << (result.first.at(variables[i]) ? "T" : "F");
            }
            ss << " & " << (result.second ? "T" : "F") << " \\\\" << endl;
        }

        ss << "\\hline" << endl;
        ss << "\\end{tabular}" << endl;
        ss << "\\caption{真值表}" << endl;
        ss << "\\label{tab:truth_table}" << endl;
        ss << "\\end{table}" << endl;

        return ss.str();
    }
};

// 主函数
int main(int argc, char* argv[]) {
    try {
        string expression;
        if (argc > 1) {
            expression = argv[1];
        } else {
            cout << "请输入布尔逻辑表达式: " << endl;
            cout << "支持的运算符: ! (非), & (与), | (或), ^ (异或), > (蕴含), == (等价)" << endl;
            cout << "示例: (A & B) | (!A & !B)" << endl;
            getline(cin, expression);
        }

        // 解析表达式
        Parser parser(expression);
        vector<string> postfix = parser.parseToPostfix();
        vector<string> variables = parser.getVariables();

        if (variables.empty()) {
            throw invalid_argument("表达式中没有变量");
        }

        // 生成所有真值组合并求值
        Evaluator evaluator(postfix, variables);
        vector<unordered_map<string, bool>> combinations = evaluator.generateAllCombinations();
        vector<pair<unordered_map<string, bool>, bool>> results;

        for (const auto& combo : combinations) {
            bool result = evaluator.evaluate(combo);
            results.emplace_back(combo, result);
        }

        // 逻辑分析
        LogicAnalyzer analyzer(variables, results);
        LogicAnalyzer::ExpressionType exprType = analyzer.analyzeExpressionType();
        string principalDisjunctive = analyzer.getPrincipalDisjunctiveNormalForm();
        string principalConjunctive = analyzer.getPrincipalConjunctiveNormalForm();

        // 输出结果
        cout << endl << "=== 真值表 ===" << endl;
        OutputFormatter formatter(variables, results);
        cout << formatter.format(OutputFormatter::TEXT) << endl;

        cout << "=== 逻辑分析 ===" << endl;
        cout << "表达式类型: " << analyzer.getExpressionTypeString(exprType) << endl;
        cout << "主析取范式: " << principalDisjunctive << endl;
        cout << "主合取范式: " << principalConjunctive << endl;

        // 询问是否需要其他输出格式
        char choice;
        cout << endl << "是否需要其他输出格式? (Y/N): ";
        cin >> choice;

        if (tolower(choice) == 'y') {
            cout << "请选择输出格式: " << endl;
            cout << "1. CSV (逗号分隔值)" << endl;
            cout << "2. LaTeX 表格" << endl;
            int formatChoice;
            cin >> formatChoice;

            string formattedOutput;
            if (formatChoice == 1) {
                formattedOutput = formatter.format(OutputFormatter::CSV);
                cout << endl << "=== CSV 输出 ===" << endl;
            } else if (formatChoice == 2) {
                formattedOutput = formatter.format(OutputFormatter::LATEX);
                cout << endl << "=== LaTeX 输出 ===" << endl;
            } else {
                cout << "无效的选择" << endl;
                return 0;
            }

            cout << formattedOutput << endl;
        }

    } catch (const exception& e) {
        cerr << "错误: " << e.what() << endl;
        return 1;
    }

    return 0;
}
