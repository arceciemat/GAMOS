///////////////////////////////////////////////////////////////////////////////
// File : GmCountProcessesUA.h
// Author: P.Arce  12.09.01
// Description:
// Modifications:
//  
///////////////////////////////////////////////////////////////////////////////

#ifndef GmCountProcessesUA_h
#define GmCountProcessesUA_h 1

#include "GamosCore/GamosUserActionMgr/include/GmUserRunAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserTrackingAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserSteppingAction.hh"

#include "globals.hh"

#include <string>
#include <map>
#include <unordered_map>
#include <tuple>
#include "G4ParticleDefinition.hh"

typedef std::multimap< G4String, G4String > mss;
typedef std::pair<G4String,G4String> pss;
typedef std::map <pss, int> mpssi;
typedef std::map<long int, mpssi* > mlmpssi;
typedef std::map<G4String,int > msi;
typedef std::map<long int, msi* > mlmsi;

class G4RRun;
class G4Track;
class G4Step;
class G4VProcess;

class GmCountProcessesUA : public GmUserRunAction, 
			   public GmUserTrackingAction, 
			   public GmUserSteppingAction
{

 public:
  GmCountProcessesUA();
  ~GmCountProcessesUA();

 public:
 virtual void BeginOfRunAction(const G4Run* );
 virtual void EndOfRunAction(const G4Run* );
 virtual void PreUserTrackingAction(const G4Track* aTrack);
 virtual void UserSteppingAction(const G4Step* aStep);

  //---- Dump list of processes for each particle. printNsteps = 1 print in how many step the process was called, print only those processes with this number <> 0
  void DumpProcessList( std::ostream& out = G4cout);
  void DumpProcessCount( std::ostream& out = G4cout);
  void DumpCreatorProcessCount( std::ostream& out = G4cout);
  void DumpParticleCount( std::ostream& out = G4cout);
  //--- Multithreading: add counts of this worker to the master instance
  void MergeToMaster();

 private:
  mss theProcessList; // list of processes 
  mlmpssi theProcessCount;  
  mlmpssi theCreatorProcessCount;

  mlmsi theParticleCount;

  //--- Cache of the process counters, to avoid building strings and searching maps at each step
  //    Key: classifier index, particle definition, process, secondaries were produced (for Ioni/Brem)
  typedef std::tuple<long int,const G4ParticleDefinition*,const G4VProcess*,bool> StepCountKey;
  struct StepCountKeyHash {
    size_t operator()(const StepCountKey& k) const {
      size_t h = std::hash<long int>()(std::get<0>(k));
      h = h*1000003u ^ std::hash<const void*>()(std::get<1>(k));
      h = h*1000003u ^ std::hash<const void*>()(std::get<2>(k));
      return h*2u + (std::get<3>(k) ? 1u : 0u);
    }
  };
  std::unordered_map<StepCountKey,int*,StepCountKeyHash> theStepCountCache; // pointers into theProcessCount (std::map nodes are stable); cleared when theProcessCount is cleared
  std::unordered_map<const G4VProcess*,bool> theProcessIsIoniBrem;

  G4String theNameSuffix;
  G4bool bCreatorModel;
};

#endif
