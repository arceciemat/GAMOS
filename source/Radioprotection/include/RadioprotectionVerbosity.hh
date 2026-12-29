#ifndef RadioprotectionVerbosity_HH
#define RadioprotectionVerbosity_HH

#include "GamosCore/GamosUtils/include/GmVerbosity.hh"
#include "GamosCore/GamosBase/Base/include/GmVVerbosity.hh"

class RadioprotectionVerbosity : public GmVVerbosity
{
public:
  RadioprotectionVerbosity();

  virtual void SetFilterLevel( int fl );
  virtual int GetFilterLevel() const;

};

extern GmVerbosity SHVerb;

#endif
