#ifndef GmEWBSAtRestAnnihilation_hh
#define GmEWBSAtRestAnnihilation_hh 1
//---------------------------------------------------------------
// GmEWBSAtRestAnnihilation
//
// Annihilation of positrons at rest with EWBS. Geant4 biasing (G4BiasingProcessInterface)
// only biases the PostStepDoIt: this process takes the place of the AtRestDoIt of the wrapped
// annihilation, so that annihilations at rest are also split, as in EGS DBS.
// In volumes without an EWBS operator for the annihilation it does the same as Geant4
//---------------------------------------------------------------
#include "G4VRestProcess.hh"
class G4BiasingProcessInterface;

class GmEWBSAtRestAnnihilation : public G4VRestProcess
{
public:
  GmEWBSAtRestAnnihilation( G4BiasingProcessInterface* wrapper );
  virtual ~GmEWBSAtRestAnnihilation() {}

  virtual G4bool IsApplicable( const G4ParticleDefinition& );
  virtual G4double AtRestGetPhysicalInteractionLength( const G4Track&, G4ForceCondition* );
  virtual G4VParticleChange* AtRestDoIt( const G4Track&, const G4Step& );

protected:
  virtual G4double GetMeanLifeTime( const G4Track&, G4ForceCondition* ) { return 0.; }

private:
  G4BiasingProcessInterface* theWrapper;
};

#endif
