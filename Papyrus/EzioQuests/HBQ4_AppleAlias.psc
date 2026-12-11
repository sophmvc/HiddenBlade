Scriptname HBQ4_AppleAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's fourth quest: the apple on the camp table - taken (or eaten on the spot) and Laura is there.}

Event OnContainerChanged(ObjectReference akNewContainer, ObjectReference akOldContainer)
	If akNewContainer == Game.GetPlayer()
		(GetOwningQuest() as HBQ_EzioQuest4Script).GotApple()
	EndIf
EndEvent

Event OnActivate(ObjectReference akActionRef)
	If akActionRef == Game.GetPlayer()
		(GetOwningQuest() as HBQ_EzioQuest4Script).GotApple()
	EndIf
EndEvent
