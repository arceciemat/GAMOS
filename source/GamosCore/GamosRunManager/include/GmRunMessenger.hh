///////////////////////////////////////////////////////////////////////////////
// File: GmRunMessenger.h
// Date: 27/03/2002 P.Arce
// Modification: 
///////////////////////////////////////////////////////////////////////////////

#ifndef GmRunMessenger_HH
#define GmRunMessenger_HH 1

#include "globals.hh"
#include "G4UImessenger.hh"

#include "GamosCore/GamosBase/Base/include/GmUIcmdWithAString.hh"
class GmRunManager;

class GmRunMessenger: public G4UImessenger {
public:
  GmRunMessenger(GmRunManager* runMgr);
  ~GmRunMessenger();
  
  void ReplaceBeamOnCommand(); // replaces the Geant4 /run/beamOn, once the Geant4 run manager has been created
  virtual void SetNewValue(G4UIcommand * command,G4String newValues);
  
private:
  void SetSeedingForBeamOn( G4int nEvents ); // seed the random engine once per bunch of events, see the .cc
  GmUIcmdWithAString* randomSetSeedsCmd;
  GmUIcmdWithAString* randomRestoreSeedsCmd;
  GmUIcmdWithAString* randomEngineCmd;
  GmUIcmdWithAString* beamOnCmd; // replaces the Geant4 /run/beamOn
  G4UIcommand* theG4BeamOnCmd;   // the Geant4 /run/beamOn
  GmRunManager* theRunManager;
};

#endif
