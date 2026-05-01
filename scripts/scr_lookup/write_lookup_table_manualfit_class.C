// ROOTfile: lookup_table_manualfit.root
// --------------------------------------------------
// Author: Sudip Bhattarai
// Date:   12/09/2024
// Purpose: Read the csv file with fit parameters and create a shower-max
// 			lookup table using the manual fit parameters
// --------------------------------------------------

#include "TF1.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>

// Namespave list to use
using std::cout, std::cerr, std::endl;
using std::vector, std::string;
using std::ifstream, std::ofstream;
using std::stringstream, std::getline;

// Define variables
const string csv_file = "outputs/files/qsim_68/fit_param.csv";

class LookupTableGenerator {
private:
    // Class members
    string csv_file;                   // Path to the CSV file
    vector<double> energyList;         // Energy values from the first column
    vector<vector<double>> fitParameters; // Fit parameters from the CSV file

public:
    // Constructor
    explicit LookupTableGenerator(const string& csvFile) : csv_file(csvFile) {}

    // Method to retrieve fit data and extract energy values
    void retrieveFitData() {
        ifstream file(csv_file);
        if (!file.is_open()) {
            cerr << "Error opening CSV file: " << csv_file << endl;
            return;
        }

        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            vector<double> row;
            string value;
            bool isFirstColumn = true;

            // Parse each line and extract values
            while (getline(ss, value, ',')) {
                double num = std::stod(value);

                // The first column is the energy list
                if (isFirstColumn) {
                    energyList.push_back(num);
                    isFirstColumn = false;
                } else {
                    row.push_back(num);
                }
            }

            // Store fit parameters (excluding the energy column)
            fitParameters.push_back(row);
        }
        file.close();
    }

    // Method to create a ROOT fit function
    TF1* createFitFunction(const string& name, const string& formula) {
        return new TF1(name.c_str(), formula.c_str());
    }

    // Method to estimate y-value for a given energy
    double estimateValue(double energy, double lowE, double upE, double lowEfitValue, double upEfitValue) const {
        if (energy < lowE || energy > upE) {
            cerr << "Error: Energy is out of bounds for interpolation.\n";
            return -1;
        }
        return lowEfitValue + (energy - lowE) * (upEfitValue - lowEfitValue) / (upE - lowE);
    }

    // Method to print retrieved energy values and fit parameters
    void printData() const {
        cout << "Energy List:\n";
        for (double energy : energyList) {
            cout << energy << " ";
        }
        cout << "\n\nFit Parameters:\n";
        for (const auto& row : fitParameters) {
            for (const auto& value : row) {
                cout << value << " ";
            }
            cout << endl;
        }
    }

    // Getter for the energy list
    const vector<double>& getEnergyList() const {
        return energyList;
    }

    // Getter for fit parameters
    const vector<vector<double>>& getFitParameters() const {
        return fitParameters;
    }
};

// Example usage
int main() {
    const string csvFile = "outputs/files/qsim_68/fit_param.csv";

    // Create an instance of the LookupTableGenerator class
    LookupTableGenerator generator(csvFile);

    // Retrieve fit data
    generator.retrieveFitData();

    // Print the energy list and fit parameters
    generator.printData();

    // Estimate value (example)
    double interpolatedValue = generator.estimateValue(300, 100, 500, 1.5, 2.5);
    cout << "Interpolated Value: " << interpolatedValue << endl;

    return 0;
}
