Scriptname HBBH_TIF extends TopicInfo
{11-19 the Brotherhood's recruiting talk (bh_dialogue.py): the first line assesses the speaker (HB_BhRoleFaction, for the next
menu), the yes lines make it a member (persuaded: a level less)}

HBBH_Roster Function R()
	Return Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
EndFunction

Function Frag_Assess(ObjectReference akSpeakerRef)
	HiddenBladeBH.Assess(akSpeakerRef as Actor)
EndFunction

Function Frag_Join(ObjectReference akSpeakerRef)
	R().Join(akSpeakerRef as Actor, 0, false)
EndFunction

Function Frag_JoinPersuaded(ObjectReference akSpeakerRef)
	R().Join(akSpeakerRef as Actor, 0, true)
EndFunction
