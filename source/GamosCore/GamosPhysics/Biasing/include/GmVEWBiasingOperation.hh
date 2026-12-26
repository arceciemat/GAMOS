//---------------------------------------------------------------
//
// GmVEWBiasingOperation
//


#ifndef GmVEWBiasingOperation_hh
#define GmVEWBiasingOperation_hh 1

#include "G4VBiasingOperation.hh"
#include "G4ParticleChange.hh"


class G4Track;

class GmVEWBiasingOperation : public G4VBiasingOperation {
public:
  // -- Constructor :
  GmVEWBiasingOperation(G4String name);
  // -- destructor:
  virtual ~GmVEWBiasingOperation();
  
public:
  G4bool IsInPlane(const G4ThreeVector dir, const G4ThreeVector pos);

  // Conditions of the DBS algorithm (EGS), common to all the processes
  // -- fat (high weight) particle, with a tolerance because (1./N)*N is not exactly 1 for some N
  static G4bool IsFat( G4double weight ) { return weight >= 1.-1.e-6; }
  G4bool IsInGas( const G4Track* track ) const;
  // -- the beam goes along -Z. By default (EWBS:RussianRoulettePlaneZ not set) everything is above the plane
  G4bool IsBelowRRPlane( const G4Track* track ) const;
  // -- beyond the plane where the field is defined there is no biasing
  G4bool IsBeyondFieldPlane( const G4Track* track ) const;
  G4double GetFieldPlaneZ() const { return thePlaneZ; }
  
public:
  // ----------------------------------------------
  // -- Additional methods, specific to this class:
  // ----------------------------------------------
  // -- Splitting factor:
  void SetNSplitAndInverse(G4int splittingFactor)
  {
    fNSplit = splittingFactor;
    fNSplitInv = 1./splittingFactor;
  }
  G4int GetNSplit() const { return fNSplit; }
  
protected:
  G4int fNSplit;
  G4double fNSplitInv;
  G4ParticleChange fParticleChange;
  G4double thePlaneX;
  G4double thePlaneY;
  G4double thePlaneZ;
  G4double theGasDensity;

  G4double theRRZ;

};

#endif
