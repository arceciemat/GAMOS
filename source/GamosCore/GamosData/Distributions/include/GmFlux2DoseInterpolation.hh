#ifndef GmFlux2DoseInterpolation_hh
#define GmFlux2DoseInterpolation_hh

#include "globals.hh"
#include <map>
#include <cmath>

//----------------------------------------------------------------
// Conversion factor from fluence to equivalent dose for an energy, from a table ENERGY -> FACTOR (ICRU57, ICRP74, ...)
//  - Between two energies: interpolation linear in log(factor) vs log(energy)
//  - Below the first energy / above the last one: the first / last factor
// Factors that are 0 in the table mean 'not given' (e.g. Hp(10,alpha) for neutrons above 20 MeV): do not add them to the table
// It is used by the GmVDataEquivalentDose data and by the GmPSEquivDose scorer, so that both give the same dose
//----------------------------------------------------------------
inline G4double GmFlux2DoseInterpolation( const std::map<G4double,G4double>& table, G4double ener )
{
  if( table.empty() ) return 0.;
  std::map<G4double,G4double>::const_iterator iteUp = table.lower_bound(ener); // first energy >= ener
  if( iteUp == table.end() ) return table.rbegin()->second;
  if( iteUp == table.begin() || iteUp->first == ener ) return iteUp->second;
  std::map<G4double,G4double>::const_iterator iteDown = iteUp;
  iteDown--;

  G4double frac = std::log(ener/iteDown->first) / std::log(iteUp->first/iteDown->first);
  return iteDown->second * std::pow( iteUp->second/iteDown->second, frac );
}

#endif
