#include "GmPSEquivDose.hh"

#include "GamosCore/GamosScoring/Management/include/GmScoringVerbosity.hh"
#include "GamosCore/GamosScoring/Management/include/GmPSPrinterMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmFilterMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmClassifierMgr.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "GamosCore/GamosData/Distributions/include/GmFlux2DoseInterpolation.hh"

#include "G4Step.hh"
#include "G4StepPoint.hh"

//-----------------------------------------------------------------------
GmPSEquivDose::GmPSEquivDose(G4String name)
 :GmVPrimitiveScorer(name)
{
  theUnit = CLHEP::mm*CLHEP::mm/(CLHEP::cm*CLHEP::cm); // flux is calculated in mm-2 and the factors are in pSv cm2
  theUnitName = G4String("pSv");
  bUseVolume = true;
  bWarnedAboveMax = false;

  GmParameterMgr* paramMgr = GmParameterMgr::GetInstance();
  G4String particle = paramMgr->GetStringValue(name+":Particle","");
  if( particle != "gamma" && particle != "neutron" ) {
    G4Exception("GmPSEquivDose::GmPSEquivDose",
		"Wrong particle name",
		FatalErrorInArgument,
		("It must be gamma or neutron, and it is '"+particle+"'. Use /gamos/setParam "+name+":Particle PARTICLE_NAME").c_str());
  }

  //----- Read conversion factors
  ReadFlux2Dose( paramMgr->GetStringValue(name+":FileName","Flux2Dose."+particle+".ICRU57.lis") );

  //----- Classify by energy and make histogram, if the energy bins are given
  BuildEnergyBins( particle );

  //----- Add particle filter
  std::vector<G4String> filterParams( 2, particle == "gamma" ? "GmGammaFilter" : "GmNeutronFilter" );
  SetGmFilter( GmFilterMgr::GetInstance()->FindOrBuildFilter( filterParams ) );
}

//-----------------------------------------------------------------------
void GmPSEquivDose::ReadFlux2Dose( const G4String& fileName )
{
  G4String filePath = GmGenUtils::FileInPath( fileName );
  GmFileIn fin = GmFileIn::GetInstance( filePath );
  std::vector<G4String> wl;
  for( ;; ) {
    if( ! fin.GetWordsInLine(wl) ) break;
    if( wl.size() < 2 ) {
      G4Exception("GmPSEquivDose::ReadFlux2Dose",
		  "Wrong number of words in line",
		  FatalErrorInArgument,
		  ("There must be at least two words: ENERGY FACTOR. File: "+filePath+" line number= "+GmGenUtils::itoa(fin.Nline())).c_str());
    }
    G4double ener = GmGenUtils::GetValue(wl[0]);
    G4double factor = GmGenUtils::GetValue(wl[1]);
    if( factor == 0. ) continue; // 0 means that it is not given in the report, e.g. Hp for neutrons above 20 MeV
    if( factor < 0. || ener <= 0. ) {
      G4Exception("GmPSEquivDose::ReadFlux2Dose",
		  "Wrong number in line",
		  FatalErrorInArgument,
		  ("Energies must be positive and factors cannot be negative. File: "+filePath+" line number= "+GmGenUtils::itoa(fin.Nline())).c_str());
    }
    theFlux2Dose[ener] = factor;
  }
  fin.Close();

  if( theFlux2Dose.empty() ) {
    G4Exception("GmPSEquivDose::ReadFlux2Dose",
		"No conversion factor found",
		FatalErrorInArgument,
		("SCORER: "+GetName()+" File: "+filePath).c_str());
  }
}

//-----------------------------------------------------------------------
void GmPSEquivDose::BuildEnergyBins( const G4String& particle )
{
  std::vector<G4String> bins = GmParameterMgr::GetInstance()->GetVStringValue(GetName()+":EnergyBins",std::vector<G4String>());
  if( bins.size() == 0 ) return; // only the total dose

  if( bins.size() != 3 ) {
    G4Exception("GmPSEquivDose::BuildEnergyBins",
		"Wrong number of parameters",
		FatalErrorInArgument,
		("There must be three: NBINS MIN MAX, and there are "+GmGenUtils::itoa(bins.size())+". Use /gamos/setParam "+GetName()+":EnergyBins").c_str());
  }

  // For neutrons the bins are in log10(energy)
  G4String dataName = "InitialKineticEnergy";
  G4String histoName = "energy.vs.EquivDose";
  if( particle == "neutron" ) {
    dataName = "log10(InitialKineticEnergy)";
    histoName = "log10_energy.vs.EquivDose";
  }

  // The names contain the scorer name, so that several scorers do not share the classifier or the histogram
  std::vector<G4String> classifParams;
  classifParams.push_back( GetName()+"_energyC" );
  classifParams.push_back( "GmClassifierByNumericData" );
  classifParams.push_back( dataName );
  classifParams.insert( classifParams.end(), bins.begin(), bins.end() );
  SetClassifier( GmClassifierMgr::GetInstance()->FindOrBuildClassifier( classifParams ) );

  std::vector<G4String> printerParams;
  printerParams.push_back( GetName()+"_histoPr" );
  printerParams.push_back( "GmPSPrinterHistos" );
  printerParams.push_back( GetName()+"."+histoName );
  printerParams.insert( printerParams.end(), bins.begin(), bins.end() );
  AddPrinter( GmPSPrinterMgr::GetInstance()->FindOrBuildPSPrinter( printerParams ) );
}

//-----------------------------------------------------------------------
G4bool GmPSEquivDose::ProcessHits(G4Step* aStep,G4TouchableHistory*)
{
  if( !AcceptByFilter( aStep ) ) return false;

  G4StepPoint* preStepPoint = aStep->GetPreStepPoint();
  G4double flux = aStep->GetStepLength() / GetVolume(aStep);
  G4double factor = EnergyToDoseFactor( preStepPoint->GetKineticEnergy() );

#ifndef GAMOS_NO_VERBOSE
  if( ScoringVerb(debugVerb) ) G4cout << " GmPSEquivDose::ProcessHits " << GetName() << " flux= " << flux << " stepLength= " << aStep->GetStepLength() 
				      << " energy= " << preStepPoint->GetKineticEnergy() << " factor= " << factor << G4endl;
#endif     
  FillScorer( aStep, flux*factor, preStepPoint->GetWeight() );

  return true;
}

//-----------------------------------------------------------------------
G4double GmPSEquivDose::EnergyToDoseFactor( G4double ener )
{
  G4double enerMax = theFlux2Dose.rbegin()->first;
  if( ener > enerMax && !bWarnedAboveMax ) {
    bWarnedAboveMax = true;
    G4Exception("GmPSEquivDose::EnergyToDoseFactor",
		"Energy above table",
		JustWarning,
		("SCORER: "+GetName()+": energy "+GmGenUtils::ftoa(ener)+" MeV is bigger than the maximum in the file, "+GmGenUtils::ftoa(enerMax)+" MeV. The last conversion factor is used. This warning is printed only once").c_str());
  }
  return GmFlux2DoseInterpolation( theFlux2Dose, ener );
}
