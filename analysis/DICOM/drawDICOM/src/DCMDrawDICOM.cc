#include "DCMDrawDICOM.hh"
#include <set>
#include <cfloat>
#include <cmath>

#include "DICOM/DICOMBase/include/DicomVImage.hh"
#include "DICOM/DICOMBase/include/DicomMgr.hh"
#include "DICOM/DICOMBase/include/DicomParameterMgr.hh"
#include "DICOM/DICOMBase/include/DicomVerbosity.hh"
#include "DICOM/DICOMBase/include/DicomPolygonSet.hh"
#include "DICOM/DICOMBase/include/DicomVLineList.hh"

#include "DICOM/DICOMBase/include/DicomDrawerROOT.hh"
#include "DICOM/DICOMBase/include/DicomDrawerSVG.hh"
#include "DICOM/DICOMReaders/include/DicomReaderMgr.hh"
#include "DICOM/DICOMReaders/include/DicomReaderRTStruct.hh"
#include "DICOM/DICOMReaders/include/DicomReaderG4dcmCT.hh"
#include "DICOM/DICOMReaders/include/DicomReaderTextLines.hh"

#include "GamosCore/GamosUtils/include/GmSVGCanvas.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosBase/Base/include/GmAnalysisMgr.hh"
#ifdef GAMOS_ROOT
#include "TStyle.h"
#endif

//---------------------------------------------------------------------------
DCMDrawDICOM::DCMDrawDICOM()
{
  theExeName = "drawDICOM";
  theDicomMgr = DicomMgr::GetInstance();
  theReaderMgr = DicomReaderMgr::GetInstance();
}

//---------------------------------------------------------------------------
void DCMDrawDICOM::ProcessArguments(int argc,char** argv)
{
  //----- PROCESS PARAMETERS
  if( argc == 1 ) {
    G4Exception(theExeName.c_str(),
		  "Error",
		FatalErrorInArgument,
		"NO ARGUMENT GIVEN ");
  } else if( argc == 2 ) {
    if( G4String(argv[1]) == "-h" || G4String(argv[1]) == "-help" ) {
       PrintHelp();
       exit(1);
    } else {
      DicomException(theExeName + ": ONLY ONE ARGUMENT: " + argv[1]);
    }
  } else {
    /*    if(argc%2 != 1) { 
      G4Exception(theExeName.c_str(),
		  "Error",
		  FatalErrorInArgument,
		  "WRONG NUMBER OF ARGUMENTS: THEY MUST BE -XX1 VAL_XX1 -XX2 VAL_XX2 ... ");
    }
    */
    
    for( G4int ii = 1; ii < argc; ii++ ){
      if( ii+1 >= argc ) {
	G4Exception(theExeName.c_str(),
		    "Error",
		    FatalErrorInArgument,
		    "WRONG NUMBER OF ARGUMENTS: THEY MUST BE -XX1 VAL_XX1 -XX2 VAL_XX2 ... ");
      }
      G4String argvstr = argv[ii];
      //      G4cout << ii << "ARGV " << argv[ii] << std::endl; //GDEB
      G4String argvstr1 = argv[ii+1];
      G4String argvName = argvstr.substr(1,999);
      if( argvstr == "-drawerType" ) {
	theParamMgr->AddParam( argvName + " " + argvstr1, PTstring );
	ii++;
      } else if( argvstr == "-palette"
		 || argvstr == "-bDrawXY"
		 || argvstr == "-bDrawXZ"
		 || argvstr == "-bDrawYZ" 
		 || argvstr == "-bDrawMateID" 
		 || argvstr == "-bDrawStructID" 
		 || argvstr == "-bDrawMateID1Fig" 
		 || argvstr == "-bDrawStructID1Fig" 
		 || argvstr == "-bDrawStruct1Fig"
		 || argvstr == "-bOnlyStructPlanes"
		 || argvstr == "-bDrawIsodLines" 
		 || argvstr == "-overSurrounding" 
		 || argvstr == "-bOverlayCT"
		 || argvstr == "-overlayOpacity"
		 || argvstr == "-CTMin"
		 || argvstr == "-CTMax"
		 || argvstr == "-bFigureTitle" ) {
	theParamMgr->AddParam( argvName + " " + argvstr1, PTdouble );
	ii++;
      } else if( argvstr == "-doseVar" ) {
	theParamMgr->AddParam( argvName + " " + argvstr1, PTstring );
	ii++;
      } else if( argvstr == "-isodPerCents" ) {
	if ( !GmGenUtils::IsInteger(argv[ii+1]) ) {
	  G4Exception(theExeName.c_str(),
		      "Wrong argument",
		      FatalErrorInArgument,
		      (G4String("ARGUMENT: ") + argv[ii+1] + "   after -isodPerCents  should come an integer (number of fractions) ").c_str());
	}
	G4int nIPC = G4int(GmGenUtils::GetValue(argv[ii+1]));
	if( ii+1+nIPC >= argc ) {
	  G4Exception(theExeName.c_str(),
		      "Error",
		      FatalErrorInArgument,
		      "WRONG NUMBER OF ARGUMENTS AFTER -isodPerCents. THET MUST BE N_VALUES %VALUE_1 %VALUE_2 ... VALUE_N ");
	}
	
	for( int iipc = 1; iipc <= nIPC; iipc++ ) {
	  theIsodPerCents.push_back(GmGenUtils::GetValue(argv[ii+1+iipc]));
	}
	ii+=1+nIPC;

      } else if( argvstr == "-isodPerCentsAbs" ) {
	if ( !GmGenUtils::IsInteger(argv[ii+1]) ) {
	  G4Exception(theExeName.c_str(),
		      "Wrong argument",
		      FatalErrorInArgument,
		      (G4String("ARGUMENT: ") + argv[ii+1] + "   after -isodPerCentsAbs  should come an integer (number of fractions) ").c_str());
	}
	G4int nIPC = G4int(GmGenUtils::GetValue(argv[ii+1]));
	if( ii+1+nIPC >= argc ) {
	  G4Exception(theExeName.c_str(),
		      "Error",
		      FatalErrorInArgument,
		      "WRONG NUMBER OF ARGUMENTS AFTER -isodPerCentsAbs. THET MUST BE N_VALUES %VALUE_1 %VALUE_2 ... VALUE_N ");
	}
	
	for( int iipc = 1; iipc <= nIPC; iipc++ ) {
	  theIsodPerCentsAbs.push_back(GmGenUtils::GetValue(argv[ii+1+iipc]));
	}
	ii+=1+nIPC;

      } else {
	G4int iAddPar = theParamMgr->ReadParameter( argv, ii );
	if( iAddPar == -1 ) {
	  PrintHelp();
	  G4Exception(theExeName.c_str(),
		      "Wrong argument",
		      FatalErrorInArgument,
		      (G4String("ARGUMENT: ") + argv[ii]).c_str());
	}
	ii += iAddPar;
      }
    }
  }

  //------ StLines and IsodLines
  G4String drawLinesFN = theParamMgr->GetStringValue("fDrawLines","");
  theDicomMgr->ReadLineDrawingOptions( drawLinesFN );
  
#ifdef GAMOS_ROOT
  G4String theDrawerType = theParamMgr->GetStringValue("drawerType","ROOT");
#else
  G4String theDrawerType = theParamMgr->GetStringValue("drawerType","SVG");
#endif
  if( theDrawerType == "ROOT" ) {
#ifdef GAMOS_ROOT
    theDrawer = new DicomDrawerROOT();
#else
    DicomException(theExeName + ": DRAWER 'ROOT' NOT AVAILABLE, GAMOS IS BUILT WITHOUT ROOT (GAMOS_ROOT not defined); USE 'SVG'");
#endif
  } else if( theDrawerType == "SVG" ) {
    // SVG figures (GmSVGCanvas), converted to imageFormat (default jpg) if a converter is found
    theDrawer = new DicomDrawerSVG();
  } else { 
    DicomException(theExeName + ": UNKNOWN DRAWER, IT CAN ONLY BE 'ROOT' OR 'SVG', WHILE IT IS "+ theDrawerType);
  }

  if( theParamMgr->GetNumericValue("overSurrounding",-1.) != -1. ) {
    theDrawer->SetOverSurrounding(theParamMgr->GetNumericValue("overSurrounding",-1));
  }
  
  G4int palette = G4int(theParamMgr->GetNumericValue("palette",55));
#ifdef GAMOS_ROOT
  gStyle->SetPalette(palette);
#endif
  GmSVGCanvas::SetPalette(palette); // SVG drawer: same palettes as ROOT (1, 51-113)
  /*  Int_t myPalette[5];
  myPalette[0] = 1;
  myPalette[1] = 2;
  myPalette[2] = 4;
  myPalette[3] = 6;
  myPalette[4] = 8;
   gStyle->SetPalette(5,myPalette);
  */
  
  bDrawXY = G4bool(theParamMgr->GetNumericValue("bDrawXY",1));
  bDrawXZ = G4bool(theParamMgr->GetNumericValue("bDrawXZ",1));
  bDrawYZ = G4bool(theParamMgr->GetNumericValue("bDrawYZ",1));
  bDrawMateID = G4bool(theParamMgr->GetNumericValue("bDrawMateID",0));
  bDrawStructID = G4bool(theParamMgr->GetNumericValue("bDrawStructID",0));
  bDrawMateID1Fig = G4bool(theParamMgr->GetNumericValue("bDrawMateID1Fig",0));
  bDrawStructID1Fig = G4bool(theParamMgr->GetNumericValue("bDrawStructID1Fig",0));
  bDrawStruct1Fig = G4bool(theParamMgr->GetNumericValue("bDrawStruct1Fig",0));
  bOnlyStructPlanes = G4bool(theParamMgr->GetNumericValue("bOnlyStructPlanes",1));
  bDrawIsodLines = G4bool(theParamMgr->GetNumericValue("bDrawIsodLines",0));
  bOverlayCT = G4bool(theParamMgr->GetNumericValue("bOverlayCT",1));

  theDrawer->SetFigureTitle(G4bool(theParamMgr->GetNumericValue("bFigureTitle",1)));

  if( theIsodPerCents.size() != 0 &&  theIsodPerCentsAbs.size() != 0 ) {
    G4Exception("DCMDrawDICOM::DCMDrawDICOM",
		"",
		FatalErrorInArgument,
		"You cannot give a list of IsodPerCents and another of IsodPerCentsAbs, as only one would be used");
  }

  if( theIsodPerCents.size() + theIsodPerCentsAbs.size() != 0 ) {
    if( !bDrawIsodLines ) {
      G4Exception("DCMDrawDICOM::DCMDrawDICOM",
		  "",
		  JustWarning,
		  "Giving a list of isodose per cents forces the drawing of isodose lines");
      bDrawIsodLines = 1;
    }
  } else {
    theIsodPerCents.push_back(90.);
    theIsodPerCents.push_back(50.);
    theIsodPerCents.push_back(10.);
  }

  if( DicomVerb(debugVerb) ) G4cout << " DCMDrawDICOM::ProcessArguments bDrawMateID " << bDrawMateID << " bDrawMateID1Fig " << bDrawMateID1Fig << " bDrawStructID " <<  bDrawStructID << " bDrawStructID1Fig " << bDrawStructID1Fig << " bDrawStruct1Fig " << bDrawStruct1Fig << " bDrawIsodLines " <<bDrawIsodLines << G4endl; 


}

//---------------------------------------------------------------------------
void DCMDrawDICOM::CheckArguments()
{
  //----- CHECK CORRECT ARGUMENTS
  size_t nfct = theParamMgr->GetNofImageFiles("ANY");
  if( nfct == 0 && !(bDrawStruct1Fig && theParamMgr->GetNofImageFiles("fRTStruct") == 1) ) { // structure lines can be drawn without image
    DicomException("THERE MUST BE ONE IMAGE FILE");
  }

  if( theParamMgr->GetNofImageFiles("fG4dcmCT") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE G4dcmCT");
  }
  if( theParamMgr->GetNofImageFiles("fG4dcmNM") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE G4dcmNM");
  }
  if( theParamMgr->GetNofImageFiles("fG4dcmDose") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE G4dcmDose");
  }
  if( theParamMgr->GetNofImageFiles("fSqdose") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE Sqdose");
  }
  if( theParamMgr->GetNofImageFiles("fRTDose") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE RTDose");
  }
  if( theParamMgr->GetNofImageFiles("fNM") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE NM");
  }
  if( theParamMgr->GetNofImageFiles("fRTStruct") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE RTSTRUCT");
  }
  if( theParamMgr->GetNofImageFiles("fInterfile") > 1 ) {
    DicomException("THERE MUST BE ONLY ONE IMAGE FILE OF TYPE Sqdose");
  }
  if( (bDrawMateID || bDrawMateID1Fig) && theParamMgr->GetNofImageFiles("fG4dcmCT") != 1 ) {
    DicomException("TO DRAW MATEID THERE MUST BE ONE IMAGE FILE OF TYPE G4dcmCT");
  }
  if( bDrawStructID || bDrawStructID1Fig ) {
    if( theParamMgr->GetNofImageFiles("fG4dcmCT") != 1 && theDicomMgr->GetNofImages(DIM_G4dcmCT_StructID) != 1 ) { 
      DicomException("TO DRAW STRUCTID THERE MUST BE ONE IMAGE FILE OF TYPE G4dcmCT WITH STRUCTURES");
    }
  }
	 
  if(bDrawStruct1Fig && theParamMgr->GetNofImageFiles("fRTStruct") != 1 ) {
    DicomException("TO DRAW STRUCTURES IN ONE FIGURE THERE MUST BE ONE IMAGE FILE OF TYPE RTSTRUCT");
  }

}

//---------------------------------------------------------------------------
void DCMDrawDICOM::ReadFilesAndGetImages()
{
  //--- READ AND BUILD IMAGES
  theReaderMgr = DicomReaderMgr::GetInstance();
  //  theReaderMgr->ProcessData();
  theReaderMgr->CreateReaders();
  theReaderMgr->SetCTOnlyHU(true);
  theReaderMgr->CreateImages();

  std::vector<DicomVImage*> images = theReaderMgr->GetImages(); //?

  theDicomMgr->OperateAll();
}

//---------------------------------------------------------------------------
void DCMDrawDICOM::DrawImages()
{
  //  std::map<DicomVImage*, DicomPolygonSet*> theIsodosePolygonSets; // each image has a set of polygons from isodoses
  DicomPolygonSet* theStPolygonSet = 0;
  //  DicomPolygonSet* theIsoDPolygonSet = 0;
  std::vector<DicomVLineSet*> theVLineSets;
  
  DicomReaderRTStruct* RTFile = 0;
  //--- Get struct lines
  std::vector<DicomVReader*> VRTFiles = theReaderMgr->GetReaders(DRM_RTStruct, false);
  //  G4cout << " N RTStruct " << VRTFiles.size() << G4endl; //GDEB
  if( VRTFiles.size() > 1 ) {
    G4Exception("DCMDrawDICOM::DrawImages",
		"",
		FatalException,
		"Only one RTStruct is allowed");
  } else if( VRTFiles.size() == 1 ) {
    RTFile = dynamic_cast<DicomReaderRTStruct*>(VRTFiles[0]);
    theStPolygonSet = RTFile->GetPolygonSet();
    //    DicomPolygonSet* polyset = dynamic_cast<DicomPolygonSet*>(theStPolygonSet);
    //    G4cout << " CREATE POLYSET " << polyset << " " << theStPolygonSet << G4endl; //GDEB
    theVLineSets.push_back(theStPolygonSet);
    // GDEB
    /*    G4cout << " DCMDrawDICOM::DrawImages ( GOT POLYGON SET " << theStPolygonSet->GetName() << " Nlists " <<  theStPolygonSet->GetLineLists().size() << G4endl;
    for( size_t ii = 0; ii <  theStPolygonSet->GetLineLists().size(); ii++ ) {
      DicomVLineList* lineList =  theStPolygonSet->GetLineLists()[ii];
      G4cout << ii << " POLYGON LINELIST " << lineList->GetName() << " Nlines "<< lineList->GetLines().size() << G4endl; 
      for( size_t jj = 0; jj < lineList->GetLines().size(); jj++ ) {
	DicomVLine* line = lineList->GetLines()[jj];
	G4cout << jj << " POLYGON LINE " << line->GetName() << " Nlines "<< line->GetPoints().size() << G4endl;
      }
      }*/
  }

  //?    std::vector<DicomVImage*> imagesSt = theReaderMgr->GetImages(DRM_RTStruct);
 //t  if( bDrawOnlySt )     RTFile->FindVoxelsInXY( images[0] );    DicomVImage* rtImage = RTFile->GetStructImage() const {
  //--- Get isodose lines
  //  G4cout << " N PolySets " << theVLineSets.size() << G4endl; //GDEB
  //  //--- at least one (empty polygon set)
  //  if( theVLineSets.size() == 0 ) {
  //    theVLineSets.push_back((DicomPolygonSet*)(0));
  //  }
  std::vector<DicomVImage*> images = theReaderMgr->GetImages();

  //---- Replace MateDens by MateID or StructID if requested
  if( bDrawMateID || bDrawStructID )  {
    G4bool bFound = false;
    std::vector<DicomVReader*>::iterator iteCT;
    // loop to readers
    VRTFiles = theReaderMgr->GetReaders(DRM_G4dcmCT, false);
    for( std::vector<DicomVReader*>::iterator ite = VRTFiles.begin(); ite != VRTFiles.end(); ite++ ) {
      DicomVReader* reader = *ite;
      //      G4cout << " LOOPING READERS " << reader->GetModalityStr(reader->GetModality()) << " " << reader->GetModality() << G4endl;  //GDEB
      if( reader->GetModality() == DRM_G4dcmCT ) {
	iteCT = ite;
	if( bDrawMateID ) {
	  std::vector<DicomVImage*> imgs = theDicomMgr->GetImages(DIM_G4dcmCT_MateID,false);
	  for( size_t iii = 0; iii < imgs.size(); iii++ ) {
	    bFound = true;
	    images.push_back(imgs[iii]);
	    /*	    std::vector<G4double>* data = imgs[iii]->GetData();
	    G4int nData = imgs[iii]->GetNoVoxels();
	    for( size_t iid = 0; iid < nData; iid++ ) {
	      G4cout << " MATEID DATA " << data->at(iid) << " " << iid << G4endl; //GDEB
	      } */
	  }
	}
	if( bDrawStructID ) {
	  //---- Build a new image, converting ID (nn:mm:ll:..) to 1 integer
	  /*	  std::vector<DicomVReader*> VG4dcmCTFiles = theReaderMgr->GetReaders(DRM_G4dcmCT,false);
	  DicomReaderG4dcmCT* g4dcmReader = dynamic_cast<DicomReaderG4dcmCT*>(VG4dcmCTFiles[0]);
	  DicomVImageStr* imgStID;
	  if( g4dcmReader->HasStructID()  ) {
	    imgStID = g4dcmReader->GetStructIDImage();
	    }*/
	  std::vector<DicomVImage*> imgs = theDicomMgr->GetImages(DIM_G4dcmCT_StructID,false);
	  DicomVImage* img = imgs[0];
	  DicomVImageStr* imgStID = dynamic_cast<DicomVImageStr*>(img); 
	  DicomVImage* imgStIDDraw = new DicomVImage(imgStID, imgStID->GetName(), imgStID->GetModality(), imgStID->GetOrientation() );
	  size_t nData = imgStID->GetNoVoxels();
	  //	  std::vector<G4String>* dataStr = imgStID->GetDataStr();
	  //	  G4cout << " NVOXELS " << nData << " " << imgStID->GetNoVoxelsX() << " " << imgStID->GetNoVoxelsY() << " " << imgStID->GetNoVoxelsZ() << " " << dataStr->size() << G4endl; //GDEB
	  std::vector<G4double>* data = imgStIDDraw->GetData();
	  for( size_t iid = 0; iid < nData; iid++ ) {
	    std::set<G4int> ists = imgStID->GetIDList(iid );
	    //	    G4cout << "DATASTR " << iid << " ISTS " << ists.size() << " " << *(ists.begin())<< G4endl; //GDEB
	    if( ists.size() > 1 ) {
	      G4Exception("DCMDrawDICOM",
			  "",
			  FatalException,
			  "It is not possible to draw Struct ID images if there are more than one structures in one voxel, you may draw 1 figure per Structure ID (-bDrawStructID1Fig 1)");
	    }
	    data->at(iid) = *(ists.begin());
	  }
	  //	  G4cout << " LOOPING READERS N IMAGES StructID " << imgs.size() << G4endl; //GDEB
	  bFound = true;
	  images.push_back(imgStIDDraw);
	}
      }
    }
    if( !bFound ) {
      if( bDrawMateID ) {
	G4Exception(theExeName.c_str(),
		    "",
		    FatalException,
		    "No MateID image found while -bDrawMateID 1");
      }
      if( bDrawStructID ) {
            G4Exception(theExeName.c_str(),
		  "",
		  FatalException,
		  "No StructID image found while -bDrawStrucID");
      }
    } else {
      //--- delete MateDens image
      for( std::vector<DicomVImage*>::iterator itevi = images.begin(); itevi != images.end(); itevi++ ) {
	if( (*itevi)->GetModality() == DIM_G4dcmCT_MateDens ) {
	  images.erase(itevi);
	  break;
	}
      }
    }
  }

  //---- Replace Sqdose by doseSq, doseErr, doseErrRel
  G4String doseVar = theParamMgr->GetStringValue("doseVar","");
  if( doseVar != "" ) {
    //    G4cout << " DOSEVAR " << doseVar << G4endl; //GDEB
      // loop to readers
    std::vector<DicomVImage*> VSqdoseImages = theDicomMgr->GetImages(DIM_Sqdose, false);
    if( VSqdoseImages.size() == 0 ) {
      G4Exception("DCMDrawDicom::DrawImages",
		  "",
		  JustWarning,
		  "Using -doseVar but there is no sqdose file");
    }
    //--- delete sqdose images from list
    std::vector<DicomVImage*>::iterator itesi;
    std::vector<DicomVImage*> imgs;
    if( doseVar != "dose" ) {
      for( itesi = VSqdoseImages.begin(); itesi != VSqdoseImages.end(); itesi++ ) {
	for( std::vector<DicomVImage*>::iterator itei = images.begin(); itei != images.end(); itei++ ) {
	  if( *itei == *itesi ) {
	    images.erase(itei);
	    break;
	  }
	}
      }
    }
    //--- add new dose images to list
    if( doseVar == "doseSq" ) {
      imgs = theDicomMgr->GetImages(DIM_Sqdose_sq,false);
    } else if( doseVar == "doseErr" ) {
      imgs = theDicomMgr->GetImages(DIM_Sqdose_err,false);
    } else if( doseVar == "doseErrRel" ) {
      imgs = theDicomMgr->GetImages(DIM_Sqdose_errRel,false);
    } else if( doseVar == "dose" ) {
      imgs = theDicomMgr->GetImages(DIM_Sqdose,false);
    } else {
      G4Exception("DCMDrawDICOM::DrawImages",
		  "",
		  FatalException,
		  ("Argument after -doseVar  must be dose/doseSq/doseErr/doseErrRel , while it is " + doseVar).c_str());
    }
    //    G4cout << " DOSEVAR N IMAGES " << imgs.size() << G4endl; //GDEB
    for( size_t iii = 0; iii < imgs.size(); iii++ ) {
      images.push_back(imgs[iii]);
    }
  }

  //----- DRAW IMAGES
  if( ! bDrawMateID1Fig && ! bDrawStructID1Fig ) {
    //--- if CT is overlaid below dose/NM images, do not also draw the CT images alone
    //    neither if 1 figure per structure is drawn, as the CT is overlaid below the structure lines
    G4bool bSkipCT = bDrawStruct1Fig;
    if( bOverlayCT ) {
      for( size_t ii = 0; ii < images.size(); ii ++ ) {
	DIModality mod = images[ii]->GetModality();
	if( images[ii]->IsDose() || mod == DIM_NM || mod == DIM_G4dcmNM || mod == DIM_Interfile ) {
	  bSkipCT = true;
	  break;
	}
      }
    }
    for( size_t ii = 0; ii < images.size(); ii ++ ) {
      DIModality mod = images[ii]->GetModality();
      if( bSkipCT && (mod == DIM_CT || mod == DIM_G4dcmCT_MateDens || mod == DIM_InterfileCT) ) continue;
      DrawImage(images[ii],theVLineSets);
    }
  }
  
  //---- Print 1 image per MateID
  if( bDrawMateID1Fig ) {
    G4bool bFound = false;
    VRTFiles = theReaderMgr->GetReaders(DRM_G4dcmCT, false);
    for( std::vector<DicomVReader*>::iterator ite = VRTFiles.begin(); ite != VRTFiles.end(); ite++ ) {
      DicomVReader* reader = *ite;
      std::map<size_t,DicomVImage*> theMateIDImages;
      if( reader->GetModality() == DRM_G4dcmCT ) {
	DicomReaderG4dcmCT* readerCT = dynamic_cast<DicomReaderG4dcmCT*>(reader);
	DicomVImage* imageMateID = readerCT->GetMateIDImage();
	//	std::map<G4int,G4String> stNames = readerCT->GetStructNames();
	theMateIDImages.clear();
	std::vector<G4double> imgData = *(imageMateID->GetData());
	size_t nVox = imageMateID->GetNoVoxels();
	for( size_t ii = 0; ii < nVox; ii++) {
	  G4int mateID = G4int(imgData[ii]);
	  std::map<size_t,DicomVImage*>::const_iterator iteimg = theMateIDImages.find(mateID);
	  DicomVImage* img1 = 0;	      
	  if( iteimg == theMateIDImages.end() ) { 
	    img1 = new DicomVImage(imageMateID,imageMateID->GetName()+"_"+readerCT->GetMaterialName(mateID),DIM_G4dcmCT_MateID);
	    img1->SetData(new std::vector<G4double>(nVox));
	    theMateIDImages[mateID] = img1;
	  } else {
	    img1 = (*iteimg).second;
	  }
	  if( mateID == 0 ) mateID = 999; // else MATEID=0 would be a bla
	  img1->SetData(ii,mateID);
	  bFound = true;;
	}
	//	G4cout << " bDrawMateID1Fig theVLineSets " << theVLineSets.size() << G4endl; //GDEB
	for( std::map<size_t,DicomVImage*>::const_iterator iteid = theMateIDImages.begin(); iteid != theMateIDImages.end(); iteid++ ) {
	  DrawImage((*iteid).second,theVLineSets);
	}	
      }
    }
    if( !bFound ) {
      G4Exception(theExeName.c_str(),
		  "",
		  FatalException,
		  "No MateID image found while -bDrawMateID1Fig 1");
    }    
  }

  //---- Print 1 image per StructID, with struct lines superimposed
  if( bDrawStructID1Fig ) {
    VRTFiles = theReaderMgr->GetReaders(DRM_G4dcmCT, false);
    for( std::vector<DicomVReader*>::iterator ite = VRTFiles.begin(); ite != VRTFiles.end(); ite++ ) {
      DicomVReader* reader = *ite;
      std::map<size_t,DicomVImage*> theStructIDImages;
      if( reader->GetModality() == DRM_G4dcmCT ) {
	DicomReaderG4dcmCT* readerCT = dynamic_cast<DicomReaderG4dcmCT*>(reader);
	DicomVImageStr* imageStructID = readerCT->GetStructIDImage();

	std::map<G4int,G4String> stNames = readerCT->GetStructNames();
	if( !imageStructID ) {
	  DicomException("No StructID image found while -bDrawStructID1Fig 1");
	}    
	theStructIDImages.clear();
	size_t nVox = imageStructID->GetNoVoxels();
	for( size_t ii = 0; ii < nVox; ii++) {
	  //	  G4cout << imageStructID << " " << ii << " PREVSTDATA " << " : " << imageStructID->GetData(ii) << G4endl;
	  std::set<G4int> ists = imageStructID->GetIDList(ii);
	  //	  if( ii%1000 == 1 ) G4cout << ii << " IDST1 " << nVox << " " << imageStructID->GetDataStr(ii) << G4endl; //GDEB
	  for( std::set<G4int>::const_iterator itest = ists.begin(); itest != ists.end(); itest++ ) {
	    size_t ist1 = *itest;
	    if( ist1 == 0 ) continue;
	    std::map<size_t,DicomVImage*>::const_iterator iteimg = theStructIDImages.find(ist1);
	    DicomVImage* img1 = 0;	      
	    if( iteimg == theStructIDImages.end() ) {
	      G4cout << " NEW theStructIDImages " << ist1 << G4endl;
	      img1 = new DicomVImage(imageStructID,imageStructID->GetName()+"_"+readerCT->GetStructName(ist1),DIM_G4dcmCT_StructID);
	      img1->SetData(new std::vector<G4double>(nVox));
	      theStructIDImages[ist1] = img1;
	    } else {
	      img1 = (*iteimg).second;
	    }
	    img1->SetData(ii,ist1);
	    //	    if( ist1 != 0 ) G4cout << img1 << " SETDATA " << ii << " = " << ist1 << G4endl; //GDEB
	  }
	}
	for( std::map<size_t,DicomVImage*>::const_iterator iteid = theStructIDImages.begin(); iteid != theStructIDImages.end(); iteid++ ) {
	  DrawImage((*iteid).second,theVLineSets);
	}	
	/*?	if( theVLineSets.size() > 0 ) {
	  DicomVLineSet* lineSet = theVLineSets[0];
	  for( std::map<size_t,DicomVImage*>::const_iterator iteid = theStructIDImages.begin(); iteid != theStructIDImages.end(); iteid++ ) {
	    //	    G4cout << (*iteid).second << " STDATA DrawImage " << stNames[(*iteid).first] << " " << (*iteid).first << " " <<(*iteid).second->GetName() << G4endl; //GDEB
	    size_t stID = (*iteid).first;
	    DicomVLineSet* lnSet = new DicomVLineSet(lineSet->GetName(),lineSet->GetOrientation());
	    lnSet->AddLineList(lineSet->GetLineList(stID));
	    std::vector<DicomVLineSet*> lnSetV;
	    lnSetV.push_back(lnSet);
	    DrawImage((*iteid).second,lnSetV,"."+stNames[stID]);
	    //	  delete pgSet;
	  }
	} else {
	  for( std::map<size_t,DicomVImage*>::const_iterator iteid = theStructIDImages.begin(); iteid != theStructIDImages.end(); iteid++ ) {
	    size_t stID = (*iteid).first;
	    DrawImage((*iteid).second,std::vector<DicomVLineSet*>(),"."+stNames[stID]);
	  }
	  }*/
      }
    }
  }
  
  //---- Print 1 image per Struct
  if( bDrawStruct1Fig ) {
    //    G4cout << " bDrawStruct1Fig " << bDrawStruct1Fig << G4endl; //GDEB
    //--- Divide theVLineSets
    if( theVLineSets.size() != 1 ) {
      DicomException("More than 1 polygon set when drawing 1 struct per file");
    }
    DicomVLineSet* lineSet = theVLineSets[0];
    DicomVImage* blankImg = BuildStructLinesImage( lineSet );
    //--- lines in red, without text (the structure name is in the title), if not defined by -fDrawLines
    std::vector<G4String> redLine;
    redLine.push_back("StructLine");
    redLine.push_back("1"); // draw only line
    redLine.push_back("1"); // red
    redLine.push_back("1"); // continuous
    redLine.push_back("2"); // width
    theDrawer->SetDefaultLineOptions( DicomLineDrawingOptions(redLine) );
    theDrawer->SetOnlyPlanesWithLines( bOnlyStructPlanes );
    std::vector<DicomVLineList*> lineLists = lineSet->GetLineLists();
    for( size_t ii = 0; ii < lineLists.size(); ii++ ) {
      DicomVLineList* lineList = lineLists[ii];
      size_t stID = lineList->GetNumber();
      //      G4cout << " bDrawStruct1Fig " << lineList->GetName() << " " << lineList->GetNumber() << G4endl; //GDEB
      DicomVLineSet* lnSet = new DicomVLineSet(lineSet->GetName(),lineSet->GetOrientation());
      if( lineSet->GetLineList(stID)->GetLines().size() == 0 ) continue;
      //      pgSet->AddLineList(polygonSet->GetLineList(stID));
      lnSet->AddLineList(lineList);
      std::vector<DicomVLineSet*> lnSetV;
      lnSetV.push_back(lnSet);      
      DrawImage(blankImg,lnSetV,"."+lineList->GetName());
      //    delete pgSet;
    }
    theDrawer->SetOnlyPlanesWithLines( false );

  }

}

//-------------------------------------------------------------------
DicomVImage* DCMDrawDICOM::BuildStructLinesImage( DicomVLineSet* lineSet )
{
  DicomVImage* ctImage = GetOverlayCTImage();
  if( ctImage != 0 ) return new DicomVImage(ctImage,"StructIDLine",DIM_RTStruct); // data are 0

  //--- No CT: image covering the lines of all structures
  G4ThreeVector posMin(DBL_MAX,DBL_MAX,DBL_MAX);
  G4ThreeVector posMax(-DBL_MAX,-DBL_MAX,-DBL_MAX);
  std::set<G4double> planes;
  std::vector<DicomVLineList*> lineLists = lineSet->GetLineLists();
  for( size_t ill = 0; ill < lineLists.size(); ill++ ) {
    std::vector<DicomVLine*> lines = lineLists[ill]->GetLines();
    for( size_t il = 0; il < lines.size(); il++ ) {
      std::vector<G4ThreeVector> points = lines[il]->GetPoints();
      if( points.size() < 2 ) continue; // structures of type POINT
      planes.insert( points[0].z() );
      for( size_t ip = 0; ip < points.size(); ip++ ) {
	for( G4int ic = 0; ic < 3; ic++ ) {
	  posMin[ic] = std::min(posMin[ic],points[ip][ic]);
	  posMax[ic] = std::max(posMax[ic],points[ip][ic]);
	}
      }
    }
  }
  if( planes.size() == 0 ) DicomException("No structure lines found while -bDrawStruct1Fig 1");

  //--- Z voxels: centered at the planes of the structure lines
  G4double width = DBL_MAX;
  for( std::set<G4double>::const_iterator ite = planes.begin(); ite != planes.end(); ite++ ) {
    std::set<G4double>::const_iterator ite2 = ite; ite2++;
    if( ite2 != planes.end() && *ite2-*ite > 0.01*CLHEP::mm ) width = std::min(width,*ite2-*ite);
  }
  if( width == DBL_MAX ) width = 1.*CLHEP::mm;
  size_t nVox[3];
  nVox[2] = size_t(std::lround((posMax.z()-posMin.z())/width)) + 1;
  posMin.setZ( posMin.z() - 0.5*width );
  posMax.setZ( posMin.z() + nVox[2]*width );
  //--- X and Y voxels: same width as Z, with a margin of 5% at each side
  for( G4int ic = 0; ic < 2; ic++ ) {
    G4double centre = 0.5*(posMin[ic]+posMax[ic]);
    nVox[ic] = size_t(std::ceil(1.1*(posMax[ic]-posMin[ic])/width)) + 2;
    posMin[ic] = centre - 0.5*nVox[ic]*width;
    posMax[ic] = centre + 0.5*nVox[ic]*width;
  }

  DicomVImage* image = new DicomVImage("StructIDLine",DIM_RTStruct);
  image->SetNoVoxelsX(nVox[0]);
  image->SetNoVoxelsY(nVox[1]);
  image->SetNoVoxelsZ(nVox[2]);
  image->SetMinX(posMin.x());
  image->SetMinY(posMin.y());
  image->SetMinZ(posMin.z());
  image->SetMaxX(posMax.x());
  image->SetMaxY(posMax.y());
  image->SetMaxZ(posMax.z());
  image->SetData( new std::vector<G4double>(nVox[0]*nVox[1]*nVox[2],0.) );

  return image;
}

//-------------------------------------------------------------------
DicomVImage* DCMDrawDICOM::GetOverlayCTImage()
{
  static G4bool bSearched = false;
  static DicomVImage* ctImage = 0;
  if( bSearched ) return ctImage;
  bSearched = true;
  std::vector<DicomVImage*> images = theReaderMgr->GetImages();
  G4int nCT = 0;
  for( size_t ii = 0; ii < images.size(); ii++ ) {
    DIModality mod = images[ii]->GetModality();
    if( mod == DIM_CT || mod == DIM_G4dcmCT_MateDens || mod == DIM_InterfileCT ) {
      if( nCT == 0 ) ctImage = images[ii];
      nCT++;
    }
  }
  if( nCT > 1 ) {
    G4Exception("DCMDrawDICOM::GetOverlayCTImage",
		"",
		JustWarning,
		("There are " + GmGenUtils::itoa(nCT) + " CT images, only the first one, " + ctImage->GetName() + " , is drawn below the dose and nuclear medicine images").c_str());
  }
  return ctImage;
}

//-------------------------------------------------------------------
void DCMDrawDICOM::DrawImage(DicomVImage* image, std::vector<DicomVLineSet*> lineSets, G4String extraFileName)
{
  //--- dose and nuclear medicine images are drawn over the CT image (CT in grey scale)
  DicomVImage* ctImage = 0;
  if( bOverlayCT ) {
    DIModality mod = image->GetModality();
    if( image->IsDose() || mod == DIM_NM || mod == DIM_G4dcmNM || mod == DIM_Interfile || mod == DIM_RTStruct ) {
      ctImage = GetOverlayCTImage();
    }
  }
#ifdef GAMOS_ROOT
  if( ctImage != 0 && dynamic_cast<DicomDrawerSVG*>(theDrawer) == 0 ) {
    static G4bool bWarned = false;
    if( !bWarned ) G4Exception("DCMDrawDICOM::DrawImage",
			       "",
			       JustWarning,
			       "Drawing the CT image below the dose and nuclear medicine images is only available with the SVG drawer (-drawerType SVG)");
    bWarned = true;
  }
#endif
  theDrawer->SetBackgroundImage( ctImage );

  std::vector<DicomVLineSet*> newLineSets;
  //   G4cout << " DrawImage DrawXY " << bDrawXY << G4endl; //GDEB
  for( size_t ils = 0; ils < lineSets.size(); ils++ ) { // only polygons from RTStruct are included 
    //    DicomVLineSet* lineSet = lineSets[ils]; // only used in debug printout below
    // GDEB
    /*    G4cout << " DCMDrawDICOM::DrawImage( BEFORE DRAW POLYGON SET " << lineSet->GetName() << " Nlists " <<  lineSet->GetLineLists().size() << G4endl;
    for( size_t ii = 0; ii <  lineSet->GetLineLists().size(); ii++ ) {
      DicomVLineList* lineList =  lineSet->GetLineLists()[ii];
      G4cout << ii << " POLYGON LINELIST " << lineList->GetName() << " Nlines "<< lineList->GetLines().size() << G4endl; 
      for( size_t jj = 0; jj < lineList->GetLines().size(); jj++ ) {
	DicomVLine* line = lineList->GetLines()[jj];
	G4cout << jj << " POLYGON LINE " << line->GetName() << " Nlines "<< line->GetPoints().size() << G4endl;
      }
      } */
    //-    DicomPolygonSet* polyset = dynamic_cast<DicomPolygonSet*>(lineSets[ils]);
    //    G4cout << ils << " DRAW POLYSET " << polyset << " " << lineSets[ils] << G4endl; //GDEB
    //    DicomVLineSet* VlineSet = new
    //-    DicomPolygonSet(dynamic_cast<DicomPolygonSet*>(lineSets[ils]), image, lineSets[ils]->GetOrientation());
    newLineSets.push_back(lineSets[ils]);
    // GDEB
    /*    G4cout << " DCMDrawDICOM::DrawImage( DRAW POLYGON SET " << lineSets[ils]->GetName() << " Nlists " <<  lineSets[ils]->GetLineLists().size() << G4endl;
    for( size_t ii = 0; ii <  lineSets[ils]->GetLineLists().size(); ii++ ) {
      DicomVLineList* lineList =  lineSets[ils]->GetLineLists()[ii];
      G4cout << ii << " POLYGON LINELIST " << lineList->GetName() << " Nlines "<< lineList->GetLines().size() << G4endl; 
      for( size_t jj = 0; jj < lineList->GetLines().size(); jj++ ) {
	DicomVLine* line = lineList->GetLines()[jj];
	G4cout << jj << " POLYGON LINE " << line->GetName() << " Nlines "<< line->GetPoints().size() << G4endl;
      }
      }*/
    //    delete lineSet;
  }
  
  std::vector<DicomVReader*> VRTFiles = theReaderMgr->GetReaders(DRM_TextLines, false);
  for( size_t ii = 0; ii < VRTFiles.size(); ii++ ) {
    DicomReaderTextLines* lineReader = dynamic_cast<DicomReaderTextLines*>(VRTFiles[ii]);
    //    G4cout << " DCMDrawDICOM::DrawImage( GetReaders(DRM_TextLines lineReader "<< lineReader << G4endl; //GDEB
    newLineSets.push_back( lineReader->GetLineSet() );
  }
  //@@@ build isodose values
  std::vector<G4double> isodoseValues;
  if( theIsodPerCents.size() != 0 ) {
    G4double maxValue = image->GetMaxValue();
    for( size_t iisod = 0; iisod < theIsodPerCents.size(); iisod++ ) {
      isodoseValues.push_back(theIsodPerCents[iisod]/100.*maxValue);
      if( DicomVerb(debugVerb) ) G4cout << " DCMDrawDICOM::DrawImage isodose " << iisod << " = " << isodoseValues[iisod]<< " = " << theIsodPerCents[iisod] << " /100* " << maxValue << std::endl;
    }
  }
  if( theIsodPerCentsAbs.size() != 0 ) {
    for( size_t iisod = 0; iisod < theIsodPerCentsAbs.size(); iisod++ ) {
      isodoseValues.push_back(theIsodPerCentsAbs[iisod]);
      if( DicomVerb(debugVerb) ) G4cout << " DCMDrawDICOM::DrawImage isodose " << iisod << " = " << isodoseValues[iisod] << std::endl;
    }
  }
  if( bDrawXY ) {
    if( bDrawIsodLines ) {
    //    if( bDrawIsodLines && image->IsDose() ) {      
      image->BuildIsodLinesXY(isodoseValues);
      newLineSets.push_back(image->GetIsodosesXY());
    }
    theDrawer->DrawXY(image,newLineSets,extraFileName);
  }
  if( bDrawXZ ) {
    if( bDrawIsodLines && image->IsDose() ) {
      image->BuildIsodLinesXZ(isodoseValues);
      newLineSets.push_back(image->GetIsodosesXZ());
    } 
    theDrawer->DrawXZ(image,newLineSets,extraFileName);

  }
  if( bDrawYZ ) {
    if( bDrawIsodLines && image->IsDose() ) {
      image->BuildIsodLinesYZ(isodoseValues);
      newLineSets.push_back(image->GetIsodosesYZ());
    } 
    theDrawer->DrawYZ(image,newLineSets,extraFileName);
  }

}
  
//-------------------------------------------------------------------
void DCMDrawDICOM::PrintHelp()
{
  ((DicomParameterMgr*)(DicomParameterMgr::GetInstance()))->PrintHelpInputFiles();
  G4cout << " -readerType READER_TYPE   type of reader (default = ROOT) " << G4endl
	 << " -bDrawMateID1Fig 0/1   option to draw one figure per each material in CT images (default = 1)" << G4endl
	 << " -bDrawStructID1Fig 0/1   option to draw figures with only structure IDs (from G4dcmCT), one figure per structure ID (default = 1)" << G4endl
	 << " -bDrawStruct1Fig 0/1   option to draw figures with only structures polygons (from RTStruct), one figure per structure and plane (default = 0). If there is a CT image it is drawn below the lines in grey scale" << G4endl
	 << " -bOnlyStructPlanes 0/1   with -bDrawStruct1Fig 1, draw only the planes crossed by the structure (default = 1), or all planes (0)" << G4endl
	 << " -bDrawMateID 0/1   option to draw colors by material name in CT images, instead of material density (default = 1)" << G4endl
	 << " -bDrawStructID 0/1   option to draw colors by structure ID in CT images, instead of material density (default = 1)" << G4endl
	 << " -bDrawXY 0/1   option to draw XY plane slices with structures superimposed (default = 1)" << G4endl
	 << " -bDrawXZ 0/1   option to draw XZ plane slices (default = 1)" << G4endl
	 << " -bDrawYZ 0/1   option to draw YZ plane slices (default = 1)" << G4endl
	 << " -palette NUMBER   choose integer code of color palette (for codes see https://root.cern.ch/doc/master/classTColor.html) " << G4endl
	 << " -paletteMin VALUE   set minimum of palette" << G4endl
	 << " -paletteMax VALUE   set maximum of palette" << G4endl
	 << " -nPixelsX VALUE   number of pixels used for each figure in the X axis. Default is 1000. " << G4endl
	 << " -nPixelsY VALUE   number of pixels used for each figure in the Y axis. Default is 1000. " << G4endl
	 << " -nPixelsZ VALUE   number of pixels used for each figure in the Z axis. Default is 1000. " << G4endl
	 << " -imageFormat FORMAT   available format are jpg (default), png, eps, ps, pdf, svg, xpm, jpg and tiff " << G4endl
	 << " -fDrawLines FILE_NAME   file where line format is defined (color, style, width, ...) " << G4endl
  	 << " -reflectY 0/1   figures are reflected in Y (default, to follow RayStation)" << G4endl
  	 << " -rotateXY180 0/1   figures are rotated 180 degrees around Z axis or not" << G4endl
	 << " -printMax  0/1   prints the maximum value of any voxel in each image together with the X/Y/Z voxel id's and X/Y/Z position of the voxel center" << G4endl
	 << " -printValueAtPoint POINT_X POINT_Y POINT_Z*: prints the value at the voxel in each image corresponding to the POINT together with the X/Y/Z voxel id's and X/Y/Z position of the voxel center" << G4endl
	 << " -bDrawIsodLines 1/0   draw isodose lines or not (default = 0)" << G4endl  
	 << " -isodPerCents N_VALUES %VALUE_1 %VALUE_2 ...    Define the isodose percentages (w.r.t. to maximum value in image) (default = 90 50 10)" << G4endl
	 << " -isodPerCentsAbs N_VALUES %VALUE_1 %VALUE_2 ...    Define the isodose percentages (in absolute values) (default = 90 50 10)" << G4endl
	 << " -overSurrounding FACTOR   limit voxel values to FACTOR*average values of surrounding voxels" << G4endl
	 << " -bOverlayCT 0/1   if there is a CT image, draw the dose and nuclear medicine images over it, with the CT in grey scale (default = 1, only with SVG drawer)" << G4endl
	 << " -overlayOpacity VALUE   opacity (0-1) of the dose or nuclear medicine colors drawn over the CT (default = 0.6)" << G4endl
	 << " -CTMin VALUE   CT value drawn as black when the CT is drawn below another image (default = minimum value in CT image)" << G4endl
	 << " -CTMax VALUE   CT value drawn as white when the CT is drawn below another image (default = maximum value in CT image)" << G4endl
	 << " -bFigureTitle    Show the figure titleor not (1) " << G4endl;
#ifndef GAMOS_ROOT
  G4cout << " Without ROOT the figures are drawn as SVG files (-drawerType SVG, default): " << G4endl
	 << " -imageFormat FORMAT   svg (no conversion), png, jpg (default), gif, bmp, tiff (built-in renderer), pdf, ps, eps, webp (converted from SVG if a converter is found) " << G4endl
	 << " -jpgQuality N   quality (1-100, default 90) of jpg files written by the built-in renderer " << G4endl
	 << " Environment variable GM_FIGURE_NTHREADS: number of threads writing png/jpg/gif/bmp/tiff figures in background (default: number of cores - 1, at most 16; 0: no threads) " << G4endl
	 << " -SVGConverter  auto   (auto/builtin: built-in renderer for png/jpg/gif/bmp/tiff, for the other formats look for rsvg-convert, inkscape, magick, convert in PATH; none; or program name/path) " << G4endl
	 << " -nContours N   number of color levels (default 20) " << G4endl;
#endif
}

  
