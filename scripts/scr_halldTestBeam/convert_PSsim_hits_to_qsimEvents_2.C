/* Script: convert_PSsim_hits_to_qsimEvents_2.C
 * Description: This macro takes the roottfile form the PSsim output and
 *      converts to the format used by qsim to run in remoll mode (secondary) simulation.
 *      The output file will have postion and momentum information of the events to be generated in qsim.
 *
 * Note: This script generates the output for Sakib's updated tree sctructure from 09/15/2025 email
 */

#include "RtypesCore.h"
#include "TFile.h"
#include "TMath.h"
#include "TTree.h"
#include "TSystem.h"
#include <iostream>
#include <string>

using namespace std;

// Function prototype
void make_event_generator_roofile(const Float_t xShift, const Float_t yShift);

// Main function:
void convert_PSsim_hits_to_qsimEvents_2() {
    for (int ix = -8; ix <= 8; ix+=4) {
        for (int iy = -18; iy <= 18; iy+=6) {
            std::cout << "ix = " << ix << "cm, iy = " << iy <<  "cm" << std::endl << std::endl;
            make_event_generator_roofile(ix, iy);
        }
    }
}

// Agrs: xShift, yShift are the x and y shifts in cm to be applied to the event position
//      to mimic the movement of the detector in test beam
void make_event_generator_roofile(const Float_t xShift = 0, const Float_t yShift = 0) {
    // Path variables
    std::string source_dir           = "/Users/sudip/moller/analysis/qsim-analysis/";
    std::string outputFileRaw        = source_dir + Form("outputs/files/qsim_event/v02/halld_events_out_x%.0f_y%.0f.root", xShift*10, yShift*10);
    std::string inputFileRaw         = "~/moller/softwares/pssim-zone/rootfiles/hallD_psc_with_shield_and_slits_1.root";

    // Expand ~ and relative paths
    std::string inputFile            = gSystem->ExpandPathName(inputFileRaw.c_str());
    std::string outputFile           = gSystem->ExpandPathName(outputFileRaw.c_str());

    // Open input file
    TFile *fin = TFile::Open(inputFile.c_str(), "READ");
    if (!fin || fin->IsZombie()) {
        std::cerr << "Error opening input file: " << inputFile << std::endl;
        return;
    }

    TTree *hits = (TTree*)fin->Get("Hits");
    if (!hits) {
        std::cerr << "Tree 'Hits' not found in input file" << std::endl;
        return;
    }

    std::cout << "Opened input:  " << inputFile << std::endl;
    std::cout << "Will write to: " << outputFile << std::endl;

    // --- Declare input variables ---
    Double_t x, y, z;
    Double_t Px, Py, Pz, P, energy;
    Double_t angle;
    Double_t PID;

    // --- Set branch addresses ---
    hits->SetBranchAddress("x", &x);
    hits->SetBranchAddress("y", &y);
    hits->SetBranchAddress("z", &z);
    hits->SetBranchAddress("Px", &Px);
    hits->SetBranchAddress("Py", &Py);
    hits->SetBranchAddress("Pz", &Pz);
    hits->SetBranchAddress("P", &P);
    hits->SetBranchAddress("energy", &energy);
    hits->SetBranchAddress("angle", &angle);
    hits->SetBranchAddress("PID", &PID);

    // --- Output file and tree ---
    TFile *fout = new TFile(outputFile.c_str(), "RECREATE");
    TTree *t = new TTree("T", "qsim tree");

    Float_t out_x, out_y, out_px, out_py, out_pz, out_p, out_energy, out_rate;
    Int_t out_pid;

    t->Branch("x", &out_x, "x/F");
    t->Branch("y", &out_y, "y/F");
    t->Branch("px", &out_px, "px/F");
    t->Branch("py", &out_py, "py/F");
    t->Branch("pz", &out_pz, "pz/F");
    t->Branch("p", &out_p, "p/F");
    t->Branch("energy", &out_energy, "energy/F");
    t->Branch("pid", &out_pid, "pid/I");
    t->Branch("rate", &out_rate, "rate/F");

    // Check how casting from Double_t to Float_t affects the outputs
    /* Long64_t nentries = hits->GetEntries();
    for (Long64_t i=0; i<nentries; i++) {
        hits->GetEntry(i);

        // Select only if momentum > 5 MeV
        if (P > 0.0) {
            // Calculate angle theta with and without casting
            Double_t theta = TMath::ACos(Pz / P) * 180 / TMath::Pi();
            Double_t theta_cast = TMath::ACos((Float_t)Pz / (Float_t)P) * 180 / TMath::Pi();
            std::cout << "Angle: " << 180 - angle << " degrees" << std::endl;
            std::cout << "theta: " << theta;
            std::cout << " theta_cast: " << theta_cast << std::endl << std::endl;
        }
    } */


    // --- Loop over entries ---
    Long64_t nentries = hits->GetEntries();
    Long64_t nfilled = 0;

    for (Long64_t i=0; i<nentries; i++) {
        hits->GetEntry(i);

        // Select only if momentum > 5 MeV
        if (P > 5.0) {
            out_x      = ((Float_t)x * -1.0 + xShift) * 10.0;
            out_y      = ((Float_t)y * -1.0 + yShift) * 10.0;
            out_px     = (Float_t)Px * -1.0;
            out_py     = (Float_t)Py * -1.0;
            out_pz     = (Float_t)Pz;
            out_p      = (Float_t)P;
            out_energy = (Float_t)energy;
            out_pid    = static_cast<Int_t>(PID);

            t->Fill();
            nfilled++;
        }
    }

    // --- Write output ---
    fout->cd();
    t->Write();
    fout->Close();
    fin->Close();

    std::cout << "Converted " << nentries
              << " entries, kept " << nfilled
              << " with p > 5 MeV into " << outputFile << std::endl;
}



