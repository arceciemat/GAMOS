#include "GmSPRMassTableUA.hh"

#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"

#include "G4Run.hh"
#include "G4Threading.hh"
#include "G4EmCalculator.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4Material.hh"
#include "G4MaterialTable.hh"
#include "G4NistManager.hh"
#include "G4tgrMaterialFactory.hh"
#include "G4tgbMaterialMgr.hh"
#include "G4SystemOfUnits.hh"
#include "G4Version.hh"

#include <fstream>
#include <iomanip>
#include <map>
#include <set>

//-----------------------------------------------------------------------
GmSPRMassTableUA::GmSPRMassTableUA()
{
  //--- Multithreading: tables are written once by the master
  SetRunOnMaster(true);

  GmParameterMgr* parMgr = GmParameterMgr::GetInstance();
  theEnergy = parMgr->GetNumericValue("GmSPRMassTableUA:Energy",-1.);
  theParticleName = parMgr->GetStringValue("GmSPRMassTableUA:Particle","proton");
  theReferenceName = parMgr->GetStringValue("GmSPRMassTableUA:ReferenceMaterial","G4_WATER");
  theFileName = parMgr->GetStringValue("GmSPRMassTableUA:FileName","SPRMass.txt");
  std::vector<G4String> defPat; defPat.push_back("*");
  theMaterialPatterns = parMgr->GetVStringValue("GmSPRMassTableUA:Materials",defPat);

  if( theEnergy <= 0. ) {
    G4Exception("GmSPRMassTableUA::GmSPRMassTableUA",
		"",
		FatalErrorInArgument,
		"Parameter GmSPRMassTableUA:Energy must be set to the energy of the HU -> SPR curve, e.g. /gamos/setParam GmSPRMassTableUA:Energy 219*MeV");
  }

  //--- build the reference material now, before the physics tables are built
  if( G4Material::GetMaterial(theReferenceName, false) == 0 ) {
    G4NistManager::Instance()->FindOrBuildMaterial(theReferenceName);
  }
  //--- build also the NIST materials given explicitly (without wildcards), e.g. G4_Fe, even if not used in the geometry
  for( size_t ii = 0; ii < theMaterialPatterns.size(); ii++ ) {
    const G4String& pat = theMaterialPatterns[ii];
    if( pat.find("*") != std::string::npos || pat.find("?") != std::string::npos ) continue;
    if( G4Material::GetMaterial(pat, false) == 0 ) G4NistManager::Instance()->FindOrBuildMaterial(pat, false, false);
  }
}

//-----------------------------------------------------------------------
G4bool GmSPRMassTableUA::IsSelected( const G4String& name )
{
  for( size_t ii = 0; ii < theMaterialPatterns.size(); ii++ ) {
    if( GmGenUtils::AreWordsEquivalent(theMaterialPatterns[ii], name) ) return true;
  }
  return false;
}

//-----------------------------------------------------------------------
void GmSPRMassTableUA::BeginOfRunAction( const G4Run* )
{
  if( G4Threading::IsMultithreadedApplication() && !G4Threading::IsMasterThread() ) return;

  G4ParticleDefinition* part = G4ParticleTable::GetParticleTable()->FindParticle(theParticleName);
  if( !part ) {
    G4Exception("GmSPRMassTableUA::BeginOfRunAction",
		"",
		FatalErrorInArgument,
		("Particle not found: " + theParticleName).c_str());
  }

  G4Material* refMate = G4Material::GetMaterial(theReferenceName, false);
  if( !refMate ) {
    G4Exception("GmSPRMassTableUA::BeginOfRunAction",
		"",
		FatalErrorInArgument,
		("Reference material not found: " + theReferenceName).c_str());
  }

  //--- materials: those of the geometry text files (built if not used by any volume) and those of the material table
  std::set<G4String> names;
  const G4mstgrmate& tgrMates = G4tgrMaterialFactory::GetInstance()->GetMaterialList();
  for( G4mstgrmate::const_iterator itet = tgrMates.begin(); itet != tgrMates.end(); itet++ ) {
    if( IsSelected((*itet).first) ) {
      G4tgbMaterialMgr::GetInstance()->FindOrBuildG4Material((*itet).first);
      names.insert((*itet).first);
    }
  }
  const G4MaterialTable* mateTable = G4Material::GetMaterialTable();
  for( size_t ii = 0; ii < mateTable->size(); ii++ ) {
    G4String name = (*mateTable)[ii]->GetName();
    if( IsSelected(name) ) names.insert(name);
  }
  //--- skip the copies with different density built for each voxel by the phantom geometry (NAME_density)
  std::set<G4String> namesFinal;
  for( std::set<G4String>::const_iterator ites = names.begin(); ites != names.end(); ites++ ) {
    G4String name = *ites;
    size_t ipos = name.rfind("_");
    if( ipos != std::string::npos && ipos+1 < name.length() ) {
      G4String base = name.substr(0,ipos);
      G4String suffix = name.substr(ipos+1);
      if( GmGenUtils::IsNumber(suffix) && names.find(base) != names.end() ) continue;
    }
    namesFinal.insert(name);
  }

  G4EmCalculator emCalc;
  G4double dedxRef = emCalc.ComputeTotalDEDX(theEnergy, part, refMate) / refMate->GetDensity();
  if( dedxRef <= 0. ) {
    G4Exception("GmSPRMassTableUA::BeginOfRunAction",
		"",
		FatalException,
		("Stopping power of reference material " + theReferenceName + " is 0, is the physics list initialised?").c_str());
  }

  std::ofstream fout(theFileName);
  fout << "// s_m = (S/rho)_material / (S/rho)_" << theReferenceName
       << " , S = G4EmCalculator::ComputeTotalDEDX , " << theEnergy/CLHEP::MeV << " MeV " << theParticleName
       << " , " << G4Version << G4endl;
  fout << "// reference " << theReferenceName << " : S/rho = " << dedxRef/(CLHEP::MeV*CLHEP::cm2/CLHEP::g) << " MeV cm2/g , I = "
       << refMate->GetIonisation()->GetMeanExcitationEnergy()/CLHEP::eV << " eV" << G4endl;
  fout << ":SPRMASS_ENER " << theEnergy/CLHEP::MeV << " " << theParticleName << G4endl;
  G4cout << "@@@ GmSPRMassTableUA: s_m at " << theEnergy/CLHEP::MeV << " MeV " << theParticleName << " relative to " << theReferenceName
	 << " -> " << theFileName << G4endl;
  for( std::set<G4String>::const_iterator ites = namesFinal.begin(); ites != namesFinal.end(); ites++ ) {
    G4Material* mate = G4Material::GetMaterial(*ites, false);
    if( !mate ) continue;
    G4double dedx = emCalc.ComputeTotalDEDX(theEnergy, part, mate) / mate->GetDensity();
    G4double sm = dedx / dedxRef;
    fout << ":MATE_SPRMASS " << mate->GetName() << " " << std::setprecision(7) << sm
	 << "  // I= " << mate->GetIonisation()->GetMeanExcitationEnergy()/CLHEP::eV << " eV" << G4endl;
    G4cout << "@@@ GmSPRMassTableUA: " << mate->GetName() << " s_m= " << std::setprecision(7) << sm
	   << " I= " << mate->GetIonisation()->GetMeanExcitationEnergy()/CLHEP::eV << " eV" << G4endl;
  }
  fout.close();
}
