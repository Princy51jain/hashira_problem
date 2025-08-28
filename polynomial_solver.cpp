#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <map>
#include "include/json.hpp"

using json = nlohmann::json;
using namespace std;

class PolynomialSolver {
private:
    long long convertToDecimal(const string& value, int base) {
        long long result = 0;
        long long power = 1;
        
        for (int i = value.size() - 1; i >= 0; i--) {
            char c = value[i];
            int digit;
            
            if (c >= '0' && c <= '9') {
                digit = c - '0';
            } else if (c >= 'a' && c <= 'z') {
                digit = 10 + (c - 'a');
            } else if (c >= 'A' && c <= 'Z') {
                digit = 10 + (c - 'A');
            } else {
                throw runtime_error("Invalid character in number");
            }
            
            if (digit >= base) {
                throw runtime_error("Digit exceeds base value");
            }
            
            result += digit * power;
            power *= base;
            
            // Check for overflow
            if (result < 0 || power < 0) {
                throw runtime_error("Number too large for long long");
            }
        }
        
        return result;
    }

    vector<long long> solveLinearSystem(vector<vector<long long>>& A, vector<long long>& b) {
        int n = A.size();
        
        for (int i = 0; i < n; i++) {
            int maxRow = i;
            for (int k = i + 1; k < n; k++) {
                if (llabs(A[k][i]) > llabs(A[maxRow][i])) {
                    maxRow = k;
                }
            }
            
            swap(A[i], A[maxRow]);
            swap(b[i], b[maxRow]);
            
            for (int k = i + 1; k < n; k++) {
                long long factor = A[k][i] / A[i][i];
                for (int j = i; j < n; j++) {
                    A[k][j] -= factor * A[i][j];
                }
                b[k] -= factor * b[i];
            }
        }
        
        vector<long long> x(n);
        for (int i = n - 1; i >= 0; i--) {
            x[i] = b[i];
            for (int j = i + 1; j < n; j++) {
                x[i] -= A[i][j] * x[j];
            }
            x[i] /= A[i][i];
        }
        
        return x;
    }

public:
    void processJSON(const string& filename) {
        cout << "Processing file: " << filename << endl;
        
        ifstream file(filename);
        if (!file.is_open()) {
            throw runtime_error("Cannot open JSON file: " + filename);
        }
        
        json data;
        file >> data;
        file.close();
        
        int n = data["keys"]["n"];
        int k = data["keys"]["k"];
        int degree = k - 1;
        
        cout << "n: " << n << ", k: " << k << ", degree: " << degree << endl;
        
        vector<pair<long long, long long>> points;
        
        for (auto it = data.begin(); it != data.end(); ++it) {
            string key = it.key();
            if (key == "keys") continue;
            
            try {
                int x = stoi(key);
                json pointData = it.value();
                
                int base = pointData["base"];
                string value = pointData["value"];
                
                long long y = convertToDecimal(value, base);
                points.emplace_back(x, y);
                
                cout << "Point " << x << ": base " << base << ", value '" << value 
                     << "' -> y = " << y << endl;
                     
            } catch (const exception& e) {
                cerr << "Error processing key " << key << ": " << e.what() << endl;
            }
        }
        
        if (points.size() < k) {
            throw runtime_error("Not enough valid points for interpolation. Got " + 
                               to_string(points.size()) + ", need " + to_string(k));
        }
        
        sort(points.begin(), points.end());
        if (points.size() > k) {
            points.resize(k);
        }
        
        cout << "\nUsing " << points.size() << " points for interpolation:" << endl;
        for (const auto& p : points) {
            cout << "(" << p.first << ", " << p.second << ")" << endl;
        }
        
        vector<vector<long long>> A(points.size(), vector<long long>(points.size()));
        vector<long long> b(points.size());
        
        for (size_t i = 0; i < points.size(); i++) {
            long long x = points[i].first;
            long long y = points[i].second;
            
            for (size_t j = 0; j < points.size(); j++) {
                A[i][j] = pow(x, j);
            }
            b[i] = y;
        }
        
        vector<long long> coefficients = solveLinearSystem(A, b);
        
        cout << "\nPolynomial Coefficients:" << endl;
        for (size_t i = 0; i < coefficients.size(); i++) {
            cout << "a" << i << " = " << coefficients[i] << endl;
        }
        
        long long secret_c = coefficients[0];
        cout << "\nSecret constant c = " << secret_c << endl;
        
        // Verification
        cout << "\nVerification:" << endl;
        for (const auto& p : points) {
            long long computed = 0;
            for (size_t i = 0; i < coefficients.size(); i++) {
                computed += coefficients[i] * pow(p.first, i);
            }
            cout << "f(" << p.first << ") = " << computed << " (expected: " << p.second << ")" 
                 << (computed == p.second ? " ✓" : " ✗") << endl;
        }
    }
};

int main() {
    try {
        PolynomialSolver solver;
        
        // Process test cases
        vector<string> testFiles = {"testcase1.json", "testcase2.json"};
        
        for (const auto& file : testFiles) {
            cout << "\n" << string(50, '=') << endl;
            cout << "PROCESSING: " << file << endl;
            cout << string(50, '=') << endl;
            
            solver.processJSON(file);
        }
        
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}