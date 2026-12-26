#include "GmBOptnEWPhotoElectric.hh"
#include "GmBiasingVerbosity.hh"

#include "G4BiasingProcessInterface.hh"
#include "G4Gamma.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

GmBOptnEWPhotoElectric::GmBOptnEWPhotoElectric(G4String name)
: GmVEWBiasingOperation(name)
{
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

GmBOptnEWPhotoElectric::~GmBOptnEWPhotoElectric()
{
}

//----------------------------------------------------------------------------
// Same algorithm as EGS DBS:
// - non-fat photon: not in gas and above the Russian roulette plane it plays Russian roulette
//   and becomes fat if it survives; in gas or below the plane it interacts normally
// - fat photon above the plane: one interaction, fat electrons; the fluorescent photons are split
//   fNSplit times isotropically
// - fat photon below the plane: fNSplit interactions, non-fat electrons and fluorescent photons
// Fluorescent photons that do not go to the field play Russian roulette
G4VParticleChange*  
GmBOptnEWPhotoElectric::
ApplyFinalStateBiasing( const G4BiasingProcessInterface* callingProcess,
                        const G4Track*                            track,
                        const G4Step*                              step,
                        G4bool&                                         )
{ 
  G4double gammaWeight = track->GetWeight();
#ifndef GAMOS_NO_VERBOSE
  if( BiasingVerb(testVerb) ) G4cout << " GmBOptnEWPhotoElectric " << callingProcess->GetProcessName() << " " << fNSplit << " WEI " <<  gammaWeight << " density= " << track->GetVolume()->GetLogicalVolume()->GetMaterial()->GetDensity()/(CLHEP::g/CLHEP::cm3)  << G4endl; 
#endif

  fParticleChange.Initialize(*track);
  fParticleChange.SetSecondaryWeightByProcess(true);
  fParticleChange.ProposeTrackStatus( fStopAndKill );

  G4bool bFat = IsFat( gammaWeight );
  if( !bFat && !IsInGas( track ) && !IsBelowRRPlane( track ) ) {
    if( CLHEP::RandFlat::shoot() >= fNSplitInv ) {
#ifndef GAMOS_NO_VERBOSE
      if( BiasingVerb(testVerb) ) G4cout << " GmBOptnEWPhotoElectric gamma REJECTED by RR " << G4endl; 
#endif
      return &fParticleChange;
    }
    gammaWeight *= fNSplit;
    bFat = true;
#ifndef GAMOS_NO_VERBOSE
    if( BiasingVerb(testVerb) ) G4cout << " GmBOptnEWPhotoElectric gamma ACCEPTED by RR increase weight " << gammaWeight << G4endl; 
#endif
  }

  const G4int nSplit = ( bFat && IsBelowRRPlane( track ) ) ? fNSplit : 1;
  const G4int nSplitFluo = ( bFat && nSplit == 1 ) ? fNSplit : 1;
  const G4double newWeight = gammaWeight/nSplit;

  std::vector<G4Track*> addTrackVector;
  G4double localEDep = 0.;
  for( G4int nCalls = 1; nCalls <= nSplit; nCalls++ ) {
    G4VParticleChange* processFinalState = callingProcess->GetWrappedProcess()->PostStepDoIt(*track, *step);
    localEDep += processFinalState->GetLocalEnergyDeposit();

    for ( G4int ii = 0 ; ii < processFinalState->GetNumberOfSecondaries() ; ii++) {
      G4Track* secoTrack = processFinalState->GetSecondary(ii);
      if( secoTrack->GetDefinition() != G4Gamma::Gamma() ) {
	//--- ELECTRONS
	secoTrack->SetWeight( newWeight );
	addTrackVector.push_back( secoTrack );
	continue;
      }
      //--- FLUORESCENT GAMMAS: the first one is the one of the interaction, the others are isotropic
      const G4double fluoWeight = newWeight/nSplitFluo;
      const G4double fluoKinE = secoTrack->GetKineticEnergy();
      const G4ThreeVector fluoPos = secoTrack->GetPosition();
      const G4double fluoTime = secoTrack->GetGlobalTime();
      const G4TouchableHandle fluoTouch = secoTrack->GetTouchableHandle();
      for( G4int ifluo = 0; ifluo < nSplitFluo; ifluo++ ) {
	G4Track* fluoTrack = secoTrack;
	if( ifluo != 0 ) {
	  G4double cosTeta = 2.*G4UniformRand()-1.; 
	  G4double sinTeta = sqrt((1.-cosTeta)*(1.0 + cosTeta));
	  G4double phi     = CLHEP::twopi * G4UniformRand();
	  G4ThreeVector direction(sinTeta*cos(phi), sinTeta*sin(phi), cosTeta);
	  fluoTrack = new G4Track( new G4DynamicParticle( G4Gamma::Gamma(), direction, fluoKinE ), fluoTime, fluoPos );
	  fluoTrack->SetTouchableHandle( fluoTouch );
	}
	if( IsInPlane( fluoTrack->GetMomentumDirection(), fluoPos ) ) {
	  fluoTrack->SetWeight( fluoWeight );
	  addTrackVector.push_back( fluoTrack );
	} else if( CLHEP::RandFlat::shoot() < fNSplitInv ) {
	  fluoTrack->SetWeight( fluoWeight*fNSplit );
	  addTrackVector.push_back( fluoTrack );
	} else {
	  delete fluoTrack;
	}
      }
    }
    processFinalState->Clear(); 
  }
  
  fParticleChange.ProposeWeight( gammaWeight );
  // the energy deposited in the step has the weight of the original track
  fParticleChange.ProposeLocalEnergyDeposit( localEDep/nSplit*gammaWeight/track->GetWeight() );
  G4int nSecos = addTrackVector.size();
  fParticleChange.SetNumberOfSecondaries( nSecos );
  for( G4int iit = 0; iit < nSecos; iit++ ) {
    fParticleChange.AddSecondary( addTrackVector[iit] );
#ifndef GAMOS_NO_VERBOSE
    if( BiasingVerb(testVerb) ) G4cout << "CHK " << " PhotoElectric "  << addTrackVector[iit]->GetDefinition()->GetParticleName() << " " <<  addTrackVector[iit]->GetWeight() << " " << track->GetWeight() << G4endl;
#endif
  }
#ifndef GAMOS_NO_VERBOSE
  if( BiasingVerb(testVerb) ) G4cout << " GmBOptnEWPhotoElectric NSECOS_FINAL " << fParticleChange.GetNumberOfSecondaries() << G4endl; 
#endif  
  
  return &fParticleChange;
}
