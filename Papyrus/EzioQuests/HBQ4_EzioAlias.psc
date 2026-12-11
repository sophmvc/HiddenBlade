Scriptname HBQ4_EzioAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's fourth quest: Ezio never goes down (the dragon) - health kept full.}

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
