// ROOTfile: write_remollroot_with_smpe.root
// -----------------------------------------------------------------------------------
// Author: Sudip Bhattarai
// Date:   01/20/2025
// Purpose: Read the csv file with fit parameters and create a shower-max
// Steps:   1. Read the csv file with fit parameters for particles (e-, gamma, mu-, pi-, neutron)
//              from ../outputs/files/qsim_68/ 
//          2. Create a fit function using the fit parameters
//          3. Get the energy bounds (upper and lower) for the given energy
// 			4. Interpolate the fit values for the given energy using the fit function
// 			    by evaluating the fit function at x and y.
// 			5. Read the remoll rootfile and add hit.smpe branch to the tree. -----------------------------------------------------------------------------------

// #include "TCanvas.h"
// #include "TF2.h"
#include "RtypesCore.h"
#include "TF2.h"
// #include "TROOT.h"
#include "TRandom.h"
#include <iostream>
#include <fstream>
#include <utility>
#include <vector>
#include <string>
#include <sstream>
#include "../include/remollToQsim.hh"

// Namespave list to use
using std::cout, std::cerr, std::endl;
using std::vector, std::string;
using std::ifstream, std::ofstream;
using std::stringstream, std::getline;
using std::pair;

// Define variables
const int nParticles = 5; //(e-, gamma, mu-, pi-, neutron) 
string particleList[] = {"e-", "gamma", "mu-", "pi-", "neutron"};
// const string csv_file = "outputs/files/qsim_68/fit_param_xy_e-_ifarm.csv";
const Double_t energyList[] = {5, 10, 50, 100, 500, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000};

//Function Declaration
vector<vector<Double_t>> retrieve_fit_data(const string& particleName);
TF2* create_fit_function(Double_t energy, const vector<vector<Double_t>>& fit_data);
pair<Double_t, Double_t> get_energy_bounds(Double_t energy); // Reading the lower and upper bounds of the energy
Double_t interpolate_fit_values(Double_t energy, Double_t x, Double_t y); // Interpolate the fit values


// Main function

void write_remollroot_with_smpe(){
    // Test the functions
    // Generate random values of r and phi for remoll
    TRandom* gRandom = new TRandom(5);
    
    // Estimate the qsim coordinates
    for (int i = 0; i < 10; i++){
        double r = gRandom->Uniform(1020, 1180);
        double th = gRandom->Uniform(0, 360);
        // double r = 1175;
        // double th = 141.5;
        double x = r * cos(th*3.14/180);
        double y = r * sin(th*3.14/180);
        cout << "Remoll coordinates (r,th,x,y): (" << r << ", " << th << ", " << x << ", " << y << ")\n";
        pair<double, double> qsimXY = ConvertRemollToQsim(x, y);
        cout << "Qsim coordinates (x, y): (" << qsimXY.first << ", " << qsimXY.second << ")\n";
    }



}

void write_remollroot_with_smpe_temp(string particleName = "gamma", Double_t energy=1003, Double_t x=0, Double_t y=0){
    // Genetate random values for x, y, theta, phi
    TRandom* gRandom = new TRandom(0);
    energy = gRandom->Uniform(5, 9000);
    x = gRandom->Uniform(-80, 75);
    y = gRandom->Uniform(-132, 132);
    particleName = particleList[gRandom->Integer(5)];

    // Print selected parameters
    cout << "Selected particle: " << particleName << endl;
    cout << "Energy: " << energy << " MeV" << endl;
    cout << "Det x and y: " << x << ", " << y << endl;

    // Get the fit parameters
    vector<vector<Double_t>> fit_data_electron = retrieve_fit_data("e-");
    vector<vector<Double_t>> fit_data_gamma = retrieve_fit_data("gamma");
    vector<vector<Double_t>> fit_data_mu = retrieve_fit_data("mu-");
    vector<vector<Double_t>> fit_data_pi = retrieve_fit_data("pi-");
    vector<vector<Double_t>> fit_data_neutron = retrieve_fit_data("neutron");

    // Get the energy bounds
    pair<Double_t, Double_t> energy_bounds = get_energy_bounds(energy);
    Double_t lowerBoundE = energy_bounds.first;
    Double_t upperBoundE = energy_bounds.second;
    cout << "Energy bounds: " << lowerBoundE << " " << upperBoundE << endl;

    // Fit function
    // cout << "Creating fit function for energy: " << lowerBoundE << " MeV" << endl;
    TF2* fitFnLower_e = create_fit_function(lowerBoundE, fit_data_electron);

    // cout << "Ceating fit function for energy: " << upperBoundE << " MeV" << endl;
    TF2* fitFnUpper = create_fit_function(upperBoundE, fit_data_electron);

    // From fit function, get the value of the function at given x and y
    Double_t valueLower = fitFnLower_e->Eval(x, y);
    Double_t valueUpper = fitFnUpper->Eval(x, y);

    cout << "Evaluated values (upper and lower): " << valueLower << ", " << valueUpper << endl;

    // Interpolate the values
    Double_t value = (valueUpper - valueLower) / (upperBoundE - lowerBoundE) * (energy - lowerBoundE) + valueLower;

    cout << "Estimated PEs: " << value << endl;
    // fit->Print();

    // // Draw the fit Function
    // TCanvas* c1 = new TCanvas("c1", "c1", 800, 600);
    // fit->Draw("surf1");

    // Cleanup
    fitFnLower_e->Clear();
    fitFnUpper->Clear();

    // Test the functions
    // vector<double> angles = CalculateQsimPlaneAngles();
    // cout << "Angles: ";
    // for (const auto& angle: angles){
    //     cout << angle*180/3.14 << endl;
    // }


}

// Function Definitions

std::pair<Double_t, Double_t> get_energy_bounds(Double_t energy) {
    // Default bounds
    Double_t lower = 0;
    Double_t upper = 0;
    int energyListSize = sizeof(energyList) / sizeof(energyList[0]);

    // Traverse the array to find the bounds
    for (int i = 0; i < energyListSize; ++i) {
        if (energyList[i] <= energy) {
            lower = energyList[i]; // Update lower bound
        }
        if (energyList[i] > energy) {
            upper = energyList[i]; // First element greater than energy
            break;
        }
    }

    return {lower, upper};
}

vector<vector<Double_t>> retrieve_fit_data(const string& particleName){
    // Read the csv file and get the fit parameters
    string csv_file_name = Form("outputs/files/qsim_68/fit_param_xy_%s_ifarm.csv", particleName.c_str());
    ifstream file(csv_file_name);
    vector<vector<Double_t>> fit_params;

    if (!file.is_open()){
        cerr << "Error: Unable to open the file: " << csv_file_name << endl;
        exit(1);
    }

    // cout << "Reading the file: " << csv_file_name << endl;

    string line;
    getline(file, line); // Skip the header
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue; // Skip empty lines or comments

        stringstream ss(line); // line buffer for getline
        string token;
        vector<Double_t> row;

        while (getline(ss, token, ',')) {
            row.push_back(std::stod(token));
        }
        fit_params.push_back(row);
    }

    file.close();
    return fit_params;
}

TF2* create_fit_function(Double_t energy, const vector<vector<Double_t>>& fit_data){
    // Create a fit function using the fit parameters
    // function string to fit
    Double_t xWeight = 0.50;
    Double_t yWeight = 0.50;
    string fit_function =   "[0]*([1] + x*[2]) + [3]*([4] + y*[5] + y*y*[6])"; // x: x[0], y: x[1], theta: x[2], phi: x[3]

    // Create a fit function
    TF2 *fitFormula = new TF2("fitFormula", fit_function.c_str());

    for (const auto& data: fit_data){
        if (data[0] == energy){
            Double_t xp0 = data[1];
            Double_t xp1 = data[2];
            Double_t yp0 = data[3];
            Double_t yp1 = data[4];
            Double_t yp2 = data[5];
            Double_t tp0 = data[6];

            fitFormula->SetParameter(0, xWeight);
            fitFormula->SetParameter(1, xp0);
            fitFormula->SetParameter(2, xp1);
            fitFormula->SetParameter(3, yWeight);
            fitFormula->SetParameter(4, yp0);
            fitFormula->SetParameter(5, yp1);
            fitFormula->SetParameter(6, yp2);
        } 
    }
    return fitFormula;
}

Double_t interpolate_fit_values(Double_t energy, Double_t x, Double_t y){
    // Interpolate the fit values
    // Get the fit parameters
    vector<vector<Double_t>> fit_data = retrieve_fit_data("e-");
    // vector<vector<Double_t>> fit_data = retrieve_fit_data(csv_file);

    // Get the energy bounds
    pair<Double_t, Double_t> energy_bounds = get_energy_bounds(energy);
    Double_t lower = energy_bounds.first;
    Double_t upper = energy_bounds.second;
    // cout << "Energy bounds: " << lower << " " << upper << endl;

    // Fit function
    TF2* fitLower = create_fit_function(lower, fit_data);
    TF2* fitUpper = create_fit_function(upper, fit_data);

    // From fit function, get the value of the function at given x and y
    Double_t valueLower = fitLower->Eval(x, y);
    Double_t valueUpper = fitUpper->Eval(x, y);

    // Interpolate the values
    Double_t value = valueLower + (valueUpper - valueLower) * (energy - lower) / (upper - lower);
    return value;
}

