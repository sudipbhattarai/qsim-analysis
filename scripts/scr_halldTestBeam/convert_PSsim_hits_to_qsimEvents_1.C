/* Script: convert_PSsim_hits_to_qsimEvents_1.C
 * Description: This macro takes the roottfile form the PSsim output and
 *      converts to the format used by qsim to run in remoll mode (secondary) simulation.
 *      The output file will have postion and momentum information of the events to be generated in qsim.
 *      This file generates the output for Sakib's old tree structure
 * */

#include "RtypesCore.h"
#include "TFile.h"
#include "TTree.h"
#include "TSystem.h"
#include <iostream>
#include <string>

// Helper struct for one particle type
struct ParticleBranches {
    Double_t x, y, z;
    Double_t px, py, pz;
    Double_t p, energy;
    Double_t rate;
};

// --- Global file names (with ~ expansion) ---
int evPosX                         = 0;
std::string source_dir           = "/Users/sudip/moller/analysis/beamtest-halld/";
std::string outputFileRaw        = source_dir + Form("data/outfiles/halld_events_out_x%d.root", evPosX);
std::string inputFileRaw         = "~/moller/softwares/pssim-zone/rootfiles/hallD_psc_with_shield_0.root";

// Expand ~ and relative paths
std::string inputFile            = gSystem->ExpandPathName(inputFileRaw.c_str());
std::string outputFile           = gSystem->ExpandPathName(outputFileRaw.c_str());

void convert_PSsim_hits_to_qsim() {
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

    // Define one set of branches for each particle
    ParticleBranches electron, positron, gamma;

    // --- Electron ---
    hits->SetBranchAddress("x_electron_cm",    &electron.x);
    hits->SetBranchAddress("y_electron_cm",    &electron.y);
    hits->SetBranchAddress("z_electron_cm",    &electron.z);
    hits->SetBranchAddress("Px_electron_MeV",  &electron.px);
    hits->SetBranchAddress("Py_electron_MeV",  &electron.py);
    hits->SetBranchAddress("Pz_electron_MeV",  &electron.pz);
    hits->SetBranchAddress("P_total_electron_MeV", &electron.p);
    hits->SetBranchAddress("Energy_electron_MeV",  &electron.energy);

    // --- Positron ---
    hits->SetBranchAddress("x_positron_cm",    &positron.x);
    hits->SetBranchAddress("y_positron_cm",    &positron.y);
    hits->SetBranchAddress("z_positron_cm",    &positron.z);
    hits->SetBranchAddress("Px_positron_MeV",  &positron.px);
    hits->SetBranchAddress("Py_positron_MeV",  &positron.py);
    hits->SetBranchAddress("Pz_positron_MeV",  &positron.pz);
    hits->SetBranchAddress("P_total_positron_MeV", &positron.p);
    hits->SetBranchAddress("Energy_positron_MeV",  &positron.energy);

    // --- Gamma ---
    hits->SetBranchAddress("x_gamma_cm",    &gamma.x);
    hits->SetBranchAddress("y_gamma_cm",    &gamma.y);
    hits->SetBranchAddress("z_gamma_cm",    &gamma.z);
    hits->SetBranchAddress("Px_gamma_MeV",  &gamma.px);
    hits->SetBranchAddress("Py_gamma_MeV",  &gamma.py);
    hits->SetBranchAddress("Pz_gamma_MeV",  &gamma.pz);
    hits->SetBranchAddress("P_total_gamma_MeV", &gamma.p);
    hits->SetBranchAddress("Energy_gamma_MeV",  &gamma.energy);

    // Output file and new tree
    TFile *fout = new TFile(outputFile.c_str(), "RECREATE");
    TTree *t = new TTree("T", "qsim tree");

    // Output branches (floats for kinematics, int for pid)
    Float_t x, y, px, py, pz, p, energy;
    Int_t pid;
    Double_t rate;

    t->Branch("x", &x, "x/F");
    t->Branch("y", &y, "y/F");
    t->Branch("px", &px, "px/F");
    t->Branch("py", &py, "py/F");
    t->Branch("pz", &pz, "pz/F");
    t->Branch("p", &p, "p/F");
    t->Branch("energy", &energy, "energy/F");
    t->Branch("pid", &pid, "pid/I");
    t->Branch("rate", &rate, "rate/D");

    // Loop over events
    Long64_t nentries = hits->GetEntries();
    Long64_t nfilled = 0;

    for (Long64_t i=0; i<nentries; i++) {
        hits->GetEntry(i);

        const ParticleBranches *chosen = nullptr;
        int chosen_pid = 0;

        // Select the one with data and assign PDG pid
        if (electron.p > 0.) { chosen = &electron; chosen_pid = 11; }
        else if (positron.p > 0.) { chosen = &positron; chosen_pid = -11; }
        else if (gamma.p > 0.) { chosen = &gamma; chosen_pid = 22; }

        // Apply momentum cut and fill
        if (chosen && chosen->p > 5.0) {
            x      = (Float_t)chosen->x*10.0;
            y      = (Float_t)chosen->y*10.0+1575.0 + evPosX;
            px     = (Float_t)chosen->px;
            py     = (Float_t)chosen->py;
            pz     = (Float_t)chosen->pz;
            p      = (Float_t)chosen->p;
            energy = (Float_t)chosen->energy;
            pid    = chosen_pid;

            t->Fill();
            nfilled++;
        }
    }

    // Write output
    fout->cd();
    t->Write();
    fout->Close();
    fin->Close();

    std::cout << "Successfully converted " << nentries 
              << " entries, filled " << nfilled 
              << " with p>5 MeV into unified tree in " 
              << outputFile << std::endl;
}
