Scriptname HBRQ_NoteAlias extends ReferenceAlias
{HiddenBlade_Recruit.esp (12-06): the note the Templars left at the camp when Solveig is not there to hand it over - read or taken,
R12 is under way.}

Event OnActivate(ObjectReference akActionRef)
	If akActionRef == Game.GetPlayer()
		(GetOwningQuest() as HBRQ_ControlScript).NoteRead()
	EndIf
EndEvent
