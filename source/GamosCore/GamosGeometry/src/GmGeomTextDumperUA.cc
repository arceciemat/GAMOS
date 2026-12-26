#include "GmGeomTextDumperUA.hh"

#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"
#include "G4Run.hh"
#include "G4Threading.hh"
#include "G4tgbGeometryDumper.hh"

#include "GmGeometryUtils.hh"

GmGeomTextDumperUA::GmGeomTextDumperUA()
{
  theFileName = GmParameterMgr::GetInstance()->GetStringValue("GmGeomTextDumperUA:OutputName","text.out");
  SetRunOnMaster(true); // multithreading: only the master thread writes the file
}

void GmGeomTextDumperUA::BeginOfRunAction( const G4Run* )
{
  //--- multithreading: the geometry is shared, if each thread writes it, all of them write on the same file
  if( !G4Threading::IsMasterThread() ) return;

  //  GmGeometryUtils::GetInstance()->DumpHierarchyTreePVLV();
  G4tgbGeometryDumper::GetInstance()->DumpGeometry(theFileName);

}
