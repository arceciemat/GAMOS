#include "GmProtontherapy.hh"

#include "G4EmParameters.hh"
#include "G4PhysicsListHelper.hh"
#include "G4hBremsstrahlung.hh"
#include "G4Proton.hh"
#include "G4SystemOfUnits.hh"
#include "G4ios.hh"

//-----------------------------------------------------------------------
GmProtontherapy::GmProtontherapy( G4int ver ) : QGSP_BIC_HP( ver )
{
  //--- Maximum energy of the EM tables: below the threshold for heavy hadrons (1.1 GeV) the
  //    Geant4 EM builders do not create hBrems, hPairProd, muBrems and muPairProd,
  //    and the EM tables are computed in a smaller energy range (faster initialisation).
  //    It must be set before the EM physics constructors are used (ConstructProcess, at /run/initialize)
  G4EmParameters::Instance()->SetMaxEnergy( 1.*GeV );

  if( ver > 0 ) {
    G4cout << "<<< GmProtontherapy: QGSP_BIC_HP with maximum energy of the EM tables = "
           << G4EmParameters::Instance()->MaxKinEnergy()/GeV << " GeV "
           << "(no radiative processes for muons and hadrons; valid only for particle energies below ~1 GeV)"
           << G4endl;
  }
}

//-----------------------------------------------------------------------
GmProtontherapy::~GmProtontherapy()
{
}

//-----------------------------------------------------------------------
void GmProtontherapy::ConstructProcess()
{
  //--- All the processes of QGSP_BIC_HP (with the EM maximum energy set in the constructor)
  QGSP_BIC_HP::ConstructProcess();

  //--- With the EM maximum energy below the threshold for heavy hadrons Geant4 does not create hBrems for protons.
  //    It is created here, in the same way as G4EmBuilder::ConstructLightHadrons does when the maximum energy is high
  G4PhysicsListHelper* ph = G4PhysicsListHelper::GetPhysicsListHelper();
  ph->RegisterProcess( new G4hBremsstrahlung(), G4Proton::Proton() );
}
