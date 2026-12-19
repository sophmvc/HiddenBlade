Scriptname HBMS_PlayerAlias extends ReferenceAlias
{HBMS_Control's player alias: a contract note or the thing to steal in the pack -> HBMS_Control.Got.}

Event OnInit()
	Filters()
EndEvent

Event OnPlayerLoadGame()
	Filters()
	(GetOwningQuest() as HBMS_Control).Loaded()
EndEvent

Function Filters()
	Int i = 0x000804
	While i <= 0x00080D
		If i <= 0x000805 || i >= 0x000808
			Form f = Game.GetFormFromFile(i, "HiddenBlade_Missives.esp")
			If f
				AddInventoryEventFilter(f)
			EndIf
		EndIf
		i += 1
	EndWhile
EndFunction

Event OnItemAdded(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akSourceContainer)
	(GetOwningQuest() as HBMS_Control).Got(akBaseItem, akSourceContainer)
EndEvent
