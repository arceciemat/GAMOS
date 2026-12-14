//---------------------------------------------------------------------
// (Purpose) 
//    Example implementation for multi-functional-detector and 
//   primitive scorer.
//    This GmScoringRun class has collections which accumulate
//   a event information into a run information.
//
//---------------------------------------------------------------------

#ifndef GmScoringRun_h
#define GmScoringRun_h 1

#include "G4Run.hh"
#include "G4Event.hh"
#include "G4THitsMap.hh"
#include <vector>
#include <functional>

class GmVPrimitiveScorer;
class GmScoringMgr;

//
class GmScoringRun : public G4Run {

public:
  // constructor and destructor.
  //  vector of multifunctionaldetector name has to given to constructor.
  GmScoringRun();
  virtual ~GmScoringRun();

public:
  // virtual method from G4Run. 
  // The method is overriden in this class for scoring.
  virtual void RecordEvent(const G4Event*);
  //--- Multithreading: called on the master run with each worker run (in the worker thread, under Geant4 mutex)
  virtual void Merge(const G4Run*);

  // Access methods for scoring information.
  // - Number of HitsMap for this RUN. 
  //   This is equal to number of collections.
  G4int GetNumberOfHitsMap() const {return theRunMap.size();}
  // - Get HitsMap of this RUN.
  //   by sequential number, by multifucntional name and collection name,
  //   and by collection name with full path.
  G4THitsMap<G4double>* GetHitsMap(G4int i){return theRunMap[i];}
  G4THitsMap<G4double>* GetHitsMap(const G4String& detName, 
				  const G4String& colName);
  G4THitsMap<G4double>* GetHitsMap(const G4String& fullName);
  // - Dump All HitsMap of this RUN.
  //   This method calls G4THisMap::PrintAll() for individual HitsMap.
  void DumpAllScorers();
  //--- Clear the run hits maps and the sums of all scorers, and start counting the events for the normalisation from now
  //    (used to dump the scores of a part of the run, e.g. each RTPlan control point, see RTPlanMgr::DumpHistosAndScorers)
  void ResetAllScorers();
  //--- Multithreading master, run divided in several runs (RTVPlanSource::BeamOnPerBeam): add the scores of this run to the ones accumulated in the previous runs,
  //    dump the accumulated scores (normalised to nEvents, the number of events of the accumulated runs) and clear them
  void AccumulateRun();
  void DumpAccumulated( G4double nEvents );
  static void ClearAccumulated();
  //--- Function that dumps the scorers at the end of the run instead of DumpAllScorers (e.g. RTPlan dumps per control point, sequential mode:
  //    last control point and whole plan, see RTPlanMgr::DumpAtEndOfRun)
  static void SetEndOfRunDumper( std::function<void(GmScoringRun*)> fun ) { theEndOfRunDumper = fun; }
  static std::function<void(GmScoringRun*)> GetEndOfRunDumper() { return theEndOfRunDumper; }

  G4THitsMap<G4double>* GetRunMap(GmVPrimitiveScorer* scorer );

private:
  std::vector<G4String> theCollName;
  std::vector<G4int> theCollID;
  std::vector<G4THitsMap<G4double>*> theRunMap;
  static std::map<G4String, std::map<G4int,G4double> > theAccRunMaps; // accumulated value of each index, for each collection
  static std::function<void(GmScoringRun*)> theEndOfRunDumper;
  GmScoringMgr* theScoringMgr;
};

//

#endif
