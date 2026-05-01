/* Script: convert_PSsim_hits_to_qsimEvents_2.C
 * Description: This macro takes the roottfile form the PSsim output and
 *      converts to the format used by qsim to run in remoll mode (secondary) simulation.
 *      The output file will have postion and momentum information of the events to be generated in qsim.
 *
 * Note: This script generates the output for Sakib's updated tree sctructure from 09/15/2025 email
 */

#include "RtypesCore.h"
#include "TFile.h"
#include "TTree.h"
#include "TSystem.h"
#include <iostream>
#include <string>
#include <cmath>

using namespace std;

// Struct for event information
struct EventInfo {
    Float_t x, y, z;
    Float_t px, py, pz;
    Float_t p;
    Float_t energy;
    Int_t pid;
};

// Function prototype
void make_event_generator_roofile(const Float_t xShift, const Float_t yShift);
EventInfo transform(EventInfo events, double angle);

// Main function:
void convert_PSsim_hits_to_qsimEvents_3() {
    for (int ix = -8; ix <= 8; ix+=4) {
        for (int iy = -18; iy <= 18; iy+=6) {
            std::cout << "ix = " << ix << "cm, iy = " << iy <<  "cm" << std::endl << std::endl;
            if (ix == 0 && iy == 0) make_event_generator_roofile(ix, iy);
        }
    }
}

// Agrs: xShift, yShift are the x and y shifts in cm to be applied to the event position
//      to mimic the movement of the detector in test beam
void make_event_generator_roofile(const Float_t xShift = 0, const Float_t yShift = 0) {
    // Path variables
    std::string source_dir           = "/Users/sudip/moller/analysis/qsim-analysis/";
    std::string outputFileRaw        = source_dir + Form("outputs/files/qsim_event/halld_events_out_x%.0f_y%.0f_test.root", xShift*10, yShift*10);
    std::string inputFileRaw         = "~/moller/softwares/pssim-zone/rootfiles/hallD_psc_with_shield_and_slits_0.root";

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

    Float_t out_x, out_y, out_z, out_px, out_py, out_pz, out_p, out_energy, out_rate;
    Int_t out_pid;

    t->Branch("x", &out_x, "x/F");
    t->Branch("y", &out_y, "y/F");
    t->Branch("z", &out_z, "z/F");
    t->Branch("px", &out_px, "px/F");
    t->Branch("py", &out_py, "py/F");
    t->Branch("pz", &out_pz, "pz/F");
    t->Branch("p", &out_p, "p/F");
    t->Branch("energy", &out_energy, "energy/F");
    t->Branch("pid", &out_pid, "pid/I");
    t->Branch("rate", &out_rate, "rate/F");


    // --- Loop over entries ---
    Long64_t nentries = hits->GetEntries();
    Long64_t nfilled = 0;

    for (Long64_t i=0; i<nentries; i++) {
        hits->GetEntry(i);

        // Select only if momentum > 5 MeV
        if (P > 5.0) {
            EventInfo event = { (Float_t)x, (Float_t)y, (Float_t)z, (Float_t)Px, (Float_t)Py, (Float_t)Pz, (Float_t)P, (Float_t)energy, (Int_t)PID };
            event = transform(event, -7.0);
            out_x      = (event.x + xShift) * 10.0;
            out_y      = (event.y * -1.0 + yShift) * 10.0;
            out_z      = event.z * 10.0;
            out_px     = event.px;
            out_py     = event.py * -1.0;
            out_pz     = event.pz;
            out_p      = event.p;
            out_energy = event.energy;
            out_pid    = event.pid;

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

EventInfo transform(EventInfo events, double angle) {
    double rad = angle * M_PI / 180.0; // Convert angle from degrees to radians
    double cos_theta = cos(rad);
    double sin_theta = sin(rad);

    double new_y = events.y * cos_theta - events.z * sin_theta;
    double new_z = events.y * sin_theta + events.z * cos_theta;
    events.y = new_y;
    events.z = new_z;

    double new_py = events.py * cos_theta - events.pz * sin_theta;
    double new_pz = events.py * sin_theta + events.pz * cos_theta;
    events.py = new_py;
    events.pz = new_pz;

    return events;
}
