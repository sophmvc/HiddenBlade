Scriptname HBBH_PlayerAlias extends ReferenceAlias
{11-19 the Brotherhood roster: after every load - mod events again, the home markers to the DLL, rest timers looked at}

Event OnPlayerLoadGame()
	(GetOwningQuest() as HBBH_Roster).Setup()
EndEvent
