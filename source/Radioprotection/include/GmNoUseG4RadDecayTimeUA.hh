//
#ifndef GmNoUseG4RadDecayTimeUA_hh
#define GmNoUseG4RadDecayTimeUA_hh
#include <map>
class G4ParticleDefinition;

#include "GamosCore/GamosUserActionMgr/include/GmUserTrackingAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserSteppingAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserStackingAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserEventAction.hh"
#include "GamosCore/GamosUserActionMgr/include/GmUserRunAction.hh"
#include <set>

class G4Track;

class SHRadDecayChainSet;

class GmNoUseG4RadDecayTimeUA : public GmUserTrackingAction, 
				public GmUserSteppingAction,
				public GmUserEventAction,
				public GmUserRunAction,
				public GmUserStackingAction
{ 
public:
  GmNoUseG4RadDecayTimeUA();
  ~GmNoUseG4RadDecayTimeUA();
  virtual void BeginOfRunAction( const G4Run* );
  virtual void PreUserTrackingAction(const G4Track* aTrack);
  virtual void PostUserTrackingAction(const G4Track* aTrack);
  virtual void UserSteppingAction(const G4Step* aStep );
  virtual void BeginOfEventAction(const G4Event*); // postponed tracks whose time has arrived are stacked
  virtual void EndOfEventAction(const G4Event*);
  virtual G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track* aTrack );

  G4double GetLifeTime( G4ParticleDefinition* part );

private:
  void SetTime( const G4Step* aStep );
  G4double GetLambdaTerm( std::vector<G4double>& lambdas, G4int iExclude = -1);
  G4double GetExpLambdaTerm( G4double trkTime, std::vector<G4double>& lambdas, G4int iInclude );

private:
  std::map<G4ParticleDefinition*,G4double> theLifeTimes;

  SHRadDecayChainSet* theDecayChainSet;

  std::set<G4int> thePrimaries;

  G4double theMinimumActivity;
  G4double theMaxPrimaryTime; // time of latest primary track
  G4double theMaxTracksTime; // max difference allowed between a track time and theMaxPrimaryTime

  //--- Postponed tracks (time > theMaxPrimaryTime + theMaxTracksTime), ordered by time. They are copies of the original tracks
  //    (that are killed): if they were postponed with fPostpone, G4StackManager::PrepareNewEvent would call ClassifyNewTrack
  //    for all of them at the start of every event, which makes the CPU time grow quadratically with the number of events
  std::multimap<G4double,G4Track*> thePostponedTracks;
  G4bool bStackingPostponed; // true while the postponed tracks are being stacked: ClassifyNewTrack does not postpone them again
  void DeletePostponedTracks();
  G4Track* CopyTrack( const G4Track* aTrack ) const;
};

#endif
