#include "GmEWBSAtRestAnnihilation.hh"
#include "GmBOptrEWBS.hh"

#include "G4BiasingProcessInterface.hh"
#include "G4EmProcessSubType.hh"
#include "G4LogicalVolume.hh"
#include "G4Positron.hh"
#include "G4Track.hh"
#include "G4VPhysicalVolume.hh"

//------------------------------------------------------------------
GmEWBSAtRestAnnihilation::GmEWBSAtRestAnnihilation( G4BiasingProcessInterface* wrapper )
  : G4VRestProcess( "annihilAtRestEWBS", fElectromagnetic ), theWrapper(wrapper)
{
  SetProcessSubType( fAnnihilation );
}

//------------------------------------------------------------------
G4bool GmEWBSAtRestAnnihilation::IsApplicable( const G4ParticleDefinition& part )
{
  return &part == G4Positron::Positron();
}

//------------------------------------------------------------------
G4double GmEWBSAtRestAnnihilation::AtRestGetPhysicalInteractionLength( const G4Track& track, G4ForceCondition* condition )
{
  return theWrapper->AtRestGetPhysicalInteractionLength( track, condition );
}

//------------------------------------------------------------------
G4VParticleChange* GmEWBSAtRestAnnihilation::AtRestDoIt( const G4Track& track, const G4Step& step )
{
  GmBOptrEWBS* oper = dynamic_cast<GmBOptrEWBS*>( G4VBiasingOperator::GetBiasingOperator( track.GetVolume()->GetLogicalVolume() ) );
  if( oper ) {
    G4VParticleChange* change = oper->ApplyAtRestAnnihilation( theWrapper, track, step );
    if( change ) return change;
  }
  return theWrapper->AtRestDoIt( track, step );
}
