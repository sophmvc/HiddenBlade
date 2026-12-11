Scriptname HBQ3_PlayerAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's third quest: Solvar's ledger picked up, and loading a save.}

Form Function Ledger()
	Return Game.GetFormFromFile(0x000C54, "HiddenBlade_Ezio.esp")
EndFunction

Function Filters()
	RemoveAllInventoryEventFilters()
	AddInventoryEventFilter(Ledger())
EndFunction

Event OnInit()
	Filters()
EndEvent

Event OnPlayerLoadGame()
	Filters()
	(GetOwningQuest() as HBQ_EzioQuest3Script).OnLoaded()
EndEvent

Event OnItemAdded(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akSourceContainer)
	If akBaseItem == Ledger()
		(GetOwningQuest() as HBQ_EzioQuest3Script).GotLedger()
	EndIf
EndEvent
