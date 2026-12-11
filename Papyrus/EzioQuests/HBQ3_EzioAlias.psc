Scriptname HBQ3_EzioAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's third quest: Ezio never goes down in the fights (health kept full). No anger here - quest two's
alias stands down while this quest runs, so a stray blow in the melee does not set it off.}

Function KeepUp(Actor ezio)
	If ezio.GetBaseActorValue("Health") < 3000.0
		ezio.SetActorValue("Health", 3000.0)
	EndIf
	ezio.RestoreActorValue("Health", 10000.0)
EndFunction

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	KeepUp(GetActorReference())
EndEvent

Event OnEnterBleedout()
	KeepUp(GetActorReference())
EndEvent
