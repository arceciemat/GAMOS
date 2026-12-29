#include "GmGenerDistTimeConstantChangeRandom.hh"
#include "GmGenerVerbosity.hh"
#include "GamosCore/GamosGenerator/include/GmParticleSource.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "CLHEP/Random/RandFlat.h"
#include "G4UnitsTable.hh"

//---------------------------------------------------------------------
GmGenerDistTimeConstantChangeRandom::GmGenerDistTimeConstantChangeRandom()
{
  thePreviousTime = 0.;
  theInterval = 0.;
}

//---------------------------------------------------------------------
G4double GmGenerDistTimeConstantChangeRandom::GenerateTime( const GmParticleSource* )
{
  G4double time = theInterval*CLHEP::RandFlat::shoot();
#ifndef GAMOS_NO_VERBOSE
  if( GenerVerb(debugVerb) ) G4cout << " GmGenerDistTimeConstantChangeRandom::GenerateTime " << thePreviousTime+time << " theInterval " << theInterval << G4endl;
#endif
  // The value returned is the time since the previous event: the offset has to be added only for the first event
  G4double timeInc = thePreviousTime+time;
  thePreviousTime = 0.;
  return timeInc;
}


//---------------------------------------------------------------------
void GmGenerDistTimeConstantChangeRandom::SetParams( const std::vector<G4String>& params )
{
  if( params.size() != 1 &&  params.size() != 2 ) {
    G4Exception("GmGenerDistTimeConstantChangeRandom::SetParams",
		"Wrong argument",
		FatalErrorInArgument,
		"One or tow parameters should be defined: TIME_INTERVAL (INITAL_TIME)");
  }

  theInterval = GmGenUtils::GetValue( params[0] );

  if( params.size() == 2 ) {
    thePreviousTime = GmGenUtils::GetValue( params[1] );
  }
}
