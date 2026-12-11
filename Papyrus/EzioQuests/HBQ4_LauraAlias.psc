Scriptname HBQ4_LauraAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's fourth quest: Laura (essential) never stays down - the dragon.
11-21: during the dragon fight only (stage 20 to 30) - the alias holds her for good, and a follower healed to full whenever
she drops below half could not be beaten.}

Bool Function DragonFight()
	Quest q = GetOwningQuest()
	Return q.GetStageDone(20) && !q.GetStageDone(30)
EndFunction

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	Actor l = GetActorReference()
	If l.GetActorValuePercentage("Health") < 0.5 && DragonFight()
		l.RestoreActorValue("Health", 10000.0)
	EndIf
EndEvent

Event OnEnterBleedout()
	If DragonFight()
		GetActorReference().RestoreActorValue("Health", 10000.0)
	EndIf
EndEvent
