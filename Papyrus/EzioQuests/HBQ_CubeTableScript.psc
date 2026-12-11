Scriptname HBQ_CubeTableScript extends ObjectReference
{HiddenBlade_Ezio.esp: the cube Ezio left on the table. 11-14 (user): not to be picked up for now - it only tells its state.}

Event OnActivate(ObjectReference akActionRef)
	If akActionRef != Game.GetPlayer()
		Return
	EndIf
	Quest q = Game.GetFormFromFile(0x000800, "HiddenBlade_Ezio.esp") as Quest
	If q.GetStageDone(200)
		(Game.GetFormFromFile(0x000823, "HiddenBlade_Ezio.esp") as Message).Show()
	Else
		(Game.GetFormFromFile(0x000824, "HiddenBlade_Ezio.esp") as Message).Show()
	EndIf
EndEvent
