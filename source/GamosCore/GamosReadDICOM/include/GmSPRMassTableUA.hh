#ifndef GmSPRMassTableUA__HH
#define GmSPRMassTableUA__HH

// Writes, for each material, the mass stopping power ratio to water
//   s_m = (S/rho)_material / (S/rho)_reference   (reference default G4_WATER)
// at a given energy and particle, computed with G4EmCalculator::ComputeTotalDEDX (unrestricted electronic + nuclear),
// with the physics list and mean excitation energies of the job.
// The output file is read by DICOM2G4 (:SPRMASS_FILE) to convert a HU -> SPR curve (:CT2SPR) to densities, rho = SPR / s_m
//
// Parameters:
//  /gamos/setParam GmSPRMassTableUA:Energy 219*MeV        (required: energy of the HU -> SPR curve; for ions, total kinetic energy)
//  /gamos/setParam GmSPRMassTableUA:Particle proton       (default proton)
//  /gamos/setParam GmSPRMassTableUA:Materials Sch_*       (default *: materials of the geometry text files and of the G4 material table; wildcards allowed)
//  /gamos/setParam GmSPRMassTableUA:ReferenceMaterial G4_WATER
//  /gamos/setParam GmSPRMassTableUA:FileName SPRMass.txt

#include "GamosCore/GamosUserActionMgr/include/GmUserRunAction.hh"
#include "globals.hh"
#include <vector>

class GmSPRMassTableUA : public GmUserRunAction
{
public:
  GmSPRMassTableUA();
  ~GmSPRMassTableUA(){};
  virtual void BeginOfRunAction( const G4Run* );

private:
  G4bool IsSelected( const G4String& name );

  G4double theEnergy;
  G4String theParticleName;
  G4String theReferenceName;
  G4String theFileName;
  std::vector<G4String> theMaterialPatterns;
};

#endif
