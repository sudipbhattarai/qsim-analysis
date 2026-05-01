// Some comment

#include "TRandom.h"
#include "iostream"
#include <string>

#include "TFormula.h"
#include <iostream>
using namespace std;

void test_formula() {
    // Define a formula with 4 variables: x[0], x[1], x[2], x[3]
    std::string formula_str = "[0]*x[0] + [1]*x[1] + [2]*x[2]*x[2] + [3]*x[3]*x[3]";
    TFormula formula("TestFormula", formula_str.c_str());

    // Set parameters for the formula
    formula.SetParameter(0, 1.0); // Coefficient for x
    formula.SetParameter(1, 2.0); // Coefficient for y
    formula.SetParameter(2, 0.5); // Coefficient for theta^2
    formula.SetParameter(3, 0.1); // Coefficient for phi^3

    // Print the formula details
    std::cout << "Formula: " << formula.GetExpFormula() << std::endl;
    std::cout << "Parameters:" << std::endl;
    for (int i = 0; i < formula.GetNpar(); ++i) {
        std::cout << "  Parameter " << i << " = " << formula.GetParameter(i) << std::endl;
    }

    // Define test values for x, y, theta, and phi
    TRandom* gRandom = new TRandom();
    gRandom->SetSeed(0);
    double x = gRandom->Uniform(-80, 75);
    double y = gRandom->Uniform(-132, 132);
    double theta = gRandom->Uniform(0,20);
    double phi = gRandom->Uniform(-180, 180);

    // Evaluate the formula
    double result = formula.Eval(x, y, theta, phi);

    // Print the result
    std::cout << "Formula evaluated at (x, y, theta, phi) = ("
              << x << ", " << y << ", " << theta << ", " << phi << ") is: " << result << std::endl;
}
