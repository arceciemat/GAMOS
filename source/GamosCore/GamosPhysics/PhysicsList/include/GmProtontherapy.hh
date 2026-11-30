#ifndef GmProtontherapy_h
#define GmProtontherapy_h 1

#include "QGSP_BIC_HP.hh"
#include "globals.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

/// Physics list for proton therapy (and other applications with all particle energies below ~1 GeV).
///
/// It is the Geant4 physics list QGSP_BIC_HP (EM option 4, Binary Cascade, high precision neutrons),
/// with a single change: the maximum kinetic energy of the EM physics tables is set to 1 GeV
/// (G4EmParameters::SetMaxEnergy, equivalent to the command /process/eLoss/maxKinEnergy 1 GeV).
///
/// Consequences (see G4EmBuilder::ConstructCharged):
///  - Geant4 does not create the high energy radiative processes of muons (muBrems, muPairProd)
///    and of pions, kaons, protons and antiprotons (hBrems, hPairProd). The ionisation, multiple scattering,
///    Coulomb scattering, decay and hadronic processes of these particles are kept.
///  - EXCEPTION: bremsstrahlung of protons (hBrems) is created explicitly in ConstructProcess(),
///    as in the full Geant4 list. (hPairProd of protons is not created: it is only active above ~7.5 GeV.)
///  - The same condition (EM maximum energy below 1.1 GeV) makes Geant4 not create hIoni and msc for some rare
///    charged particles: sigma+, sigma-, xi-, omega-, tau+, tau-, anti_sigma+, anti_sigma-, anti_xi-, anti_omega-,
///    anti_deuteron, anti_triton, anti_He3, anti_alpha. They are not produced at proton therapy energies.
///  - The EM tables of all particles are built up to 1 GeV only, which makes the initialisation
///    (building of the EM physics tables) about a factor two faster.
///
/// DO NOT USE it if the simulation has particles above ~1 GeV (high energy beams, cosmic rays...):
/// the EM tables would not cover their energies.
/// The value can be changed by the user before /run/initialize with /process/eLoss/maxKinEnergy
/// (minimum accepted by Geant4: 600 MeV; the radiative processes are created only if it is above 1.1 GeV).
///
/// Use it with:  /gamos/physicsList GmProtontherapy

class GmProtontherapy : public QGSP_BIC_HP
{
public:
  GmProtontherapy( G4int ver = 1 );
  virtual ~GmProtontherapy();

  /// Standard QGSP_BIC_HP processes + bremsstrahlung (hBrems) for protons
  virtual void ConstructProcess();
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
