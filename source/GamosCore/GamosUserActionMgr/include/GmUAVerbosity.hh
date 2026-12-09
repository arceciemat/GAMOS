#ifndef GmUAVerbosity_HH
#define GmUAVerbosity_HH

#include "GamosCore/GamosUtils/include/GmVerbosity.hh"
#include "GamosCore/GamosBase/Base/include/GmVVerbosity.hh"

class GmUAVerbosity : public GmVVerbosity
{
public:
  GmUAVerbosity();

  virtual void SetFilterLevel( int fl );
  virtual int GetFilterLevel() const;

};

#ifdef WIN32
  #if defined GamosCore_GamosUserActionMgr_EXPORTS
    extern __declspec(dllexport) GmVerbosity UAVerb;
  #else
    extern __declspec(dllimport) GmVerbosity UAVerb;
  #endif
#else
  extern GmVerbosity UAVerb;
#endif

#endif
