Scriptname HBQ2_DoorAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's second quest: the shack's inner door (Skyrim.esm 050F28). The vanilla door has no lock of
its own, and a "requires key" lock with no key let the player straight out (11-16 test) - so while Ezio keeps it shut,
activating it is blocked and only says it is locked.}

Event OnActivate(ObjectReference akActionRef)
	(GetOwningQuest() as HBQ_EzioQuest2Script).DoorUsed(akActionRef)
EndEvent
