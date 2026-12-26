#include "GmModuleJaws.hh"
#include "GmModuleMgr.hh"

#include "G4tgrUtils.hh"
#include "G4tgrVolumeMgr.hh"
#include "G4UIcommand.hh"
#include "CLHEP/Units/SystemOfUnits.h"
#include "GmGeomVerbosity.hh"
#include "GamosCore/GamosData/Distributions/include/GmNumericDistributionLinLin.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmDistributionMgr.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"

#include <sstream>

//------------------------------------------------------------------------
GmModuleJaws::GmModuleJaws( const std::vector<G4String>& par ) : GmVModule(par)
{
}

//------------------------------------------------------------------------
void GmModuleJaws::BuildObjects()
{
  G4int ip = 0;

  SetWord("NAME",ip++);
  GmModuleMgr::GetInstance()->RegisterModule(this,theWords["NAME"]);
  theName = theWords["NAME"];

  SetWord("ORIENTATION",ip++);
  if( theWords["ORIENTATION"]!="X" &&  theWords["ORIENTATION"]!="Y"){
    G4Exception("GmModuleJaws::BuildObjects",
		"Wrong ORIENTATION",
		FatalErrorInArgument,
		G4String("It is: "+theWords["ORIENTATION"]+" , while it should be X or Y").c_str());
  }  
  SetWord("JAWSTIPTYPE",ip++);
  /*if( theWords["LEAFTIPTYPE"] == "ROUND_DISP_POSFILE" ) {
    theWords["LEAFTIPTYPE"] == "ROUND_POSFILE";
    }*/
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintW("NAME") << PrintW("ORIENTATION") << PrintW("JAWSTIPTYPE") << G4endl;
#endif
  SetWord("XHDIM",ip++);
  SetWord("YHDIM",ip++);
  SetWord("ZHDIM",ip++);
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) )  G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("XHDIM") << PrintWVal("YHDIM") << PrintWVal("ZHDIM") << G4endl;
#endif
  if( theWords["JAWSTIPTYPE"] == "ROUND" ) {
    SetWord("TIP_RADIUS",ip++);
    theWords["TIP_CIRCLE_Z"] = theWords["ZHDIM"];
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("TIP_RADIUS") << G4endl;
#endif
  } else if( theWords["JAWSTIPTYPE"] == "ROUND_DISP" ) {
    SetWord("TIP_RADIUS",ip++);
    SetWord("TIP_CIRCLE_Z",ip++);
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("TIP_RADIUS") << PrintWVal("TIP_CIRCLE_Z") << theWords["TIP_POS_FILE"] << G4endl;
#endif
  } else if( theWords["JAWSTIPTYPE"] == "ROUND_DISP_POSFILE" ) {
    SetWord("TIP_RADIUS",ip++);
    SetWord("TIP_CIRCLE_Z",ip++);
    SetWord("TIP_POS_FILE",ip++);
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("TIP_RADIUS") << PrintWVal("TIP_CIRCLE_Z") << PrintWVal("TIP_POS_FILE") << G4endl;
#endif
  } else if( theWords["JAWSTIPTYPE"].substr(0,8) == "STRAIGHT" ) {
  } else {
    G4Exception("GmModuleJaws:BuildObjects",
		"MJ001",
		FatalException,
		("JAWS TYPE HAS TO BE STRAIGHT, STRAIGHT_HORIZ, ROUND, ROUND_DISP OR ROUND_DISP_POSFILE, WHILE IT IS "+theWords["JAWSTIPTYPE"]).c_str());
  }
  G4double HVL = 0.;
  if( theWords["JAWSTIPTYPE"] == "ROUND" 
      || theWords["JAWSTIPTYPE"] == "ROUND_DISP" ){
    SetWord("HVL",ip++);
    HVL = G4tgrUtils::GetDouble(theWords["HVL"]);
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("HVL") << G4endl;
  #endif
  }
  
  SetWord("Z_FOCUS",ip++); G4double Z_FOCUS    = G4tgrUtils::GetDouble(theWords["Z_FOCUS"]);
  if( theWords["JAWSTIPTYPE"].substr(0,8) == "STRAIGHT" ) {
    SetWord("RADIUS",ip++);
    if( G4tgrUtils::GetDouble(theWords["RADIUS"]) <= 0. )  {
      G4Exception("GmModuleJaws::BuildObjects",
		  "",
		  FatalErrorInArgument,
		  G4String("RADIUS of movement is " + theWords["RADIUS"]+" , while it should be positive").c_str());
    }
#ifndef GAMOS_NO_VERBOSE
    if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("RADIUS") << G4endl;
#endif
  }
  SetWord("Z_CENTRE",ip++); 
  G4double posZ = G4tgrUtils::GetDouble(theWords["Z_CENTRE"]);
  SetWord("Z_ISOCENTRE",ip++); G4double Z_ISOCENTRE= G4tgrUtils::GetDouble(theWords["Z_ISOCENTRE"]);
  
#ifndef GAMOS_NO_VERBOSE
  if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("Z_FOCUS") << PrintWVal("Z_CENTRE") << PrintWVal("Z_ISOCENTRE") << G4endl;
#endif
  SetWord("FIELD_NEG",ip++);
  SetWord("FIELD_POS",ip++);
  G4double openingNeg = G4tgrUtils::GetDouble(theWords["FIELD_NEG"]);
  G4double openingPos = G4tgrUtils::GetDouble(theWords["FIELD_POS"]);
#ifndef GAMOS_NO_VERBOSE
  if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintWVal("FIELD_NEG") << PrintWVal("FIELD_POS") << G4endl;
#endif
  SetWord("MATE",ip++);
  SetWord("MOTHER_VOLUME",ip++);
#ifndef GAMOS_NO_VERBOSE
  if( GeomVerb(debugVerb) ) G4cout << " GmModuleJaws::BuildObjects " << PrintW("MATE") << PrintW("MOTHER_VOLUME") << G4endl;
#endif
  
  G4String tipType = theWords["JAWSTIPTYPE"];
  G4double XHDIM = G4tgrUtils::GetDouble(theWords["XHDIM"]);
  G4double YHDIM = G4tgrUtils::GetDouble(theWords["YHDIM"]);
  G4double ZHDIM = G4tgrUtils::GetDouble(theWords["ZHDIM"]);
  G4bool bOrientX = ( theWords["ORIENTATION"] == "X" );
  G4double LONGHDIM = bOrientX ? XHDIM : YHDIM; // half length in the direction of movement

  if( Z_ISOCENTRE == Z_FOCUS ) {
    G4Exception("GmModuleJaws::BuildObjects",
		"MJ002",
		FatalErrorInArgument,
		("Z_ISOCENTRE and Z_FOCUS cannot be the same, in module "+theName).c_str());
  }
  G4double slopeN = openingNeg / (Z_ISOCENTRE-Z_FOCUS);
  G4double slopeP = openingPos / (Z_ISOCENTRE-Z_FOCUS);

  std::ostringstream fout;
  fout.precision(10);
  // Names contain the module name, so that there can be several JAWS modules
  G4String RM0Name = "RM0_"+theName;
  G4String RM90Name = "RM90_"+theName;
  G4String RM180Name = "RM180Z_"+theName;
  fout << ":ROTM " << RM0Name << " 0.*deg 0.*deg 0.*deg"; 
  BuildObject( fout );

  //@@@@@ STRAIGHT : jaws are rotated around the focus, so that the tip face is parallel to the line from the focus to the field edge
  if( tipType.substr(0,8) == "STRAIGHT" ) {
    fout << ":VOLU " << theName << " BOX " 
	 << XHDIM << " " << YHDIM << " " << ZHDIM << " " 
	 << theWords["MATE"];
    BuildObject( fout );

    G4double RADIUS = G4tgrUtils::GetDouble(theWords["RADIUS"]);
    G4double signZ = (Z_ISOCENTRE > Z_FOCUS) ? 1. : -1.; // beam direction
    G4String rotname = "RMJ_" + theName;

    //--- First the negative jaw (copy 1), then the positive one (copy 2)
    for( G4int ij = 1; ij <= 2; ij++ ) {
      G4double side = (ij == 1) ? -1. : 1.;
      G4double angle = atan( (ij == 1) ? slopeN : slopeP ); 
      G4double angleB = angle*signZ; // angle with respect to the beam direction: it has the sign of the field
      // position of the centre of the tip face
      G4double borderT = 0.;
      G4double borderZ = 0.;
      if( tipType == "STRAIGHT" ) { // movement along a circle
	borderT = RADIUS*sin(angleB);
	borderZ = posZ - signZ*RADIUS*(1.-cos(angleB));
      } else { // STRAIGHT_HORIZ: the centre of the tip face moves along a straight line
	borderT = RADIUS*tan(angleB);
	borderZ = Z_FOCUS + signZ*RADIUS;
      }
      G4double centreT = borderT + side*LONGHDIM*cos(angleB);
      G4double centreZ = borderZ - side*signZ*LONGHDIM*sin(angleB);
#ifndef GAMOS_NO_VERBOSE
      if( GeomVerb(debugVerb) ) G4cout << " JAWS " << ij << " angle " << angleB/CLHEP::deg << " RADIUS " << RADIUS << " borderT " << borderT << " borderZ " << borderZ << " centreT " << centreT << " centreZ " << centreZ << G4endl;
#endif
      // :ROTM rotates the frame of the mother, i.e. the jaw rotates in the opposite direction
      fout << ":ROTM " << rotname << "_" << ij;
      if( bOrientX ) {
	fout << " 0.*deg " << -angle/CLHEP::deg << "*deg 0.*deg";
      } else {
	fout << " " << angle/CLHEP::deg << "*deg 0.*deg 0.*deg";
      }
      BuildObject( fout );

      PlaceJaw( fout, ij, rotname + "_" + GmGenUtils::itoa(ij), bOrientX, centreT, centreZ );
    }

    //@@@@@ ROUND, ROUND_DISP, ROUND_DISP_POSFILE
  } else { 
    G4double TIP_RADIUS = G4tgrUtils::GetDouble(theWords["TIP_RADIUS"]);
    G4double TIP_CIRCLE_Z = G4tgrUtils::GetDouble(theWords["TIP_CIRCLE_Z"]);
    G4double circleZ = ZHDIM - TIP_CIRCLE_Z; // Z of the circle centre with respect to the jaw centre
    if( LONGHDIM*2 <= TIP_RADIUS ) {
      // the circle is longer than the jaw
      fout << ":SOLID " << theName << "_b TUBE 0. " << TIP_RADIUS << " " << (bOrientX ? YHDIM : XHDIM)+1.;
      BuildObject( fout );
    } else {
      // The circle is shorter than the jaw: a box is added, so that the back of the jaw is not made round
      fout << ":SOLID " << theName << "_tube TUBE 0. " << TIP_RADIUS << " " << (bOrientX ? YHDIM : XHDIM)+1.;
      BuildObject( fout );
      G4double boxHLen = LONGHDIM - TIP_RADIUS/2. + 0.5; // from the circle centre to 1 mm after the back of the jaw
      fout << ":SOLID " << theName << "_box BOX ";
      if( bOrientX ) {
	fout << boxHLen << " " << TIP_RADIUS << " " << YHDIM+1.;
      } else {
	fout << TIP_RADIUS << " " << boxHLen << " " << XHDIM+1.;
      }
      BuildObject( fout );
      fout << ":SOLID " << theName << "_b UNION " << theName << "_tube " << theName << "_box " << RM0Name << " ";
      if( bOrientX ) {
	fout << boxHLen << " 0. 0.";
      } else {
	fout << "0. " << boxHLen << " 0.";
      }
      BuildObject( fout );
    }

    fout << ":SOLID " << theName << "_a BOX " << XHDIM << " " << YHDIM << " " << ZHDIM;
    BuildObject( fout );

    if( bOrientX ) {
      fout << ":ROTM " << RM90Name << " 90.*deg 0.*deg 0.*deg ";
      BuildObject( fout );
      fout << ":SOLID " << theName << " INTERSECTION " << theName << "_a " << theName << "_b "
	   << RM90Name << " " << TIP_RADIUS-XHDIM << " 0. " << circleZ;
    } else {
      fout << ":ROTM " << RM90Name << " 0.*deg 90.*deg 0.*deg ";
      BuildObject( fout );
      fout << ":SOLID " << theName << " INTERSECTION " << theName << "_a " << theName << "_b "
	   << RM90Name << " 0. " << TIP_RADIUS-YHDIM << " " << circleZ;
    }
    BuildObject( fout );
    
    fout << ":VOLU " << theName << " "  << theName << " "  << theWords["MATE"];
    BuildObject( fout );

    fout << ":ROTM " << RM180Name << " 0.*deg 0.*deg 180.*deg ";
    BuildObject( fout );

    //--- Calculate the positions of the centres of the jaws
    G4double posCircleZ = posZ + circleZ;
    G4double posCN = 0.;
    G4double posCP = 0.;
    if( tipType == "ROUND" || tipType == "ROUND_DISP" ) {
      posCN = GetPosRound( posCircleZ-Z_FOCUS, slopeN, TIP_RADIUS, GetHalfHVLX(HVL,slopeN), -1 );
      posCP = GetPosRound( posCircleZ-Z_FOCUS, slopeP, TIP_RADIUS, GetHalfHVLX(HVL,slopeP), 1 );
#ifndef GAMOS_NO_VERBOSE
      if( GeomVerb(debugVerb) ) G4cout << " POS_CIRCLE_CENTRE NEG " << posCN << " slopeN " << slopeN << " POS " << posCP << " slopeP " << slopeP << " posCircleZ " << posCircleZ  <<  G4endl;  
#endif
      posCN -= LONGHDIM-TIP_RADIUS;
      posCP += LONGHDIM-TIP_RADIUS;
      
    } else { // ROUND_DISP_POSFILE
      G4String distName = "leafPosJawsDist_"+theName;
      GmParameterMgr::GetInstance()->AddParam(distName+":FileName " + theWords["TIP_POS_FILE"], PTstring);
      GmParameterMgr::GetInstance()->AddParam(distName+":Data InitialPosX", PTstring); // dummy data
      std::vector<G4String> paramDist;
      paramDist.push_back(distName);
      paramDist.push_back("GmNumericDistributionLinLin");
      GmNumericDistributionLinLin* posLeafDist = (GmNumericDistributionLinLin*)(GmDistributionMgr::GetInstance()->FindOrBuildDistribution(paramDist));
      posLeafDist->Initialize();
      
      posCN = -posLeafDist->GetNumericValueFromIndex(-openingNeg);
      posCP = posLeafDist->GetNumericValueFromIndex(openingPos);
#ifndef GAMOS_NO_VERBOSE
      if( GeomVerb(debugVerb) ) G4cout << " posCN " << posCN << " from " << openingNeg << " posCP " << posCP << " from " << openingPos << G4endl;
#endif
      // values in file are projected in the isocentre plane
      G4double scale = (posCircleZ-Z_FOCUS)/(Z_ISOCENTRE-Z_FOCUS);
      posCN *= scale;
      posCP *= scale;

      G4double angle = asin( fabs(circleZ)/TIP_RADIUS );
#ifndef GAMOS_NO_VERBOSE
      if( GeomVerb(testVerb) )  G4cout << " ZHDIM-TIP_CIRCLE_Z ANGLE " << angle << " " << cos(angle) << " posCN " << posCN << " posCP " << posCP << G4endl;
#endif
      posCN -= LONGHDIM*cos(angle);
      posCP += LONGHDIM*cos(angle);
    }
    
    //--- First the negative jaw (copy 2), then the positive one (copy 1)
    PlaceJaw( fout, 2, RM180Name, bOrientX, posCN, posZ );
    PlaceJaw( fout, 1, RM0Name, bOrientX, posCP, posZ );
  }

}

//------------------------------------------------------------------------
void GmModuleJaws::PlaceJaw( std::ostringstream& fout, G4int copyNo, const G4String& rotName, G4bool bOrientX, G4double posT, G4double posZ )
{
  fout << ":PLACE " << theName << " " << copyNo << " " << theWords["MOTHER_VOLUME"] << " " << rotName << " ";
  if( bOrientX ) {
    fout << posT << " 0. ";
  } else {
    fout << "0. " << posT << " ";
  }
  fout << posZ;
  BuildObject( fout );
}

//------------------------------------------------------------------------
GmModuleJaws::~GmModuleJaws()
{
}
