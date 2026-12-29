#include "GmVDataEquivalentDose.hh"

#include "GamosCore/GamosData/Distributions/include/GmFlux2DoseInterpolation.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosData/Management/include/GmDataVerbosity.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VSolid.hh"

//----------------------------------------------------------------
GmVDataEquivalentDose::GmVDataEquivalentDose()
{
  theHMax = 100.;
  bWarnedAboveMax = false;
}

//----------------------------------------------------------------
GmVDataEquivalentDose::~GmVDataEquivalentDose()
{
}

//----------------------------------------------------------------
G4double GmVDataEquivalentDose::DoseFromEnergy( G4double ener, const G4Step* aStep )
{
  G4double eqdose = aStep->GetStepLength() / aStep->GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetSolid()->GetCubicVolume();
  G4double doseFactor =  EnergyToDoseFactor( ener );
#ifndef WIN32
#ifndef GAMOS_NO_VERBOSE 
  if( DataVerb(debugVerb) ) G4cout << "GmVDataEquivalentDose::DoseFromEnergy " << eqdose * doseFactor
				   << " flux = " << eqdose 
				   << " DoseFactor = " << doseFactor << G4endl;
#endif
#endif
  return eqdose * doseFactor;
}


//----------------------------------------------------------------
G4double GmVDataEquivalentDose::EnergyToDoseFactor( G4double ener )
{
  G4double enerMax = theFlux2Dose->rbegin()->first;
  if( ener > enerMax && !bWarnedAboveMax ) { // the last value is used
    bWarnedAboveMax = true;
    G4Exception("GmVDataEquivalentDose::EnergyToDoseFactor",
		"Energy above table",
		JustWarning,
		("Data: "+theName+": energy "+GmGenUtils::ftoa(ener)+" MeV is bigger than the maximum in the file, "+GmGenUtils::ftoa(enerMax)+" MeV. The last conversion factor is used. This warning is printed only once").c_str());
  }
  // interpolate in log(factor) vs log(energy)
  G4double doseFactor = GmFlux2DoseInterpolation( *theFlux2Dose, ener );

#ifndef WIN32
#ifndef GAMOS_NO_VERBOSE 
  if( DataVerb(debugVerb) ) G4cout << "GmVDataEquivalentDose::EnergyToDoseFactor = " << doseFactor << G4endl;
#endif
#endif

  return doseFactor;
}

//------------------------------------------------------------------
std::map<G4double,G4double>* GmVDataEquivalentDose::ReadEnergyBinsForNeutrons()
{
  G4String flux2DoseFile = GmParameterMgr::GetInstance()->GetStringValue(theName+":Flux2DoseFileName","Flux2Dose.neutron.ICRU57.lis");

  //  std::set<float>* energyBins = new std::set<float>;
  std::map<G4double,G4double>* flux2DoseNeutron  = new std::map<G4double,G4double>;
  flux2DoseFile = GmGenUtils::FileInPath( flux2DoseFile );
  GmFileIn fin = GmFileIn::GetInstance(flux2DoseFile);
  std::vector<G4String> wl;
  for( ;; ){
    if(! fin.GetWordsInLine( wl ) ) break;
    if( wl.size() != 8 ) { 
      G4Exception("GmPDSScorer::ReadEnergyBinsForNeutrons",
		   G4String("Wrong number of words in file "+flux2DoseFile + " line number = " + GmGenUtils::itoa(fin.Nline()).c_str()),
		  FatalErrorInArgument,
		  G4String("There must be 8 words, there are "+ GmGenUtils::itoa(wl.size())).c_str());
    }
    // columns: ENERGY Hstar Hp0 Hp15 Hp30 Hp45 Hp60 Hp75, in the same order as the enum equivDose
    AddFactor( flux2DoseNeutron, GmGenUtils::GetValue(wl[0]), GmGenUtils::GetValue(wl[1+theEquivDose]), flux2DoseFile );
  }

  fin.Close();

  if( flux2DoseNeutron->empty() ) {
    G4Exception("GmVDataEquivalentDose",
		"No conversion factor found",
		FatalErrorInArgument,
		("Data: "+theName+" File: "+flux2DoseFile).c_str());
  }

  return flux2DoseNeutron;
}


//------------------------------------------------------------------
std::map<G4double,G4double>* GmVDataEquivalentDose::ReadEnergyBinsForGammas()
{
  if( theEquivDose != edHstar ) {
    G4Exception("GmVDataEquivalentDose::ReadEnergyBinsForGammas",
		"Wrong EquivDoseType",
		FatalErrorInArgument,
		("Only Hstar is available for gammas: the file of conversion factors does not contain the Hp values. Data: "+theName).c_str());
  }

  G4String energyBinsFile = GmParameterMgr::GetInstance()->GetStringValue(theName+":GammaFlux2DoseFileName","Flux2Dose.gamma.ICRU57.lis");

  //  std::set<float>* energyBins = new std::set<float>;
  std::map<G4double,G4double>* flux2DoseGamma 
    = new std::map<G4double,G4double>;
  energyBinsFile = GmGenUtils::FileInPath( energyBinsFile );
  GmFileIn fin = GmFileIn::GetInstance(energyBinsFile);
  std::vector<G4String> wl;
  for( ;; ){
    if(! fin.GetWordsInLine( wl ) ) break;
    if( wl.size() != 6 ) {
      G4Exception("GmPDSScorer::ReadEnergyBinsForGammas",
		   G4String("Wrong number of words in file "+energyBinsFile + " line number = " + GmGenUtils::itoa(fin.Nline()).c_str()),
		  FatalErrorInArgument,
		  G4String("There must be 6 words, there are "+ GmGenUtils::itoa(wl.size())).c_str());
    }
    // H*(10)/F (column 5 is air kerma, K/F)
    AddFactor( flux2DoseGamma, GmGenUtils::GetValue(wl[0]), GmGenUtils::GetValue(wl[1]), energyBinsFile );
  }

  fin.Close();

  if( flux2DoseGamma->empty() ) {
    G4Exception("GmVDataEquivalentDose",
		"No conversion factor found",
		FatalErrorInArgument,
		("Data: "+theName+" File: "+energyBinsFile).c_str());
  }

  return flux2DoseGamma;
}

//------------------------------------------------------------------
void GmVDataEquivalentDose::AddFactor( std::map<G4double,G4double>* flux2Dose, G4double ener, G4double factor, const G4String& fileName )
{
  if( factor == 0. ) return; // 0 means that it is not given in the report, e.g. Hp for neutrons above 20 MeV
  if( factor < 0. || ener <= 0. ) {
    G4Exception("GmVDataEquivalentDose::AddFactor",
		"Wrong number in file of conversion factors",
		FatalErrorInArgument,
		("Energies must be positive and factors cannot be negative. File: "+fileName+" Energy= "+GmGenUtils::ftoa(ener)+" Factor= "+GmGenUtils::ftoa(factor)).c_str());
  }
  (*flux2Dose)[ener] = factor*100; //flux will be calculated in mm-2
}

//------------------------------------------------------------------
void GmVDataEquivalentDose::SetEquivDoseType( const G4String& doseName ) 
{
  theName = doseName;

  G4String eqDoseS = GmParameterMgr::GetInstance()->GetStringValue(doseName+":EquivDoseType","Hstar");

  if( eqDoseS == "Hstar" ) {
    theEquivDose = edHstar;
  } else if( eqDoseS == "Hp0" ) {
    theEquivDose = edHp0;
  } else if( eqDoseS == "Hp15" ) {
    theEquivDose = edHp15;
  } else if( eqDoseS == "Hp30" ) {
    theEquivDose = edHp30;
  } else if( eqDoseS == "Hp45" ) {
    theEquivDose = edHp45;
  } else if( eqDoseS == "Hp60" ) {
    theEquivDose = edHp60;
  } else if( eqDoseS == "Hp75" ) {
    theEquivDose = edHp75;
  } else {
    G4Exception("GmVDataEquivalentDose::SetEquivDoseType",
		"Wrong EquivDoseType",
		FatalErrorInArgument,
		("It can be Hstar, Hp0, Hp15, Hp30, Hp45, Hp60 or Hp75, and it is "+eqDoseS+". Data: "+doseName).c_str());
  }

}
