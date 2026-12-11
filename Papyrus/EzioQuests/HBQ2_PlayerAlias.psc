Scriptname HBQ2_PlayerAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's second quest: the courier's letter, the shack key, and loading a save.}

Form Function Letter()
	Return Game.GetFormFromFile(0x000C09, "HiddenBlade_Ezio.esp")
EndFunction

Form Function Key()
	Return Game.GetFormFromFile(0x000C08, "HiddenBlade_Ezio.esp")
EndFunction

Function Filters()
	RemoveAllInventoryEventFilters()
	AddInventoryEventFilter(Letter())
	AddInventoryEventFilter(Key())
EndFunction

Event OnInit()
	Filters()
EndEvent

Event OnPlayerLoadGame()
	Filters()
	(GetOwningQuest() as HBQ_EzioQuest2Script).OnLoaded()
EndEvent

Event OnItemAdded(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akSourceContainer)
	If akBaseItem == Letter()
		(GetOwningQuest() as HBQ_EzioQuest2Script).GotLetter()
	ElseIf akBaseItem == Key()
		(GetOwningQuest() as HBQ_EzioQuest2Script).GotKey()
	EndIf
EndEvent
