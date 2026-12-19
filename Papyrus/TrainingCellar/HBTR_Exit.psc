Scriptname HBTR_Exit extends ObjectReference
{HiddenBlade_Training.esp: the pull chain by the cellar's wall - out, everything as it was.}

Event OnActivate(ObjectReference akActionRef)
	If akActionRef == Game.GetPlayer()
		HBTR_Control c = Game.GetFormFromFile(0x000800, "HiddenBlade_Training.esp") as HBTR_Control
		If c
			c.Leave(True)
		EndIf
	EndIf
EndEvent
