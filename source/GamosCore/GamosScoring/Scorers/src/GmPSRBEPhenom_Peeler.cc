#include "GmPSRBEPhenom_Peeler.hh"
#include "G4UnitsTable.hh"
#include "G4EmCalculator.hh"
#include "GamosCore/GamosScoring/Management/include/GmScoringVerbosity.hh"

//--------------------------------------------------------------------
GmPSRBEPhenom_Peeler::GmPSRBEPhenom_Peeler(G4String name)
  :GmVPSRBEPhenom(name)
{
  theUnit = 1.;
  theUnitName = G4String("");
  // new G4EmCalculator;
}

//--------------------------------------------------------------------
GmPSRBEPhenom_Peeler::~GmPSRBEPhenom_Peeler()
{;}

//--------------------------------------------------------------------
G4double GmPSRBEPhenom_Peeler::GetRBEMin( G4double LETd, G4double alphaBetaX )
{

  G4double rbeMin = 1.24 + 0.00074 * alphaBetaX *LETd*LETd*LETd;
#ifndef GAMOS_NO_VERBOSE
  if( ScoringVerb(debugVerb) ) G4cout << " GmPSRBEPhenom_Peeler::GetRBEMin " << rbeMin << G4endl; 
#endif
  return rbeMin;
}

//--------------------------------------------------------------------
G4double GmPSRBEPhenom_Peeler::GetRBEMax( G4double LETd, G4double alphaBetaX )
{
  G4double rbeMax = 0.75 + 0.00143 * LETd*LETd*LETd/alphaBetaX;
#ifndef GAMOS_NO_VERBOSE
  if( ScoringVerb(debugVerb) ) G4cout << " GmPSRBEPhenom_Peeler::GetRBEMax " << rbeMax << G4endl; 
#endif
  return rbeMax;
}

//--------------------------------------------------------------------
G4bool GmPSRBEPhenom_Peeler::ProcessHits(G4Step* aStep,G4TouchableHistory*)
{
  if( bOnlyEndOfEvent ) return false;
  
  if( aStep == 0 ) return FALSE;  // it is 0 when called by GmScoringMgr after last event
  if( !AcceptByFilter( aStep ) ) return false;
  G4double edep = aStep->GetTotalEnergyDeposit();
  if ( edep == 0. ) return FALSE;

  G4double rbe = GetRBE(aStep);

  G4double weight = aStep->GetPreStepPoint()->GetWeight(); 
#ifndef GAMOS_NO_VERBOSE
  if( ScoringVerb(debugVerb) ) 
    G4cout << "  GmPSRBEPhenom_Peeler::ProcessHits rbe " << rbe 
	   << G4endl;
#endif

  G4int index = GetIndex(aStep);
  FillScorer( aStep, index, rbe, weight );
  
  return TRUE;
} 

