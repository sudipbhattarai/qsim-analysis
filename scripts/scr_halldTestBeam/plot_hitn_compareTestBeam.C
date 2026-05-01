// This script plots the hit.n distribution from qsim

#include <cstddef>
#include <string>
#include <iostream>
#include <vector>
#include "RtypesCore.h"
#include "TROOT.h"
#include "TString.h"
#include "TStyle.h"
#include "TGaxis.h"
#include "TH1.h"
#include "TF1.h"
#include "TCanvas.h"
#include "TPaveStats.h"
#include "TSystem.h"
#include "TLatex.h"
#include "TChain.h"
#include "TFile.h"
#include "TSystem.h"

using namespace std;

void plot_hitn_compareTestBeam(){
    //gROOT->Reset();
    gStyle->SetOptStat("neMR");
    //gStyle->SetTitleYOffset(1.3);
    //gStyle->SetPadGridX(1);
    //gStyle->SetPadGridY(1);
    TGaxis::SetMaxDigits(3);
    
    string sourceDir = "~/moller/analysis/qsim-analysis/";
    string config = "qsim_70";
    string particle = "positron";
    float beamEnergy[] = {3.0, 4.5, 6.0};
    string geometry = "showerMaxDetector_v3-1-2";
    int color[] = {kBlack, kRed, kGreen+2,kBlue, kMagenta};

    int hist_xmin = 0;
    // int hist_xmax = geomXmax[geometry];
    int hist_xmax = 450;
    int nbins = 450; 
    const int nFiles = 3;
    int pePerEvent = (hist_xmax-hist_xmin)/nbins;

    string inFileDir = Form("~/moller/softwares/qsim-zone/rootfiles/%s/",config.c_str());
    string inRootFileName[nFiles] = {Form("qsim_out_3.0GeV_%s_10k_1001.root", geometry.c_str()),
                              Form("qsim_out_4.5GeV_%s_10k_1001.root", geometry.c_str()),
                              Form("qsim_out_6.0GeV_%s_10k_1001.root", geometry.c_str())};
    string inRootFile[nFiles];
    

    TH1F* h_hitn[nFiles];
    TH1F* h_hitn_lp425[nFiles];
    TH1F* h_hitn_lp450[nFiles];
    TF1* fit[nFiles];
    TPaveStats* stat[nFiles];
    // TCanvas* c1 = new TCanvas("c1", "Hitn distribution", 800, 600);

    for (int i=0; i<nFiles; i++){
        inRootFile[i] = inFileDir + inRootFileName[i];
        const char *inRootFileChar = gSystem->ExpandPathName(inRootFile[i].c_str());
        cout << "Reading file: " << inRootFileChar << endl;
        // Check if the file exists
        if (gSystem->AccessPathName(inRootFileChar)) {
            cout << "File " << inRootFile[i] << " does not exist." << endl;
            continue;
        }
        TFile *f = new TFile(inRootFile[i].c_str());
        TTree *T = (TTree*)f->Get("T");


        Int_t hitn;
        Double_t hitE[1000];
        T->SetBranchAddress("hit.n", &hitn);
        T->SetBranchAddress("hit.e", hitE);
        int nEvents = T->GetEntries();

        h_hitn[i] = new TH1F(Form("%.1fGeV",beamEnergy[i]), Form("PE hits distribution of %s with %s beam;PEs; Events/%dPEs", geometry.c_str(), particle.c_str(), pePerEvent),
                nbins, hist_xmin, hist_xmax);
        h_hitn_lp425[i] = new TH1F(Form("%.1fGeV_lp425",beamEnergy[i]), Form("PE hits distribution (with lp425) of %s with %s beam;PEs; Events/%dPEs", geometry.c_str(), particle.c_str(), pePerEvent),
                nbins, hist_xmin, hist_xmax);
        h_hitn_lp450[i] = new TH1F(Form("%.1fGeV_lp450",beamEnergy[i]), Form("PE hits distribution (with lp450) of %s with %s beam;PEs; Events/%dPEs", geometry.c_str(), particle.c_str(), pePerEvent),
                nbins, hist_xmin, hist_xmax);
        
        // Loop over the events
        for (int iEvent=0; iEvent<nEvents; iEvent++){
            T->GetEntry(iEvent);
            h_hitn[i]->Fill(hitn);

            int hitCount_lp425 = 0; 
            int hitCount_lp450 = 0;

            for (int iHit=0; iHit<hitn; iHit++){
                if (1240.0/(hitE[iHit]*1e9)>425) hitCount_lp425++;
            }
           
            for (size_t iHit=0; iHit<hitn; iHit++){
                if (1240.0/(hitE[iHit]*1e9)>450){
                    hitCount_lp450++; 
                }

            }

            h_hitn_lp425[i]->Fill(hitCount_lp425);
            h_hitn_lp450[i]->Fill(hitCount_lp450);
            
            if (iEvent%1000==0) cout << "\tfilled " << iEvent << " events." << endl;
        }

        // // Fit the histogram
        // double fit_min = h_hitn[i]->GetMean() - 2*h_hitn[i]->GetRMS();
        // double fit_max = h_hitn[i]->GetMean() + 2*h_hitn[i]->GetRMS();
        // fit[i] = new TF1(Form("fit_%.1fGeV",beamEnergy[i]), "gaus", fit_min, fit_max);
        // fit[i]->SetLineColor(color[i+1]);
        // h_hitn[i]->Fit(Form("fit_%.1fGeV",beamEnergy[i]), "QR");
        // // h_hitn[i]->Draw();
        
        // Close the files and delete them
        // f->Close();
        // delete f;
    }
    
    // Save the histograms in a root file
    gSystem->Exec(Form("mkdir -p outputs/files/%s/",config.c_str()));
    TFile *outfile = new TFile(Form("%soutputs/files/%s/testbeam_energies_hitn_%s_%s.root",sourceDir.c_str(), config.c_str(), geometry.c_str(),particle.c_str()), "RECREATE");
    for (int i=0; i<nFiles; i++){
        h_hitn[i]->Write(Form("h_hitn_%.1fGeV",beamEnergy[i]));
        h_hitn_lp425[i]->Write(Form("h_hitn_%.1fGeV_lp425",beamEnergy[i]));
        h_hitn_lp450[i]->Write(Form("h_hitn_%.1fGeV_lp450",beamEnergy[i]));
    }

    outfile->Close();
    
    // // Draw the histograms
    // for (int i=0; i<nFiles; i++){
    //     //gPad->SetLogy();
    //     if (i==0) h_hitn[i]->Draw();
    //     else h_hitn[i]->Draw("sames");
    // }


    // gPad->Update();
    // float widthStat = 0.25; //width of a stat box
    // float heightStat = 0.20;
    // int nColStat = 1;   //number of columns of the stat boxes
    // for (int i=0; i<nFiles; i++){
    //     stat[i] = (TPaveStats*)h_hitn[i]->FindObject("stats");
    //     stat[i]->SetTextColor(color[i+1]);
    //     stat[i]->SetX1NDC(0.9-widthStat-(i%nColStat)*widthStat);
    //     stat[i]->SetX2NDC(0.9-(i%nColStat)*widthStat);
    //     stat[i]->SetY1NDC(0.9-(float(i)/nColStat)*heightStat);
    //     stat[i]->SetY2NDC(0.9-heightStat-(float(i)/nColStat)*heightStat);
    // 
    //     // Retrieve the stats box
    //     TPaveStats *ps = (TPaveStats*)c1->GetPrimitive("stats");
    //     ps->SetName("myStats");
    //     TList *listOfLines = ps->GetListOfLines();
    //     
    //     // Add a new line in the stat box
    //     TLatex *t = new TLatex(0,0,Form("RMS/mean(fit) = %.2f",fit[i]->GetParameter(2)/fit[i]->GetParameter(1)));
    //     t->SetTextFont(62);
    //     t->SetTextSize(0.03);
    //     t->SetTextColor(color[i+1]);
    //     listOfLines->Add(t);     
    //
    //     h_hitn[i]->SetStats(0);
    //     c1->Modified();
    //
        //stat[i]->Draw();
    // }
    // gSystem->Exec(Form("mkdir -p outputs/plots/%s/",config.c_str()));
    // c1->SaveAs(Form("%s/outputs/plots/%s/testbeam_energies_%s_%s.pdf",sourceDir.c_str(), config.c_str(), geometry.c_str(),particle.c_str()));

}
