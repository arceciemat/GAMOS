#ifndef GmPSEquivDose_h
#define GmPSEquivDose_h 1

#include "GamosCore/GamosScoring/Management/include/GmVPrimitiveScorer.hh"
#include "G4THitsMap.hh"

#include <map>

////////////////////////////////////////////////////////////////////////////////
// (Description)
//   This is a primitive scorer class for scoring equivalent dose of gammas or neutrons:
//     volume flux (step length / volume) X conversion factor flux -> equivalent dose, that depends on the energy
//   The conversion factors are read from a file ENERGY(MeV) FACTOR(pSv cm2), and interpolated in log(factor) vs log(energy)
//   The energy is the one at the start of the step, i.e. the one the particle has along the step
//   The result is in pSv
//
///////////////////////////////////////////////////////////////////////////////

class GmPSEquivDose : public GmVPrimitiveScorer
{
 
public: // with description
  GmPSEquivDose(G4String name);
  virtual ~GmPSEquivDose(){};
  
protected: // with description
  virtual G4bool ProcessHits(G4Step*,G4TouchableHistory*);

private:
  void ReadFlux2Dose( const G4String& fileName );
  void BuildEnergyBins( const G4String& particle );
  G4double EnergyToDoseFactor( G4double ener );
  
private:
  std::map<G4double,G4double> theFlux2Dose; // energy -> factor
  G4bool bWarnedAboveMax;
};

#endif
