Scriptname HBRB_PlayerAlias extends ReferenceAlias
{HiddenBlade_RecruitBounty.esp: every load.}

Event OnPlayerLoadGame()
	(GetOwningQuest() as HBRB_ControlScript).Loaded()
EndEvent
