//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  GAMOS software  is  copyright of the Copyright  Holders  of *
// * the GAMOS Collaboration.  It is provided  under  the  terms  and *
// * conditions of the GAMOS Software License,  included in the  file *
// * LICENSE and available at  http://fismed.ciemat.es/GAMOS/license .*
// * These include a list of copyright holders.                       *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GAMOS collaboration.                       *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the GAMOS Software license.           *
// ********************************************************************
//

#include "G4GeometryManager.hh"
#include <map>
#include <set>
#include <cmath>
#include "CLHEP/Evaluator/Evaluator.h"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosReadDICOM/include/GmSqdose.hh"
#include "DICOM/DICOMBase/include/DicomMgr.hh"
#include "DICOM/DICOMBase/include/DicomParameterMgr.hh"
#include "DICOM/DICOMBase/include/DicomVImage.hh"
#include "DICOM/DICOMBase/include/DicomVImageStr.hh"
#include "DICOM/DICOMReaders/include/DicomReaderMgr.hh"
#include "DICOM/DICOMReaders/include/DicomReaderG4dcmCT.hh"


G4String theOperation;
std::vector<G4String> theFileInNames;
G4String theFileOutName;

void ReadAlphaBetaPerVoxel(const std::vector<G4String>& g4dcmCTFiles, const G4String& alphaFileName, size_t nVoxels);
size_t theNVoxelsNoAlpha = 0; // voxels in no structure with alpha/beta
G4double theAlphaDefault = 0.;
G4bool bAlphaDefault = false;
std::vector<G4double> theAlphaBetas; // alpha/beta of each voxel (only if -fG4dcmCT and -fAlphaBeta are given)
G4String ReplaceStandaloneAB(const G4String& oper, const G4String& value);
G4double SafeEvaluate(const G4String& expr, G4bool& bOK);
size_t theNVoxelsEvalError = 0; // voxels where the operation cannot be evaluated (division by 0, sqrt of negative...): dose set to 0
G4String theFirstEvalError;
G4bool bMinValue = false; // -min option: minimum value of the result
G4double theMinValue = 0.;
size_t theNVoxelsAtMin = 0;
void DoFilteringOut();
void DoArithmeticOperation();
bool applyOperator(G4double lhs, G4String op, G4double rhs);
int verbose = 1;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

int main(int argc,char** argv) 
{
  //  G4tgrUtils::bAllowErrors = true;
  
  if( argc < 2 || G4String(argv[1]) == "-help" ) {
    G4cout << "USAGE: operateSqdose OPERATION -fIn SQDOSE1 [-fIn SQDOSE2 ...] -fOut SQDOSE_OUT [-min VALUE] [-fG4dcmCT G4DCMCT_FILE -fAlphaBeta ALPHABETA_FILE]" << G4endl
	   << "   (old syntax still valid: operateSqdose OPERATION SQDOSE_OUT SQDOSE1 SQDOSE2 ...)" << G4endl
	   << "  OPERATION  expression of X1, X2 ... (dose of each -fIn file, in order); in the expression quote the operation: 'X1*X2'" << G4endl
	   << "             or filterOut=... (only one -fIn file)" << G4endl
	   << "             If -fG4dcmCT and -fAlphaBeta are given, the word AB in the operation is replaced in each voxel by the alpha/beta of its structure" << G4endl
	   << "  -min       minimum value of the result of the operation: a voxel with a lower result is set to this value (voxels where the operation cannot be evaluated are not changed, they are set to 0)" << G4endl
	   << "  -fG4dcmCT  G4dcmCT file that contains the structures of each voxel" << G4endl
	   << "  -fAlphaBeta   text file with one line per structure: STRUCTURE_NAME alpha/beta  (a line 'DEFAULT value' sets the value for voxels in no listed structure)" << G4endl;
    return 0;
  }

  theOperation = argv[1];
  std::vector<G4String> theG4dcmCTFiles;
  G4String theAlphaBetaFileName;
  if( argc > 2 && argv[2][0] == '-' ) {
    //--- new syntax: options
    DicomParameterMgr* paramMgr = (DicomParameterMgr*)(DicomParameterMgr::GetInstance());
    for( G4int ii = 2; ii < argc; ii += 2 ) {
      G4String argvstr = argv[ii];
      if( ii+1 >= argc || argv[ii+1][0] == '-' ) {
	G4Exception("operateSqdose","Wrong arguments",FatalErrorInArgument,
		    ("Argument without value: "+argvstr).c_str());
      }
      if( argvstr == "-fIn" ) {
	//--- -fIn can be followed by several files, until next option
	theFileInNames.push_back(argv[ii+1]);
	while( ii+2 < argc && argv[ii+2][0] != '-' ) {
	  theFileInNames.push_back(argv[ii+2]);
	  ii++;
	}
      } else if( argvstr == "-fOut" ) {
	theFileOutName = argv[ii+1];
      } else if( argvstr == "-min" ) {
	theMinValue = GmGenUtils::GetValue(argv[ii+1]);
	bMinValue = true;
      } else if( argvstr == "-fAlphaBeta" || argvstr == "-alphaBeta" ) {
	theAlphaBetaFileName = argv[ii+1];
      } else if( argvstr == "-fG4dcmCT" ) {
	theG4dcmCTFiles.push_back(argv[ii+1]);
	if( paramMgr->ReadParameter( argv, ii ) == -1 ) {
	  G4Exception("operateSqdose","Wrong argument",FatalErrorInArgument,"Cannot process -fG4dcmCT");
	}
      } else {
	G4Exception("operateSqdose","Wrong argument",FatalErrorInArgument,
		    ("Argument can be -fIn -fOut -min -fG4dcmCT -fAlphaBeta (or -alphaBeta), it is "+argvstr).c_str());
      }
    }
    if( theFileOutName == "" || theFileInNames.size() == 0 ) {
      G4Exception("operateSqdose","Missing argument",FatalErrorInArgument,"YOU MUST SUPPLY AT LEAST ONE -fIn AND ONE -fOut");
    }
    if( theG4dcmCTFiles.size() > 1 ) {
      G4Exception("operateSqdose","Wrong argument",FatalErrorInArgument,"AT MOST ONE -fG4dcmCT FILE");
    }
    if( (theG4dcmCTFiles.size() == 1) != (theAlphaBetaFileName != "") ) {
      G4Exception("operateSqdose","Wrong argument",FatalErrorInArgument,"-fG4dcmCT AND -fAlphaBeta MUST BE GIVEN TOGETHER");
    }
  } else {
    //--- old syntax
    theFileOutName =  argv[2];
    for( G4int ii = 3; ii < argc; ii++){
      theFileInNames.push_back(argv[ii]);
    }
  }
  if( verbose >= 1 ) G4cout << " theOperation " << theOperation << G4endl;

  if( theOperation.substr(0,10) != "filterOut=" ) {
    if( theFileInNames.size() < 1 ) {
      G4Exception("sumSqdose",
		  "DoArithmeticOperation ",
		  FatalErrorInArgument,
		  "YOU MUST SUPPLY AT LEAST ONE INPUT SQDOSE FILE: OPERATION SQDOSE_OUT SQDOSE1 SQDOSE2 ... SQDOSEn");
    }
    if( theAlphaBetaFileName != "" ) ReadAlphaBetaPerVoxel( theG4dcmCTFiles, theAlphaBetaFileName, 0 );
    DoArithmeticOperation();
    
  } else {
    if( theFileInNames.size() != 1 ) {
      G4Exception("sumSqdose",
		  "DoFilteringOut",
		  FatalErrorInArgument,
		  "YOU MUST SUPPLY ONE INPUT SQDOSE FILE: OPERATION SQDOSE_OUT SQDOSE1 ");
    }
    theOperation = theOperation.substr(10);
    DoFilteringOut();
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
void DoArithmeticOperation()
{
  G4int nFilesInOper = 0;
  for( G4int ii=1; ; ii++ ) {
    if( theOperation.find("X"+GmGenUtils::itoa(ii)) != std::string::npos ) {
      nFilesInOper ++;
      if( verbose >= 1 ) G4cout << ii << " operateSqdose " << nFilesInOper << " " << theFileInNames.size() << G4endl; 
    } else {
      if( verbose >= 1 ) G4cout << ii << " " << "X"+GmGenUtils::itoa(ii) << " operateSqdose " << nFilesInOper << " " << theFileInNames.size() << G4endl;
      break;
    }
  }
  G4int nFilesInArguments = theFileInNames.size();
  if( nFilesInOper != nFilesInArguments ) { 
	  G4Exception("operateSqdose",
		      "Wrong type of output file (third argument)",
		      FatalErrorInArgument,
		      "Number of sqdose files must be the same that number of Xi in operation");   
  }


  //--- Check the operation before reading any file: it must contain only X1..Xn, AB (if -fAlphaBeta is given) and math functions
  {
    G4String testOper = theOperation;
    for( G4int jj = nFilesInOper; jj >= 1; jj-- ) { // from the biggest, so that X1 does not replace part of X10
      testOper = GmGenUtils::ReplaceAll(testOper, "X"+GmGenUtils::itoa(jj), "1");
    }
    if( theAlphaBetas.size() != 0 ) testOper = ReplaceStandaloneAB(testOper, "1");
    G4bool bTestOK;
    SafeEvaluate(testOper, bTestOK); // fatal error if it has a syntax error, unknown variable or unknown function
  }

  FILE* fout  = fopen(theFileOutName,"wb");

  std::vector<GmSqdose*> theSqdoseFiles;
  std::vector<std::vector<float>> theDoseValues;
  std::vector<float> theDoseSqs;
  size_t nVoxels = 0;
  SqdoseType sqtype = SqTALL;

  for( size_t ii = 0; ii < theFileInNames.size(); ii++){
    if( verbose >= 1 ) G4cout << "operateSqdose: Reading file " << theFileInNames[ii] << G4endl;
    GmSqdose* sqdose = new GmSqdose();
    sqdose->Read(theFileInNames[ii]);
    theSqdoseFiles.push_back(sqdose);
    std::vector<float> doses = sqdose->GetDoses();
    if( verbose >= 1 ) G4cout << "operateSqdose: Read file " << theFileInNames[ii] << " NDOSES " << doses.size() << G4endl;
    theDoseValues.push_back(doses);
    if( ii == 0 ) {
      nVoxels = doses.size();
      theDoseSqs = sqdose->GetDoseSqs(); 
      sqtype = sqdose->GetSqdoseType();
    } else {
      if( nVoxels != doses.size() ) {
	G4ExceptionDescription msg;
	msg << "Two sqdose files with different number of voxels: "
	    << theFileInNames[0] <<": " << GmGenUtils::itoa(nVoxels)
	    << theFileInNames[ii] <<": " << GmGenUtils::itoa(doses.size()) << G4endl;
	G4Exception("operateSqdose",
		    "",
		    FatalErrorInArgument,
		    msg);
      }
      if( sqtype != sqdose->GetSqdoseType() ) {
	G4ExceptionDescription msg;
	msg << "Two sqdose files with different type: "
	    << theFileInNames[0] <<": " << theSqdoseFiles[0]->GetTypeStr()
	    << theFileInNames[ii] <<": " << sqdose->GetTypeStr() << G4endl;
	G4Exception("operateSqdose",
		    "",
		    FatalErrorInArgument,
		    msg);
      }
    }
  }

  if( theAlphaBetas.size() != 0 && theAlphaBetas.size() != nVoxels ) {
    G4ExceptionDescription msg;
    msg << "Number of voxels in G4dcmCT structures (" << theAlphaBetas.size() << ") is different from number of voxels in sqdose files (" << nVoxels << ")";
    G4Exception("operateSqdose","",FatalErrorInArgument,msg);
  }

  //---- Initialize sqdose out with 1st sqdose (any would serve) 
  GmSqdose sqdoseOut;
  GmSqdose* sqdose1st = theSqdoseFiles[0];
  GmSqdoseHeader* sqdoseOutHeader = sqdose1st->GetHeader();
  sqdoseOut.SetHeader(sqdoseOutHeader);
  std::vector<float> doses1st = sqdose1st->GetDoses(); 
  sqdoseOut.SetDoses( doses1st );
  std::vector<float> doseSqs1st = sqdose1st->GetDoses(); 
  sqdoseOut.SetDoseSqs( doseSqs1st );
  std::vector<float> dosesOut = sqdoseOut.GetDoses();
  SqdoseType sqtypeOut = sqdose1st->GetSqdoseType();
  sqdoseOut.SetSqdoseType(sqtypeOut);
    
  //----- Loop to voxels and fill using the operation
  for( size_t ii =0; ii < nVoxels; ii++ ) {
    G4String operSubs = theOperation;
    for( G4int jj=0; jj < nFilesInOper; jj++ ) {
      G4String xstr = "X"+GmGenUtils::itoa(jj+1);
      G4String doseStr = GmGenUtils::ftoa(theDoseValues[jj][ii]);
      operSubs = GmGenUtils::ReplaceAll(operSubs, xstr, doseStr);
      // G4cout << ii << jj << " operSubs.replace " << operSubs << " " << xstr << " -> " << doseStr <<G4endl;
    }
    if( theAlphaBetas.size() != 0 ) {
      operSubs = ReplaceStandaloneAB(operSubs, GmGenUtils::ftoa(theAlphaBetas[ii]));
    }
    G4bool bEvalOK;
    G4double newDose = SafeEvaluate(operSubs, bEvalOK);
    if( !bEvalOK ) {
      if( theNVoxelsEvalError == 0 ) theFirstEvalError = operSubs;
      theNVoxelsEvalError++;
      newDose = 0.;
    } else if( bMinValue && newDose < theMinValue ) {
      newDose = theMinValue;
      theNVoxelsAtMin++;
    }
    /*    if (std::isnan(newDose)) {
      newDose = 0.0;  
    }
    if (std::isinf(newDose)) {
      newDose = 0.0;  
      } */
    dosesOut[ii] = newDose;
    if( verbose >= 3 && dosesOut[ii] != 0. ) G4cout << ii << " " <<operSubs << " dosesOut " << dosesOut[ii] << G4endl;
  }

  sqdoseOut.SetDoses(dosesOut);
  sqdoseOut.Print(fout);

  if( bMinValue ) {
    G4cout << "operateSqdose: " << theNVoxelsAtMin << " of " << nVoxels << " voxels had a result below the minimum " << theMinValue << " and were set to it" << G4endl;
  }
  if( theNVoxelsEvalError != 0 ) {
    G4cout << "operateSqdose: " << theNVoxelsEvalError << " of " << nVoxels << " voxels could not be evaluated (division by zero, square root of negative number...): output value set to 0. First one: " << theFirstEvalError << G4endl;
  }
  if( theNVoxelsNoAlpha != 0 ) {
    G4cout << "operateSqdose: " << theNVoxelsNoAlpha << " of " << nVoxels << " voxels are in no structure with an alpha/beta: "
	   << (bAlphaDefault ? "used DEFAULT value " + GmGenUtils::ftoa(theAlphaDefault) : G4String("alpha/beta set to 0 (add a DEFAULT line to the alpha/beta file to change it)")) << G4endl;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
void DoFilteringOut()
{

  //--- Separate filters
  std::vector<G4String> theFilters;
  /*  std::stringstream ss(theOperation);
  std::string item;
  while (std::getline(ss, item, '&')) {
    theFilters(item);
    }*/
  size_t istart = 0;
  size_t ipos;
  std::vector<G4String> theOperatorsBetweenFilters;
  while ((ipos = theOperation.find('&', istart)) != std::string::npos || (ipos = theOperation.find('|', istart)) != std::string::npos) {
        theFilters.push_back(theOperation.substr(istart, ipos - istart));
        istart = ipos + 1;
	theOperatorsBetweenFilters.push_back(theOperation.substr(ipos,1));
	if( verbose >= 1 ) G4cout<< "DoFilteringOut theOperatorsBetweenFilters " << theOperation.substr(ipos,1) << " N=" << theOperatorsBetweenFilters.size() << G4endl;
  }
  theFilters.push_back(theOperation.substr(istart)); // last part

  std::vector<G4String> theFilterTexts;
  std::vector<G4String> theFilterOperators;
  std::vector<G4double> theFilterLimits;
  //--- Each filter must have a >, < or =
  for( G4String filt : theFilters ) {
    if( verbose >= 1 ) G4cout << " FILTER LOOP " << filt << G4endl;
    G4int operLength = -1;
    size_t iop = filt.find("<=");;
    if( iop != std::string::npos ) {
      operLength = 2;
    } else {
      iop = filt.find("<");
      if( iop != std::string::npos ) {
	operLength = 1;
      } else {
	iop = filt.find("<");
	if( iop != std::string::npos ) {
	  operLength = 1;
	} else {
	  iop = filt.find("=");
	  if( iop != std::string::npos ) {
	    operLength = 1;
	  } else {
	    iop = filt.find("==");
	    if( iop != std::string::npos ) {
	      operLength = 2;
	    } else {
	      iop = filt.find(">");
	      if( iop != std::string::npos ) {
		operLength = 1;
	      } else {
		iop = filt.find(">=");
		if( iop != std::string::npos ) {
		  operLength = 2;
		} else {
		  G4Exception("operateSqdose",
			      "DoFilteringOut",
			      FatalErrorInArgument,
			      ("Operation does not contain an operator <, <=, =, ==, >=, > "+theOperation).c_str());
		}
	      }
	    }
	  }
	}
      }
    }
    theFilterTexts.push_back(filt.substr(0,iop));
    theFilterOperators.push_back(filt.substr(iop,operLength));
    theFilterLimits.push_back(GmGenUtils::GetValue(filt.substr(iop+operLength,9999)));
    if( verbose >= 1 ) G4cout<< "DoFilteringOut  theFilterTexts " << filt.substr(0,iop) << " theFilterOperators " << filt.substr(iop,operLength)
	  << " theFilterLimits " << GmGenUtils::GetValue(filt.substr(iop+operLength,9999)) << " N=" << theFilterLimits.size() << G4endl;
  }
    
  G4int nFilesInArguments = theFileInNames.size();
  if ( nFilesInArguments != 1 ){
    G4Exception("operateSqdose",
		"DoFilteringOut",
		FatalErrorInArgument,
		"Filtering can only be done for one file");   
  }
  FILE* fout  = fopen(theFileOutName,"wb");

  if( verbose >= 1 ) G4cout << "operateSqdose: Reading file " << theFileInNames[0] << G4endl;
  GmSqdose* sqdose = new GmSqdose();
  sqdose->Read(theFileInNames[0]);
  std::vector<float> doses = sqdose->GetDoses();
  std::vector<float> doseSqs = sqdose->GetDoseSqs(); 
  if( verbose >= 1 ) G4cout << "operateSqdose: Read file " << theFileInNames[0] << " NDOSES " << doses.size() << G4endl;

  //---- Initialize sqdose out with 1st, and unique, sqdose 
  GmSqdose sqdoseOut;
  GmSqdoseHeader* sqdoseOutHeader = sqdose->GetHeader();
  sqdoseOut.SetHeader(sqdoseOutHeader);
  sqdoseOut.SetDoses( doses );
  sqdoseOut.SetDoseSqs( doseSqs );
  std::vector<float> dosesOut = sqdoseOut.GetDoses();
  sqdoseOut.SetSqdoseType(sqdose->GetSqdoseType());
    
  //----- Loop to voxels and fill using the filters 
  size_t nVoxels = doses.size();
  for( size_t ii =0; ii < nVoxels; ii++ ) {
    G4double dose = doses[ii];
    for( size_t jj = 0; jj < theFilterLimits.size(); jj++ ) {
      G4String operSubs = theFilterTexts[jj];
      G4String xstr = "X1";
      G4String doseStr = GmGenUtils::ftoa(dose);
      operSubs = GmGenUtils::ReplaceAll(operSubs, xstr, doseStr);
      if( verbose >= 3 ) G4cout << ii << ":" << jj << " operSubs.replace " << operSubs << " " << xstr << " -> " << doseStr <<G4endl;
      G4double newDose = GmGenUtils::GetValue(operSubs);
      G4String op = theFilterOperators[jj];
      G4double limit = theFilterLimits[jj];
      if( applyOperator( newDose, op, limit ) ) {
	newDose = 0.;
      }
      dosesOut[ii] = newDose;
      G4double newDose2 = GmGenUtils::GetValue(operSubs); 
      if( verbose >= 3  &&  newDose2 != 0. ) G4cout << ii << ":" << jj <<" " << newDose << " " << operSubs << " op " << op << " limit " << limit << " ORIG " << newDose2 << G4endl;
      
    }
    if( dosesOut[ii] != 0. ) G4cout << ii << " dosesOut " << dosesOut[ii] << G4endl;
  }

  sqdoseOut.SetDoses(dosesOut);
  sqdoseOut.Print(fout);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
bool applyOperator(G4double lhs, G4String op, G4double rhs) {
    if (op == "<")  return lhs < rhs;
    if (op == ">")  return lhs > rhs;
    if (op == "<=") return lhs <= rhs;
    if (op == ">=") return lhs >= rhs;
    if (op == "=" || op == "==") return lhs == rhs;
    return false; // unknown operator
}



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
void ReadAlphaBetaPerVoxel(const std::vector<G4String>& g4dcmCTFiles, const G4String& alphaFileName, size_t )
{
  //--- Read structure -> alpha/beta list
  std::map<G4String,G4double> alphaOfStruct;
  G4bool bDefault = false;
  G4double alphaDefault = 0.;
  GmFileIn fin = GmFileIn::GetInstance(alphaFileName,true);
  std::vector<G4String> wl;
  for( ;; ) {
    if( !fin.GetWordsInLine(wl) ) break;
    if( wl.size() < 2 ) {
      G4Exception("operateSqdose","",FatalErrorInArgument,
		  ("Line in alpha/beta file must be STRUCTURE_NAME alpha/beta, in file "+alphaFileName).c_str());
    }
    if( wl[0] == "DEFAULT" ) {
      bDefault = true;
      alphaDefault = GmGenUtils::GetValue(wl[1]);
    } else {
      alphaOfStruct[wl[0]] = GmGenUtils::GetValue(wl[1]);
    }
  }

  //--- Read structures from G4dcmCT file
  DicomReaderMgr::GetInstance()->ProcessData();
  std::vector<DicomVReader*> readers = DicomReaderMgr::GetInstance()->GetReaders(DRM_G4dcmCT,false);
  if( readers.size() != 1 ) {
    G4Exception("operateSqdose","",FatalErrorInArgument,"Cannot read the -fG4dcmCT file");
  }
  DicomReaderG4dcmCT* reader = dynamic_cast<DicomReaderG4dcmCT*>(readers[0]);
  if( !reader->HasStructID() ) {
    G4Exception("operateSqdose","",FatalErrorInArgument,("File "+g4dcmCTFiles[0]+" does not contain structures").c_str());
  }
  DicomVImageStr* stImage = reader->GetStructIDImage();
  std::map<G4int,G4String> stNames = reader->GetStructNames();

  //--- alpha/beta of each structure ID
  std::map<G4int,G4double> alphaOfID;
  for( std::map<G4String,G4double>::const_iterator ite = alphaOfStruct.begin(); ite != alphaOfStruct.end(); ite++ ) {
    G4bool bFound = false;
    for( std::map<G4int,G4String>::const_iterator ites = stNames.begin(); ites != stNames.end(); ites++ ) {
      if( GmGenUtils::AreWordsEquivalent( ite->first, ites->second ) ) {
	alphaOfID[ites->first] = ite->second;
	bFound = true;
	break;
      }
    }
    if( !bFound ) G4Exception("operateSqdose","",JustWarning,("Structure in alpha/beta file not found in G4dcmCT file: "+ite->first).c_str());
  }

  //--- alpha/beta of each voxel: a voxel may be in several structures, the average of the alpha/beta of those that have one is taken
  size_t nVox = stImage->GetNoVoxels();
  theAlphaBetas.assign( nVox, alphaDefault );
  theNVoxelsNoAlpha = 0;
  for( size_t ii = 0; ii < nVox; ii++ ) {
    std::set<G4int> ids = stImage->GetIDList( ii );
    G4double sum = 0.;
    G4int nAlpha = 0;
    for( std::set<G4int>::const_iterator ite = ids.begin(); ite != ids.end(); ite++ ) {
      std::map<G4int,G4double>::const_iterator itea = alphaOfID.find(*ite);
      if( itea != alphaOfID.end() ) {
	sum += itea->second;
	nAlpha++;
      }
    }
    if( nAlpha != 0 ) theAlphaBetas[ii] = sum/nAlpha;
    else theNVoxelsNoAlpha++;
  }
  theAlphaDefault = alphaDefault;
  bAlphaDefault = bDefault;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
//--- replace each word AB that is not part of a longer word or number (no letter, digit, '_' or '.' just before or after it)
G4String ReplaceStandaloneAB(const G4String& oper, const G4String& value)
{
  G4String out;
  for( size_t ii = 0; ii < oper.length(); ii++ ) {
    if( oper.compare(ii,2,"AB") == 0 ) {
      G4bool bPrev = ( ii > 0 && ( isalnum(oper[ii-1]) || oper[ii-1] == '_' || oper[ii-1] == '.' ) );
      G4bool bNext = ( ii+2 < oper.length() && ( isalnum(oper[ii+2]) || oper[ii+2] == '_' ) );
      if( !bPrev && !bNext ) {
	out += "(" + value + ")";
	ii++;
	continue;
      }
    }
    out += oper[ii];
  }
  return out;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
//--- evaluate an expression; if it is wrong (syntax) it is a fatal error, if it cannot be calculated for this voxel (division by 0...) bOK is false
G4double SafeEvaluate(const G4String& expr, G4bool& bOK)
{
  static HepTool::Evaluator* eval = 0;
  static G4bool bSyntaxChecked = false;
  if( !eval ) {
    eval = new HepTool::Evaluator();
    eval->setStdMath();
  }
  bOK = true;
  G4double val = eval->evaluate(expr.c_str());
  if( eval->status() != HepTool::Evaluator::OK ) {
    if( eval->status() != HepTool::Evaluator::ERROR_CALCULATION_ERROR && !bSyntaxChecked ) {
      eval->print_error();
      G4Exception("operateSqdose","Wrong operation",FatalErrorInArgument,
		  ("OPERATION IS WRONG: it can only contain X1...Xn (n = number of -fIn files), AB (only if -fAlphaBeta is given), numbers, operators and math functions (sqrt, exp, log...). "
		   "Check for typos, unknown names or unbalanced parentheses. Expression with X's and AB set to 1: "+expr).c_str());
    }
    bOK = false;
    return 0.;
  }
  if( !std::isfinite(val) ) {
    bOK = false;
    return 0.;
  }
  bSyntaxChecked = true;
  return val;
}
