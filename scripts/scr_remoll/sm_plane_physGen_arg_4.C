//Description:  Fills histograms of rHit and eneergy and save in a root file for all 3 phi regions 
//              of SM plane (det 30) with all three physics generators, particles type and energy cut.
//To run:
//      Change rootfile_dir and rootfile TString object variale.
//      > ./path_to_remoll/build/reroot "<this file name>(arg1, arg2, arg3, arg4)"

#include <vector>
#include <iostream>
#include "TString.h"
#include "TROOT.h"
#include "TH1D.h"
#include "TFile.h"
#include "TChain.h"
#include "TSystem.h"
#include "TF1.h"
#include "TCut.h"
#include "../include/smPlaneAnalysisConst.hh"
#include "../include/histogramUtilities.h"
#include <sys/utsname.h>

using namespace std;

void sm_plane_physGen_arg_4(int argGen = 2, int argSector=0, int argParticle = 0, int argEnergyCut=0, bool argTgtVer = false){
	/* Arguments:
	 * argGen: 0 for all generators, 1 for moller, 2 for elastic, 3 for inelastic
	 * argSector: 0 for all sectors, 1 for open, 2 for closed, 3 for trans
	 * argParticle: 0 for all particles, 1 for electron, 2 for gamma, 3 for poistron
	 * argEnergyCut: 0 for all energy, 1 for e>2MeV, 2 for e>5MeV
	 * argTgtVer: true for vertex in target, false for vertex not in target
	*/
	//Set globle styles
	gROOT->Reset();

	//Define variables
	TString config = "sm_plane_v11";

	TString tgtCut = "";
	if (argTgtVer) tgtCut = "tgtVtx";
	else tgtCut = "noTgtVtx";
	
	//Machine dependent variables
	#if defined(__APPLE__)
		Int_t totalRemollFileCount = 9;
		Int_t totalGoodFileCount = 8; // This is the maximum number of uncorrputed files for each generator
		TString inRootfile_dir = "/Users/sudip/test/remoll_rootfiles/smStack_v23/";
	#elif __linux
		Int_t totalRemollFileCount = 150;
		Int_t totalGoodFileCount = 144;
		TString inRootfile_dir = "/lustre19/expphy/volatile/halla/moller12gev/sudip/remoll_rootfiles/sm_tqStack/smStack_v23/";
	#endif

	//Point to rootfile directory and the files
	//TString inRootfile[] = {"sm_tqStack_3sector_*_50k_*.root", "sm_tqStack_3sector_moller_50k_*.root", "sm_tqStack_3sector_elastic_50k_*.root", "sm_tqStack_3sector_inelastic_50k_*.root"};
	TString outRootFileDir = Form("rootfiles/%s/", config.Data());

	gSystem->Exec("mkdir -p "+outRootFileDir);
	// Declare rootfile to save histograms
	TString outRootFile = Form("%ssm_plane_physGen_%d_%d_%d_%d_%d.root", outRootFileDir.Data(), argGen, argSector, argParticle, argEnergyCut, argTgtVer);
	TFile* fOut = new TFile(outRootFile, "RECREATE");

	//Declare histograms
	TH1D* h_rHitRate;			//Radial histogram weighted by rate
	TH1D* h_rHitRateEnergy;		//Radial histogram weighted by rate*energy
	TH1D* h_rHitAsym;			//Radial histogram weighted by asymmetry
	TH1D* h_rHitAsymEnergy;		//Radial histogram weighted by asymmetry*energy
	TH1D* h_energyRate;			//Energy histogram weighted by rate

	//Define histrograms
	h_rHitRate = new TH1D(Form("rHitRate_%s_%s_%s_eGr%dMeV_%s", generator[argGen].Data(), sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		Form("Rate weighted rHit: %s gen, %s sector, %s, eCut(>%d), %s; r[mm]; rate [GHz/65uA/mm]", generator[argGen].Data(),sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		nBinr[argSector], r_min[argSector], r_max[argSector]);
	h_rHitRateEnergy = new TH1D(Form("rHitRateEnergy_%s_%s_%s_eGr%dMeV_%s", generator[argGen].Data(), sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		Form("Rate weighted rHit: %s gen, %s sector, %s, eCut(>%d), %s; r[mm]; rate [GHz/65uA/mm]", generator[argGen].Data(),sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		nBinr[argSector], r_min[argSector], r_max[argSector]);
	h_rHitAsym = new TH1D(Form("rHitAsym_%s_%s_%s_eGr%dMeV_%s", generator[argGen].Data(), sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		Form("Rate*Asym weighted rHit: %s gen, %s sector, %s, eCut(>%d), %s; r[mm]; rate*Asym [GHz*ppb/65uA/mm]", generator[argGen].Data(),sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		nBinr[argSector], r_min[argSector], r_max[argSector]);
	h_rHitAsymEnergy = new TH1D(Form("rHitAsymEnergy_%s_%s_%s_eGr%dMeV_%s", generator[argGen].Data(), sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		Form("Rate*Asym weighted rHit: %s gen, %s sector, %s, eCut(>%d), %s; r[mm]; rate*Asym [GHz*ppb/65uA/mm]", generator[argGen].Data(),sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		nBinr[argSector], r_min[argSector], r_max[argSector]);
	h_energyRate = new TH1D(Form("energyRate_%s_%s_%s_eGr%dMeV_%s", generator[argGen].Data(), sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		Form("Rate weighted energy: %s gen, %s sector, %s, eCut(>%d), %s; energy[MeV]; rate [GHz/65uA/MeV]", generator[argGen].Data(),sector[argSector].Data(), particle[argParticle].Data(), energyCut[argEnergyCut], tgtCut.Data()), 
		nBinE, e_min, e_max);

	//Process rootfiles
	TChain* T = new TChain("T");

    Int_t loopSelectInitial[nGen] = {1, 1, 2, 3}; //This is to select the number of generators to loop over
    Int_t loopSelectFinal[nGen] = {3, 1, 2, 3}; //This is to select the number of generators to loop over
    Int_t goodFileCount; //This is to count the number of files added to the TChain for each generator

    // Add the rootfiles to the TChain depending on the generator
    for (Int_t iGen=loopSelectInitial[argGen]; iGen<=loopSelectFinal[argGen]; iGen++){
        goodFileCount=0;    //Reset fileCount for the next generator
        for (Int_t iFile = 0; goodFileCount<totalRemollFileCount; iFile++){
            TString inRootfile = inRootfile_dir + Form("sm_tqStack_3sector_%s_50k_%d.root", genRemollName[iGen].Data(), 1001+iFile);
			cout << "Checking file: " << inRootfile << endl;
			if (goodFileCount>=totalGoodFileCount) break; //If file number exceeds the total number of files, break the loop
            if (gSystem->AccessPathName(inRootfile.Data())) continue; //If file does not exist (deleted recovered rootfiles), continue the loop
            TFile *f = TFile::Open(inRootfile.Data(), "READ");
            if(!(f->TestBit(TFile::kRecovered) || f->IsZombie())){
                T->Add(inRootfile);
                cout << "File added: " << inRootfile << endl;
                goodFileCount++;    //Increment fileCount for each file added
            }
            f->Close();
        }
    }

    cout << "Total number of files added from " << genRemollName[argGen] << " generator: " << goodFileCount << endl;
	
	Long64_t nEntries = T->GetEntries();
	cout << "Total number of entries in the chain: " << nEntries << endl;
	std::vector<remollGenericDetectorHit_t> *fHit = 0;
	remollEvent_t *fEv = 0;
	Double_t fRate = 0;
	Float_t energy(-1.0e-12), energyRate(-1.0e-12), hitr(-1.0e-12), phi(-1.0e-12), rate(-1.0e-12), 
			asym(-1.0e-12), PE(-1.0e-12), PEelectron(-1.0e-12), fracPE(-1.0e-12), hitvz(-1.0e-12), hitpz(-1.0e-12);
	Int_t pid(0), det(0), sect(0), trid(0);
	
	T->SetBranchAddress("hit", &fHit);
	T->SetBranchAddress("rate", &fRate);
	T->SetBranchAddress("ev", &fEv);

	//This loop goes over all the events in the root files
	for (Long64_t iEvent = 0; iEvent < nEntries; iEvent++){
		if (iEvent % (nEntries/10) == 0)
			cout << "With " << generator[argGen].Data() << " generator, " << sector[argSector].Data() << " sector on " 
			<< particle[argParticle].Data() << ", analyzed " << iEvent << " events."  << endl;
		T->GetEntry(iEvent); //Reads all the branches for entry(iEvent) and writes it to the respective variable(fHit or fRate) 

		//This loop goes over all the hits in the specific event
		for (Int_t iHit = 0; iHit < fHit->size(); iHit++){
			det = fHit->at(iHit).det;
			energy = fHit->at(iHit).e;
			hitr = fHit->at(iHit).r;
			pid = fHit->at(iHit).pid;
			phi = fHit->at(iHit).ph;
			hitvz = fHit->at(iHit).vz;
			hitpz = fHit->at(iHit).pz;
			asym = -1*fEv->A;
			rate = fRate/1.0e9/goodFileCount; // convert to GHz/uA
			sect = getSector(phi); //sector starts from 1

			//Fill histograms with proper cuts
			bool all_cuts = (det == smDetNum && 													//det number 30 is SM plane
							hitr>500 && 															//r>500 mm
							energy>energyCut[argEnergyCut] &&  										//energy cut
							hitpz>0 && 																//particle coming from upstream (pz>0)
							(argParticle==0 || pid==particleID[argParticle]) && 					//particle cut	
							(argSector==0 || argSector==sect) && 									//sector cut
							(argTgtVer==false || (argTgtVer==true && hitvz>-5130 && hitvz<-3870)));	//vertex falls within LH2 target z range (-5130, -3870)
			
			if (all_cuts){
				h_rHitRate->Fill(hitr,rate);
				h_rHitRateEnergy->Fill(hitr,rate*energy);
				h_rHitAsym->Fill(hitr,rate*asym);
				h_rHitAsymEnergy->Fill(hitr,rate*asym*energy);
				h_energyRate->Fill(energy,rate);
			}
		}
	}
	cout << "Root file " << outRootFile << " created." << endl;

	fOut->Write();

	delete h_rHitRate;
	delete h_rHitRateEnergy;
	delete h_rHitAsym;
	delete h_rHitAsymEnergy;
	delete h_energyRate;

	fOut->Close();
}