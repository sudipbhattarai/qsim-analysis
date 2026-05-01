// File: plot_hits_vs_p.cxx
// Compile & run with: root -l -q plot_hits_vs_p.cxx'("input.root")'

#include "TCut.h"
#include "TVirtualPad.h"
#include <ROOT/RDataFrame.hxx>
#include <TCanvas.h>
#include <TH2D.h>
#include <TProfile.h>
#include <TPad.h>
#include <TStyle.h>
#include <TLatex.h>
#include <TSystem.h>
#include <string>


//----------------------------------------------------
// Helper functions
//----------------------------------------------------
auto makeHist2D(ROOT::RDF::RNode df,
                const std::string &name,
                const std::string &title,
                const std::string &xvar,
                const std::string &yvar,
                int nbinsX, double xlow, double xhigh,
                int nbinsY, double ylow, double yhigh) {
    return df.Histo2D({name.c_str(), title.c_str(),
        nbinsX, xlow, xhigh,
        nbinsY, ylow, yhigh},
                      xvar, yvar);
}

auto makeProfile(ROOT::RDF::RNode df,
                 const std::string &name,
                 const std::string &title,
                 const std::string &xvar,
                 const std::string &yvar,
                 int nbinsX, double xlow, double xhigh) {
    return df.Profile1D({name.c_str(), title.c_str(),
        nbinsX, xlow, xhigh},
                        xvar, yvar);
}

std::string expandPath(const std::string &path);

//----------------------------------------------------
// Global variables
//----------------------------------------------------
std::string rootFileDir = "~/moller/softwares/qsim-zone/rootfiles/qsim_71/";
std::string sourceDir = "~/moller/softwares/qsim-zone/";


//----------------------------------------------------
// Main function
//----------------------------------------------------
void plot_eVsHitn() {
    // Style
    gStyle->SetOptStat("emr");
    gStyle->SetOptFit(1);

    // File name
    const std::string filename = "qsim_out_halld_showerMaxDetector_v3-1-2_5k_1001.root";
    std::string rootFileDirExpanded = expandPath(rootFileDir);
    std::string rootFileGlob = rootFileDirExpanded + "*.root";

    // Exit if file not found
    // if (gSystem->AccessPathName(filePath.Data())) {
    //     std::cout << "File " << filePath << " not found." << std::endl;
    //     return;
    // }

    // Load tree
    // ROOT::RDataFrame df_raw("T", filePath.Data());
    ROOT::RDataFrame df_raw("T", rootFileGlob);
    auto df = df_raw.Filter("hit.n>1");
    // df.Display({"ev.p", "hit.n"}, 5)->Print();


    // Define derived column
    auto df_def = df.Define("hit_over_p", "hit.n / ev.p")
        .Define("ev_theta", "TMath::RadToDeg() * TMath::ACos(ev.pz / ev.p)")
        .Define("ev_phi", "TMath::RadToDeg() * TMath::ATan(ev.py / ev.px)");

    // Cuts
    std::string cut1 = "ev_theta < 10";
    std::string cut2 = "ev_theta < 10 && ev_theta > 5";
    std::string cut3 = "ev_theta < 10 && ev_theta > 5 && ev_phi > 85 && ev_phi < 95";
    std::string cut4 = "ev_theta < 10 && ev_theta > 5 && ev_phi > -95 && ev_phi < -85";
    std::string cut5 = "ev_theta < 10 && ev_theta > 5 && ev_phi > -5 && ev_phi < 5";

    std::string cut = cut4;
    auto df_cut = df_def.Filter(cut);
    // df_cut.Display({"ev.p", "hit.n", "ev_theta", "ev_phi"}, 20)->Print();

    // Histograms and profiles
    auto h1 = makeHist2D(df_cut, "h1", Form("Energy resposne: %s; p [GeV]; Num of PEs", cut.c_str()),
                         "ev.p", "hit.n", 100, 3.0, 6.0, 100, 10, 310);
    auto p1 = makeProfile(df_cut, "p1", "Profile of Energy response; Energy [GeV]; Num of PEs",
                          "ev.p", "hit.n", 100, 3.0, 6.0);

    auto h2 = makeHist2D(df_cut, "h2", "Energy normalized PEs; p [GeV]; PEs/E",
                         "ev.p", "hit_over_p", 100, 3.0, 6.0, 100, 10, 70);
    auto p2 = makeProfile(df_cut, "p2", "Profile of energy normalized PEs; Energy [GeV]; PEs/E",
                          "ev.p", "hit_over_p", 100, 3.0, 6.0);

    //------------------------------------------------
    // Canvas setup
    //------------------------------------------------
    TCanvas *c = new TCanvas("c", "Hit analysis", 1000, 600);
    c->Divide(2, 2);

    // 1: hit.n vs ev.p
    c->cd(1);
    h1->DrawClone("COLZ");

    // 2: Profile of hit.n vs ev.p
    c->cd(2);
    p1->SetLineColor(kBlack);
    p1->Fit("pol1", "");
    p1->DrawClone();

    // 3: hit.n/ev.p vs ev.p
    c->cd(3);
    h2->DrawClone("COLZ");

    // 4: Profile of hit.n/ev.p vs ev.p
    c->cd(4);
    p2->SetLineColor(kBlack);
    p2->SetAxisRange(10, 70, "Y");
    p2->Fit("pol1", "");
    p2->DrawClone();

    c->Update();

    // Save canvas
    // c->SaveAs(Form("%s/outputs/plots/qsim_71/eNormVsHitn_%s.pdf", expandPath(sourceDir).c_str(), cut.c_str()));
}

//------------------------------------------------
// Helper functions definitions
//------------------------------------------------
std::string expandPath(const std::string &path) {
    TString tpath(path);               // convert std::string → TString
    gSystem->ExpandPathName(tpath);    // expand ~ and $ENV
    return std::string(tpath.Data());  // back to std::string
}
