#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <map>
#include <set>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

// 运算符优先级
const std::map<char, int> OPERATOR_PRECEDENCE = {
    {'!', 3},
    {'^', 2},
    {'&', 2},
    {'|', 1},
    {'-', 0},
    {'=', 0}
};

// 运算符结合性
const std::map<char, bool> OPERATOR_LEFT_ASSOCIATIVE = {
    {'!', false},
    {'^', true},
    {'&', true},
    {'|', true},
    {'-', false},
    {'=', false}
};

// 词法分析器类
class Lexer {
private:
    std::string input;
    size_t pos;
    char current_char;

    void advance() {
        pos++;
        if (pos < input.size()) {
            current_char = input[pos];
        } else {
            current_char = '\0';
        }
    }

    void skip_whitespace() {
        while (pos < input.size() && isspace(current_char)) {
            advance();
        }
    }

public:
    Lexer(const std::string& expr) : input(expr), pos(0) {
        if (input.empty()) {
            current_char = '\0';
        } else {
            current_char = input[0];
        }
    }

    struct Token {
        enum Type { VARIABLE, OPERATOR, LEFT_PAREN, RIGHT_PAREN, END };
        Type type;
        char value;
        Token() : type(END), value('\0') {}
        Token(Type t, char v = '\0') : type(t), value(v) {}
    };

    Token get_next_token() {
        skip_whitespace();

        if (current_char == '\0') {
            return Token(Token::END);
        }

        if (isalpha(current_char)) {
            char var = current_char;
            advance();
            return Token(Token::VARIABLE, var);
        }

        if (current_char == '(') {
            advance();
            return Token(Token::LEFT_PAREN, '(');
        }

        if (current_char == ')') {
            advance();
            return Token(Token::RIGHT_PAREN, ')');
        }

        if (OPERATOR_PRECEDENCE.count(current_char)) {
            char op = current_char;
            advance();
            return Token(Token::OPERATOR, op);
        }

        throw std::invalid_argument("无效的字符: " + std::string(1, current_char));
    }
};

// 语法分析器类（调度场算法）
class Parser {
private:
    Lexer lexer;
    Lexer::Token current_token;

    void eat(Lexer::Token::Type expected_type) {
        if (current_token.type == expected_type) {
            current_token = lexer.get_next_token();
        } else {
            throw std::invalid_argument("语法错误: 预期 " + std::to_string(expected_type) + ", 实际 " + std::to_string(current_token.type));
        }
    }

public:
    Parser(const std::string& expr) : lexer(expr) {
        current_token = lexer.get_next_token();
    }

    std::vector<Lexer::Token> infix_to_postfix() {
        std::vector<Lexer::Token> output;
        std::stack<Lexer::Token> op_stack;

        while (current_token.type != Lexer::Token::END) {
            if (current_token.type == Lexer::Token::VARIABLE) {
                output.push_back(current_token);
                eat(Lexer::Token::VARIABLE);
            } else if (current_token.type == Lexer::Token::LEFT_PAREN) {
                op_stack.push(current_token);
                eat(Lexer::Token::LEFT_PAREN);
            } else if (current_token.type == Lexer::Token::RIGHT_PAREN) {
                while (!op_stack.empty() && op_stack.top().type != Lexer::Token::LEFT_PAREN) {
                    output.push_back(op_stack.top());
                    op_stack.pop();
                }
                if (op_stack.empty()) {
                    throw std::invalid_argument("语法错误: 括号不匹配");
                }
                op_stack.pop();
                eat(Lexer::Token::RIGHT_PAREN);
            } else if (current_token.type == Lexer::Token::OPERATOR) {
                while (!op_stack.empty() && op_stack.top().type == Lexer::Token::OPERATOR) {
                    char current_op = current_token.value;
                    char top_op = op_stack.top().value;
                    
                    auto current_assoc_it = OPERATOR_LEFT_ASSOCIATIVE.find(current_op);
                    auto current_prec_it = OPERATOR_PRECEDENCE.find(current_op);
                    auto top_prec_it = OPERATOR_PRECEDENCE.find(top_op);
                    
                    if (current_assoc_it == OPERATOR_LEFT_ASSOCIATIVE.end() || 
                        current_prec_it == OPERATOR_PRECEDENCE.end() || 
                        top_prec_it == OPERATOR_PRECEDENCE.end()) {
                        throw std::invalid_argument("未知运算符: " + std::string(1, current_op) + " 或 " + std::string(1, top_op));
                    }
                    
                    bool current_assoc = current_assoc_it->second;
                    int current_prec = current_prec_it->second;
                    int top_prec = top_prec_it->second;
                    
                    if ((current_assoc && current_prec <= top_prec) ||
                        (!current_assoc && current_prec < top_prec)) {
                        output.push_back(op_stack.top());
                        op_stack.pop();
                    } else {
                        break;
                    }
                }
                op_stack.push(current_token);
                eat(Lexer::Token::OPERATOR);
            }
        }

        while (!op_stack.empty()) {
            if (op_stack.top().type == Lexer::Token::LEFT_PAREN) {
                throw std::invalid_argument("语法错误: 括号不匹配");
            }
            output.push_back(op_stack.top());
            op_stack.pop();
        }

        return output;
    }

    std::vector<char> extract_variables() {
        std::set<char> variables_set;
        Lexer temp_lexer(lexer);
        Lexer::Token token = temp_lexer.get_next_token();

        while (token.type != Lexer::Token::END) {
            if (token.type == Lexer::Token::VARIABLE) {
                variables_set.insert(token.value);
            }
            token = temp_lexer.get_next_token();
        }

        return std::vector<char>(variables_set.begin(), variables_set.end());
    }
};

// 逻辑求值器类
class Evaluator {
private:
    std::vector<Lexer::Token> postfix_expr;
    std::vector<char> variables;

    bool evaluate_postfix(const std::map<char, bool>& values) {
        std::stack<bool> stack;

        for (const auto& token : postfix_expr) {
            if (token.type == Lexer::Token::VARIABLE) {
                auto it = values.find(token.value);
                if (it == values.end()) {
                    throw std::invalid_argument("变量值未找到: " + std::string(1, token.value));
                }
                stack.push(it->second);
            } else if (token.type == Lexer::Token::OPERATOR) {
                if (token.value == '!') {
                    if (stack.empty()) {
                        throw std::invalid_argument("后缀表达式错误: 栈为空");
                    }
                    bool a = stack.top();
                    stack.pop();
                    stack.push(!a);
                } else {
                    if (stack.size() < 2) {
                        throw std::invalid_argument("后缀表达式错误: 栈元素不足");
                    }
                    bool b = stack.top();
                    stack.pop();
                    bool a = stack.top();
                    stack.pop();

                    switch (token.value) {
                        case '&': stack.push(a && b); break;
                        case '|': stack.push(a || b); break;
                        case '^': stack.push(a != b); break;
                        case '-': stack.push(!a || b); break; // 蕴含: a→b ≡ ¬a∨b
                        case '=': stack.push(a == b); break; // 等价: a↔b ≡ (a→b)∧(b→a)
                        default: throw std::invalid_argument("未知运算符: " + std::string(1, token.value));
                    }
                }
            }
        }

        if (stack.size() != 1) {
            throw std::invalid_argument("后缀表达式错误: 最终栈元素数量不为1");
        }

        return stack.top();
    }

public:
    Evaluator(const std::vector<Lexer::Token>& postfix, const std::vector<char>& vars) 
        : postfix_expr(postfix), variables(vars) {}

    struct TruthTableRow {
        std::map<char, bool> variable_values;
        bool result;
    };

    std::vector<TruthTableRow> generate_truth_table() {
        std::vector<TruthTableRow> table;
        int num_vars = variables.size();
        int num_rows = 1 << num_vars; // 2^num_vars

        for (int i = 0; i < num_rows; i++) {
            TruthTableRow row;
            for (int j = 0; j < num_vars; j++) {
                bool value = (i >> (num_vars - 1 - j)) & 1;
                row.variable_values[variables[j]] = value;
            }
            row.result = evaluate_postfix(row.variable_values);
            table.push_back(row);
        }

        return table;
    }
};

// 逻辑分析器类
class LogicAnalyzer {
private:
    std::vector<Evaluator::TruthTableRow> truth_table;
    std::vector<char> variables;

public:
    LogicAnalyzer(const std::vector<Evaluator::TruthTableRow>& table, const std::vector<char>& vars) 
        : truth_table(table), variables(vars) {}

    enum ExpressionType { TAUTOLOGY, CONTRADICTION, CONTINGENCY };

    ExpressionType determine_type() {
        bool has_true = false;
        bool has_false = false;

        for (const auto& row : truth_table) {
            if (row.result) {
                has_true = true;
            } else {
                has_false = true;
            }
        }

        if (has_true && !has_false) {
            return TAUTOLOGY;
        } else if (!has_true && has_false) {
            return CONTRADICTION;
        } else {
            return CONTINGENCY;
        }
    }

    std::string get_type_name(ExpressionType type) {
        switch (type) {
            case TAUTOLOGY: return "Tautology";
            case CONTRADICTION: return "Contradiction";
            case CONTINGENCY: return "Contingency";
            default: return "Unknown";
        }
    }

    std::string generate_prenex_normal_form(bool is_dnf) {
        std::vector<std::string> clauses;

        for (const auto& row : truth_table) {
            if (row.result == is_dnf) {
                std::vector<std::string> literals;
                for (char var : variables) {
                    auto value_it = row.variable_values.find(var);
                    if (value_it == row.variable_values.end()) {
                        throw std::invalid_argument("变量值未找到: " + std::string(1, var));
                    }
                    bool value = value_it->second;
                    if (is_dnf) {
                        literals.push_back(value ? std::string(1, var) : "!" + std::string(1, var));
                    } else {
                        literals.push_back(value ? "!" + std::string(1, var) : std::string(1, var));
                    }
                }
                
                if (literals.size() == 1) {
                    clauses.push_back(literals[0]);
                } else {
                    std::string clause = "(";
                    for (size_t i = 0; i < literals.size(); i++) {
                        if (i > 0) {
                            clause += is_dnf ? " & " : " | ";
                        }
                        clause += literals[i];
                    }
                    clause += ")";
                    clauses.push_back(clause);
                }
            }
        }

        if (clauses.empty()) {
            return is_dnf ? "F" : "T";
        }

        std::string result;
        for (size_t i = 0; i < clauses.size(); i++) {
            if (i > 0) {
                result += is_dnf ? " | " : " & ";
            }
            result += clauses[i];
        }

        return result;
    }

    std::string generate_dnf() {
        return generate_prenex_normal_form(true);
    }

    std::string generate_cnf() {
        return generate_prenex_normal_form(false);
    }
};

// 输出格式化器类
class OutputFormatter {
private:
    std::vector<Evaluator::TruthTableRow> truth_table;
    std::vector<char> variables;
    std::string original_expr;

public:
    OutputFormatter(const std::vector<Evaluator::TruthTableRow>& table, const std::vector<char>& vars, const std::string& expr) 
        : truth_table(table), variables(vars), original_expr(expr) {}

    void print_text_table(std::ostream& out) {
        // 计算列宽
        size_t var_col_width = 3;
        size_t expr_col_width = original_expr.size() + 4;
        
        // 打印表头
        for (char var : variables) {
            out << std::setw(var_col_width) << var << " | ";
        }
        out << std::setw(expr_col_width) << original_expr << std::endl;

        // 打印分隔线
        for (char var : variables) {
            out << std::string(var_col_width, '-') << "+-";
        }
        out << std::string(expr_col_width, '-') << std::endl;

        // 打印表格内容
        for (const auto& row : truth_table) {
            for (char var : variables) {
                auto value_it = row.variable_values.find(var);
                if (value_it == row.variable_values.end()) {
                    throw std::invalid_argument("变量值未找到: " + std::string(1, var));
                }
                out << std::setw(var_col_width) << (value_it->second ? "T" : "F") << " | ";
            }
            out << std::setw(expr_col_width) << (row.result ? "T" : "F") << std::endl;
        }
    }

    void print_csv(std::ostream& out) {
        // 打印表头
        for (size_t i = 0; i < variables.size(); i++) {
            if (i > 0) {
                out << ",";
            }
            out << variables[i];
        }
        out << "," << original_expr << std::endl;

        // 打印内容
        for (const auto& row : truth_table) {
            for (size_t i = 0; i < variables.size(); i++) {
                auto value_it = row.variable_values.find(variables[i]);
                if (value_it == row.variable_values.end()) {
                    throw std::invalid_argument("变量值未找到: " + std::string(1, variables[i]));
                }
                if (i > 0) {
                    out << ",";
                }
                out << (value_it->second ? "True" : "False");
            }
            out << "," << (row.result ? "True" : "False") << std::endl;
        }
    }

    void print_latex_table(std::ostream& out) {
        out << "\\begin{table}[ht]" << std::endl;
        out << "\\centering" << std::endl;
        out << "\\begin{tabular}{";
        for (size_t i = 0; i < variables.size(); i++) {
            out << "c | ";
        }
        out << "c}" << std::endl;
        out << "\\hline" << std::endl;

        // 表头
        for (size_t i = 0; i < variables.size(); i++) {
            if (i > 0) {
                out << " & ";
            }
            out << variables[i];
        }
        out << " & \(" << original_expr << "\) \\" << std::endl;
        out << "\\hline" << std::endl;

        // 内容
        for (const auto& row : truth_table) {
            for (size_t i = 0; i < variables.size(); i++) {
                auto value_it = row.variable_values.find(variables[i]);
                if (value_it == row.variable_values.end()) {
                    throw std::invalid_argument("变量值未找到: " + std::string(1, variables[i]));
                }
                if (i > 0) {
                    out << " & ";
                }
                out << (value_it->second ? "T" : "F");
            }
            out << " & " << (row.result ? "T" : "F") << " \\" << std::endl;
        }

        out << "\\hline" << std::endl;
        out << "\\end{tabular}" << std::endl;
        out << "\\caption{真值表: \(" << original_expr << "\)}" << std::endl;
        out << "\\label{tab:truth_table}" << std::endl;
        out << "\\end{table}" << std::endl;
    }
};

// 主函数
int main() {
    std::string expression;
    std::cout << "Please enter a boolean logic expression: ";
    std::getline(std::cin, expression);

    try {
        // 解析表达式
        Parser parser(expression);
        std::vector<Lexer::Token> postfix = parser.infix_to_postfix();
        std::vector<char> variables = parser.extract_variables();

        if (variables.empty()) {
            std::cout << "No variables in the expression" << std::endl;
            return 0;
        }

        // 生成真值表
        Evaluator evaluator(postfix, variables);
        std::vector<Evaluator::TruthTableRow> truth_table = evaluator.generate_truth_table();

        // 逻辑分析
        LogicAnalyzer analyzer(truth_table, variables);
        LogicAnalyzer::ExpressionType type = analyzer.determine_type();

        // 输出结果
        OutputFormatter formatter(truth_table, variables, expression);

        std::cout << "\n=== Truth Table ===" << std::endl;
        formatter.print_text_table(std::cout);

        std::cout << "\n=== Logic Analysis ===" << std::endl;
        std::cout << "Expression Type: " << analyzer.get_type_name(type) << std::endl;
        std::cout << "Disjunctive Normal Form (DNF): " << analyzer.generate_dnf() << std::endl;
        std::cout << "Conjunctive Normal Form (CNF): " << analyzer.generate_cnf() << std::endl;

        // 询问输出格式
        std::cout << "\n=== Output Options ===" << std::endl;
        std::cout << "1. Display only in console" << std::endl;
        std::cout << "2. Save as CSV file" << std::endl;
        std::cout << "3. Save as LaTeX file" << std::endl;
        std::cout << "Please select output method (1-3): ";
        int choice;
        std::cin >> choice;

        if (choice == 2) {
            std::string filename;
            std::cout << "Please enter CSV file name: ";
            std::cin >> filename;
            std::ofstream csv_file(filename);
            if (csv_file.is_open()) {
                formatter.print_csv(csv_file);
                std::cout << "CSV file saved: " << filename << std::endl;
            } else {
                std::cerr << "Cannot open file: " << filename << std::endl;
            }
        } else if (choice == 3) {
            std::string filename;
            std::cout << "Please enter LaTeX file name: ";
            std::cin >> filename;
            std::ofstream latex_file(filename);
            if (latex_file.is_open()) {
                formatter.print_latex_table(latex_file);
                std::cout << "LaTeX file saved: " << filename << std::endl;
            } else {
                std::cerr << "无法打开文件: " << filename << std::endl;
            }
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
