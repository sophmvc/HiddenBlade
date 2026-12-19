Scriptname HBTR_TIF extends TopicInfo Hidden
{HiddenBlade_Training.esp: the dialogue fragment - Laura sends the player into the cellar.}

Function Enter(ObjectReference akSpeakerRef)
	(GetOwningQuest() as HBTR_Control).Enter()
EndFunction
