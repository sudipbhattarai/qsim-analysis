// Date: 11/11/2024
// Author: Sudip Bhattarai
// Purpose: Plot the graph of different variables vs hit.n for electron beam of
// different energies
//         The variables are ev.vx, ev.vy, ev.th and ev.ph
//         These plots are used to make lookup table for remoll simulation to
//         get shower-max detector response in terms of hit.n (# of PEs)
//         Compared to the script plot_graph_varVsHit_electron.C, this script
//         process for both xy and thph modes together.

#include "Rtypes.h"
#include "TAxis.h"
#include "TChain.h"
#include "TF1.h"
#include "TGaxis.h"
#include "TGraphErrors.h"
#include "TH1.h"
#include "TMultiGraph.h"
#include "TROOT.h" 
#include "TString.h" 
#include "TStyle.h"
#include "TSystem.h"
#include <TCanvas.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// Used namespace list
using std::cout, std::endl;
using std::pair;
using std::string;
using std::vector;

// Global variables
string config = "qsim_68";
string particle = "e-";
string rootfileDir = Form("~/moller/softwares/qsim-zone/rootfiles/%s/", config.c_str());
string geometry = "showerMaxDetector_v3-1-2";

// Detector and event parameters
const float xMin = -80.0, xMax = 80.0, xStep = 8.0;
const float yMin = -130.0, yMax = 130.0, yStep = 13.0;
const float thMin = 0.0, thMax = 20.0, thStep = 1.0;
const float phMin = -180.0, phMax = 180.0, phStep = 18.0;

int nFiles = 1; // Number of files to read for each energy
int color[] = { kBlack, kRed, kBlue, kGreen + 2, kMagenta, kCyan, kOrange };

// Function declaration
TChain* getChainedTree(float energy, string mode, int fileCount); // Reads the rootfile for the specified energy and retrieves the TTree object
pair<float, float> getMeanHitn(TChain* T, string branch, float minCut, float maxCut); // Returns the pair of hit.n mean and error values for minCut and maxCut of the branch
void processOneEnergy(float energy); // moving variable type (xy or th)
void writeResponseTable(float energy, string variable, std::vector<float> varValue, std::vector<float> hitn, std::vector<float> hitnError); // Write the response table for the given energy

// Main function
void plot_graph_varVsHit_electron_1(float energy = 1000)
{
    // gROOT->Reset();
    gStyle->SetOptStat("neMR");
    // gStyle->SetTitleYOffset(1.3);
    // gStyle->SetPadGridX(1);
    // gStyle->SetPadGridY(1);
    gStyle->SetOptFit();
    // TGaxis::SetMaxDigits(3);

    processOneEnergy(energy);
}

// Function definitions
// Process the data for one energy (in MeV) and moving variable type (xy or th),
// ph is not made constant in qsim
void processOneEnergy(float energy)
{
    // Define variables
    vector<float> xValues, meanHitnX, meanHitnXError;
    vector<float> yValues, meanHitnY, meanHitnYError;
    vector<float> thValues, meanHitnTh, meanHitnThError;
    vector<float> phValues, meanHitnPh, meanHitnPhError;

    // Define the mode
    string mode = "xy";

    // Make chains of trees if required
    TChain* chXY = getChainedTree(energy, mode, nFiles);

    // Open the fit parameters file and write parameters
    string fitFileName = Form("outputs/files/%s/fit_param_local.csv", config.c_str());
    std::ofstream fitFile;
    if (energy < 6 || !std::filesystem::exists(fitFileName.c_str())) { // Create new file if energy is less than 6
        // MeV (5MeV is the first energy)
        cout << "Creating fit parameter file..." << endl;
        fitFile.open(fitFileName.c_str());
        fitFile << "energy,xp0,xp1,yp0,yp1,yp2,thp0,thp1,thp2,php0,php1,php2"
            << endl;
    }
    fitFile.close();

    // Process 'xy' mode
    string evXCut = "ev.vx*1000"; // Convert to mm
    string evYCut = "ev.vy*1000";

    // Fill x values
    for (float ix = xMin; ix < xMax; ix += xStep) {
        std::pair<float, float> meanNerr = getMeanHitn(chXY, evXCut, ix, ix + xStep);
        xValues.push_back(ix);
        meanHitnX.push_back(meanNerr.first);
        meanHitnXError.push_back(meanNerr.second);
    }

    // Fill y values
    for (float iy = yMin; iy < yMax; iy += yStep) {
        std::pair<float, float> meanNerr = getMeanHitn(chXY, evYCut, iy, iy + yStep);
        yValues.push_back(iy);
        meanHitnY.push_back(meanNerr.first);
        meanHitnYError.push_back(meanNerr.second);
    }

    // Write the response table and plot graphs
    // writeResponseTable(energy, "X", xValues, meanHitnX, meanHitnXError);
    // writeResponseTable(energy, "Y", yValues, meanHitnY, meanHitnYError);

    TCanvas* c1 = new TCanvas(Form("c_%.0f_xy", energy), Form("c_%.0f_xy", energy), 1500, 300);
    c1->Divide(4, 1);

    // X plot
    c1->cd(1);
    gPad->SetGrid();
    TGraphErrors* gX = new TGraphErrors(xValues.size(), &xValues[0], &meanHitnX[0], nullptr,
        &meanHitnXError[0]);
    gX->SetTitle(Form("Mean PE vs x for %.0f MeV", energy));
    gX->GetXaxis()->SetTitle("ev.vx [mm]");
    gX->GetYaxis()->SetTitle("Mean PE");
    gX->SetMarkerStyle(20);
    gX->Draw("AP");

    TF1* fitX = new TF1("fitX", "pol1", -75, 80);
    gX->Fit(fitX, "R");
    fitX->SetLineColor(kRed);
    fitX->Draw("same");

    // Y plot
    c1->cd(2);
    gPad->SetGrid();
    TGraphErrors* gY = new TGraphErrors(yValues.size(), &yValues[0], &meanHitnY[0], nullptr,
        &meanHitnYError[0]);
    gY->SetTitle(Form("Mean PE vs y for %.0f MeV", energy));
    gY->GetXaxis()->SetTitle("ev.vy [mm]");
    gY->GetYaxis()->SetTitle("Mean PE");
    gY->SetMarkerStyle(20);
    gY->Draw("AP");

    TF1* fitY = new TF1("fitY", "pol2", -150, 150);
    gY->Fit(fitY, "R");
    fitY->SetLineColor(kRed);
    fitY->Draw("same");

    gSystem->mkdir(Form("outputs/plots/%s", config.c_str()), kTRUE);
    c1->SaveAs(Form("outputs/plots/%s/xyVsHitn_%s_%s_%04dMeV_1.pdf", config.c_str(), geometry.c_str(), particle.c_str(), static_cast<int>(energy)));

    /*
    // Process 'thph' (theta-phi) mode
    mode = "th";

    TChain* chTh = getChainedTree(energy, mode, nFiles);

    string evThCut = "TMath::ACos(ev.pz/ev.p)*180/TMath::Pi()"; // Convert to degree
    string evPhCut = "TMath::ATan2(ev.py,ev.px)*180/TMath::Pi()";

    // Fill th values
    for (float iTh = 0; iTh < 20; iTh += 1.0) {
        std::pair<float, float> meanNerr = getMeanHitn(chTh, evThCut, iTh, iTh + 1.0);
        thValues.push_back(iTh);
        meanHitnTh.push_back(meanNerr.first);
        meanHitnThError.push_back(meanNerr.second);
    }

    // Fill ph values
    for (float iPh = -180; iPh < 180; iPh += 18.0) {
        std::pair<float, float> meanNerr = getMeanHitn(chTh, evPhCut, iPh, iPh + 18.0);
        phValues.push_back(iPh);
        meanHitnPh.push_back(meanNerr.first);
        meanHitnPhError.push_back(meanNerr.second);
    }

    // Write the response table and plot graphs
    // writeResponseTable(energy, "th", thValues, meanHitnTh, meanHitnThError);
    // writeResponseTable(energy, "ph", phValues, meanHitnPh, meanHitnPhError);

    // TCanvas* c2 = new TCanvas(Form("c_%.0f_thPh", energy), Form("c_%.0f_thPh", energy), 800, 300);
    // c2->Divide(2, 1);

    // Theta plot
    c1->cd(3);
    gPad->SetGrid();
    TGraphErrors* gTh = new TGraphErrors(thValues.size(), &thValues[0], &meanHitnTh[0], nullptr, &meanHitnThError[0]);
    gTh->SetTitle(Form("Mean PE vs #theta for %.0f MeV", energy));
    gTh->GetXaxis()->SetTitle("ev.th [deg]");
    gTh->GetYaxis()->SetTitle("Mean PE");
    gTh->SetMarkerStyle(20);
    gTh->Draw("AP");

    // Fit the theta plot
    TF1* fitTh = new TF1("fitTh", "pol2", 0, 20);
    gTh->Fit(fitTh, "R");
    fitTh->SetLineColor(kRed);
    fitTh->Draw("same");

    // Phi plot
    c1->cd(4);
    gPad->SetGrid();
    TGraphErrors* gPh = new TGraphErrors(phValues.size(), &phValues[0], &meanHitnPh[0], nullptr, &meanHitnPhError[0]);
    gPh->SetTitle(Form("Mean PE vs #phi for %.0f MeV", energy));
    gPh->GetXaxis()->SetTitle("ev.ph [deg]");
    gPh->GetYaxis()->SetTitle("Mean PE");
    gPh->SetMarkerStyle(20);
    gPh->Draw("AP");

    // Fit the phi plot
    TF1* fitPh = new TF1("fitPh", "pol2", -180, 180);
    gPh->Fit(fitPh, "R");
    fitPh->SetLineColor(kRed);
    fitPh->Draw("same");

    // Open the fit parameters file and write parameters
    fitFile.open(fitFileName.c_str(), std::ios_base::app);
    fitFile << static_cast<int>(energy) << ",";
    fitFile << fitX->GetParameter(0) << "," << fitX->GetParameter(1) << ",";
    fitFile << fitY->GetParameter(0) << "," << fitY->GetParameter(1) << "," << fitY->GetParameter(2) << ",";
    fitFile << fitTh->GetParameter(0) << "," << fitTh->GetParameter(1) << "," << fitTh->GetParameter(2) << ",";
    fitFile << fitPh->GetParameter(0) << "," << fitPh->GetParameter(1) << "," << fitPh->GetParameter(2) << endl;

    fitFile.close();

    gSystem->mkdir(Form("outputs/plots/%s", config.c_str()), kTRUE);
    c1->SaveAs(Form("outputs/plots/%s/varVsHitn_%s_%s_%04dMeV_1.pdf", config.c_str(), geometry.c_str(), particle.c_str(), static_cast<int>(energy)));
}

    // Clean up
    delete chXY;
    // delete chTh;
}
// Reads the rootfile for the specified energy and retrieves the TTree object
TChain* getChainedTree(float energy, string mode, int fileCount)
{
    TChain* T = new TChain("T");

    // For given fileCount, check if the file exists, if yes, then add it to the
    // TChain
    for (int iFile = 0; iFile < fileCount; iFile++) {
        string rootfilePath = Form(
            "%sqsim_out_%s_%s_%.0fMeV_2k_%s_%d.root", rootfileDir.c_str(),
            geometry.c_str(), particle.c_str(), energy, mode.c_str(), 1001 + iFile);
        std::cout << "Reading file: "
                  << gSystem->ExpandPathName(rootfilePath.c_str()) << std::endl;

        // Check if the file exists
        if (gSystem->AccessPathName(gSystem->ExpandPathName(rootfilePath.c_str()),
                kFileExists)) {
            std::cout << "File does not exists..." << std::endl;
        } else {
            std::cout << "File exists, adding to TChain..." << std::endl;
            T->Add(rootfilePath.c_str());
        }
    }
    return T;
}

// Returns the pair of hit.n mean values for minCut and maxCut of the branch
std::pair<float, float> getMeanHitn(TChain* T, string evCut, float minCut,
                                    float maxCut)
{
    // Make cuts
    string cut = Form("%s>%f && %s<=%f", evCut.c_str(), minCut, evCut.c_str(), maxCut);
    T->Draw(Form("hit.n>>hitn"), Form("%s", cut.c_str()), "goff");
    TH1F* h = (TH1F*)gDirectory->FindObject("hitn");
    float mean = h->GetMean();
    float meanError = h->GetMeanError();
    delete h;
    return std::make_pair(mean, meanError);
}

// Write the response table for the given energy
void writeResponseTable(float energy, string variable, std::vector<float> value,
                        std::vector<float> valueError,
                        std::vector<float> hitn)
{
    gSystem->mkdir(Form("outputs/files/%s", config.c_str()), kTRUE);
    string filename = Form("outputs/files/%s/respose_%s_%s_%s_%.0fMeV.csv", config.c_str(),
                           variable.c_str(), geometry.c_str(), particle.c_str(), energy);
    std::ofstream file(filename.c_str());
    file << "Value, ValueError, Hit.n" << std::endl;
    for (int i = 0; i < value.size(); i++) {
        file << value[i] << ", " << valueError[i] << ", " << hitn[i] << std::endl;
    }
    file.close();
    std::cout << "Response table written to: " << filename << std::endl;
}
