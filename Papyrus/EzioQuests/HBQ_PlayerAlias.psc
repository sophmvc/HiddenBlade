Scriptname HBQ_PlayerAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp: tells the quest when the cube comes into the backpack, and when a save is loaded.}

MiscObject Function Cube()
	Return Game.GetFormFromFile(0x000818, "HiddenBlade_Ezio.esp") as MiscObject
EndFunction

Event OnInit()
	AddInventoryEventFilter(Cube())
EndEvent

Event OnPlayerLoadGame()
	RemoveAllInventoryEventFilters()
	AddInventoryEventFilter(Cube())
	(GetOwningQuest() as HBQ_EzioQuestScript).OnLoaded()
EndEvent

Event OnItemAdded(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akSourceContainer)
	If akBaseItem == Cube()
		(GetOwningQuest() as HBQ_EzioQuestScript).GotCube()
	EndIf
EndEvent
