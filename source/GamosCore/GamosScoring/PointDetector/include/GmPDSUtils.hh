#ifndef GmPDSUtils_HH
#define GmPDSUtils_HH
//
#include "globals.hh"
#include "G4Track.hh"
#include <vector>

G4double GetWeight( const G4Track* aTrack, G4bool bWeightMustExist = TRUE );
void SetWeight( G4Track* aTrack, G4double wei );

G4double GetPDSNumericParameter(const G4String& param, G4String partName, G4double defVal);
G4String GetPDSStringParameter(const G4String& param, G4String partName, G4String defVal);
std::vector<G4String> GetPDSVStringParameter(const G4String& param, G4String partName, const std::vector<G4String>& defVal);

#endif
