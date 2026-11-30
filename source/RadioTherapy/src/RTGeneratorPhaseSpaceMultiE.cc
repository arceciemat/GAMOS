#include "G4Event.hh"
#include "G4ParticleDefinition.hh"
#include "G4PrimaryVertex.hh"
#include "G4PrimaryParticle.hh"
#include "G4Gamma.hh"
#include "G4Electron.hh"
#include "G4Positron.hh"
#include "G4Neutron.hh"
#include "G4Proton.hh"
#include "G4RunManager.hh"
#include "G4Threading.hh"
#include "G4StateManager.hh"
#include "G4AutoLock.hh"
#include "globals.hh"
#include <vector>
#include <cmath>

#include "RTGeneratorPhaseSpaceMultiE.hh"
#include "GamosCore/GamosGenerator/include/RTIonPlanScanSpotSource.hh"
#include "GamosCore/GamosGenerator/include/RTVPlanSource.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"
#include "iaea_header.hh"
#include "iaea_record.hh"
#include "iaea_utilities.hh"
#include "RTVerbosity.hh"

namespace {
  //--- Multithreading: file position shared by all the threads, each particle is read once
  struct SharedPS {
    FILE* theFile;
    G4int theNRecycled;
    G4bool bExhausted;
  };
  G4Mutex theMultiEMutex = G4MUTEX_INITIALIZER;
  std::map<G4String,SharedPS*> theSharedPSs;
}

//------------------------------------------------------------------------
RTGeneratorPhaseSpaceMultiE::RTGeneratorPhaseSpaceMultiE()
{
  Init();
}

//------------------------------------------------------------------------
RTGeneratorPhaseSpaceMultiE::~RTGeneratorPhaseSpaceMultiE()
{
}

//------------------------------------------------------------------------
void RTGeneratorPhaseSpaceMultiE::Init()
{
  //--- Multithreading: the plan source places the phantom at the isocenter of the plan in the master thread when it is created,
  //--- so the geometry has to exist (else the beam would miss the phantom)
  if( G4Threading::IsMultithreadedApplication() && G4Threading::IsMasterThread()
      && G4StateManager::GetStateManager()->GetCurrentState() == G4State_PreInit ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::Init",
		"",
		FatalException,
		"In multithreading, /gamos/generator RTGeneratorPhaseSpaceMultiE has to be selected after /run/initialize (the geometry must exist to place the phantom at the isocenter of the plan). Move the plan parameters (source:...) and RTGeneratorPhaseSpaceMultiE:... parameters before the generator, and the generator after /run/initialize");
  }

  GmParameterMgr* parmgr = GmParameterMgr::GetInstance();

  theSourceName = parmgr->GetStringValue("RTGeneratorPhaseSpaceMultiE:SourceName", "source");
  theFileListName = parmgr->GetStringValue("RTGeneratorPhaseSpaceMultiE:FileListName", "");
  if( theFileListName == "" ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::Init",
		"",
		FatalException,
		"No list of phase space files, use parameter '/gamos/setParam RTGeneratorPhaseSpaceMultiE:FileListName <FILE_NAME>', with lines: ENERGY PHASE_SPACE_FILE_NAME");
  }
  theEnergyTolerance = parmgr->GetNumericValue("RTGeneratorPhaseSpaceMultiE:EnergyTolerance", 0.01*CLHEP::MeV);
  theMaxNRecycle = G4int(parmgr->GetNumericValue("RTGeneratorPhaseSpaceMultiE:MaxNRecycle", 1000));

  //--- Transformation from the frame of the phase space to the beam frame
  std::vector<G4double> inidisp = parmgr->GetVNumericValue("RTGeneratorPhaseSpaceMultiE:OriginalBeamDisplacement", std::vector<G4double>());
  if( inidisp.size() == 0 ) {
    theOriginalBeamDisplacement = G4ThreeVector(0.,0.,0.);
  } else if( inidisp.size() == 3 ){
    theOriginalBeamDisplacement = G4ThreeVector(inidisp[0],inidisp[1],inidisp[2]);
  } else {
    G4Exception("RTGeneratorPhaseSpaceMultiE::Init",
		"",
		FatalErrorInArgument,
		G4String("RTGeneratorPhaseSpaceMultiE:OriginalBeamDisplacement must have 3 arguments: POS_X POS_Y POS_Z, and it has "+GmGenUtils::itoa(inidisp.size())).c_str());
  }

  std::vector<G4double> inirot = parmgr->GetVNumericValue("RTGeneratorPhaseSpaceMultiE:OriginalBeamRotAngles", std::vector<G4double>());
  theOriginalBeamRotAngleX = theOriginalBeamRotAngleY = theOriginalBeamRotAngleZ = 0.;
  if( inirot.size() == 3 ){
    theOriginalBeamRotAngleX = inirot[0];
    theOriginalBeamRotAngleY = inirot[1];
    theOriginalBeamRotAngleZ = inirot[2];
  } else if( inirot.size() != 0 ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::Init",
		"",
		FatalErrorInArgument,
		G4String("RTGeneratorPhaseSpaceMultiE:OriginalBeamRotAngles must have 3 arguments: ANG_X ANG_Y ANG_Z, and it has "+GmGenUtils::itoa(inirot.size())).c_str());
  }

  bOriginalBeamInvert = G4bool(parmgr->GetNumericValue("RTGeneratorPhaseSpaceMultiE:OriginalBeamInvert",0));
  if( bOriginalBeamInvert && inirot.size() != 0 ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::Init",
		"",
		FatalErrorInArgument,
		"RTGeneratorPhaseSpaceMultiE:OriginalBeamRotAngles and RTGeneratorPhaseSpaceMultiE:OriginalBeamInvert cannot be used together");
  }

  ReadFileList();

  theCurrentFile = 0;

  //--- The plan is handled by an RTVPlanSource
  //--- (in multithreading it is also created in the master, where it places the phantom at the isocenter of the plan)
  theRTSource = new RTIonPlanScanSpotSource( theSourceName, "proton" ); // particle is not used, it is given by the phase space file
}

//------------------------------------------------------------------------
void RTGeneratorPhaseSpaceMultiE::ReadFileList()
{
  G4String fileListName = GmGenUtils::FileInPath( theFileListName );
  GmFileIn fin = GmFileIn::GetInstance(fileListName);

  std::vector<G4String> wl;
  G4int ii = 1;
  for( ;; ii++ ){
    if( !fin.GetWordsInLine( wl ) ) break;
    if( wl.size() != 2 ) {
      G4Exception("RTGeneratorPhaseSpaceMultiE::ReadFileList",
		  "",
		  FatalErrorInArgument,
		  G4String("Reading file " + fileListName + ", line number " + GmGenUtils::itoa(ii)
			   + ": all lines must have two words: ENERGY PHASE_SPACE_FILE_NAME").c_str());
    }
    G4String fileName = wl[1];
    if( fileName.length() > 11 && fileName.substr(fileName.length()-11,11) == ".IAEAheader" ) fileName = fileName.substr(0,fileName.length()-11);
    if( fileName.length() > 9 && fileName.substr(fileName.length()-9,9) == ".IAEAphsp" ) fileName = fileName.substr(0,fileName.length()-9);
    theFileNames[ GmGenUtils::GetValue(wl[0]) ] = fileName;
  }

  if( theFileNames.size() == 0 ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::ReadFileList",
		"",
		FatalErrorInArgument,
		("No phase space files in " + fileListName).c_str());
  }
}

//------------------------------------------------------------------------
RTGeneratorPhaseSpaceMultiE::PSFileData* RTGeneratorPhaseSpaceMultiE::GetFileData( G4double energy )
{
  //--- find the closest energy in the list
  std::map<G4double,G4String>::const_iterator ite, iteBest = theFileNames.end();
  G4double diffBest = DBL_MAX;
  for( ite = theFileNames.begin(); ite != theFileNames.end(); ite++ ) {
    G4double diff = std::fabs( (*ite).first - energy );
    if( diff < diffBest ) {
      diffBest = diff;
      iteBest = ite;
    }
  }
  if( iteBest == theFileNames.end() || diffBest > theEnergyTolerance ) {
    G4cerr << " Available energies: " << G4endl;
    for( ite = theFileNames.begin(); ite != theFileNames.end(); ite++ ) {
      G4cerr << " ENERGY " << (*ite).first << " " << (*ite).second << G4endl;
    }
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		"",
		FatalException,
		("No phase space file for energy " + GmGenUtils::ftoa(energy) + " (tolerance " + GmGenUtils::ftoa(theEnergyTolerance) + ")").c_str());
  }

  G4double fileEnergy = (*iteBest).first;
  std::map<G4double,PSFileData*>::const_iterator itef = theFiles.find( fileEnergy );
  if( itef != theFiles.end() ) return (*itef).second;

  //--- first time that the energy is used: open the file (once for all threads) and read its header
  PSFileData* fd = new PSFileData;
  fd->theName = (*iteBest).second;
  {
    G4AutoLock l(&theMultiEMutex);
    std::map<G4String,SharedPS*>::const_iterator itesh = theSharedPSs.find( fd->theName );
    if( itesh == theSharedPSs.end() ) {
      SharedPS* sh = new SharedPS;
      sh->theFile = open_file(const_cast<char*>(fd->theName.c_str()),(char *)(".IAEAphsp"),(char *)("rb"));
      if( !sh->theFile ) {
	G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		    "Wrong argument",
		    FatalErrorInArgument,
		    G4String("Error file not found :  " + fd->theName + ".IAEAphsp").c_str());
      }
      sh->theNRecycled = 0;
      sh->bExhausted = false;
      theSharedPSs[ fd->theName ] = sh;
      fd->theShared = sh;
    } else {
      fd->theShared = (*itesh).second;
    }
  }

  fd->theHeader = (iaea_header_type *) calloc(1, sizeof(iaea_header_type));
  fd->theHeader->fheader = open_file(const_cast<char*>(fd->theName.c_str()),(char *)(".IAEAheader"),(char *)("rb"));
  if( !fd->theHeader->fheader ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		"Wrong argument",
		FatalErrorInArgument,
		G4String("File not found :  " + fd->theName + ".IAEAheader").c_str());
  }
  if( fd->theHeader->read_header() ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		"Wrong argument",
		FatalErrorInArgument,
		G4String("Error reading phase space file:  " + fd->theName + ".IAEAheader").c_str());
  }
  fd->theNParticles = fd->theHeader->nParticles;
  fd->theNOrigEvents = fd->theHeader->orig_histories;
  if( fd->theNParticles <= 0 ) {
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		"",
		FatalErrorInArgument,
		("No particles in phase space file " + fd->theName).c_str());
  }

  fd->theRecord = (iaea_record_type *) calloc(1, sizeof(iaea_record_type));
  fd->theHeader->get_record_contents( fd->theRecord );
  if( fd->theNOrigEvents > 0. ) {
    fd->theWeightFactor = fd->theNParticles / fd->theNOrigEvents;
  } else {
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetFileData",
		"",
		JustWarning,
		("Number of original histories is 0 in file " + fd->theName + ", assuming that it is equal to the number of particles").c_str());
    fd->theWeightFactor = 1.;
  }

#ifndef GAMOS_NO_VERBOSE
  if( RTVerb(infoVerb) ) G4cout << "RTGeneratorPhaseSpaceMultiE: energy " << energy << " uses file " << fd->theName << " NParticles " << fd->theNParticles << " NOrigHistories " << fd->theNOrigEvents << G4endl;
#endif

  theFiles[ fileEnergy ] = fd;
  return fd;
}

//------------------------------------------------------------------------
G4bool RTGeneratorPhaseSpaceMultiE::ReadParticle( PSFileData* fd )
{
  G4AutoLock l(&theMultiEMutex);
  SharedPS* sh = static_cast<SharedPS*>(fd->theShared);
  if( sh->bExhausted ) return false;

  fd->theRecord->p_file = sh->theFile;
  if( fd->theRecord->read_particle() == FAIL ) {
    fclose( sh->theFile );
    sh->theFile = 0;
    if( sh->theNRecycled >= theMaxNRecycle ) {
      sh->bExhausted = true;
      return false;
    }
    sh->theFile = open_file(const_cast<char*>(fd->theName.c_str()),(char *)(".IAEAphsp"),(char *)("rb"));
    sh->theNRecycled++;
#ifndef GAMOS_NO_VERBOSE
    if( RTVerb(infoVerb) ) G4cout << "RTGeneratorPhaseSpaceMultiE: RECYCLING phase space file " << fd->theName << " " << sh->theNRecycled << G4endl;
#endif
    fd->theRecord->p_file = sh->theFile;
    if( !sh->theFile || fd->theRecord->read_particle() == FAIL ) {
      sh->bExhausted = true;
      return false;
    }
  }
  return true;
}

//------------------------------------------------------------------------
void RTGeneratorPhaseSpaceMultiE::SelectFile( G4double energy )
{
  theCurrentFile = GetFileData( energy );
#ifndef GAMOS_NO_VERBOSE
  if( RTVerb(debugVerb) ) G4cout << "RTGeneratorPhaseSpaceMultiE::SelectFile energy " << energy << " file " << theCurrentFile->theName << " weight factor " << theCurrentFile->theWeightFactor << G4endl;
#endif
}

//------------------------------------------------------------------------
G4ParticleDefinition* RTGeneratorPhaseSpaceMultiE::GetParticleDef( G4int iaeaType ) const
{
  switch( iaeaType ){
  case 1:
    return G4Gamma::Gamma();
  case 2:
    return G4Electron::Electron();
  case 3:
    return G4Positron::Positron();
  case 4:
    return G4Neutron::Neutron();
  case 5:
    return G4Proton::Proton();
  default:
    G4Exception("RTGeneratorPhaseSpaceMultiE::GetParticleDef",
		"Wrong argument",
		FatalErrorInArgument,
		G4String("Particle code not supported " + GmGenUtils::itoa( iaeaType )).c_str());
  }
  return 0;
}

//------------------------------------------------------------------------
void RTGeneratorPhaseSpaceMultiE::GeneratePrimaries(G4Event* evt)
{
  //--- Each event is a particle of the beam: the plan gives the beam state (and then the phase space file) of the event.
  //--- In multithreading the event ID is the global one, so the spot only depends on it.
  static G4bool bWarnedShifter = false;
  if( !bWarnedShifter ) {
    bWarnedShifter = true;
    if( !GmParameterMgr::GetInstance()->IsParameterInScript("RTVPlanSource:BeamVolumesAssociated") ) {
      G4Exception("RTGeneratorPhaseSpaceMultiE::GeneratePrimaries","No beam volumes associated",JustWarning,
        "No volume has been associated to the beam: the phase spaces do not include the range shifter (or any other nozzle element placed after the phase space plane), so if the plan uses it, it must be associated with /gamos/generator/RTPlan/associateBeamVolumes SOURCE_NAME VOLUME_NAME. Otherwise the dose will be wrong.");
    }
  }
  G4bool bOK = true;
  G4bool bChanged = false;
  RTBeamStateData bsdata = theRTSource->GetBeamStateForEvent( evt, bOK, bChanged );
  if( !bOK ) return; // end of plan
  if( bChanged || !theCurrentFile ) SelectFile( bsdata.Energy );

  if( !ReadParticle( theCurrentFile ) ) {
    G4RunManager::GetRunManager()->AbortRun();
    G4Exception("RTGeneratorPhaseSpaceMultiE::GeneratePrimaries",
		"Too many events demanded",
		JustWarning,
		G4String("FAILED reading event " + GmGenUtils::itoa(evt->GetEventID()) + " from file " + theCurrentFile->theName
			 + ": no more particles, increase RTGeneratorPhaseSpaceMultiE:MaxNRecycle").c_str() );
    return;
  }

  iaea_record_type* rec = theCurrentFile->theRecord;

  G4ParticleDefinition* particleDef = GetParticleDef( rec->particle );

  //--- Position and momentum in the frame of the phase space -> beam frame (beam along -Z, origin at the beam axis)
  G4double mom = std::sqrt( rec->energy*rec->energy + 2.*rec->energy*particleDef->GetPDGMass() );
  G4ThreeVector pos( rec->x, rec->y, rec->z );
  pos *= CLHEP::cm;
  G4ThreeVector dir( rec->u, rec->v, rec->w );

  if( bOriginalBeamInvert ) {
    pos *= -1;
    dir *= -1;
  } else {
    dir.rotateX( theOriginalBeamRotAngleX );
    dir.rotateY( theOriginalBeamRotAngleY );
    dir.rotateZ( theOriginalBeamRotAngleZ );
    pos.rotateX( theOriginalBeamRotAngleX );
    pos.rotateY( theOriginalBeamRotAngleY );
    pos.rotateZ( theOriginalBeamRotAngleZ );
  }
  pos += theOriginalBeamDisplacement;

  //--- beam frame -> world: spot divergence, gantry angles and position of the beam of the plan (done by the RTVPlanSource)
  G4ThreeVector worldPos, worldDir;
  theRTSource->TransformFromBeam( pos, dir.unit(), worldPos, worldDir );
  G4ThreeVector momV = worldDir * mom;

#ifndef GAMOS_NO_VERBOSE
  if( RTVerb(debugVerb) ) G4cout << "RTGeneratorPhaseSpaceMultiE::GeneratePrimaries EventID " << evt->GetEventID() << " file " << theCurrentFile->theName
				 << " E " << rec->energy << " pos " << pos << " -> " << worldPos << " dir " << dir << " -> " << worldDir << G4endl;
#endif

  G4PrimaryParticle* particle = new G4PrimaryParticle( particleDef, momV.x(), momV.y(), momV.z() );
  //--- the file has nParticles particles for nOrigEvents beam particles, and each event is a beam particle
  particle->SetWeight( rec->weight * theCurrentFile->theWeightFactor );

  G4PrimaryVertex* vtx = new G4PrimaryVertex( worldPos, 0. );
  vtx->SetPrimary( particle );
  evt->AddPrimaryVertex( vtx );
}
