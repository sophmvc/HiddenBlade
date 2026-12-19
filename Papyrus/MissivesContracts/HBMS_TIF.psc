Scriptname HBMS_TIF extends TopicInfo Hidden
{HiddenBlade_Missives.esp: the dialogue fragments (the password said to a clerk of the Adventurers Guild's hall).}

Function Unlock(ObjectReference akSpeakerRef)
	(GetOwningQuest() as HBMS_Control).Unlock()
EndFunction
