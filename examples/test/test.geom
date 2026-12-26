:ROTM RM0 0.*deg 0.*deg 0.*deg

:P POSZ 5
:VOLU world BOX 100. 100. 100. G4_AIR
:VOLU "my tube" TUBS 0. 10. 20. 0.*deg 360.*deg G4_AIR
:PLACE "my tube" 1 world RM0 0. 0. $POSZ
:VOLU sphere ORB 5. G4_Pb
:ROTM RM90X 90*deg 0*deg 0*deg 
:PLACE sphere 1 "my tube" RM90X 0. 1. $POSZ
