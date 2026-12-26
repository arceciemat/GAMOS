#include "DicomReaderCT.hh"
#include "DICOM/DICOMBase/include/DicomVerbosity.hh"
#include "DICOM/DICOMBase/include/DicomPolygon.hh"
#include "DICOM/DICOMBase/include/DicomPolygonList.hh"
#include "DICOM/DICOMBase/include/DicomPolygonSet.hh"
#include "DICOM/DICOMBase/include/DicomMgr.hh"

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmVerbosity.hh"
#include "GamosCore/GamosReadDICOM/include/GmReadPhantomStMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"

#include "G4ThreeVector.hh"
#include "G4UIcommand.hh"
#include "CLHEP/Units/SystemOfUnits.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

#include "dcmtk/dcmdata/dcfilefo.h"
#include "dcmtk/dcmdata/dcdeftag.h"
#include "dcmtk/dcmdata/dcpixel.h"
#include "dcmtk/dcmdata/dcpxitem.h"
#include "dcmtk/dcmdata/dcpixseq.h"
#include "dcmtk/config/osconfig.h"   // make sure OS specific configuration is included 
#include "dcmtk/dcmrt/drtdose.h"    // DRTDoseIOD
using namespace std;

G4bool DicomReaderCT::bMaterialDensities = false;
std::map<G4double, G4String> DicomReaderCT::theMaterials;
std::map<G4int, G4double> DicomReaderCT::theCT2Density;
std::map<G4double, G4String> DicomReaderCT::theMaterialDensities;
std::map<G4double,G4double> DicomReaderCT::theCT2SPR;
G4double DicomReaderCT::theSPREnergy = -1.;
G4String DicomReaderCT::theSPRParticle = "";
std::map<G4String,G4double> DicomReaderCT::theMateSPRMass;
G4double DicomReaderCT::theSPRMassEnergy = -1.;
G4String DicomReaderCT::theSPRMassParticle = "";
std::vector<G4double> DicomReaderCT::theSPRThresholds;
std::vector<G4double> DicomReaderCT::theSPRMassByIndex;
std::vector<G4double> DicomReaderCT::theRhoLimByIndex;
std::vector<G4String> DicomReaderCT::theNameByIndex;
G4bool DicomReaderCT::bSPRThresholdsBuilt = false;
G4double DicomReaderCT::theSPRMidpointMaxStep = 0.05;
 
#include "CLHEP/Random/RandFlat.h"

//-----------------------------------------------------------------------------
DicomReaderCT::DicomReaderCT(DcmDataset* dset) : DicomVReaderImage(dset, DRM_CT)
{
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(debugVerb) ) G4cout << this <<"DicomReaderCT::DicomReaderCT(DcmDataset " << dset << G4endl; 
#endif
  theMateIDImage = 0;
  theMateDensImage = 0;
  bSPRConverted = false;
  
  ReadHeaderAndPixels();
  bOnlyHU = false;
}

//-----------------------------------------------------------------------------
DicomReaderCT::DicomReaderCT(G4String fName ) : DicomVReaderImage(DRM_CT)
{
  theFileName = fName;
  theMateIDImage = 0;
  theMateDensImage = 0;
  bSPRConverted = false;

#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(debugVerb) ) G4cout << "DicomReaderCT::DicomReaderCT fileName " << fName << G4endl; 
#endif
  DcmFileFormat dfile;
  if( ! (dfile.loadFile(fName.c_str())).good() ) {
    G4Exception("DicomReaderCT::ReadFile",
		"",
		FatalErrorInArgument,
		("Error reading file " + fName).c_str());
  }
  DcmDataset* dset = dfile.getDataset();
  theDataset = dset;

  ReadHeaderAndPixels();

  bOnlyHU = false;
}

//-----------------------------------------------------------------------------
DicomReaderCT::DicomReaderCT() : DicomVReaderImage(DRM_CT)
{
  theMateIDImage = 0;
  theMateDensImage = 0;
  bSPRConverted = false;

  InitialiseTo0();

  bOnlyHU = false;
}

//-----------------------------------------------------------------------------
void DicomReaderCT::DICOMCreateImages()
{
  theDicomImage = CreateImage("CT_HU", DIM_CT, true, false );

  if( bOnlyHU ) return;
  
  theMateIDImage = CreateImage("CT_MateID", DIM_G4dcmCT_MateID, false, false );
  //  G4cout << this << " DicomReaderCT::DICOMCreateImages " << theMateIDImage << G4endl;  //GDEB
  
  std::vector<G4double>* imageMateIDData = theMateIDImage->GetData();
  std::vector<G4double>* imageHUData = theDicomImage->GetData();
 
  theMateDensImage = CreateImage("CT_MateDens", DIM_G4dcmCT_MateDens, false, false );
  std::vector<G4double>* imageMateDensData = theMateDensImage->GetData();

  size_t copyNo = 0;
  size_t copyNoC = 0;
  double meanHU = 0.;
  size_t nVoxelXY = theNoVoxelsX*theNoVoxelsY;
  for( size_t iz = 0; iz < theNoVoxelsZ; iz ++ ) {
    for( size_t ir = 0; ir < theNoVoxelsY; ir += theCompression ) {
      for( size_t ic = 0; ic < theNoVoxelsX; ic += theCompression ) {
	//	size_t copyNoC = ic+ir*theNoVoxelsXC+iz*theNoVoxelsXYC;
#ifndef GAMOS_NO_VERBOSE
	if( DicomVerb(testVerb) )  G4cout << "iz " << iz << " ir " << ir << " ic " << ic << G4endl;
#endif
	meanHU = 0.;
	int isumrMax = min(ir+theCompression,theNoVoxelsY);
	int isumcMax = min(ic+theCompression,theNoVoxelsX);
	for( int isumr = ir; isumr < isumrMax; isumr ++ ) {
	  for( int isumc = ic; isumc < isumcMax; isumc ++ ) {
	    copyNo = isumc+isumr*theNoVoxelsX+iz*nVoxelXY;
	    meanHU += imageHUData->at(copyNo);
#ifndef GAMOS_NO_VERBOSE
	    if( DicomVerb(testVerb) )  G4cout << " COPYNO= " << copyNo << " HU " << imageHUData->at(copyNo) << " meanHU " << meanHU << G4endl; 
#endif
	    //      G4cout << isumr << " " << isumc << " GET mean " << meanHU << G4endl;
	  }
	}
	meanHU /= (isumrMax-ir)*(isumcMax-ic);
	//--- in SPR mode (:CT2SPR) the image holds the SPR until ConvertSPRToDensity()
	G4double meanDens = IsSPRMode() ? Hounsfield2SPR(std::round(meanHU)) : Hounsfield2density(std::round(meanHU));
	imageMateDensData->at(copyNoC) = meanDens;	
	size_t mateID = GetMaterialIndex(meanDens);
#ifndef GAMOS_NO_VERBOSE
	if( DicomVerb(testVerb) ) G4cout << copyNo << " " << iz << ":" << ir << ":" << ic << " FINAL meanHU " << meanHU << " " << meanDens << " mateID " << mateID << G4endl; 
#endif
	imageMateIDData->at(copyNoC++) = mateID;	
      }	
    }
  }

  //-  G4cout << " MATEIDIMAGE2 " << theMateIDImage->IsAutomaticOperate() << G4endl; //GDEB
  DicomVOperator* operResize = DicomMgr::GetInstance()->FindOperator("DicomOperResize");
  if( operResize ) {
    /*    GmParameterMgr* paramMgr = GmParameterMgr::GetInstance();
        if( paramMgr->IsParameterInScript("nVoxX") || paramMgr->IsParameterInScript("nVoxY") ) {
      G4Exception(" DicomReaderCT::DICOMCreateImages",
		  "",
		  FatalException,
		  "Cannot change nVoxX / nVoxY, because Hounsfield numbers have to be recalculated: use :COMPRESSION in metadata file instead");
		  }*/
  }
  
}

//-----------------------------------------------------------------------------
void DicomReaderCT::AddMaterial( std::vector<G4String> wl )
{
  if( theMaterials.size() > 0 && bMaterialDensities ) {
    G4Exception("DicomReaderCT::AddMaterial",
		"",
		FatalException,
		"Trying to add a Material with :MATE and another with :MATE_DENS, check your input file");
  }
  bMaterialDensities = false;
  theMaterials[G4UIcommand::ConvertToDouble(wl[2])] = wl[1];
}

//-----------------------------------------------------------------------------
void DicomReaderCT::AddMaterialDensity( std::vector<G4String> wl )
{
  if( theMaterialDensities.size() > 0 && !bMaterialDensities ) {
    G4Exception("DicomReaderCT::AddMaterial",
		"",
		FatalException,
		"Trying to add a Material with :MATE and another with :MATE_DENS, check your input file");
  }
  bMaterialDensities = true;
  theMaterialDensities[G4UIcommand::ConvertToDouble(wl[2])] = wl[1];
}


//-----------------------------------------------------------------------------
void DicomReaderCT::AddCT2Density( std::vector<G4String> wl)
{
  theCT2Density[GmGenUtils::GetInt(wl[1])] = GmGenUtils::GetValue(wl[2]);
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(debugVerb) ) G4cout << " AddCT2density " << theCT2Density.size() << " : " << GmGenUtils::GetInt(wl[1]) << " = " << GmGenUtils::GetValue(wl[2]) <<G4endl;
#endif

}
 
//-----------------------------------------------------------------------------
G4double DicomReaderCT::Hounsfield2density(G4int Hval)
{
  if( theCT2Density.size() == 0 ) {
    G4Exception("DicomReaderCT::Hounsfield2density",
		"",
		FatalException,
		"No :CT2D line in input file");
  }
  std::map<G4int,G4double>::const_iterator ite = theCT2Density.begin();
  G4int minHval = (*ite).first;
  if( Hval < minHval ) {
    G4Exception("DicomReaderCT::Hounsfield2density",
		"",
		FatalException,
		("Hval value too small, change input file "+std::to_string(G4int(Hval)) + " < " + std::to_string(minHval)).c_str());
  }

  ite = theCT2Density.end(); ite--;
  G4int maxHval = (*ite).first;
  if( G4int(Hval) > maxHval ) {
    G4Exception("DicomReaderCT::Hounsfield2density",
		"",
		FatalException,
		("Hval value too big, change CT2Density.dat file "+std::to_string(G4int(Hval)) + " > " + std::to_string(maxHval)).c_str());
  }
  
  G4float density = -1.;
  G4double deltaCT = 0;
  G4double deltaDensity = 0;
  
  ite = theCT2Density.upper_bound(Hval);
  std::map<G4int,G4double>::const_iterator itePrev = ite; itePrev--;
  
  deltaCT = (*ite).first - (*itePrev).first;
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(testVerb) ) G4cout << " CT2D deltaCT " << deltaCT << " " <<  (*ite).first<< " - " << (*itePrev).first << G4endl;
#endif
  deltaDensity = (*ite).second - (*itePrev).second;
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(testVerb) ) G4cout << " CT2D deltaDensity " <<deltaDensity  << " " <<  (*ite).second<< " - " << (*itePrev).second << G4endl;
#endif
  
  // interpolating linearly
  density = (*ite).second - (((*ite).first-Hval)*deltaDensity/deltaCT );
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(testVerb) ) G4cout << " density= " << density << " = " << (*ite).second << " - (( " << (*ite).first << " - " << Hval << " )* " << deltaDensity << " / " << deltaCT << G4endl;
#endif

  if(density < 0.) {
    G4Exception("DicomReaderCT::Hounsfield2Density",
		"",
		FatalException,
		G4String("@@@ Error negative density = " + std::to_string(density) + " from HV = " + std::to_string(G4int(Hval))).c_str());
  }

#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(testVerb) ) G4cout << " Hval2density " << Hval << " -> " << density << G4endl;
#endif
  
  return density;
  
}

//-----------------------------------------------------------------------------
size_t DicomReaderCT::GetMaterialIndex( G4double Hval)
{
  if( IsSPRMode() ) return GetMaterialIndexSPR(Hval);
  std::map<G4double,G4String>::iterator ite = theMaterials.upper_bound(Hval);
  if( ite == theMaterials.end() ) {
    ite--;
    G4Exception("DicomReaderCT::GetMaterialIndex",
		"",
		FatalException,
		("Hounsfield value too big, change input file "+std::to_string(Hval) + " > " + std::to_string((*ite).first)).c_str());
  }

  size_t dist = std::distance( theMaterials.begin(), ite );
  
  return  dist;
  
}


//-----------------------------------------------------------------------------
size_t DicomReaderCT::GetMaterialIndexByDensity( G4double density )
{
  std::map<G4double,G4String>::iterator ite = theMaterialDensities.upper_bound(density);
  if( ite == theMaterialDensities.end() ) {
    ite--;
    G4Exception("DicomReaderCT::GetMaterialIndexByDensity",
		"",
		FatalException,
		("Density too big, change input file "+std::to_string(density) + " > " + std::to_string((*ite).first)).c_str());
  }

  size_t dist = std::distance( theMaterialDensities.begin(), ite );
  
  return  dist;
  
}

//-----------------------------------------------------------------------------
void DicomReaderCT::RecalculateMateIDFromMateDens()
{
  size_t nVoxelX = theMateDensImage->GetNoVoxelsX();
  size_t nVoxelY = theMateDensImage->GetNoVoxelsY();
  size_t nVoxelZ = theMateDensImage->GetNoVoxelsZ();
  theMateIDImage->SetHeader(theMateDensImage);
  std::vector<G4double>* imageMateIDData = theMateIDImage->GetData();
  std::vector<G4double>* imageMateDensData = theMateDensImage->GetData();

#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(debugVerb) ) G4cout << this << " DicomReaderCT::RecalculateMateIDFromMateDens " << G4endl; 
#endif
  size_t copyNo = 0;
  for( size_t iz = 0; iz < nVoxelZ; iz ++ ) {
    for( size_t ir = 0; ir < nVoxelY; ir ++ ) {
      for( size_t ic = 0; ic < nVoxelX; ic ++ ) {
#ifndef GAMOS_NO_VERBOSE
	if( DicomVerb(testVerb) )  G4cout << "iz " << iz << " ir " << ir << " ic " << ic << G4endl; 
#endif
	G4double meanDens = imageMateDensData->at(copyNo);
	//      G4cout << ir << " " << ic << " FINAL mean " << meanDens << G4endl;
	size_t mateID = GetMaterialIndex(meanDens);
	imageMateIDData->at(copyNo++) = mateID;	
      }	
    }
  }

  //-  G4cout << " MATEIDIMAGE2 " << theMateIDImage->IsAutomaticOperate() << G4endl; //GDEB
  
}

//-----------------------------------------------------------------------------
std::map<G4double, G4String> DicomReaderCT::GetMaterials() 
{
  return theMaterials;
}

//-----------------------------------------------------------------------------
G4bool DicomReaderCT::IsMaterialDensities()
{
  return bMaterialDensities;
}

//-----------------------------------------------------------------------------
std::map<G4double, G4String> DicomReaderCT::GetMaterialDensities()
{
  return theMaterialDensities;
}

//-----------------------------------------------------------------------------
std::map<G4int, G4double> DicomReaderCT::GetCT2Density()
{
  return theCT2Density;
}

//=============================================================================
//----- HU -> SPR mode (:CT2SPR)
// The user provides HU -> SPR (relative to water) at one energy (:SPR_ENER).
// Each material i (:MATE name rho_lim_i, rho_lim_i = density at the upper HU edge of its bin)
// has a mass stopping power ratio s_m,i = (S/rho)_i/(S/rho)_water at that energy (:MATE_SPRMASS, written by GmSPRMassTableUA).
// Material selection: SPR thresholds at the middle of the overlap between consecutive materials,
//   SPR_lim_i = rho_lim_i * (s_m,i + s_m,i+1)/2
// if the relative step |s_m,i - s_m,i+1|/s_m,i is not bigger than :SPR_MIDPOINT_MAXSTEP (default 0.05);
// if it is bigger (change of tissue family, e.g. bone -> metal), the maximum SPR of material i: SPR_lim_i = rho_lim_i * s_m,i
// Voxel density: rho = SPR / s_m(material), so that Geant4 reproduces the user SPR at the SPR energy
//=============================================================================
void DicomReaderCT::AddCT2SPR( std::vector<G4String> wl )
{
  G4double hu = GmGenUtils::GetValue(wl[1]);
  if( theCT2SPR.find(hu) != theCT2SPR.end() ) {
    G4Exception("DicomReaderCT::AddCT2SPR",
		"",
		FatalErrorInArgument,
		("Repeated HU value in :CT2SPR lines: "+wl[1]).c_str());
  }
  theCT2SPR[hu] = GmGenUtils::GetValue(wl[2]);
}

//-----------------------------------------------------------------------------
void DicomReaderCT::SetSPREnergy( std::vector<G4String> wl )
{
  theSPREnergy = GmGenUtils::GetValue(wl[1]); // in MeV if no unit is given
}

//-----------------------------------------------------------------------------
void DicomReaderCT::SetSPRParticle( std::vector<G4String> wl )
{
  theSPRParticle = wl[1];
}

//-----------------------------------------------------------------------------
void DicomReaderCT::AddMaterialSPRMass( std::vector<G4String> wl )
{
  if( theMateSPRMass.find(wl[1]) != theMateSPRMass.end() ) {
    G4Exception("DicomReaderCT::AddMaterialSPRMass",
		"",
		JustWarning,
		("Material "+wl[1]+" has two :MATE_SPRMASS lines, the last one is used").c_str());
  }
  G4double sm = GmGenUtils::GetValue(wl[2]);
  if( sm <= 0. ) {
    G4Exception("DicomReaderCT::AddMaterialSPRMass",
		"",
		FatalErrorInArgument,
		("Material "+wl[1]+" has :MATE_SPRMASS <= 0 : "+wl[2]).c_str());
  }
  theMateSPRMass[wl[1]] = sm;
}

//-----------------------------------------------------------------------------
void DicomReaderCT::SetSPRMassEnergy( std::vector<G4String> wl )
{
  theSPRMassEnergy = GmGenUtils::GetValue(wl[1]);
  theSPRMassParticle = wl[2];
}

//-----------------------------------------------------------------------------
void DicomReaderCT::SetSPRMidpointMaxStep( std::vector<G4String> wl )
{
  theSPRMidpointMaxStep = GmGenUtils::GetValue(wl[1]);
}

//-----------------------------------------------------------------------------
G4double DicomReaderCT::Hounsfield2SPR(G4double Hval)
{
  if( theCT2SPR.size() < 2 ) {
    G4Exception("DicomReaderCT::Hounsfield2SPR",
		"",
		FatalException,
		"Less than two :CT2SPR lines in input file");
  }
  std::map<G4double,G4double>::const_iterator ite = theCT2SPR.begin();
  if( Hval < (*ite).first ) {
    G4Exception("DicomReaderCT::Hounsfield2SPR",
		"",
		FatalException,
		("HU value too small, change :CT2SPR lines "+std::to_string(Hval) + " < " + std::to_string((*ite).first)).c_str());
  }
  ite = theCT2SPR.end(); ite--;
  if( Hval > (*ite).first ) {
    G4Exception("DicomReaderCT::Hounsfield2SPR",
		"",
		FatalException,
		("HU value too big, change :CT2SPR lines "+std::to_string(Hval) + " > " + std::to_string((*ite).first)).c_str());
  }
  if( Hval == (*ite).first ) return (*ite).second;

  ite = theCT2SPR.upper_bound(Hval);
  std::map<G4double,G4double>::const_iterator itePrev = ite; itePrev--;
  G4double spr = (*itePrev).second + (Hval-(*itePrev).first)*((*ite).second-(*itePrev).second)/((*ite).first-(*itePrev).first);
  if( spr < 0. ) {
    G4Exception("DicomReaderCT::Hounsfield2SPR",
		"",
		FatalException,
		("Negative SPR = " + std::to_string(spr) + " from HU = " + std::to_string(Hval)).c_str());
  }
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(testVerb) ) G4cout << " Hval2SPR " << Hval << " -> " << spr << G4endl;
#endif
  return spr;
}

//-----------------------------------------------------------------------------
G4double DicomReaderCT::HUOfSPR( G4double spr )
{
  //--- inverse of :CT2SPR (first segment that contains spr); returns DBL_MAX if not found
  std::map<G4double,G4double>::const_iterator ite = theCT2SPR.begin();
  std::map<G4double,G4double>::const_iterator itePrev = ite;
  for( ite++; ite != theCT2SPR.end(); ite++, itePrev++ ) {
    G4double s1 = (*itePrev).second;
    G4double s2 = (*ite).second;
    if( (spr-s1)*(spr-s2) <= 0. && s1 != s2 ) {
      return (*itePrev).first + (spr-s1)*((*ite).first-(*itePrev).first)/(s2-s1);
    }
  }
  return DBL_MAX;
}

//-----------------------------------------------------------------------------
void DicomReaderCT::BuildSPRThresholds()
{
  if( bSPRThresholdsBuilt ) return;
  bSPRThresholdsBuilt = true;

  if( !theCT2Density.empty() ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		FatalErrorInArgument,
		"Both :CT2D (HU->density) and :CT2SPR (HU->SPR) lines found, use only one of them");
  }
  if( bMaterialDensities ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		FatalErrorInArgument,
		":CT2SPR cannot be used with :MATE_DENS, use :MATE lines");
  }
  if( theMaterials.empty() ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		FatalErrorInArgument,
		"No :MATE lines in input file");
  }

  //--- energy and particle of the SPR curve and of the s_m table must be the same
  if( theSPRParticle == "" ) theSPRParticle = "proton";
  if( theSPREnergy < 0. ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		JustWarning,
		"No :SPR_ENER line: the energy of the :CT2SPR curve cannot be checked against the energy of the :MATE_SPRMASS values");
  }
  if( theSPRMassEnergy < 0. ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		JustWarning,
		"No :SPRMASS_ENER line: the energy of the :MATE_SPRMASS values is unknown and cannot be checked");
  }
  if( theSPREnergy >= 0. && theSPRMassEnergy >= 0. ) {
    if( fabs(theSPREnergy-theSPRMassEnergy) > 1.e-3*theSPREnergy || theSPRParticle != theSPRMassParticle ) {
      G4Exception("DicomReaderCT::BuildSPRThresholds",
		  "",
		  FatalErrorInArgument,
		  ("The :MATE_SPRMASS values were calculated for " + GmGenUtils::ftoa(theSPRMassEnergy/CLHEP::MeV) + " MeV " + theSPRMassParticle
		   + ", but the :CT2SPR curve is for " + GmGenUtils::ftoa(theSPREnergy/CLHEP::MeV) + " MeV " + theSPRParticle
		   + ". Recalculate them with GmSPRMassTableUA").c_str());
    }
  }

  //--- s_m of each material, in the order of theMaterials (ordered by density limit)
  G4String missing;
  std::map<G4double,G4String>::const_iterator ite;
  for( ite = theMaterials.begin(); ite != theMaterials.end(); ite++ ) {
    std::map<G4String,G4double>::const_iterator itesm = theMateSPRMass.find((*ite).second);
    if( itesm == theMateSPRMass.end() ) {
      missing += " " + (*ite).second;
      continue;
    }
    theRhoLimByIndex.push_back( (*ite).first );
    theNameByIndex.push_back( (*ite).second );
    theSPRMassByIndex.push_back( (*itesm).second );
  }
  if( missing != "" ) {
    G4Exception("DicomReaderCT::BuildSPRThresholds",
		"",
		FatalErrorInArgument,
		("No :MATE_SPRMASS value for materials:" + missing + " . Calculate them with GmSPRMassTableUA (use 1 explicitly if you really want SPR = density)").c_str());
  }

  //--- SPR thresholds: middle of the overlap at each boundary, or maximum SPR of the lower material if the s_m step is big
  size_t nMate = theNameByIndex.size();
  std::vector<G4bool> bMidpoint;
  for( size_t ii = 0; ii < nMate; ii++ ) {
    G4double sm = theSPRMassByIndex[ii];
    G4double smNext = (ii+1 < nMate) ? theSPRMassByIndex[ii+1] : sm;
    G4bool bMid = fabs(sm-smNext)/sm <= theSPRMidpointMaxStep;
    bMidpoint.push_back(bMid);
    theSPRThresholds.push_back( bMid ? theRhoLimByIndex[ii] * 0.5*(sm+smNext) : theRhoLimByIndex[ii] * sm );
  }

  //--- report
  if( DicomVerb(warningVerb) ) {
    G4cout << G4endl << "@@@ DicomReaderCT: HU -> SPR mode (:CT2SPR). SPR curve energy: ";
    if( theSPREnergy >= 0. ) {
      G4cout << theSPREnergy/CLHEP::MeV << " MeV " << theSPRParticle;
    } else {
      G4cout << "UNKNOWN";
    }
    G4cout << " ; s_m table energy: ";
    if( theSPRMassEnergy >= 0. ) {
      G4cout << theSPRMassEnergy/CLHEP::MeV << " MeV " << theSPRMassParticle;
    } else {
      G4cout << "UNKNOWN";
    }
    G4cout << G4endl
	   << "@@@ SPR threshold = rho_lim * (s_m + s_m_next)/2 (MID), or rho_lim * s_m (MAX) if |s_m - s_m_next|/s_m > " << theSPRMidpointMaxStep << " (:SPR_MIDPOINT_MAXSTEP)" << G4endl
	   << "@@@ OVERLAP = SPR range at the upper edge that both materials can give ; HU_EDGE = HU of SPR threshold in :CT2SPR" << G4endl
	   << "@@@ MATERIAL  RHO_LIM  S_M  SPR_THRESHOLD RULE  OVERLAP_LOW OVERLAP_HIGH (%)  HU_EDGE" << G4endl;
    for( size_t ii = 0; ii < nMate; ii++ ) {
      G4cout << "@@@ " << theNameByIndex[ii] << " " << theRhoLimByIndex[ii] << " " << theSPRMassByIndex[ii] << " " << theSPRThresholds[ii]
	     << (bMidpoint[ii] ? " MID" : " MAX");
      if( ii+1 < nMate ) {
	G4double s1 = theRhoLimByIndex[ii]*theSPRMassByIndex[ii];
	G4double s2 = theRhoLimByIndex[ii]*theSPRMassByIndex[ii+1];
	G4cout << " " << std::min(s1,s2) << " " << std::max(s1,s2) << " (" << 100.*fabs(s1-s2)/theSPRThresholds[ii] << " %)";
      } else {
	G4cout << " - - (-)";
      }
      G4double huEdge = HUOfSPR(theSPRThresholds[ii]);
      if( huEdge != DBL_MAX ) {
	G4cout << " " << huEdge;
      } else {
	G4cout << " OUT_OF_CT2SPR";
      }
      G4cout << G4endl;
    }
  }

  //--- thresholds must increase
  for( size_t ii = 1; ii < nMate; ii++ ) {
    if( theSPRThresholds[ii] <= theSPRThresholds[ii-1] ) {
      G4Exception("DicomReaderCT::BuildSPRThresholds",
		  "",
		  FatalErrorInArgument,
		  ("SPR threshold of material " + theNameByIndex[ii] + " = " + GmGenUtils::ftoa(theSPRThresholds[ii])
		   + " is not bigger than the one of " + theNameByIndex[ii-1] + " = " + GmGenUtils::ftoa(theSPRThresholds[ii-1])
		   + " . Check :MATE densities and :MATE_SPRMASS values").c_str());
    }
  }

}

//-----------------------------------------------------------------------------
size_t DicomReaderCT::GetMaterialIndexSPR( G4double spr )
{
  BuildSPRThresholds();
  std::vector<G4double>::const_iterator ite = std::upper_bound(theSPRThresholds.begin(), theSPRThresholds.end(), spr);
  if( ite == theSPRThresholds.end() ) {
    G4Exception("DicomReaderCT::GetMaterialIndexSPR",
		"",
		FatalException,
		("SPR value too big, add a material with a higher :MATE value: " + std::to_string(spr) + " >= " + std::to_string(theSPRThresholds.back())).c_str());
  }
  return std::distance( std::vector<G4double>::const_iterator(theSPRThresholds.begin()), ite );
}

//-----------------------------------------------------------------------------
void DicomReaderCT::ConvertSPRToDensity()
{
  if( !IsSPRMode() || bSPRConverted || theMateDensImage == 0 ) return;
  bSPRConverted = true;
  BuildSPRThresholds();

  std::vector<G4double>* dataDens = theMateDensImage->GetData();
  std::vector<G4double>* dataID = theMateIDImage->GetData();
  if( dataDens->size() != dataID->size() ) {
    G4Exception("DicomReaderCT::ConvertSPRToDensity",
		"",
		FatalException,
		("Material ID and density images have different number of voxels " + std::to_string(dataID->size()) + " != " + std::to_string(dataDens->size())).c_str());
  }

  size_t nMate = theNameByIndex.size();
  std::vector<size_t> nVox(nMate,0);
  std::vector<G4double> sprMin(nMate,DBL_MAX), sprMax(nMate,-DBL_MAX);
  std::vector<G4double> rhoMin(nMate,DBL_MAX), rhoMax(nMate,-DBL_MAX), rhoSum(nMate,0.);
  for( size_t iv = 0; iv < dataDens->size(); iv++ ) {
    size_t id = size_t(dataID->at(iv)+0.5);
    if( id >= nMate ) {
      G4Exception("DicomReaderCT::ConvertSPRToDensity",
		  "",
		  FatalException,
		  ("Wrong material ID " + std::to_string(id) + " in voxel " + std::to_string(iv)).c_str());
    }
    G4double spr = dataDens->at(iv);
    G4double rho = spr / theSPRMassByIndex[id];
    dataDens->at(iv) = rho;
    nVox[id]++;
    sprMin[id] = std::min(sprMin[id],spr);
    sprMax[id] = std::max(sprMax[id],spr);
    rhoMin[id] = std::min(rhoMin[id],rho);
    rhoMax[id] = std::max(rhoMax[id],rho);
    rhoSum[id] += rho;
  }

  //--- report: compare densities obtained with the density range of each material (from :MATE density limits)
  if( DicomVerb(warningVerb) ) {
    G4cout << G4endl << "@@@ DicomReaderCT: SPR converted to density, rho = SPR / s_m. RHO_RANGE = :MATE density limits of the material ; RATIO = RHO_MEAN / middle of RHO_RANGE" << G4endl
	   << "@@@ MATERIAL  N_VOXELS  SPR_MIN SPR_MAX  RHO_MIN RHO_MEAN RHO_MAX  RHO_RANGE  RATIO" << G4endl;
    for( size_t ii = 0; ii < nMate; ii++ ) {
      G4double rhoLow = (ii == 0) ? 0. : theRhoLimByIndex[ii-1];
      G4cout << "@@@ " << theNameByIndex[ii] << " " << nVox[ii];
      if( nVox[ii] == 0 ) {
	G4cout << " - - - - - " << rhoLow << "-" << theRhoLimByIndex[ii] << " -" << G4endl;
	continue;
      }
      G4double rhoMean = rhoSum[ii]/nVox[ii];
      G4double ratio = rhoMean / (0.5*(rhoLow+theRhoLimByIndex[ii]));
      G4cout << " " << sprMin[ii] << " " << sprMax[ii]
	     << " " << rhoMin[ii] << " " << rhoMean << " " << rhoMax[ii]
	     << " " << rhoLow << "-" << theRhoLimByIndex[ii] << " " << ratio;
      if( ii != 0 && (rhoMean < 0.95*rhoLow || rhoMean > 1.05*theRhoLimByIndex[ii]) ) G4cout << "  <-- CHECK: mean density more than 5% outside the material density range";
      G4cout << G4endl;
    }
  }
}
