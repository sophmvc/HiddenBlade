Scriptname HBRQ_PlayerAlias extends ReferenceAlias
{HiddenBlade_Recruit.esp: the control quest's player - after every load, the DLL events again and the run of the quest under way.}

Event OnPlayerLoadGame()
	(GetOwningQuest() as HBRQ_ControlScript).Loaded()
EndEvent
