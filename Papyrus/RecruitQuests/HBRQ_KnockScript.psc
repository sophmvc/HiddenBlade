Scriptname HBRQ_KnockScript extends ObjectReference
{12-08 R11: the knock spot on the bedroom wall (an invisible activator, placed as a prop of R11). The player knocks: one of the three
comes over to look (HBRQ_RecruitQuest.Knock decides who, or nobody).}

Event OnActivate(ObjectReference akActionRef)
	If akActionRef != Game.GetPlayer()
		Return
	EndIf
	HBRQ_RecruitQuest q = Game.GetFormFromFile(0x000AC0, "HiddenBlade_Recruit.esp") as HBRQ_RecruitQuest
	If q
		q.Knock()
	EndIf
EndEvent
