#include <iostream>
#include <vector>
#include <string>
#include "truth_table_generator.cpp"

void testExpression(const std::string& expression, const std::string& description) {
    try {
        std::cout << "\n=== 测试: " << description << " ===" << std::endl;
        std::cout << "表达式: " << expression << std::endl;
        
        TruthTableGenerator generator(expression);
        generator.generate();
        
        // 输出真值表
        OutputFormatter formatter(generator.getVariables(),
                                 generator.getTruthCombinations(),
                                 generator.getResults(),
                                 generator.getExpression());
        formatter.printConsoleTable();
        
        // 输出表达式类型
        TruthTableGenerator::ExpressionType exprType = generator.getExpressionType();
        std::cout << "表达式类型: " << generator.getExpressionTypeName(exprType) << std::endl;
        
        // 输出范式
        std::cout << "主析取范式(DNF): " << generator.generateDNF() << std::endl;
        std::cout << "主合取范式(CNF): " << generator.generateCNF() << std::endl;
        
        std::cout << "测试通过!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "测试失败: " << e.what() << std::endl;
    }
}

int main() {
    std::cout << "=== 真值表生成器测试套件 ===" << std::endl;
    
    // 测试用例1: 简单的与运算
    testExpression("A & B", "简单与运算");
    
    // 测试用例2: 简单的或运算
    testExpression("A | B", "简单或运算");
    
    // 测试用例3: 非运算
    testExpression("!A", "非运算");
    
    // 测试用例4: 异或运算
    testExpression("A ^ B", "异或运算");
    
    // 测试用例5: 蕴含运算
    testExpression("A -> B", "蕴含运算");
    
    // 测试用例6: 等价运算
    testExpression("A <-> B", "等价运算");
    
    // 测试用例7: 重言式 (排中律)
    testExpression("A | !A", "排中律(重言式)");
    
    // 测试用例8: 矛盾式 (矛盾律)
    testExpression("A & !A", "矛盾律(矛盾式)");
    
    // 测试用例9: 复杂表达式
    testExpression("(A & B) | (C & D)", "四变量复杂表达式");
    
    // 测试用例10: 括号和优先级
    testExpression("A & B | C & D", "运算符优先级测试");
    
    // 测试用例11: 中文运算符
    testExpression("A ∧ B ∨ C", "中文运算符测试");
    
    // 测试用例12: 蕴含和等价组合
    testExpression("(A -> B) <-> (!A | B)", "蕴含等价式(重言式)");
    
    // 测试用例13: 德摩根定律
    testExpression("!(A & B) <-> !A | !B", "德摩根定律(重言式)");
    
    // 测试用例14: 三变量表达式
    testExpression("A & (B | C)", "三变量表达式");
    
    std::cout << "\n=== 所有测试完成 ===" << std::endl;
    return 0;
}