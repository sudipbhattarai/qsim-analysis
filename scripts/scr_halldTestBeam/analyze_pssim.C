// This script plots the hit.n distribution from qsim

#include <cstdlib>
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include "TLegend.h"
#include "TROOT.h"
#include "TString.h"
#include "TStyle.h"
#include "TGaxis.h"
#include "TProfile.h"
#include "TCanvas.h"
#include "ROOT/RDataFrame.hxx"
#include "TVirtualPad.h"
#include "utils.hh"


using namespace std;

// -----------------------------------------------------------
// Function prototypes
// -----------------------------------------------------------
vector<double> get_hods_average_energy_vector(const string filename);
void plot_compare_energy_profile(string inRootFileName);
void plot_events_variables(string inRootFileName);
void plot_hitn_energyResponse(string inRootFileName);
void plot_hitn_posnResponse(string inRootFileName);
void plot_hitn_posnResponse_hodEnWeight(string inRootFileName);

// -----------------------------------------------------------
// Global variables
// -----------------------------------------------------------
string config = "qsim_76";
string inRootFileDir = "/Users/sudip/Documents/Academics/Research/moller/softwares/qsim-zone/rootfiles/" + config + "/";
string sourceDir = "/Users/sudip/moller/analysis/qsim-analysis/";
string ps_energy_file = "data/inputs/PS_energy.txt";

// -----------------------------------------------------------
// Main function
// -----------------------------------------------------------
void analyze_pssim(int xShift=0, int yShift=0) {
    string inRootFileName = Form("%sqsim_out_x%d_y%d.root", inRootFileDir.c_str(), xShift, yShift);
    // string inRootFileName = Form("/Users/sudip/moller/softwares/qsim-zone/qsim-moller/rootfiles/qsim_out_pshalld_x0_y0_test.root");

    // Check if the file exists
    if (!TFile::Open(inRootFileName.c_str(), "READ")) {
        std::cerr << "File " << inRootFileName << " does not exist. Exiting..." << std::endl;
        return;
    }
    cout << "Processing file: " << inRootFileName << endl;

    // Make a directory for the poutput plots if not exist
    string outputDir = Form("%sdata/outputs/plots/%s/", sourceDir.c_str(), config.c_str());
    system(Form("mkdir -p %s", outputDir.c_str()));

    plot_events_variables(inRootFileName);
    // plot_compare_energy_profile(inRootFileName);
    // plot_hitn_energyResponse(inRootFileName);
    // plot_hitn_posnResponse(inRootFileName);
    // plot_hitn_posnResponse_hodEnWeight(inRootFileName);

}

// -----------------------------------------------------------
// Function definitions
// ----------------------------------------------------------- 
/* @brief: Read the PS_energy.txt file and return the energy bins
 *          to use for histograms
 * @params: Path name of the energy bins file (PS_energy.txt)
 * @return: vector of energy nBinsX
 */
vector<double> get_hods_energy_bins(string filename) {
    ifstream infile(filename);
    vector<double> energy_bins;

    if (!infile.is_open()) {
        cerr << "Cannot open file: " << filename << endl;
        return energy_bins;
    }

    string line;
    int line_count = 0;

    // Skip first 4 lines
    while (line_count < 4 && getline(infile, line)) {
        line_count++;
    }

    double last_max = 0.0;
    bool first = true;

    // Read the energy ranges
    while (getline(infile, line)) {
        istringstream ss(line);
        double e_min, e_max;
        if (ss >> e_min >> e_max) {
            if (first) {
                energy_bins.push_back(e_min);  // Push only the first min
                first = false;
            }
            energy_bins.push_back(e_max);    // Always push max
        }
        line_count++;
    }

    infile.close();

    // Now make a custom bins 
    std::vector<double> custom_bins;
    for (int i = 0; i <= 105; ++i)
        custom_bins.push_back(energy_bins[i]);
    for (int i = 106; i <= 145; i += 2)
        custom_bins.push_back(energy_bins[i]);

    return custom_bins;
}

/* @brief: Reads the PS_energy.txt file and return the energy energy_averages
 *          to use for histograms weighting
 * @params: Path name of the energy bins file (PS_energy.txt)
 * @return: vector of energy_averages
 */
vector<double> get_hods_average_energy_vector(const string filename) {
    ifstream infile(filename);
    vector<double> energy_averages;

    if (!infile.is_open()) {
        cerr << "Cannot open file: " << filename << endl;
        return energy_averages;
    }

    string line;
    int line_count = 0;

    // Skip first 4 lines
    while (line_count < 4 && getline(infile, line)) {
        line_count++;
    }

    // Process each line
    while (getline(infile, line)) {
        istringstream ss(line);
        double val1, val2;
        if (ss >> val1 >> val2) {
            double avg = 0.5 * (val1 + val2);
            energy_averages.push_back(avg);
        }
    }

    infile.close();
    return energy_averages;
}

/* @brief: Plot ev.vy vs mean energy and compare with hodoscope energy (ps_energy.txt)
* @params: full path of the input rootfile
* @returns: void
*/
void plot_compare_energy_profile(string inRootFileName) {
    gStyle->SetOptStat("");
    gStyle->SetPadGridX(1);
    gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);

    // --- Check if file exists ---
    TFile *f = TFile::Open(inRootFileName.c_str(), "READ");
    if (!f || f->IsZombie()) {
        Error("plot_compare_energy_profile", "Cannot open file: %s", inRootFileName.c_str());
        return;
    }

    // --- Check if tree exists ---
    TTree *t = dynamic_cast<TTree*>(f->Get("T"));
    if (!t) {
        Error("plot_compare_energy_profile", "Tree 'T' not found in file: %s", inRootFileName.c_str());
        f->Close();
        return;
    }

    // Extract xy from filename
    string xy = extractXY(inRootFileName);

    // Hodoscope energy bins and averages
    string ps_energy_filepath = Form("%sdata/inputs/PS_energy.txt", sourceDir.c_str());
    vector<double> hods_avg_energy = get_hods_average_energy_vector(ps_energy_filepath);
    vector<double> hods_energy_bins = get_hods_energy_bins(ps_energy_filepath);

    // Create a vector of bin centers for plotting hodoscope energy
    vector<double> hods_vy_centers;
    const double min_vy = -0.125;
    const double max_vy = 0.240;
    const int num_vy_bins = 125;
    const double bin_width_vy = (max_vy - min_vy) / num_vy_bins;

    for (int i = 0; i < num_vy_bins; ++i) {
        hods_vy_centers.push_back(min_vy + (i + 0.5) * bin_width_vy);
    }
    std::reverse(hods_vy_centers.begin(), hods_vy_centers.end());

    // Use RDataFrame
    ROOT::RDataFrame df_raw(*t);

    // Filter for events with non-zero ev.p to avoid division by zero if it were used
    auto df = df_raw.Filter("ev.p > 0.01");

    // Create TProfile of ev.p vs ev.vy
    int nBinsHods = static_cast<int>(hods_avg_energy.size());
    // Use the actual min_vy and max_vy from the code logic
    auto prof_ev_p_vs_vy = df.Profile1D({"prof_ev_p_vs_vy", Form("Mean Energy vs Azimuthal Position: %s;Azimuthal Position [m];<Energy> [GeV]", xy.c_str()),
                                         nBinsHods, min_vy, max_vy}, "ev.vy", "ev.p");
    prof_ev_p_vs_vy->SetTitle(Form("Mean Energy vs Azimuthal Position (Simulation vs Hodoscope): %s;Azimuthal Position [m];<Energy> [GeV]", xy.c_str()));
    prof_ev_p_vs_vy->SetMarkerStyle(21);
    prof_ev_p_vs_vy->SetMarkerColor(kBlue);
    prof_ev_p_vs_vy->SetLineColor(kBlue);
    prof_ev_p_vs_vy->SetLineWidth(2);

    // Create a TGraph for hodoscope energies
    TGraph *gr_hods_energy = new TGraph(hods_vy_centers.size(), hods_vy_centers.data(), hods_avg_energy.data());
    gr_hods_energy->SetTitle(Form("Hodoscope Avg Energy: %s;Azimuthal Position [m];Avg Energy [GeV]", xy.c_str()));
    gr_hods_energy->SetMarkerStyle(20);
    gr_hods_energy->SetMarkerColor(kRed);
    gr_hods_energy->SetLineColor(kRed);
    gr_hods_energy->SetLineWidth(2);

    // Canvas for comparison
    TCanvas* c_compare = new TCanvas("c_compare", "Energy Profile Comparison", 1000, 700);
    c_compare->cd();

    // Draw
    prof_ev_p_vs_vy->GetYaxis()->SetRangeUser(0, 7.0);
    prof_ev_p_vs_vy->DrawClone();
    gr_hods_energy->DrawClone("LP SAME");

    // Add a legend
    TLegend *legend = new TLegend(0.7, 0.75, 0.9, 0.85);
    legend->AddEntry(prof_ev_p_vs_vy.GetPtr(), "Simulation Energy Profile", "lp");
    legend->AddEntry(gr_hods_energy, "Hodoscope Energy", "lp");
    legend->Draw();

    // Save
    string plotname = Form("%sdata/outputs/plots/%s/pssim-energy-profile-compare_%s.pdf", sourceDir.c_str(), config.c_str(), xy.c_str());
    c_compare->SaveAs(plotname.c_str());

}

/* @brief: Plot important event variables; theta, angle, position vs energy
* @params: full path of the input rootfile
* @returns: void
*/
void plot_events_variables(string inRootFileName) {
    gStyle->SetOptStat("eMR");
    gStyle->SetOptFit(1);
    gStyle->SetPadGridX(1);
    gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);

    // --- Check if file exists ---
    TFile *f = TFile::Open(inRootFileName.c_str(), "READ");
    if (!f || f->IsZombie()) {
        Error("plot_event_variables", "Cannot open file: %s", inRootFileName.c_str());
        return;
    }

    // --- Check if tree exists ---
    TTree *t = dynamic_cast<TTree*>(f->Get("T")); // <-- change "T" if tree name differs
    if (!t) {
        Error("plot_event_variables", "Tree 'T' not found in file: %s", inRootFileName.c_str());
        f->Close();
        return;
    }

    // Extract xy from filename
    string xy = extractXY(inRootFileName);

    ROOT::RDataFrame df_raw(*t);

    // Define ev_theta in degrees
    auto df = df_raw.Define("ev_theta", "TMath::ACos(ev.pz / ev.p) * 180.0 / 3.14")
                    .Filter("ev.pid==22");

        // Canvas with 4 pads
    TCanvas* c1 = new TCanvas("c1", "Event Variables", 1000, 700);
    c1->Divide(2, 2);

    // --- Pad 1: ev_theta (histogram) ---
    c1->cd(1);
    auto h_evtheta = df.Histo1D({"h_evtheta", Form("ev_theta: %s;ev_theta [deg];Counts", xy.c_str()), 
                                 100, -5, 10}, "ev_theta");
    h_evtheta->DrawClone();

    // --- Pad 2: ev.vy (histogram) ---
    c1->cd(2);
    auto h_evy = df.Histo1D({"h_evy", "ev.vy (azimuthal));ev.vy [m];Counts", 
                             100, -0.2, 0.3}, "ev.vy");
    h_evy->DrawClone();

    // --- Pad 3: ev.vy vs ev.p (2D) ---
    c1->cd(3);
    auto h2_px = df.Histo2D({"h2_px", "ev.vy (azimuthal) vs Energy;ev.vy [m];Energy [GeV]", 
                             1000, -0.2, 0.3, 100, 0, 7}, "ev.vy", "ev.p");
    h2_px->DrawClone("COLZ");

    // --- Pad 4: ev.vy vs ev_theta (2D) ---
    c1->cd(4);
    auto h2_theta = df.Histo2D({"h2_theta", "ev.vy (azimuthal) vs ev_theta;ev.vy [m];ev_theta [deg]", 
                                100, -0.2, 0.3, 100, 0, 5}, "ev.vy", "ev_theta");
    h2_theta->DrawClone("COLZ");


    string plotname = Form("%sdata/outputs/plots/%s/pssim-event-variables_%s.pdf", sourceDir.c_str(), config.c_str(), xy.c_str()); 
    // c1->SaveAs(plotname.c_str());
}

/* @brief: Plot hit.n vs energy of all events
* @params: full path of the input rootfile 
* @returns: void
*/
void plot_hitn_energyResponse(string inRootFileName) {
    gStyle->SetOptStat("e");
    gStyle->SetOptFit(1);
    gStyle->SetPadGridX(1);
    gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);


    // --- Check if file exists ---
    TFile *f = TFile::Open(inRootFileName.c_str(), "READ");
    if (!f || f->IsZombie()) {
        Error("plot_hitn_compareTestBeam", "Cannot open file: %s", inRootFileName.c_str());
        return;
    }

    // --- Check if tree exists ---
    TTree *t = dynamic_cast<TTree*>(f->Get("T")); // <-- change "T" if your tree has a different name
    if (!t) {
        Error("plot_hitn_compareTestBeam", "Tree 'T' not found in file: %s", inRootFileName.c_str());
        f->Close();
        return;
    }

    // Extract xy from filename
    string xy = extractXY(inRootFileName);

    // Use RDataFrame
    ROOT::RDataFrame df_raw(*t);

    // Define new column: hit.n / ev.p
    auto df = df_raw.Filter("hit.n > 0")
            .Filter("ev.p > 0.01")
            .Define("hit_over_evp", "hit.n / ev.p");


    // Canvas with 4 pads
    TCanvas* c2 = new TCanvas("c2", "Hitn vs Evp Comparisons", 1000, 600);
    c2->Divide(2, 2);

    // --- Pad 1: 2D Histogram hit.n vs ev.p ---
    c2->cd(1);
    auto h2 = df.Histo2D({"h2", "Number of PEs vs Energy;Energy [GeV];Number of PEs", 100, 0, 6, 100, 0, 300}, "ev.p", "hit.n");
    h2->DrawClone("COLZ");

    // --- Pad 2: Profile of Pad 1 (mean hit.n vs ev.p) ---
    c2->cd(2);
    auto prof1 = df.Profile1D({"prof1", "Profile: Number of PEs vs Energy;Energy [GeV];#LT Number of PEs #GT", 100, 0, 6}, "ev.p", "hit.n");
    prof1->Fit("pol1", "Q", "", 1, 5);
    prof1->DrawClone();


    // --- Pad 3: 2D Histogram hit.n/ev.p vs ev.p with profile overlay ---
    c2->cd(3);
    auto h2_ratio = df.Histo2D({"h2_ratio", "hit.n/ev.p vs Energy;Energy [GeV];hit.n/ev.p", 100, 0, 6, 60, 10, 70}, "ev.p", "hit_over_evp");
    h2_ratio->DrawClone("COLZ");

    // --- Pad 4: Profile hit.n/ev.p vs ev.p ---
    c2->cd(4);
    auto prof2 = df.Profile1D({"prof2", "Profile: hit.n/ev.p vs Energy;Energy [GeV];#LT hit.n/ev.p #GT", 100, 0, 6}, "ev.p", "hit_over_evp");
    prof2->SetAxisRange(10, 70, "Y");
    prof2->Fit("pol1", "Q", "", 1, 5);
    prof2->DrawClone();

    // Save
    string plotname = Form("%sdata/outputs/plots/%s/pssim-hitn-energyResponse_%s.pdf", sourceDir.c_str(), config.c_str(), xy.c_str()); 
    c2->SaveAs(plotname.c_str());
}


/* @brief: Plot hit.n vs position with energy weighting, the energy value is obtained
*           from the ev.p branch 
* @params: string inRootFileName - pull path to root file
* @returns: void 
*/
void plot_hitn_posnResponse(string inRootFileName) {
    gStyle->SetOptStat("e");
    gStyle->SetOptFit(1);
    gStyle->SetPadGridX(1);
    gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);


    // --- Check if file exists ---
    TFile *f = TFile::Open(inRootFileName.c_str(), "READ");
    if (!f || f->IsZombie()) {
        Error("plot_hitn_compareTestBeam", "Cannot open file: %s", inRootFileName.c_str());
        return;
    }

    // --- Check if tree exists ---
    TTree *t = dynamic_cast<TTree*>(f->Get("T")); // <-- change "T" if your tree has a different name
    if (!t) {
        Error("plot_hitn_compareTestBeam", "Tree 'T' not found in file: %s", inRootFileName.c_str());
        f->Close();
        return;
    }
    
    // Extract xy from filename
    string xy = extractXY(inRootFileName);

    // Use RDataFrame
    ROOT::RDataFrame df_raw(*t);

    // Define new column: hit.n / ev.vy
    auto df = df_raw.Filter("hit.n > 0")
            .Filter("ev.p > 0.01")
            .Define("hit_over_evp", "hit.n / ev.p");


    // Canvas with 4 pads
    TCanvas* c3 = new TCanvas("c3", "Hitn vs position Comparisons", 1000, 600);
    c3->Divide(2, 2);

    // --- Pad 1: 2D Histogram hit.n vs ev.vy ---
    c3->cd(1);
    auto h2 = df.Histo2D({"h2", "Number of PEs vs Azimuthal position;Azimuthal position [m];Number of PEs", 100, -0.2, 0.2, 100, 0, 300}, "ev.vy", "hit.n");
    h2->DrawClone("COLZ");

    // --- Pad 2: Profile of Pad 1 (mean hit.n vs ev.vy) ---
    c3->cd(2);
    auto prof1 = df.Profile1D({"prof1", "Profile: Number of PEs vs Azimuthal position;Azimuthal position [m];#LT Number of PEs #GT", 100, -0.2, 0.2}, "ev.vy", "hit.n");
    prof1->Fit("pol1", "Q", "", -0.1, 0.1);
    prof1->DrawClone();


    // --- Pad 3: 2D Histogram hit.n/ev.vy vs ev.vy with profile overlay ---
    c3->cd(3);
    auto h2_ratio = df.Histo2D({"h2_eNorm", "Energy normalixed nPEs vs Azimuthal position;ev.vy [m];hit.n/ev.p", 100, -0.2, 0.2, 60, 10, 70}, "ev.vy", "hit_over_evp");
    h2_ratio->DrawClone("COLZ");

    // --- Pad 4: Profile hit.n/ev.vy vs ev.vy ---
    c3->cd(4);
    auto prof2 = df.Profile1D({"prof2", "Profile: Energy normalixed nPEs vs Azimuthal position;ev.vy [m];hit.n/ev.p", 100, -0.2, 0.2}, "ev.vy", "hit_over_evp");
    prof2->SetAxisRange(10, 70, "Y");
    prof2->Fit("pol1", "Q", "", -0.1, 0.1);
    prof2->DrawClone();

    // Save
    string plotname = Form("%sdata/outputs/plots/%s/pssim-hitn-posnResponse_%s.pdf", sourceDir.c_str(), config.c_str(), xy.c_str()); 
    c3->SaveAs(plotname.c_str());
}

/* @brief: Plot hit.n vs position with energy weighting, the energy value is obtained
*         from the PS_energy.txt file
* @params: full path of the input rootfile
* @returns: void
*/
void plot_hitn_posnResponse_hodEnWeight(string inRootFileName){
    gStyle->SetOptStat("e");
    gStyle->SetOptFit(1);
    gStyle->SetPadGridX(1);
    gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);


    // --- Check if file exists ---
    TFile *f = TFile::Open(inRootFileName.c_str(), "READ");
    if (!f || f->IsZombie()) {
        Error("plot_hitn_compareTestBeam", "Cannot open file: %s", inRootFileName.c_str());
        return;
    }

    // --- Check if tree exists ---
    TTree *t = dynamic_cast<TTree*>(f->Get("T")); // <-- change "T" if your tree has a different name
    if (!t) {
        Error("plot_hitn_compareTestBeam", "Tree 'T' not found in file: %s", inRootFileName.c_str());
        f->Close();
        return;
    }
    
    // Extract xy from filename
    string xy = extractXY(inRootFileName);

    // Hodoscope energy bins
    string ps_energy_filepath = Form("%sdata/inputs/ps_energy.txt", sourceDir.c_str());
    vector<double> hods_energy = get_hods_average_energy_vector(ps_energy_filepath);
    
    // Use RDataFrame
    ROOT::RDataFrame df_raw(*t);

    // Define new column: hit.n / ev.vy
    auto df = df_raw.Filter("hit.n > 5")
        .Filter("ev.p > 2.0")
        .Define("hit_over_evp", "hit.n / ev.p")
        .Define("hit_over_hodE", [hods_energy](int hit_n, double ev_vy, double ev_p) {
            // If hods_energy is empty, or ev_p is zero, return 0 to avoid division by zero.
            // This acts as a fallback or a default value for invalid cases.
            if (hods_energy.empty() || ev_p <= 0.0) {
                return 0.0;
            }

            const double min_vy = -0.125;
            const double max_vy = 0.240;
            const int num_vy_bins = 125;
            const double bin_width_vy = (max_vy - min_vy) / num_vy_bins;

            int bin_index = static_cast<int>(floor((ev_vy - min_vy) / bin_width_vy));

            // Clamp bin_index to be within the valid range for hods_energy
            // If bin_index is out of bounds, clamp it to the nearest valid index.
            if (bin_index < 0) {
                bin_index = 0;
            } else if (bin_index >= hods_energy.size()) {
                bin_index = hods_energy.size() - 1;
            }

            // Get the corresponding hodoscope energy
            double hod_energy_val = hods_energy[hods_energy.size() - 1 - bin_index];

            // If the hodoscope energy is zero, use ev.p for normalization as a fallback.
            if (hod_energy_val == 0.0) {
                return hit_n / ev_p;
            }

            // Otherwise, use the hodoscope energy for normalization.
            return hit_n / hod_energy_val;
        }, {"hit.n", "ev.vy", "ev.p"});

    // Histogram bin information
    int nBinsHods = static_cast<int>(hods_energy.size());
    double minHods = -0.125;
    double maxHods = 0.240;
    double binWidthHods = (maxHods - minHods) / nBinsHods;
    int nBinsHitn = 100;
    double minHitn = 0;
    double maxHitn = 300;
    double binWidthHitn = (maxHitn - minHitn) / nBinsHitn;

    // Canvas with 4 pads
    TCanvas* c3 = new TCanvas("c3", "Hitn vs position Comparisons", 1000, 600);
    c3->Divide(2, 2);

    // --- Pad 1: 2D Histogram hit.n vs ev.vy ---
    c3->cd(1);
    auto h2 = df.Histo2D({"h2", "Number of PEs vs Azimuthal position;Azimuthal position [m];Number of PEs", nBinsHods, minHods, maxHods, nBinsHitn, minHitn, maxHitn}, "ev.vy", "hit.n");
    h2->DrawClone("COLZ");

    // --- Pad 2: Profile of Pad 1 (mean hit.n vs ev.vy) ---
    c3->cd(2);
    auto prof1 = df.Profile1D({"prof1", "Profile: Number of PEs vs Azimuthal position;Azimuthal position [m];#LT Number of PEs #GT", nBinsHods, minHods, maxHods}, "ev.vy", "hit.n");
    prof1->Fit("pol1", "Q", "", -0.1, 0.1);
    prof1->DrawClone();


    // --- Pad 3: 2D Histogram hit.n/ev.vy vs ev.vy with profile overlay ---
    c3->cd(3);
    auto h2_ratio = df.Histo2D({"h2_eNorm", "Energy normalixed nPEs vs Azimuthal position;ev.vy [m];hit.n/ev", nBinsHods, minHods, maxHods, 60, 10, 70}, "ev.vy", "hit_over_hodE");
    h2_ratio->DrawClone("COLZ");

    // --- Pad 4: Profile hit.n/ev.vy vs ev.vy ---
    c3->cd(4);
    auto prof2 = df.Profile1D({"prof2", "Profile: Energy normalixed nPEs vs Azimuthal position;ev.vy [m];hit.n/ev.p", nBinsHods, minHods, maxHods}, "ev.vy", "hit_over_hodE");
    prof2->SetAxisRange(10, 70, "Y");
    prof2->Fit("pol1", "Q", "", -0.1, 0.1);
    prof2->DrawClone();

    // Save
    string plotname = Form("%sdata/outputs/plots/%s/pssim-hitn-posnResponse_hodEnWeight_%s.pdf", sourceDir.c_str(), config.c_str(), xy.c_str()); 
    // c3->SaveAs(plotname.c_str());
 
}
