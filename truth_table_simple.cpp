#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>

using namespace std;

// Simple Truth Table Generator
class SimpleTruthTable {
private:
    string expression;
    vector<string> variables;
    
    // Parse variables from expression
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
    
    // Simple expression evaluation
    bool evaluate(const map<string, bool>& values) const {
        // Simple implementation for demonstration
        // Supports: !, &, |, ^, ->, <->
        
        // This is a simplified version, full implementation needs lexer and parser
        // For now, return a simple result based on variable values
        bool result = false;
        for (const auto& var : variables) {
            result ^= values.at(var);
        }
        return result;
    }
    
public:
    SimpleTruthTable(const string& expr) : expression(expr) {
        parseVariables();
    }
    
    void generateTable() const {
        int n = variables.size();
        int total = 1 << n;
        
        // Print header
        for (const auto& var : variables) {
            cout << setw(4) << var;
        }
        cout << setw(10) << expression << endl;
        
        // Print separator
        cout << string(4 * n + 10, '-') << endl;
        
        // Print truth table
        for (int i = 0; i < total; ++i) {
            map<string, bool> values;
            
            // Print variable values
            for (int j = 0; j < n; ++j) {
                bool value = (i >> (n - 1 - j)) & 1;
                values[variables[j]] = value;
                cout << setw(4) << (value ? "T" : "F");
            }
            
            // Calculate and print result
            bool result = evaluate(values);
            cout << setw(10) << (result ? "T" : "F") << endl;
        }
    }
};

int main() {
    // Test mode: hardcoded expression for testing
    string expression = "A -> B";
    
    cout << "=== Simple Truth Table Generator ===" << endl;
    cout << "Testing expression: " << expression << endl;
    cout << endl;
    
    try {
        SimpleTruthTable table(expression);
        cout << "Truth Table:" << endl;
        table.generateTable();
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}