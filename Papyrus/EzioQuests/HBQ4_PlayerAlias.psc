Scriptname HBQ4_PlayerAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's fourth quest: the courier's letter, and loading a save.}

Form Function Letter()
	Return Game.GetFormFromFile(0x00084D, "HiddenBlade_Ezio.esp")
EndFunction

Function Filters()
	RemoveAllInventoryEventFilters()
	AddInventoryEventFilter(Letter())
EndFunction

Event OnInit()
	Filters()
EndEvent

Event OnPlayerLoadGame()
	Filters()
	(GetOwningQuest() as HBQ_EzioQuest4Script).OnLoaded()
EndEvent

; 11-23: the horse came along on the fast travel to the summit - down to the camp at once (the first frame there)
Event OnPlayerFastTravelEnd(Float afTravelGameTimeHours)
	(GetOwningQuest() as HBQ_EzioQuest4Script).Travelled()
EndEvent

Event OnItemAdded(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akSourceContainer)
	If akBaseItem == Letter()
		(GetOwningQuest() as HBQ_EzioQuest4Script).GotLetter()
	EndIf
EndEvent
