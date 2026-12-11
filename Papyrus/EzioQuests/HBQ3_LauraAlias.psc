Scriptname HBQ3_LauraAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's third quest: Laura (essential) gets up again at once.
11-21 (quest four QA): only till quest three is done - the alias holds her for good, and as a follower (quest four) she got
up at full health from every fall.}

Event OnEnterBleedout()
	If GetOwningQuest().GetStageDone(200)
		Return
	EndIf
	Actor l = GetActorReference()
	l.RestoreActorValue("Health", 10000.0)
EndEvent
