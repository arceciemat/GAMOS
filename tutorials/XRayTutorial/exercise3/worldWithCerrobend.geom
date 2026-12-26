:VOLU world BOX 500. 500. 1500. G4_AIR

:include ../../../data/shielding.geom

:VOLU shield BOX 10./2.*cm 10./2.*cm 2./2.*mm CERROBEND
:ROTM RM0 0.*deg 0.*deg 0.*deg 
:PLACE shield 1 world RM0 0. 0. 995.

:CHECK_OVERLAPS * ON
