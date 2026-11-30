#include "GmRunMessenger.hh"
#include "GmRunManager.hh"

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"

#include "G4UImanager.hh"
#include "G4Threading.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmUIcmdWithAString.hh"
#include "CLHEP/Random/Random.h"
#include "CLHEP/Random/MTwistEngine.h"
#include "CLHEP/Random/RanecuEngine.h"
#include "CLHEP/Random/Ranlux64Engine.h"
#include "CLHEP/Random/DualRand.h"
#include "CLHEP/Random/RanluxEngine.h"
#include "CLHEP/Random/RanshiEngine.h"
#include "CLHEP/Random/JamesRandom.h"
#include "CLHEP/Random/MixMaxRng.h"

#include <sstream>

//---------------------------------------------------------------------
GmRunMessenger::GmRunMessenger(GmRunManager* runMgr) :
  theRunManager(runMgr)
{
  randomSetSeedsCmd = new GmUIcmdWithAString("/gamos/random/setSeeds",this);
  randomSetSeedsCmd->SetGuidance("Set the global random seeds");
  randomSetSeedsCmd->SetParameterName("choice",true);
  randomSetSeedsCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  randomRestoreSeedsCmd = new GmUIcmdWithAString("/gamos/random/restoreSeeds",this);
  randomRestoreSeedsCmd->SetGuidance("Restore the global random seeds from a file");
  randomRestoreSeedsCmd->SetParameterName("choice",true);
  randomRestoreSeedsCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  randomEngineCmd = new GmUIcmdWithAString("/gamos/random/setEngine",this);
  randomEngineCmd->SetGuidance("Set the global random engine");
  randomEngineCmd->SetParameterName("choice",true);
  randomEngineCmd->AvailableForStates(G4State_PreInit);

  beamOnCmd = 0;
  theG4BeamOnCmd = 0;

}

//---------------------------------------------------------------------
void GmRunMessenger::ReplaceBeamOnCommand()
{
  //--- Called when the Geant4 run manager has been created (the Geant4 command /run/beamOn exists)
  //--- Replace the Geant4 command /run/beamOn (master thread only), keeping the Geant4 one to be called by this one.
  //--- In multithreading, if an RTIon plan source has volumes associated to the beam (e.g. range shifter) that have to be moved
  //--- when the beam changes, the run is divided in one run for each beam (see SetNewValue). The user does not see it
  if( G4Threading::IsMasterThread() ) {
    G4UImanager* ui = G4UImanager::GetUIpointer();
    G4UIcommand* g4cmd = ui->FindCommand("/run/beamOn");
    if( g4cmd ) {
      theG4BeamOnCmd = g4cmd;
      ui->RemoveCommand( g4cmd );
      beamOnCmd = new GmUIcmdWithAString("/run/beamOn",this);
      beamOnCmd->SetGuidance("Start a run of N events: N [MACRO_FILE [N_SELECT]]. See the Geant4 command /run/beamOn.");
      beamOnCmd->SetGuidance("In multithreading, if an RTIon plan source has volumes associated to the beam (e.g. range shifter),");
      beamOnCmd->SetGuidance("that have to be moved when the beam changes, the run is divided in one run for each beam (/gamos/generator/RTPlan/beamOnPerBeam)");
      beamOnCmd->SetParameterName("choice",true);
      beamOnCmd->AvailableForStates(G4State_Idle);
      beamOnCmd->SetToBeBroadcasted(false); // as the Geant4 command
    }
  }
}

//---------------------------------------------------------------------
GmRunMessenger::~GmRunMessenger() 
{
  if (randomSetSeedsCmd) delete randomSetSeedsCmd;
  if (randomRestoreSeedsCmd) delete randomRestoreSeedsCmd;
  if (randomEngineCmd) delete randomEngineCmd;
  if (beamOnCmd) delete beamOnCmd;
  // CLHEP::HepRandom hran;  
  //  float l = hran.flat();
  //  G4cout << "GamosRandom: Very last random number is " << l << "\n" << G4endl;
}

//---------------------------------------------------------------------
void GmRunMessenger::SetNewValue(G4UIcommand * command, G4String newValues)    
{ 
  if (command == beamOnCmd) {
    //--- Set by RTVPlanSource::AssociateBeamVolumes in the master thread of a multithreaded job
    static G4bool bDividing = false; // true while the run is divided: the /run/beamOn of each beam is the Geant4 one
    G4String beamSource = GmParameterMgr::GetInstance()->GetStringValue("RTVPlanSource:BeamOnPerBeamSource","");
    std::vector<G4String> wl = GmGenUtils::GetWordsInString( newValues );
    if( !bDividing && beamSource != "" && G4Threading::IsMultithreadedApplication() && G4Threading::IsMasterThread() && wl.size() >= 1 ) {
      if( wl.size() > 1 ) {
	G4Exception("GmRunMessenger::SetNewValue","",JustWarning,("Run divided in one run for each beam: arguments after the number of events are ignored: " + newValues).c_str());
      }
      G4cout << "GmRunMessenger: /run/beamOn " << wl[0] << " changed to /gamos/generator/RTPlan/beamOnPerBeam " << beamSource << " " << wl[0] << G4endl;
      G4String cmd = "/gamos/generator/RTPlan/beamOnPerBeam " + beamSource + " " + wl[0];
      bDividing = true;
      G4UImanager::GetUIpointer()->ApplyCommand( cmd.c_str() );
      bDividing = false;
    } else {
      G4int rc = theG4BeamOnCmd->DoIt( newValues );
      if( rc != 0 ) G4cerr << "GmRunMessenger: /run/beamOn " << newValues << " failed with code " << rc << G4endl;
    }
    return;
  }
  if (command == randomSetSeedsCmd) {
    G4String indexStr;
    G4String nTriesStr;
    
    std::istringstream is((char*)newValues.c_str());
    is >> indexStr >> nTriesStr;
    
    G4int index = GmGenUtils::GetInteger(indexStr);
    G4int nTries = GmGenUtils::GetInteger(nTriesStr);

    //    G4cout << " GamosRandom indexStr " << indexStr << " nTriesStr " << nTriesStr << " index " << index << " nTries " << nTries << G4endl;
    theRunManager->SetRandomSeeds( index, nTries );

  } else if (command == randomRestoreSeedsCmd) {
    G4String indexStr;
    G4String nTriesStr;
    
    std::istringstream is((char*)newValues.c_str());
    is >> indexStr >> nTriesStr;
    
    G4int index = GmGenUtils::GetInteger(indexStr);
    G4int nTries = GmGenUtils::GetInteger(nTriesStr);

    //    G4cout << " GamosRandom indexStr " << indexStr << " nTriesStr " << nTriesStr << " index " << index << " nTries " << nTries << G4endl;
    theRunManager->RestoreRandomSeeds( index, nTries );

  }else if (command == randomEngineCmd) {
    if( newValues == "DualRand" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::DualRand);
    } else if( newValues == "HepJamesRandom" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::HepJamesRandom);
    } else if( newValues == "MTwistEngine" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::MTwistEngine);
    } else if( newValues == "RanecuEngine" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine);
    } else if( newValues == "RanluxEngine" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::RanluxEngine);
    } else if( newValues == "Ranlux64Engine" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::Ranlux64Engine);
    } else if( newValues == "RanshiEngine" ){  
      CLHEP::HepRandom::setTheEngine(new CLHEP::RanshiEngine);
    } else if( newValues == "MixMaxRng" ){ 
      CLHEP::HepRandom::setTheEngine(new CLHEP::MixMaxRng);

    } else {
      G4Exception("GmRunMessenger::SetNewValue",
		  "Engine does not exists",
		  FatalErrorInArgument,
		  G4String("Engine= " + newValues + " Available engines: DualRand HepJamesRandom MTwistEngineRanecuEngine RanluxEngine Ranlux64Engine RanshiEngine").c_str());
    }
    GmRunManager::UpdateMTMasterRandomEngine();
    
  }
    
}

  
