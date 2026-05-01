// Date: 12/03/2024
// Author: Sudip Bhattarai
// Purpose: Write a shower-max detector response table for specific particle and
// different energies
//         The variables are ev.vx, ev.vy, ev.th and ev.ph
//         These plots are used to make lookup table for remoll simulation to
//         get shower-max detector response in terms of hit.n (# of PEs)

#include <iostream>
#include "THnSparse.h"
#include "TFile.h"
#include "TTree.h"
#include "TSystem.h"
#include "TChain.h"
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
int color[] = {
    kBlack,
    kRed,
    kBlue,
    kGreen + 2,
    kMagenta,
};

// Function declaration
TChain *getChainedTree(int fileCount, std::string particle);                 // Reads the rootfile for the specified energy and retrieves the TTree object
void create_THnSparse();                                                     // Create THnSparse
void query_THnSparse(double eInMeV, double xpos, double ypos, double theta); // Query THnSparse

// Main function
void write_lookup_table_nSparse()
{
    // Create THnSparse
    // create_THnSparse();
    query_THnSparse(1342, 0, 0, 3);
}

void create_THnSparse()
{
    // Step 1: Define the number of bins and their ranges
    const Int_t nDimensions = 4;                        // Energy, x, y, theta
    const Int_t nBins[nDimensions] = {100, 20, 20, 20}; // Number of bins for each variable
    const Double_t min[nDimensions] = {5, -80, -135, 0};
    const Double_t max[nDimensions] = {8500, 80, 135, 20};

    // Create the THnSparse
    THnSparseD *sparse = new THnSparseD("sm_PE_lookup", "Lookup table for shower-max PE response",
                                        nDimensions, nBins, min, max);

    // Read rootfiles from qsim
    TChain *tree = getChainedTree(nFiles, particle);

    // Set branch addresses
    Double_t vx, vy, px, py, pz, p;
    Int_t nPE;
    tree->SetBranchAddress("ev.p", &p);
    tree->SetBranchAddress("ev.vx", &vx);
    tree->SetBranchAddress("ev.vy", &vy);
    tree->SetBranchAddress("ev.px", &px);
    tree->SetBranchAddress("ev.py", &py);
    tree->SetBranchAddress("ev.pz", &pz);
    tree->SetBranchAddress("hit.n", &nPE);

    // Step 4: Fill the sparse histogram
    Long64_t nEntries = tree->GetEntries();
    for (Long64_t i = 0; i < nEntries; i++)
    {
        tree->GetEntry(i);

        // Create an array for sparse input
        Double_t values[nDimensions] = {p * 1000, vx * 1000, vy * 1000, TMath::ACos(pz / p) * 180 / TMath::Pi()};
        sparse->Fill(values, nPE);
    }

    // Save the sparse histogram to a ROOT file
    gSystem->Exec(Form("mkdir -p ~/moller/analysis/qsim-analysis/outputs/files/%s", config.c_str()));
    std::string outputFileName = Form("~/moller/analysis/qsim-analysis/outputs/files/%s/lookup_table_THnSparse.root", config.c_str());
    TFile *outputFile = new TFile(outputFileName.c_str(), "RECREATE");
    sparse->Write();
    outputFile->Close();

    std::cout << "Lookup table saved in " << outputFileName << std::endl;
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

void query_THnSparse(double eInMeV, double xpos, double ypos, double theta)
{
    // Open the file and retrieve the sparse histogram
    std::string lookupRootFile = Form("~/moller/analysis/qsim-analysis/outputs/files/%s/lookup_table_THnSparse_ifarm.root", config.c_str());
    // std::cout << "Opening lookup table file: " << lookupRootFile << std::endl;
    if (!gSystem->AccessPathName(lookupRootFile.c_str()))
    {
        std::cerr << "Error: Lookup table file not found!" << std::endl;
        return;
    }
    TFile *file = TFile::Open(lookupRootFile.c_str());
    THnSparseD *sparse = (THnSparseD *)file->Get("sm_PE_lookup");

    std::cout << "Bins: " << sparse->GetNbins() << std::endl;
    // Check and plot the sparse histogram
    // TH3D *h = sparse->Projection(0, 1, 2);
    // h->Draw("hist E");

    // Query for a specific set of variables
    Double_t queryValues[] = {eInMeV, xpos, ypos, theta};
    Int_t bin = sparse->GetBin(queryValues);   // Find the bin corresponding to the query values
    Double_t nPE = sparse->GetBinContent(bin); // Retrieve the nPE value

    std::cout << "Estimated nPE for energy " << eInMeV << " MeV, x = " << xpos << ", y = " << ypos << ", theta = " << theta << " is " << nPE << std::endl;
}
