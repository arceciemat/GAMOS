#ifndef GmBOptrEWBS_hh
#define GmBOptrEWBS_hh 1

#include "GmVBiasingOperator.hh"
class GmBOptnEWBS;
class G4Step;

class GmBOptrEWBS : public GmVBiasingOperator {
public:
  GmBOptrEWBS( G4String name );
  virtual ~GmBOptrEWBS() {}

  virtual void AddParticleProcess( G4String partName, G4String procName );
  // -- all the processes of e-, e+ and gamma, plus the splitting plane of e- and e+ if it is defined
  virtual void AddRTProcesses();

    // -- Call at run start:
  virtual void      StartRun();
  // -- Call at each track starting:
  virtual void StartTracking( const G4Track* track );
  // -- Annihilation at rest, returns 0 if it is not biased
  G4VParticleChange* ApplyAtRestAnnihilation( const G4BiasingProcessInterface* callingProcess, const G4Track& track, const G4Step& step );
private:
  // -----------------------------
  // -- Mandatory from base class:
  // -----------------------------
  // -- Unused:
  virtual G4VBiasingOperation*
  ProposeNonPhysicsBiasingOperation(const G4Track* /* track */,
                                    const G4BiasingProcessInterface* /* callingProcess */)
  { return 0; }
  virtual G4VBiasingOperation* 
  ProposeOccurenceBiasingOperation (const G4Track* /* track */,
                                    const G4BiasingProcessInterface* /* callingProcess */)
  { return 0; }
  // -- Used:
  virtual G4VBiasingOperation*
  ProposeFinalStateBiasingOperation(const G4Track* track,
                                    const G4BiasingProcessInterface* callingProcess);
  
private:
  // -- Avoid compiler complaining for (wrong) method shadowing,
  // -- this is because other virtual method with same name exists.
  using GmVBiasingOperator::OperationApplied;

protected:
  GmBOptnEWBS* fSplittingOperation;
  G4int                          fNSplit;
  G4bool                         fBiasPrimaryOnly;
  G4bool                            fBiasOnlyOnce;
  G4int                             nInteractions;

};

#endif
