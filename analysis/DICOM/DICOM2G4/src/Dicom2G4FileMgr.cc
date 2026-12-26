#include "Dicom2G4FileMgr.hh"

#include "DICOM/DICOMBase/include/DicomVImage.hh"
#include "DICOM/DICOMBase/include/DicomParameterMgr.hh"
#include "DICOM/DICOMBase/include/DicomMgr.hh"
#include "DICOM/DICOMBase/include/DicomOperCompressXY.hh"
#include "DICOM/DICOMReaders/include/DicomOperResize.hh"
#include "DICOM/DICOMBase/include/DicomVerbosity.hh"

#include "DICOM/DICOMReaders/include/DicomVReaderImage.hh"
#include "DICOM/DICOMReaders/include/DicomReaderMgr.hh"
#include "DICOM/DICOMReaders/include/DicomReaderCT.hh"
#include "DICOM/DICOMReaders/include/DicomReaderNM.hh"
#include "DICOM/DICOMReaders/include/DicomReaderRTDose.hh"
#include "DICOM/DICOMReaders/include/DicomReaderRTStruct.hh"
#include "DICOM/DICOMReaders/include/DicomReaderInterfile.hh"

#include "DICOM/DICOM2G4/include/DicomReaderRTPlan.hh"
#include "DICOM/DICOM2G4/include/DicomReaderRTIonPlan.hh"

#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"

#include "G4RunManager.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4VModularPhysicsList.hh"
#include "G4EmStandardPhysics.hh"
#include "G4EmStandardPhysics_option1.hh"
#include "G4EmStandardPhysics_option2.hh"
#include "G4EmStandardPhysics_option3.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4EmLivermorePhysics.hh"
#include "G4EmPenelopePhysics.hh"
#include "G4EmCalculator.hh"
#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleTable.hh"
#include "G4tgrFileReader.hh"
#include "G4tgbMaterialMgr.hh"
#include "G4Version.hh"
#include "CLHEP/Units/SystemOfUnits.h"
#include <iomanip>

#include "dcmtk/dcmdata/dcdeftag.h"
#include "dcmtk/dcmdata/dcuid.h"

Dicom2G4FileMgr* Dicom2G4FileMgr::theInstance = 0;

//-----------------------------------------------------------------------------
Dicom2G4FileMgr* Dicom2G4FileMgr::GetInstance()
{
  if( !theInstance ) {
    theInstance = new Dicom2G4FileMgr;
  }
  return theInstance;
}

//-----------------------------------------------------------------------------
Dicom2G4FileMgr::Dicom2G4FileMgr()
{
  fCompression = 1.;
  theStructureNCheck = 4;
  
  theDicomMgr = DicomMgr::GetInstance();

  bIsInterfile = false;
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::Convert( G4String fileName )
{
  bFileOutByUser = false;
  std::vector<G4String> wl; 
  //----- Open file
  GmFileIn fin = GmFileIn::GetInstance(fileName, true);
  if( DicomVerb(warningVerb) ) G4cout << "@@@@@@@ Reading FILE: " << fileName << G4endl;

  //----- Read metadata 
  int ii;
  for( ii = 0;; ii++) {
    if( ! fin.GetWordsInLine(wl) ) break;
    if( wl[0] == ":COMPRESSION" ) {
      CheckNColumns(wl,2);
      SetCompression(wl[1]);
    } else if( wl[0] == ":FILE" ) {
      CheckNColumns(wl,2);
      if( DicomVerb(warningVerb) ) G4cout << "@@@@@@@ Reading FILE: " << wl[1]  << G4endl;
      AddFile(wl[1]);
    } else if( wl[0] == ":FILE_IF" ) {
      CheckNColumns(wl,2);
      if( DicomVerb(warningVerb) ) G4cout << "@@@@@@@ Reading FILE: " << wl[1]  << G4endl;
      bIsInterfile = true;
      AddFileInterfile(wl[1]);
    } else if( wl[0] == ":FILE_OUT" ) {
      CheckNColumns(wl,2);
      theFileOutName = wl[1];
      bFileOutByUser = true;
    } else if( wl[0] == ":MATE_DENS" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddMaterialDensity(wl);
    } else if( wl[0] == ":MATE" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddMaterial(wl);
    } else if( wl[0] == ":CT2D" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddCT2Density(wl);
      //----- HU -> SPR mode
    } else if( wl[0] == ":CT2SPR" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddCT2SPR(wl);
    } else if( wl[0] == ":SPR_ENER" ) {
      CheckNColumns(wl,2);
      DicomReaderCT::SetSPREnergy(wl);
    } else if( wl[0] == ":SPR_PARTICLE" ) {
      CheckNColumns(wl,2);
      DicomReaderCT::SetSPRParticle(wl);
    } else if( wl[0] == ":MATE_SPRMASS" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddMaterialSPRMass(wl);
    } else if( wl[0] == ":SPRMASS_ENER" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::SetSPRMassEnergy(wl);
    } else if( wl[0] == ":SPR_GEOM" ) {
      CheckNColumns(wl,2);
      theSPRGeomFiles.push_back(wl[1]);
    } else if( wl[0] == ":SPR_EM_PHYSICS" ) {
      CheckNColumns(wl,2);
      theSPREMPhysics = wl[1];
    } else if( wl[0] == ":SPR_MIDPOINT_MAXSTEP" ) {
      CheckNColumns(wl,2);
      DicomReaderCT::SetSPRMidpointMaxStep(wl);
    } else if( wl[0] == ":SPRMASS_FILE" ) {
      CheckNColumns(wl,2);
      ReadSPRMassFile(wl[1]);
    } else {      
      G4Exception("Dicom2G4FileMgr::Convert",
		  "",
		  FatalErrorInArgument,
		  G4String("UNKNOWN TAG IN FILE  "+wl[0]).c_str());
    }
    
  }

  //----- HU -> SPR mode: compute s_m of the materials
  if( DicomReaderCT::IsSPRMode() && theSPRGeomFiles.size() != 0 ) {
    ComputeSPRMass();
  } else if( theSPRGeomFiles.size() != 0 ) {
    G4Exception("Dicom2G4FileMgr::Convert",
		"",
		JustWarning,
		":SPR_GEOM given without :CT2SPR lines, it is ignored");
  }

  //----- Process files
  ProcessFiles();
  
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::ReadSPRMassFile( G4String fileName )
{
  //----- File written by GmSPRMassTableUA: :SPRMASS_ENER and :MATE_SPRMASS lines
  GmFileIn fin = GmFileIn::GetInstance(fileName, true);
  std::vector<G4String> wl;
  for( ;; ) {
    if( ! fin.GetWordsInLine(wl) ) break;
    if( wl[0] == ":MATE_SPRMASS" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::AddMaterialSPRMass(wl);
    } else if( wl[0] == ":SPRMASS_ENER" ) {
      CheckNColumns(wl,3);
      DicomReaderCT::SetSPRMassEnergy(wl);
    } else {
      G4Exception("Dicom2G4FileMgr::ReadSPRMassFile",
		  "",
		  FatalErrorInArgument,
		  G4String("UNKNOWN TAG IN FILE " + fileName + " : " + wl[0] + " (only :MATE_SPRMASS and :SPRMASS_ENER are allowed)").c_str());
    }
  }
  fin.Close();
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::CheckNColumns(std::vector<G4String> wl, size_t vsizeTh )
{
  if( wl.size() != vsizeTh ) {
    G4cerr << " Reading line " << G4endl;
    for( size_t ii = 0; ii < wl.size(); ii++){
      G4cerr << wl[ii] << " ";
    }
    G4cerr << G4endl;
    G4Exception("DICOM2G4",
		"",
		FatalErrorInArgument,
		("Wrong number of columns in line " + std::to_string(wl.size()) + " <> " + std::to_string(vsizeTh)).c_str());
  }

}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::SetCompression( G4String fComp )
{
  fCompression = GmGenUtils::GetValue(fComp);
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::AddFile( G4String fileName )
{
  DcmFileFormat dfile;
  if( ! (dfile.loadFile(fileName.c_str())).good() ) {
    G4Exception("DicomHandler::ReadFile",
		"",
		FatalErrorInArgument,
		("Error reading file " + fileName).c_str());
  }
  DcmDataset* dset = dfile.getDataset();
  //  G4cout << " Dicom2G4FileMgr dset " << dset << " " << fileName << G4endl; //GDEB
  OFString dModality;
  // https://wiki.cancerimagingarchive.net/display/Public/DICOM+Modality+Abbreviations
  if( !dset->findAndGetOFString(DCM_Modality,dModality).good() ) {
    G4Exception("DicomHandler::ReadData ",
		"",
		FatalException,
		" Have not read Modality");
  }

  OFString sopClassUID;
  if( !dset->findAndGetOFString(DCM_SOPClassUID,sopClassUID).good() ) {
    G4Exception("Dicom2G4FileMgr::ReadData ",
		"",
		FatalException,
		" Have not read SOPClassUID");
  }
  
  if( sopClassUID == UID_CTImageStorage 
    || sopClassUID == UID_RTImageStorage
    || sopClassUID == UID_EnhancedCTImageStorage ) { 
    //  if( dModality == "CT" ) {
    DicomReaderCT* df = new DicomReaderCT(dset);
    if( fCompression != 1 ) df->SetCompression( fCompression );
    //G4cout << " CT IMAGE " << df->GetImage() << " nZ " << df->GetImage()->GetNoVoxelsZ() << G4endl;//GDEB
    G4cout << " CT IMAGE " << df->GetImage() << G4endl;
    
  } else if( sopClassUID == UID_NuclearMedicineImageStorage
	     || sopClassUID == UID_PositronEmissionTomographyImageStorage 
	     || sopClassUID == UID_EnhancedPETImageStorage ) {   
    //  } else if( dModality == "PT" ) {
    //  } else if( dModality == "NM" ) {
    DicomReaderNM* df = new DicomReaderNM(dset);
    if( fCompression != 1 ) df->SetCompression( fCompression );
  } else if( sopClassUID == UID_RTDoseStorage ) {
    //  } else if( dModality == "RTDose" ) {
    DicomReaderRTDose* df = new DicomReaderRTDose(dset);
    if( fCompression != 1 ) df->SetCompression( fCompression );
  } else if( sopClassUID == UID_RTStructureSetStorage ) {
    //  } else if( dModality == "RTStruct" ) {     
    new DicomReaderRTStruct(dset);
  } else if( sopClassUID == UID_RTPlanStorage ) {
 //  } else if( dModality == "RTPlan" ) {
    DicomReaderRTPlan* df = new DicomReaderRTPlan(dset);
    df->SetFileName( fileName );
  } else if( sopClassUID == UID_RTIonPlanStorage ) {
 //  } else if( dModality == "RTIonPlan" ) {
    DicomReaderRTIonPlan* df = new DicomReaderRTIonPlan(dset);
    df->SetFileName( fileName );
  } else {
    G4Exception("DicomHandler::ReadData ",
		"",
		FatalException,
		(G4String("File is not of type CT or NM or RTStruct or RTPlan or RTIonPLAN, but: ") + sopClassUID).c_str());
  }
  
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::AddFileInterfile( G4String fileName )
{
  DicomReaderInterfile* df = new DicomReaderInterfile(fileName);
  if( fCompression != 1 ) df->SetCompression( fCompression );

}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::ProcessFiles()
{
  theReaderMgr = DicomReaderMgr::GetInstance();
  if( theReaderMgr->GetNofReaders() == 0 ) {
    G4Exception("Dicom2G4FileMgr::ProcessFiles",
		"",
		FatalException,
		"no :FILE provided in metadata file");
  }    

  theReaderMgr->CreateImages();
  
  std::vector<DicomVReaderImage*> CTReaders = theReaderMgr->GetImageReaders(DRM_CT, false);
  theCTReaderAll = 0;
  //  G4cout << " GDEB Dicom2G4FileMgr::ProcessFiles " << CTReaders.size() << G4endl; //GDEB
  if( CTReaders.size() != 0 ) theCTReaderAll = (DicomReaderCT*)CTReaders[0];

  //  G4cout << "GDEB Dicom2G4FileMgr::ProcessFiles  " << CTReaders[0] << " " << theCTReaderAll << G4endl;  //GDEB
  std::vector<DicomVReaderImage*> NMReaders = theReaderMgr->GetImageReaders(DRM_NM, false);
  theNMReaderAll = 0;
  if( NMReaders.size() != 0 ) theNMReaderAll = (DicomReaderNM*)NMReaders[0];

  std::vector<DicomVReaderImage*> RTDoseReaders = theReaderMgr->GetImageReaders(DRM_RTDose, false);
  theRTDoseReaderAll = 0;
  if( RTDoseReaders.size() != 0 ) theRTDoseReaderAll = (DicomReaderRTDose*)RTDoseReaders[0];
  //  G4cout << theRTDoseReaderAll << " Dicom2G4FileMgr DicomReaderRTDose RTDoseReaders " << RTDoseReaders[0] << " IMAGE " << theRTDoseReaderAll->GetImage() << G4endl; //GDEB

  std::vector<DicomVReader*> RTStructReaders = theReaderMgr->GetReaders(DRM_RTStruct, false);
  theRTStructReader = 0;
  if( RTStructReaders.size() != 0 ) theRTStructReader = (DicomReaderRTStruct*)RTStructReaders[0];
  if( RTStructReaders.size() > 1 ) {
    G4Exception("Dicom2G4FileMgr::ProcessFiles",
		"",
		FatalException,
		"more than one RTStruct file");
  }

  std::vector<DicomVReader*> RTPlanReaders = theReaderMgr->GetReaders(DRM_RTPlan,false);
  theRTPlanReader = 0;
  if( RTPlanReaders.size() != 0 ) theRTPlanReader = (DicomReaderRTPlan*)RTPlanReaders[0];

  std::vector<DicomVReader*> RTIonPlanReaders = theReaderMgr->GetReaders(DRM_RTIonPlan,false);
  theRTIonPlanReader = 0;
  if( RTIonPlanReaders.size() != 0 ) theRTIonPlanReader = (DicomReaderRTIonPlan*)RTIonPlanReaders[0];
  
  std::vector<DicomVReaderImage*> IFReaders = theReaderMgr->GetImageReaders(DRM_Interfile, false);
  theIFReaderAll = 0;
  //  G4cout << " GDEB Dicom2G4FileMgr::ProcessFiles " << CTReaders.size() << G4endl; //GDEB
  if( IFReaders.size() != 0 ) {
      if( theCTReaderAll != 0 ){
	G4Exception("Dicom2G4FileMgr::ProcessFiles",
		    "",
		    FatalException,
		    "There cannot be a CT file and a Interfile file");
      }
      
      theIFReaderAll = (DicomReaderInterfile*)IFReaders[0];
  }
  
  DicomMgr::GetInstance()->OperateAll();

  //----- HU -> SPR mode: the density image holds the SPR until here; convert it to density with the material of each voxel
  if( theCTReaderAll != 0 ) theCTReaderAll->ConvertSPRToDensity();

  DumpToTextFile();

}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::DumpToTextFile()
{
  if( theCTReaderAll != 0 ) {
    if( !bFileOutByUser ) theFileOutName = "testCT.g4dcm";
    if( DicomVerb(warningVerb) ) G4cout << " Dicom2G4FileMgr::Dumping CT To Text File " << theFileOutName << G4endl;
    std::ofstream fout(theFileOutName);
    
#ifndef WIN32
    if( !DicomReaderCT::IsMaterialDensities() ) {
      static std::map<G4double, G4String> materials = DicomReaderCT::GetMaterials();
#else
    if( !theCTReaderAll->IsMaterialDensities()) {
      static std::map<G4double, G4String> materials = theCTReaderAll->GetMaterials();
#endif
      fout << materials.size() << std::endl;
      std::map<G4double,G4String>::const_iterator ite;
      G4int ii = 0;
      for(ite = materials.begin(); ite != materials.end(); ite++, ii++){
	fout << ii << " \"" << (*ite).second << "\"" << std::endl;
      }
      //      if( DicomVerb(warningVerb) ) G4cout << " DUMPED MATE IDS " << materials.size() << G4endl;
    } else {
#ifndef WIN32
      static std::map<G4double, G4String> materialDensities = DicomReaderCT::GetMaterialDensities();
#else
      static std::map<G4double, G4String> materialDensities = theCTReaderAll->GetMaterialDensities();
#endif
      fout << materialDensities.size() << std::endl;
      std::map<G4double,G4String>::const_iterator ite;
      G4int ii = 0;
      for(ite = materialDensities.begin(); ite != materialDensities.end(); ite++, ii++){
	fout << ii << " \"" << (*ite).second << "\"" << std::endl;
      }
      
      //      G4cout << " DUMPED MATE DENS " << materialDensities.size() << G4endl; //GDEB
    }
    
    DicomVImage* imageDicomMateID = theCTReaderAll->GetMateIDImage();
    //    G4cout << "GDEB Dicom2G4FileMgr::DumpToTextFile  " << theCTReaderAll << " : " << imageDicomMateID << G4endl;  //GDEB
    imageDicomMateID->DumpHeaderToTextFile( fout );
    imageDicomMateID->DumpDataToTextFile( fout );
    
    DicomVImage* imageDicomMateDens = theCTReaderAll->GetMateDensImage();
    imageDicomMateDens->DumpDataToTextFile( fout, true );
    
    if( theRTStructReader != 0 ) {
      DicomVImage* imageDicomStructures = theRTStructReader->GetStructImage();
      imageDicomStructures->DumpDataToTextFile( fout );
      std::map<G4int,DicomROI*> rois = theRTStructReader->GetROIs();
      std::map<G4int,DicomROI*>::const_iterator iter; 
      for( iter = rois.begin(); iter != rois.end(); iter++ ) {
	DicomROI* roi = (*iter).second;
	fout << roi->GetNumber() << " \"" << roi->GetName() << "\"" <<G4endl;
      }
    }
    
    fout.close();
  }
    
  if( theNMReaderAll != 0 ) {
    if( !bFileOutByUser ) theFileOutName = "testNM.g4dcm";
    if( DicomVerb(warningVerb) ) G4cout << " Dicom2G4FileMgr::Dumping NM To Text File " << theFileOutName << G4endl;
    std::ofstream fout(theFileOutName);
    DicomVImage* imageDicomNM = theNMReaderAll->GetImage();
    imageDicomNM->DumpHeaderToTextFile( fout );
    imageDicomNM->DumpDataToTextFile( fout );
  }

  if( theRTDoseReaderAll != 0 ) {
    if( !bFileOutByUser ) theFileOutName = "testDose.g4dcm";
    if( DicomVerb(warningVerb) ) G4cout << " Dicom2G4FileMgr::Dumping RTDose To Text File " << theFileOutName << G4endl;
    std::ofstream fout(theFileOutName);
    DicomVImage* imageDicomRTDose = theRTDoseReaderAll->GetImage();
    imageDicomRTDose->DumpHeaderToTextFile( fout );
    imageDicomRTDose->DumpDataToTextFile( fout );

    if( !bFileOutByUser ) {
      theFileOutName = "testDose.sqdose";
    } else {
      theFileOutName += ".sqdose";
    }
    FILE* foutf = fopen((theFileOutName).c_str(),"wb");
    imageDicomRTDose->DumpToSqdoseFile( foutf);

  }

  if( theRTPlanReader != 0 ) {
    theRTPlanReader->SetControlPointMetersets();
    theRTPlanReader->DumpToFile();
  }

  if( theRTIonPlanReader != 0 ) {
    theRTIonPlanReader->SetControlPointMetersets();
    theRTIonPlanReader->DumpToFile();
  }

  if( theIFReaderAll != 0 ) {
    if( !bFileOutByUser ) theFileOutName = "testCT.g4dcm";
    if( DicomVerb(warningVerb) ) G4cout << " Dicom2G4FileMgr::Dumping CT To Text File " << theFileOutName << G4endl;
    std::ofstream fout(theFileOutName);
    
#ifndef WIN32
    if( !DicomReaderCT::IsMaterialDensities() ) {
      static std::map<G4double, G4String> materials = DicomReaderCT::GetMaterials();
#else
    if( !theCTReaderAll->IsMaterialDensities()) {
      static std::map<G4double, G4String> materials = theCTReaderAll->GetMaterials();
#endif
      fout << materials.size() << std::endl;
      std::map<G4double,G4String>::const_iterator ite;
      G4int ii = 0;
      for(ite = materials.begin(); ite != materials.end(); ite++, ii++){
	fout << ii << " \"" << (*ite).second << "\"" << std::endl;
      }
      //      if( DicomVerb(warningVerb) ) G4cout << " DUMPED MATE IDS " << materials.size() << G4endl;
    } else {
#ifndef WIN32
      static std::map<G4double, G4String> materialDensities = DicomReaderCT::GetMaterialDensities();
#else
      static std::map<G4double, G4String> materialDensities = theCTReaderAll->GetMaterialDensities();
#endif
      fout << materialDensities.size() << std::endl;
      std::map<G4double,G4String>::const_iterator ite;
      G4int ii = 0;
      for(ite = materialDensities.begin(); ite != materialDensities.end(); ite++, ii++){
	fout << ii << " \"" << (*ite).second << "\"" << std::endl;
      }
      
      //      G4cout << " DUMPED MATE DENS " << materialDensities.size() << G4endl; //GDEB
    }
    
    DicomVImage* imageDicomMateID = theCTReaderAll->GetMateIDImage();
    //    G4cout << "GDEB Dicom2G4FileMgr::DumpToTextFile  " << theCTReaderAll << " : " << imageDicomMateID << G4endl;  //GDEB
    imageDicomMateID->DumpHeaderToTextFile( fout );
    imageDicomMateID->DumpDataToTextFile( fout );
    
    DicomVImage* imageDicomMateDens = theCTReaderAll->GetMateDensImage();
    imageDicomMateDens->DumpDataToTextFile( fout, true );
    
    if( theRTStructReader != 0 ) {
      DicomVImage* imageDicomStructures = theRTStructReader->GetStructImage();
      imageDicomStructures->DumpDataToTextFile( fout );
      std::map<G4int,DicomROI*> rois = theRTStructReader->GetROIs();
      std::map<G4int,DicomROI*>::const_iterator iter; 
      for( iter = rois.begin(); iter != rois.end(); iter++ ) {
	DicomROI* roi = (*iter).second;
	fout << roi->GetNumber() << " \"" << roi->GetName() << "\"" <<G4endl;
      }
    }
    
    fout.close();
  }

}


//=============================================================================
//----- HU -> SPR mode: s_m of each :MATE material, computed with Geant4
namespace {
  class SPRWorld : public G4VUserDetectorConstruction {
  public:
    G4VPhysicalVolume* Construct() override {
      G4Material* vac = G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic");
      G4Box* box = new G4Box("SPRWorld",1.*CLHEP::m,1.*CLHEP::m,1.*CLHEP::m);
      G4LogicalVolume* lv = new G4LogicalVolume(box,vac,"SPRWorld");
      return new G4PVPlacement(0,G4ThreeVector(),lv,"SPRWorld",0,false,0);
    }
  };
  class SPRPhysics : public G4VModularPhysicsList {
  public:
    SPRPhysics( const G4String& opt ) {
      SetVerboseLevel(0);
      if( opt == "opt0" || opt == "standard" ) {
	RegisterPhysics(new G4EmStandardPhysics(0));
      } else if( opt == "opt1" ) {
	RegisterPhysics(new G4EmStandardPhysics_option1(0));
      } else if( opt == "opt2" ) {
	RegisterPhysics(new G4EmStandardPhysics_option2(0));
      } else if( opt == "opt3" ) {
	RegisterPhysics(new G4EmStandardPhysics_option3(0));
      } else if( opt == "opt4" ) {
	RegisterPhysics(new G4EmStandardPhysics_option4(0));
      } else if( opt == "livermore" ) {
	RegisterPhysics(new G4EmLivermorePhysics(0));
      } else if( opt == "penelope" ) {
	RegisterPhysics(new G4EmPenelopePhysics(0));
      } else {
	G4Exception("Dicom2G4FileMgr::ComputeSPRMass",
		    "",
		    FatalErrorInArgument,
		    ("Unknown :SPR_EM_PHYSICS " + opt + " , options are: opt0 (= standard), opt1, opt2, opt3, opt4, livermore, penelope").c_str());
      }
    }
  };
}

//-----------------------------------------------------------------------------
void Dicom2G4FileMgr::ComputeSPRMass()
{
  G4double energy = DicomReaderCT::GetSPREnergy();
  G4String partName = DicomReaderCT::GetSPRParticle();
  if( energy <= 0. ) {
    G4Exception("Dicom2G4FileMgr::ComputeSPRMass",
		"",
		FatalErrorInArgument,
		":SPR_GEOM needs the energy of the :CT2SPR curve, add a line :SPR_ENER, e.g. :SPR_ENER 219*MeV");
  }

  //--- read the material files (before G4tgbMaterialMgr is created, as it copies the materials when created)
  G4tgrFileReader* tgrReader = G4tgrFileReader::GetInstance();
  for( size_t ii = 0; ii < theSPRGeomFiles.size(); ii++ ) {
    tgrReader->AddTextFile(theSPRGeomFiles[ii]);
  }
  tgrReader->ReadFiles();

  //--- build the :MATE materials
  std::map<G4double, G4String> mates = DicomReaderCT::GetMaterials();
  std::vector<G4Material*> g4mates;
  G4String missing;
  for( std::map<G4double, G4String>::const_iterator ite = mates.begin(); ite != mates.end(); ite++ ) {
    G4String name = (*ite).second;
    if( DicomReaderCT::HasMaterialSPRMass(name) ) {
      g4mates.push_back(0); // given explicitly with :MATE_SPRMASS
      continue;
    }
    G4Material* mate = G4tgbMaterialMgr::GetInstance()->FindOrBuildG4Material(name, false);
    if( !mate ) mate = G4NistManager::Instance()->FindOrBuildMaterial(name, false, false);
    if( !mate ) missing += " " + name;
    g4mates.push_back(mate);
  }
  if( missing != "" ) {
    G4Exception("Dicom2G4FileMgr::ComputeSPRMass",
		"",
		FatalErrorInArgument,
		("Materials of :MATE lines not found in :SPR_GEOM files nor in Geant4 NIST materials:" + missing + " (or give them with :MATE_SPRMASS)").c_str());
  }
  G4Material* water = G4NistManager::Instance()->FindOrBuildMaterial("G4_WATER");

  //--- minimal Geant4 job to build the EM tables
  G4RunManager* runMgr = G4RunManager::GetRunManager();
  if( !runMgr ) runMgr = new G4RunManager;
  runMgr->SetVerboseLevel(0);
  runMgr->SetUserInitialization(new SPRWorld);
  runMgr->SetUserInitialization(new SPRPhysics(theSPREMPhysics));
  runMgr->Initialize();
  runMgr->BeamOn(0);

  G4ParticleDefinition* part = G4ParticleTable::GetParticleTable()->FindParticle(partName);
  if( !part ) {
    G4Exception("Dicom2G4FileMgr::ComputeSPRMass",
		"",
		FatalErrorInArgument,
		("Particle not found: " + partName + " (:SPR_PARTICLE)").c_str());
  }
  G4EmCalculator emCalc;
  G4double dedxW = emCalc.ComputeTotalDEDX(energy, part, water) / water->GetDensity();
  if( dedxW <= 0. ) {
    G4Exception("Dicom2G4FileMgr::ComputeSPRMass",
		"",
		FatalException,
		"Stopping power of G4_WATER is 0");
  }

  G4cout << G4endl << "@@@ DICOM2G4: s_m = (S/rho)_mate / (S/rho)_G4_WATER at " << energy/CLHEP::MeV << " MeV " << partName
	 << " , EM physics " << theSPREMPhysics << " , " << G4Version << G4endl
	 << "@@@ G4_WATER S/rho= " << dedxW/(CLHEP::MeV*CLHEP::cm2/CLHEP::g) << " MeV cm2/g I= " << water->GetIonisation()->GetMeanExcitationEnergy()/CLHEP::eV << " eV" << G4endl
	 << "@@@ MATERIAL  S_M  I(eV)" << G4endl;
  size_t im = 0;
  for( std::map<G4double, G4String>::const_iterator ite = mates.begin(); ite != mates.end(); ite++, im++ ) {
    G4Material* mate = g4mates[im];
    if( !mate ) {
      G4cout << "@@@ " << (*ite).second << " GIVEN_WITH_:MATE_SPRMASS" << G4endl;
      continue;
    }
    G4double sm = emCalc.ComputeTotalDEDX(energy, part, mate) / mate->GetDensity() / dedxW;
    DicomReaderCT::SetMaterialSPRMass( (*ite).second, sm );
    G4cout << "@@@ " << (*ite).second << " " << std::setprecision(7) << sm << " " << mate->GetIonisation()->GetMeanExcitationEnergy()/CLHEP::eV << G4endl;
  }
  DicomReaderCT::SetSPRMassEnergy( energy, partName );
}
