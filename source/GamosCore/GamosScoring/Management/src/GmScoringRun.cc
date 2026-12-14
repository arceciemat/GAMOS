//=====================================================================
//
//  (Description)
//    GmScoringRun Class is for accumulating scored quantities which is 
//  scored using G4MutiFunctionalDetector and G4VPrimitiveScorer.
//  Accumulation is done using G4THitsMap object.
//
//    The constructor GmScoringRun(const std::vector<G4String> mfdName)
//  needs a vector filled with MultiFunctionalDetector names which
//  was assigned at instantiation of MultiFunctionalDetector(MFD).
//  Then GmScoringRun constructor automatically scans primitive scorers
//  in the MFD, and obtains collectionIDs of all collections associated
//  to those primitive scorers. Futhermore, the G4THitsMap objects 
//  for accumulating during a RUN are automatically created too.
//  (*) Collection Name is same as primitive scorer name.
// 
//    The resultant information is kept inside GmScoringRun objects as
//  data members.
//  std::vector<G4String> theCollName;            // Collection Name,
//  std::vector<G4int> theCollID;                 // Collection ID,
//  std::vector<G4THitsMap<G4double>*> theRunMap; // HitsMap for RUN.
//
//  The resualtant HitsMap objects are obtain using access method,
//  GetHitsMap(..).
//
//=====================================================================

#include "GmScoringRun.hh"
#include "GmScoringMgr.hh"
#include "GmScoringVerbosity.hh"
#include "GamosCore/GamosScoring/Management/include/GmVPrimitiveScorer.hh"
#include "GamosCore/GamosUtils/include/GmNumberOfEvent.hh"
#include "G4SDManager.hh"

#include "G4MultiFunctionalDetector.hh"
#include "G4VPrimitiveScorer.hh"

//
//   (The vector of MultiFunctionalDetector name has to given.)
GmScoringRun::GmScoringRun(): G4Run()
{
  theScoringMgr = GmScoringMgr::GetInstance();
  theScoringMgr->SetScoringRun( this );
  
  std::map<G4String,G4MultiFunctionalDetector*> MFDs = theScoringMgr->GetMFDs();
  std::map<G4String,G4MultiFunctionalDetector*>::const_iterator ite;

  //  G4cout <<  "GmScoringRun::GmScoringRun " <<  mfdName << G4endl;
  G4SDManager* SDman = G4SDManager::GetSDMpointer();
  //=================================================
  //  Initalize RunMaps for accumulation.
  //  Get CollectionIDs for HitCollections.
  //=================================================
  //  G4int Nmfd = mfdName.size();
  //  for ( G4int idet = 0; idet < Nmfd ; idet++){  // Loop for all MFD.
  //    G4String detName = mfdName[idet];
  for( ite = MFDs.begin(); ite != MFDs.end(); ite++ ) {
    //    G4String detName = mfdName;
    G4String detName = ((*ite).second)->GetName();
    //    G4cout <<  "GmScoringRun::GmScoringRun " << detName << G4endl;
    //--- Seek and Obtain MFD objects from SDmanager.
    G4MultiFunctionalDetector* mfd =
      (G4MultiFunctionalDetector*)(SDman->FindSensitiveDetector(detName));
    //  G4cout  <<  "GmScoringRun::GmScoringRun mfd " << mfd << G4endl;
    //
    if ( mfd ){
      //  G4cout  <<  "GmScoringRun::GmScoringRun mfd primi " <<  mfd->GetNumberOfPrimitives() << G4endl;
	//--- Loop over the registered primitive scorers.
	for (G4int icol = 0; icol < mfd->GetNumberOfPrimitives(); icol++){
	    // Get Primitive Scorer object.
	    G4VPrimitiveScorer* scorer=mfd->GetPrimitive(icol);
	    // collection name and collectionID for HitsCollection,
            // where type of HitsCollection is G4THitsMap in case of primitive scorer.
            // The collection name is given by <MFD name>/<Primitive Scorer name>.
	    G4String collectionName = scorer->GetName();
	    G4String fullCollectionName = detName+"/"+collectionName;
	    G4int    collectionID = SDman->GetCollectionID(fullCollectionName);
	    //    G4cout  <<  "GmScoringRun::GmScoringRun collectionID " << collectionID << G4endl;

	    //
	    if ( collectionID >= 0 ){
	      //	      G4cout << "GmScoringRun++ "<<fullCollectionName<< " id " << collectionID << G4endl;
		// Store obtained HitsCollection information into data members.
		// And, creates new G4THitsMap for accumulating quantities during RUN.
		theCollName.push_back(fullCollectionName);
		theCollID.push_back(collectionID);
		theRunMap.push_back(new G4THitsMap<G4double>(detName,collectionName));
	    }else{
		G4cout << "** collection " << fullCollectionName << " not found. "<<G4endl;
	    }
	}
    }
  }
}

//
// Destructor
//    clear all data members.
GmScoringRun::~GmScoringRun()
{
  //--- Clear HitsMap for RUN
  G4int Nmap = theRunMap.size();
  for ( G4int i = 0; i < Nmap; i++){
    if(theRunMap[i] ) theRunMap[i]->clear();
  }
  theCollName.clear();
  theCollID.clear();
  theRunMap.clear();
}

//
//  RecordEvent is called at end of event.
//  For scoring purpose, the resultant quantity in a event,
//  is accumulated during a Run.
void GmScoringRun::RecordEvent(const G4Event* aEvent)
{
  numberOfEvent++;  // This is an original line.

  //=============================
  // HitsCollection of This Event
  //============================
  G4HCofThisEvent* HCE = aEvent->GetHCofThisEvent();
  if (!HCE) return;

  //=======================================================
  // Sum up HitsMap of this Event  into HitsMap of this RUN
  //=======================================================
  G4int Ncol = theCollID.size();
  for ( G4int i = 0; i < Ncol ; i++ ){  // Loop over HitsCollection
    G4THitsMap<G4double>* EvtMap=0;
    if ( theCollID[i] >= 0 ){           // Collection is attached to HCE
      EvtMap = (G4THitsMap<G4double>*)(HCE->GetHC(theCollID[i]));
    }else{
      G4cout <<" Error EvtMap Not Found "<< i << G4endl;
    }
    //     G4cout << " EVTMAP " << i << " = " << EvtMap->entries() << G4endl;
    if ( EvtMap )  {
      //=== Sum up HitsMap of this event to HitsMap of RUN.===
      *theRunMap[i] += *EvtMap;
      //======================================================
    }
  }
#ifndef GAMOS_NO_VERBOSE
  if( ScoringVerb(testVerb) )  {
    G4int n = GetNumberOfHitsMap();
    //  G4cout << " GmScoringRun::DumpAllScorer() " << n << " " << theRunMap.size() << G4endl;
    // - GetHitsMap and dump values.
    for ( G4int i = 0; i < n ; i++ ){
      G4THitsMap<G4double>* RunMap = GetHitsMap(i);
      //    G4cout << " GmScoringRun::DumpAllScorer RunMap " << RunMap << G4endl;
      if ( RunMap ) {
	//      G4cout << " PrimitiveScorer RUN: SD = " 
	//	     << RunMap->GetSDname() <<" SCORER = "<< RunMap->GetName() << G4endl;
	G4cout << "GmScoringRun::RecordEvent Number of entries= " << RunMap->entries() << G4endl;
	std::map<G4int,G4double*>::iterator ite;
	for(ite = RunMap->GetMap()->begin(); ite != RunMap->GetMap()->end(); ite++){	
	  G4double sumX = (*(ite->second));
	  G4int index = ite->first;
	  G4cout << RunMap->GetName() << " " << index << " RunMap_score " << sumX << G4endl;
	}
      }
    }
  }
	/*    for ( G4int i = 0; i < Ncol ; i++ ){  // Loop over HitsCollection
      G4cout << GetHitsMap(i)->GetName() << " " << i << G4endl;
      std::map<G4int,G4double*>::iterator ite;
      //      G4THitsMap<G4double> RunMap = *theRunMap[i];
      //   for(ite = RunMap.GetMap()->begin(); ite != RunMap.GetMap()->end(); ite++){
      //	G4cout << RunMap.GetName() << " " << ite->first << " RunMap_score " << *(ite->second) << G4endl;
      // }*/
#endif
}
  
//=================================================================
//  Access method for HitsMap of the RUN
//
//-----
// Access HitsMap.
//  By  MultiFunctionalDetector name and Collection Name.
G4THitsMap<G4double>* GmScoringRun::GetHitsMap(const G4String& detName,
					 const G4String& colName){
    G4String fullName = detName+"/"+colName;
    return GetHitsMap(fullName);
}

//-----
// Access HitsMap.
//  By full description of collection name, that is
//    <MultiFunctional Detector Name>/<Primitive Scorer Name>
G4THitsMap<G4double>* GmScoringRun::GetHitsMap(const G4String& fullName){
    G4int Ncol = theCollName.size();
    for ( G4int i = 0; i < Ncol; i++){
	if ( theCollName[i] == fullName ){
	    return theRunMap[i];
	}
    }
    return NULL;
}

//-----
// - Dump All HitsMap of this RUN. (for debuging and monitoring of quantity).
//   This method calls G4THisMap::PrintAll() for individual HitsMap.
void GmScoringRun::DumpAllScorers()
{
  //  PrintAllScorers();
  std::map<G4String,GmVPrimitiveScorer*> scorers = theScoringMgr->GetScorers();
  if( scorers.size() == 0 ) return; // somebody has initialized a G4Run
  /*  for( auto itep = scorers.begin(); itep != scorers.end(); itep++ ) {
   G4cout << "GmScoringRun scorers " << itep->first << " " << itep->second << G4endl; //GDEB
   } */
  
  // - Number of HitsMap in this RUN.
  G4int n = GetNumberOfHitsMap();
  // G4cout << " GmScoringRun::DumpAllScorer() " << n << " " << theRunMap.size() << G4endl; //GDEB
  // - GetHitsMap and dump values.
  for ( G4int i = 0; i < n ; i++ ){
    //    G4cout << "GmScoringRun GETHITSMAP N= " << GetHitsMap(i)->entries() << G4endl; //GDEB

   G4THitsMap<G4double>* RunMap = GetHitsMap(i);
    //    G4cout << " GmScoringRun::DumpAllScorer RunMap " << RunMap << G4endl;
    //      G4cout << " PrimitiveScorer RUN: SD = " 
    //	     << RunMap->GetSDname() <<" SCORER = "<< RunMap->GetName() << G4endl;
    GmVPrimitiveScorer* scorer = scorers[RunMap->GetName()];
    scorer->Normalize(RunMap);
    
    scorer->CalculateErrors(RunMap);

    scorer->DumpAll(RunMap);
    /*      G4cout << " Number of entries " << RunMap->entries() << G4endl;
	    std::map<G4int,G4double*>::iterator itr = RunMap->GetMap()->begin();
	    for(; itr != RunMap->GetMap()->end(); itr++) {
	    G4cout << "  copy no.: " << itr->first
	       << "  Run Value : " << *(itr->second) 
	       << G4endl;
	       } */
    scorer->Normalize(RunMap, true);
   
  }

}

//----------------------------------------------------------------------
G4THitsMap<G4double>* GmScoringRun::GetRunMap(GmVPrimitiveScorer* scorer )
{
  G4int n = GetNumberOfHitsMap();
  G4THitsMap<G4double>* RunMap = 0;
  for ( G4int i = 0; i < n ; i++ ){
    RunMap =GetHitsMap(i);
    //    G4cout << " GmScoringRun::DumpAllScorer RunMap " << RunMap << G4endl;
    if ( RunMap ) {
      GmVPrimitiveScorer* scorer2 = theScoringMgr->GetScorer( RunMap->GetName(), true );
      if( scorer == scorer2 ) {
	 RunMap = GetHitsMap(i);
	 break;
      }
    }
  }
  
  if( RunMap == 0 ) {
    G4Exception("GmScoringRun::GetRunMap",
		"",
		FatalException,
		("No RunMap found for scorer " + scorer->GetName()).c_str());
  }
  
  return RunMap;
}

//----------------------------------------------------------------
void GmScoringRun::Merge(const G4Run* aRun)
{
  const GmScoringRun* workerRun = dynamic_cast<const GmScoringRun*>(aRun);
  if( workerRun ) {
    //--- sum the hits maps of the worker run
    G4int nmap = workerRun->theRunMap.size();
    for( G4int ii = 0; ii < nmap; ii++ ) {
      G4THitsMap<G4double>* masterMap = GetHitsMap( workerRun->theCollName[ii] );
      if( !masterMap ) {
	G4Exception("GmScoringRun::Merge",
		    "",
		    FatalException,
		    ("Scorer collection " + workerRun->theCollName[ii] + " exists in worker thread but not in master").c_str());
      }
      *masterMap += *(workerRun->theRunMap[ii]);
    }
    //--- sum the scorer data (sum of squares, ...) of this worker thread
    std::map<G4String,GmVPrimitiveScorer*> workerScorers = GmScoringMgr::GetInstance()->GetScorers(); // worker instance (this is called in the worker thread)
    for( auto ite = workerScorers.begin(); ite != workerScorers.end(); ite++ ) {
      GmVPrimitiveScorer* masterScorer = theScoringMgr->GetScorer( ite->first, true );
      ite->second->MergeToMaster( masterScorer );
    }
  }

  G4Run::Merge(aRun);
}

//-----------------------------------------------------------------
void GmScoringRun::ResetAllScorers()
{
  for( size_t ii = 0; ii < theRunMap.size(); ii++ ) {
    theRunMap[ii]->clear();
  }
  std::map<G4String,GmVPrimitiveScorer*> scorers = theScoringMgr->GetScorers();
  for( auto ite = scorers.begin(); ite != scorers.end(); ite++ ) {
    ite->second->ResetScores();
  }
  GmVPrimitiveScorer::ResetNEventsScored();
}

//-----------------------------------------------------------------
std::map<G4String, std::map<G4int,G4double> > GmScoringRun::theAccRunMaps;
std::function<void(GmScoringRun*)> GmScoringRun::theEndOfRunDumper;

//-----------------------------------------------------------------
void GmScoringRun::AccumulateRun()
{
  std::map<G4String,GmVPrimitiveScorer*> scorers = theScoringMgr->GetScorers();
  for( size_t ii = 0; ii < theRunMap.size(); ii++ ) {
    std::map<G4int,G4double>& acc = theAccRunMaps[theCollName[ii]];
    std::map<G4int,G4double*>* runMap = theRunMap[ii]->GetMap();
    for( auto ite = runMap->begin(); ite != runMap->end(); ite++ ) acc[ite->first] += *(ite->second);
  }
  for( auto ite = scorers.begin(); ite != scorers.end(); ite++ ) {
    ite->second->AddToAccumulated();
  }
}

//-----------------------------------------------------------------
void GmScoringRun::DumpAccumulated( G4double nEvents )
{
  std::map<G4String,GmVPrimitiveScorer*> scorers = theScoringMgr->GetScorers();
  if( scorers.size() == 0 ) return;
  //--- The master normalises to the total number of events if it is set
  GmNumberOfEvent::SetNumberOfEventTotal( nEvents );
  //--- Sequential mode: normalise to all the events of the run, not only the ones since the scorers were last reset
  G4double nEventsAtReset = GmVPrimitiveScorer::GetNEventsAtReset();
  GmVPrimitiveScorer::SetNEventsAtReset( 0. );
  for( size_t ii = 0; ii < theRunMap.size(); ii++ ) {
    G4THitsMap<G4double>* accMap = new G4THitsMap<G4double>( theRunMap[ii]->GetSDname(), theRunMap[ii]->GetName() );
    std::map<G4int,G4double>& acc = theAccRunMaps[theCollName[ii]];
    for( auto ite = acc.begin(); ite != acc.end(); ite++ ) accMap->set( ite->first, ite->second );
    GmVPrimitiveScorer* scorer = scorers[theRunMap[ii]->GetName()];
    scorer->LoadAccumulated();
    scorer->Normalize(accMap);
    scorer->CalculateErrors(accMap);
    scorer->DumpAll(accMap);
    scorer->UnloadAccumulated();
    delete accMap;
  }
  GmVPrimitiveScorer::SetNEventsAtReset( nEventsAtReset );
  GmNumberOfEvent::SetNumberOfEventTotal( -1 );
}

//-----------------------------------------------------------------
void GmScoringRun::ClearAccumulated()
{
  theAccRunMaps.clear();
  std::map<G4String,GmVPrimitiveScorer*> scorers = GmScoringMgr::GetInstance()->GetScorers();
  for( auto ite = scorers.begin(); ite != scorers.end(); ite++ ) {
    ite->second->ClearAccumulated();
  }
}
