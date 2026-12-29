#ifndef GmVDataEquivalentDose_hh
#define GmVDataEquivalentDose_hh

#include "GamosCore/GamosData/Management/include/GmVData.hh"
#include <map>
class G4Step;

enum equivDose {edHstar, edHp0, edHp15, edHp30, edHp45, edHp60, edHp75 };

class GmVDataEquivalentDose : public GmVData
{
public:
  GmVDataEquivalentDose();
  ~GmVDataEquivalentDose();

protected:
  G4double DoseFromEnergy( G4double ener, const G4Step* aStep );
  G4double EnergyToDoseFactor( G4double ener );
  std::map<G4double,G4double>* ReadEnergyBinsForNeutrons();
  std::map<G4double,G4double>* ReadEnergyBinsForGammas();
  void AddFactor( std::map<G4double,G4double>* flux2Dose, G4double ener, G4double factor, const G4String& fileName );
  void SetEquivDoseType( const G4String& doseName );

protected:
  std::map<G4double,G4double>* theFlux2Dose;
  equivDose theEquivDose;
  G4bool bWarnedAboveMax;

};
#endif
