:ROTM RM0 0.*deg 0.*deg 0.*deg

:VOLU world BOX 100. 100. 100. G4_AIR

:VOLU target BOX 50. 50. 50. G4_STAINLESS-STEEL
:PLACE target 1 world RM0 0. 0. 50.

:VOLU target_Cu BOX 50 50 10 G4_Cu
:PLACE target_Cu 1 target RM0 0. 0. -40.


:CHECK_OVERLAPS * ON
