#include "DicomVDrawer.hh"
#include "DicomVImage.hh"
#include "DicomParameterMgr.hh"
#include "DicomVerbosity.hh"
#include "DicomPolygonSet.hh"
#include "DicomPolygonList.hh"
#include "DicomPolygon.hh"
#include "DicomVLineSet.hh"
#include "DicomVLineList.hh"
#include "DicomVLine.hh"
#include <set>
#include <cfloat>
#include <map>
#include <cmath>
#include <algorithm>

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"


//-----------------------------------------------------------------------------
DicomVDrawer::DicomVDrawer()
{
  bAverageSurroundingBig = false;
  theBackgroundImage = 0;
}

//-----------------------------------------------------------------------------
DicomPolygonSet* DicomVDrawer::VoxelsInUseClosest( DicomPolygonSet* polySet, DicomVImage* image )
{
  DicomPolygonSet* newPolySet = new DicomPolygonSet(polySet->GetName(),polySet->GetOrientation());
  std::vector<DicomVLineList*> lineLists = polySet->GetLineLists();
  std::vector<DicomVLineList*> newLineLists;
  // build lines in polylist, taking closest to voxel
  G4double imMinZ = image->GetMinZ();
  G4double imMaxZ = image->GetMaxZ();
  G4double imWidthZ = image->GetVoxelDimZ();
  for( size_t ipl = 0; ipl < lineLists.size(); ipl++ ) {
    DicomPolygonList* polyList = (DicomPolygonList*)(lineLists[ipl]);
    DicomPolygonList* newPolyList = new DicomPolygonList(polyList->GetName(),polyList->GetNumber(),polySet->GetOrientation());
#ifndef GAMOS_NO_VERBOSE
    if( DicomVerb(debugVerb) ) {
      G4cout << " bVoxelsInUseClosest polylist " << polyList->GetName() << " N " << polyList->GetLines().size() << G4endl;
    }
#endif
    std::vector<DicomVLine*> lines = polyList->GetLines();
    if( lines.size() == 0 ) continue;
    
    mmddp posOrderedLines = polyList->BuildPosOrderedLines();
    pmmddpi polygonsInPlane;
    pmmddpi pitet;
#ifndef GAMOS_NO_VERBOSE
    if( DicomVerb(debugVerb) ) {
      G4cout << "DicomPolygonList bVoxelsInUseClosest N " << posOrderedLines.size() << G4endl;
    }
#endif
    // line_range=line+-1/2*distance_between_lines
    G4double line_range = 0;
    mmddp::const_iterator iteDOWN = posOrderedLines.begin();
    mmddp::const_iterator iteUP = posOrderedLines.end(); iteUP--;
#ifndef GAMOS_NO_VERBOSE
    if( DicomVerb(debugVerb) ) {
      G4cout << imMinZ << " posOrderedLines BOTTOM " << iteDOWN->first << " TOP " << iteUP->first << G4endl; 
    }
#endif
    G4bool bOnePolygonZ = false;
    pitet = posOrderedLines.equal_range((*iteDOWN).first);
    if( pitet.first->first == pitet.second->first ) bOnePolygonZ = true;
    // all polygons in one unique Z
    // lines are all below image: check if adding line_range is in
    if( iteUP->first < imMinZ ) {
      if( bOnePolygonZ ) { // all polygons in one unique Z
	return polySet;
      } else {
	pitet = posOrderedLines.equal_range((*iteUP).first);
	mmddpi ite1 = pitet.first; ite1--;
	line_range = (ite1->first-pitet.first->first)/2.;
	if( iteUP->first+line_range < imMinZ ) {
	  return polySet;
	} else {
	  polygonsInPlane = posOrderedLines.equal_range((*iteUP).first);
	  for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
	    newPolyList->AddDisplacedLine( (*item).second, +line_range );
	  }
	}
      }
      // lines are all above image: check if subtracting line_range is in
    } else if( iteDOWN->first > imMaxZ ) {
      if( bOnePolygonZ ) { // all polygons in one unique Z
	return polySet;
      } else {
	pitet = posOrderedLines.equal_range((*iteDOWN).first);
	mmddpi ite1 = pitet.second; ite1++; 
	line_range = -(pitet.first->first-ite1->first)/2.;
	if( iteDOWN->first-line_range > imMaxZ ) {
	  return polySet;
	} else {	
	  polygonsInPlane = posOrderedLines.equal_range((*iteDOWN).first);
	  for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
	    newPolyList->AddDisplacedLine( (*item).second, +line_range );
	  }
	}
      }
    } else {
      if( bOnePolygonZ ) { // all polygons in one unique Z
	polygonsInPlane = posOrderedLines.equal_range((*iteUP).first);
	for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
	  newPolyList->AddDisplacedLine( (*item).second, +line_range );
	}
      } else {
	// If 2*line_range > voxelBinWidth: a voxel lower edge and upper edge will have the same lineList as upper
	// If 2*line_range < voxelBinWidth: two or more polygons are in the same voxel: take the one closest to the voxel center
	// loop to all voxels from the ones of the minimum polygon to the maximum one
	G4int iPolygonZMin = std::max(iteDOWN->second->GetPolygonZIndex( image ),0);
	G4int iPolygonZMax = std::min(iteUP->second->GetPolygonZIndex( image ),G4int(image->GetNoVoxelsZ())-1);
#ifndef GAMOS_NO_VERBOSE
	if( DicomVerb(debugVerb) ) {
	  G4cout << " DicomPolygonList  iPolygonZMin/Max " << iPolygonZMin << " " << iPolygonZMax << G4endl;
	}
#endif
	mmddp::const_iterator mite;
	for( int ipz = iPolygonZMin; ipz <= iPolygonZMax; ipz++ ) {
	  line_range = 0.;
	  G4double poszUP = imMinZ+(ipz+1)*imWidthZ; // upper position of voxels in Z plane
	  iteUP = posOrderedLines.upper_bound(poszUP);
	  G4double poszDOWN = imMinZ+ipz*imWidthZ; // lower position of voxels in Z plane
	  iteDOWN = posOrderedLines.upper_bound(poszDOWN);
#ifndef GAMOS_NO_VERBOSE
	  if( DicomVerb(debugVerb) ) {
	    G4cout << iteUP->first << " FROM poszUP " << poszUP << " = " << imMinZ << " + " << (ipz+1) << " * " << imWidthZ << G4endl;
	    G4cout << iteDOWN->first << " FROM poszDOWN " << poszDOWN << " = " << imMinZ << " + " << ipz << " * " << imWidthZ << G4endl;
	  }
#endif
	  std::set<G4double> positions; // how many different Z pos in this Z plane
	  for( mite = iteDOWN; mite != iteUP; mite++ )  {
	    positions.insert((*mite).first);
#ifndef GAMOS_NO_VERBOSE
	    if( DicomVerb(debugVerb) ) {
	      G4cout << " INSERT POSITION " << (*mite).first << G4endl;
	    }
#endif
	  }
	  positions.insert((*mite).first); // iteUP
	  
	  G4int distance = positions.size()-1;
	  //	G4cout << "DicomPolygonList  distance " << distance << G4endl; //GDEB
	  if( distance == 0 ) { // if upper_bound of poszDOWN and poszUP is equal, both are above
	    // No polygon: use the one above or the one below (the one that is closest to the voxel boundaries) subtracting/adding line_range
	    pitet = posOrderedLines.equal_range((*iteUP).first);
	    mmddpi ite1 = pitet.first;  ite1--;
	    line_range = (pitet.first->first-ite1->first)/2.;
	    G4double dist2up = iteUP->first - poszUP;
	    iteDOWN = pitet.first; iteDOWN--; // polygon below poszDOWN
	    G4double dist2down = poszDOWN - iteDOWN->first;
	    line_range = ((*iteUP).first-(*iteDOWN).first)/2.;
#ifndef GAMOS_NO_VERBOSE
	    if( DicomVerb(debugVerb) ) {
	      G4cout << " DISTANCE 0  UP: " << dist2up << " = " << iteUP->first << " - " << poszUP << " DOWN: " << dist2down << " = " << poszDOWN << " -  " << iteDOWN->first << " line_range " << line_range << G4endl;
	    }
#endif
	    if(dist2up <= dist2down) {
	      polygonsInPlane = posOrderedLines.equal_range((*iteUP).first);
	      for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
		newPolyList->AddDisplacedLine( (*item).second, +line_range );
	      }
	      line_range *= -1;
	    } else {
	      polygonsInPlane = posOrderedLines.equal_range((*iteDOWN).first);
	      for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
		newPolyList->AddDisplacedLine( (*item).second, +line_range );
	      }
	      //	      line_range *= +1;
	    }
	  } else if( distance == 1 ) {
#ifndef GAMOS_NO_VERBOSE
	    if( DicomVerb(debugVerb) ) {
	      G4cout << " DISTANCE 1  USE DOWN : " << iteDOWN->first << G4endl;
	    }
#endif
	    // OK: loop to all Polygon's with  Z = the one below
	    polygonsInPlane = posOrderedLines.equal_range((*iteDOWN).first);
	    for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
	      newPolyList->AddDisplacedLine( (*item).second, +line_range );
	    }
	    //pmite = posOrderedLines.equal_range((*iteDOWN).first);
	  } else {
	    // find the one closest to voxel center
	    G4double poszCENTRE = imMinZ+(ipz+0.5)*imWidthZ;
	    std::map<G4double, DicomPolygon*>::const_iterator iteoC;
	    std::map<G4double, DicomPolygon*>::const_iterator iteoClosest;
	    G4double distMin = DBL_MAX; 
	    for( iteoC = iteDOWN; iteoC != iteUP; iteoC++ ) {
	      G4double dist = fabs( (*iteoC).first - poszCENTRE );
#ifndef GAMOS_NO_VERBOSE
	      if( DicomVerb(debugVerb) ) {
		G4cout << " DISTANCE >1  DIST " << dist << " = fabs " << (*iteoC).first << " - " << poszCENTRE << G4endl;
	      }
#endif
	      if( dist < distMin ) {
		dist = distMin;
		iteoClosest = iteoC;
	      }
	    }
	    polygonsInPlane = posOrderedLines.equal_range(iteoClosest->first);
	    for( mmddpi item = polygonsInPlane.first; item != polygonsInPlane.second; item++ ) {
	      newPolyList->AddDisplacedLine( (*item).second, +line_range );
	    }
	  }
	}
      }
    }
    newLineLists.push_back(newPolyList);
#ifndef GAMOS_NO_VERBOSE
    if( DicomVerb(debugVerb) ) {
      G4cout << " bVoxelsInUseClosest newLineLists ADD " << newPolyList->GetName() << " N " << newLineLists.size() << G4endl;
    }
#endif
  } // end of old poly list loop
  newPolySet->SetLineLists(newLineLists);

  return newPolySet;

}

//-----------------------------------------------------------------------------
G4double DicomVDrawer::GetValueSurrounding(size_t ix, size_t iy, size_t iz, G4double value, DicomVImage* image, std::vector<G4double>* imgDatap ) 
{
  G4double valueAve = 0.;
  G4int nVals = 0;
  if( ix > 0 ) {
    nVals++;
    valueAve += imgDatap->at(ix-1+iy*image->GetNoVoxelsX()+iz*image->GetNoVoxelsXY());
  }
  if( iy > 0 ) {
    nVals++;
    valueAve += imgDatap->at(ix+(iy-1)*image->GetNoVoxelsX()+iz*image->GetNoVoxelsXY());
  }
  if( iz > 0 ) {
    nVals++;
    valueAve += imgDatap->at(ix+iy*image->GetNoVoxelsX()+(iz-1)*image->GetNoVoxelsXY());
  }
  if( ix < image->GetNoVoxelsX()-1 ) {
    nVals++;
    valueAve += imgDatap->at(ix+1+iy*image->GetNoVoxelsX()+iz*image->GetNoVoxelsXY());
  }
  if( iy < image->GetNoVoxelsY()-1 ) {
    nVals++;
    valueAve += imgDatap->at(ix+(iy+1)*image->GetNoVoxelsX()+iz*image->GetNoVoxelsXY());
  }
  if( iz < image->GetNoVoxelsZ()-1 ) {
    nVals++;
    valueAve += imgDatap->at(ix+iy*image->GetNoVoxelsX()+(iz+1)*image->GetNoVoxelsXY());
  }

  if( value > valueAve*theOverSurrounding ) {
    value = valueAve*theOverSurrounding;
  }
  return value;
}


//-----------------------------------------------------------------------
G4String DicomVDrawer::CoordToString( G4double val, G4double minVal, G4double maxVal )
{
  G4double maxAbs = std::max( std::fabs(minVal), std::fabs(maxVal) );
  size_t nDig = 1;
  while( maxAbs >= 10. ) { maxAbs /= 10.; nDig++; }

  G4String str = GmGenUtils::ftoa(val);
  size_t ipos = ( str[0] == '-' || str[0] == '+' ) ? 1 : 0;
  size_t iend = str.find_first_of(".eE", ipos);
  if( iend == std::string::npos ) iend = str.length();
  size_t nIntDig = iend - ipos;
  if( nIntDig < nDig ) str.insert( ipos, std::string(nDig-nIntDig,'0') );
  return str;
}

//-----------------------------------------------------------------------
namespace {
  typedef std::pair<G4double,G4double> DDInterval;
  struct DicomXSTrack {
    std::vector<G4ThreeVector> left;  // stored as (along,0,z)
    std::vector<G4ThreeVector> right;
    DDInterval last;
    G4double zStart;
  };
  G4bool IntervalsOverlap( const DDInterval& a, const DDInterval& b ) {
    return a.first < b.second && b.first < a.second;
  }
  void FinishTrack( DicomXSTrack& tr, G4double halfThick, std::vector<std::vector<G4ThreeVector> >& outlines )
  {
    // closed outline, extended half thickness beyond the first and last planes
    std::vector<G4ThreeVector> out;
    out.push_back( G4ThreeVector(tr.left.front().x(),0.,tr.zStart-halfThick) );
    out.insert( out.end(), tr.left.begin(), tr.left.end() );
    G4double zTop = tr.left.back().z()+halfThick;
    out.push_back( G4ThreeVector(tr.left.back().x(),0.,zTop) );
    out.push_back( G4ThreeVector(tr.right.back().x(),0.,zTop) );
    out.insert( out.end(), tr.right.rbegin(), tr.right.rend() );
    out.push_back( G4ThreeVector(tr.right.front().x(),0.,tr.zStart-halfThick) );
    out.push_back( out.front() );
    outlines.push_back(out);
  }
}

//-----------------------------------------------------------------------
DicomVLineSet* DicomVDrawer::BuildCrossSection( DicomVLineSet* xySet, DPOrientation orient, G4double pos, G4double defaultHalfThick )
{
  DicomVLineSet* newSet = new DicomVLineSet( xySet->GetName(), orient );
  if( orient != DPOrientXZ && orient != DPOrientYZ ) return newSet;
  if( xySet->GetOrientation() != DPOrientXY ) return newSet;
  // coordinate cut by the plane and coordinate along the plane
  size_t icut = (orient == DPOrientXZ) ? 1 : 0;
  size_t ialong = (orient == DPOrientXZ) ? 0 : 1;

  std::vector<DicomVLineList*> lineLists = xySet->GetLineLists();
  for( size_t ill = 0; ill < lineLists.size(); ill++ ) {
    std::vector<DicomVLine*> lines = lineLists[ill]->GetLines();
    // crossings of the polygons of each Z plane with the cut plane
    std::map<G4double,std::vector<G4double> > crossings;
    G4String lineName = lineLists[ill]->GetName();
    for( size_t il = 0; il < lines.size(); il++ ) {
      if( lines[il]->GetOrientation() != DPOrientXY ) continue;
      std::vector<G4ThreeVector> pts = lines[il]->GetPoints();
      if( pts.size() < 3 ) continue;
      lineName = lines[il]->GetName();
      std::vector<G4double>& cr = crossings[lines[il]->GetPlanePosition()]; // creates the plane even if no crossing
      for( size_t ip = 0; ip < pts.size(); ip++ ) {
	G4ThreeVector p1 = pts[ip];
	G4ThreeVector p2 = pts[(ip+1)%pts.size()]; // polygons are closed
	if( (p1(icut) > pos) != (p2(icut) > pos) ) {
	  G4double f = (pos-p1(icut))/(p2(icut)-p1(icut));
	  cr.push_back( p1(ialong) + f*(p2(ialong)-p1(ialong)) );
	}
      }
    }
    if( crossings.size() == 0 ) continue;

    // half distance between planes
    G4double halfThick = defaultHalfThick;
    G4double dzMin = DBL_MAX;
    std::map<G4double,std::vector<G4double> >::const_iterator itec, itec2;
    for( itec = crossings.begin(); itec != crossings.end(); itec++ ) {
      itec2 = itec; itec2++;
      if( itec2 == crossings.end() ) break;
      G4double dz = itec2->first - itec->first;
      if( dz > 1.E-6 && dz < dzMin ) dzMin = dz;
    }
    if( dzMin != DBL_MAX ) halfThick = dzMin/2.;
    G4double maxGap = (dzMin != DBL_MAX) ? 2.5*dzMin : DBL_MAX; // planes further apart are not connected

    std::vector<std::vector<G4ThreeVector> > outlines;
    std::vector<DicomXSTrack> active;
    G4double prevZ = 0.;
    G4bool bFirst = true;
    for( itec = crossings.begin(); itec != crossings.end(); itec++ ) {
      G4double z = itec->first;
      std::vector<G4double> cr = itec->second;
      std::sort(cr.begin(), cr.end());
      std::vector<DDInterval> intervals; // inside intervals (even-odd rule)
      for( size_t ic = 0; ic+1 < cr.size(); ic += 2 ) intervals.push_back( DDInterval(cr[ic],cr[ic+1]) );

      // one-to-one connections between active tracks and new intervals
      std::vector<G4int> matchOfTrack(active.size(),-1);
      if( !bFirst && z-prevZ <= maxGap ) {
	for( size_t it = 0; it < active.size(); it++ ) {
	  G4int nov = 0, iov = -1;
	  for( size_t ii = 0; ii < intervals.size(); ii++ ) {
	    if( IntervalsOverlap(active[it].last,intervals[ii]) ) { nov++; iov = ii; }
	  }
	  if( nov != 1 ) continue;
	  G4int nov2 = 0;
	  for( size_t it2 = 0; it2 < active.size(); it2++ ) {
	    if( IntervalsOverlap(active[it2].last,intervals[iov]) ) nov2++;
	  }
	  if( nov2 == 1 ) matchOfTrack[it] = iov;
	}
      }
      std::vector<DicomXSTrack> newActive(intervals.size());
      std::vector<G4bool> bContinued(intervals.size(),false);
      for( size_t it = 0; it < active.size(); it++ ) {
	if( matchOfTrack[it] >= 0 ) {
	  G4int ii = matchOfTrack[it];
	  newActive[ii] = active[it];
	  bContinued[ii] = true;
	} else {
	  FinishTrack( active[it], halfThick, outlines );
	}
      }
      for( size_t ii = 0; ii < intervals.size(); ii++ ) {
	if( !bContinued[ii] ) newActive[ii].zStart = z;
	newActive[ii].left.push_back( G4ThreeVector(intervals[ii].first,0.,z) );
	newActive[ii].right.push_back( G4ThreeVector(intervals[ii].second,0.,z) );
	newActive[ii].last = intervals[ii];
      }
      active = newActive;
      prevZ = z;
      bFirst = false;
    }
    for( size_t it = 0; it < active.size(); it++ ) FinishTrack( active[it], halfThick, outlines );

    // build lines
    DicomVLineList* newList = new DicomVLineList( lineLists[ill]->GetName(), lineLists[ill]->GetNumber(), orient );
    for( size_t io = 0; io < outlines.size(); io++ ) {
      std::vector<G4ThreeVector> pts3;
      for( size_t ip = 0; ip < outlines[io].size(); ip++ ) {
	G4ThreeVector pt;
	pt(ialong) = outlines[io][ip].x();
	pt(icut) = pos;
	pt(2) = outlines[io][ip].z();
	pts3.push_back(pt);
      }
      DicomVLine* newLine = new DicomVLine( pts3, lineName, orient );
      newLine->ForceOrientation( orient, pos );
      newList->AddLine( newLine );
    }
    if( newList->GetLines().size() != 0 ) newSet->AddLineList( newList );
    else delete newList;
  }

  return newSet;
}
