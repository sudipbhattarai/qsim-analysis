#include <iostream>
#include "TChain.h"
#include "TMultiDimFit.h"
#include "TTree.h"
#include "TSystem.h"
#include "TFile.h"
#include "TMath.h"

// Global variables
std::string config = "qsim_69";
std::string particle = "e-";
std::string rootfileDir =
    Form("~/moller/software/qsim-zone/rootfiles/%s/", config.c_str());
std::string geometry = "showerMaxDetector_v3-1-2";
std::string rootfile = Form("%s%s_%s.root", rootfileDir.c_str(), particle.c_str(),
                            geometry.c_str());
int nFiles = 5; // Number of files to read for each energy

// Function declaration
TChain *getChainedTree(int fileCount, std::string particle); // Reads the rootfile for the specified energy and retrieves the TTree object

void write_lookup_table_multiDimFit()
{
    // Step 1: Read the data
    TChain *tree = getChainedTree(nFiles, particle);

    // Variables to read from the tree
    Double_t vx, vy, px, py, pz, p;
    Int_t nPE;
    tree->SetBranchAddress("ev.p", &p);      // Energy
    tree->SetBranchAddress("ev.vx", &vx);   // X position
    tree->SetBranchAddress("ev.vy", &vy);   // Y position
    tree->SetBranchAddress("ev.px", &px);   // Momentum x
    tree->SetBranchAddress("ev.py", &py);   // Momentum y
    tree->SetBranchAddress("ev.pz", &pz);   // Momentum z
    tree->SetBranchAddress("hit.n", &nPE); // Number of photoelectrons

    // Step 2: Initialize TMultiDimFit
    const Int_t nVariables = 4; // Energy, x, y, theta
    TMultiDimFit *fit = new TMultiDimFit(nVariables, TMultiDimFit::kLegendre);
    // fit->SetMaxPowers(3);              // Allow cubic polynomials
    fit->SetMaxFunctions(1000);        // Allow up to 1000 terms
    fit->SetMaxTerms(500);             // Max terms in the fit
    // fit->SetMinimizeRMS(true);         // Minimize RMS of the residuals
    fit->SetMinRelativeError(0.01);    // Minimum relative error for a fit
    // fit->SetFormula("x0 + x1 + x2 + x3 + x0*x1 + x1*x2 + x3*x2"); // Custom formula (optional)

    // Step 3: Feed data to TMultiDimFit
    Long64_t nEntries = tree->GetEntries();
    for (Long64_t i = 0; i < nEntries; i++)
    {
        tree->GetEntry(i);

        // Prepare the input array for TMultiDimFit
        Double_t vars[nVariables] = {p * 1000, vx * 1000, vy * 1000, TMath::ACos(pz / p) * 180 / TMath::Pi()};
        Double_t target = static_cast<Double_t>(nPE);

        // Add the data point
        fit->AddRow(vars, target);
    }

    // Step 4: Perform the fit
    // fit->MakeFit();
    // fit->PrintResults(); // Print the fit results

    // Step 5: Save the model to a ROOT file
    TFile *outputFile = new TFile(Form("~/moller/analysis/qsim-analysis/outputs/files/%s/nPE_fit_model.root", config.c_str()), "RECREATE");
    fit->Write("nPE_fit_model");
    outputFile->Close();

    std::cout << "Fit model saved to ~/moller/analysis/qsim-analysis/outputs/files/" << config << "/nPE_fit_model.root" << std::endl;

    // Step 6: Query the fit for new values
    Double_t queryVars[nVariables] = {7500, 0, 0, 0}; // Energy, x, y, theta
    Double_t estimated_nPE = fit->Eval(queryVars);
    std::cout << "Estimated nPE: " << estimated_nPE << std::endl;
}

// Reads the rootfile for the specified energy and retrieves the TTree object
TChain *getChainedTree(int fileCount, std::string particle)
{
    TChain *T = new TChain("T");

    // For given fileCount, check if the file exists, if yes, then add it to the
    // TChain
    for (int iFile = 0; iFile < fileCount; iFile++)
    {
        std::string rootfilePath =
            Form("%sqsim_out_%s_%s_5k_%d.root", rootfileDir.c_str(),
                 geometry.c_str(), particle.c_str(), 1001 + iFile);
        std::cout << "Reading file: " << rootfilePath << std::endl;

        // Check if the file exists
        if (gSystem->AccessPathName(rootfilePath.c_str()))
        {
            std::cout << "File exists, adding to TChain..." << std::endl;
            T->Add(rootfilePath.c_str());
        }
        else
        {
            std::cout << "File does not exists..." << std::endl;
        }
    }
    return T;
}