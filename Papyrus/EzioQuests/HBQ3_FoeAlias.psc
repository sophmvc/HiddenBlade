Scriptname HBQ3_FoeAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's third quest: a thug or a Templar - struck before the fight starts it; deaths are counted.}

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	If akAggressor == Game.GetPlayer()
		(GetOwningQuest() as HBQ_EzioQuest3Script).Provoked()
	EndIf
EndEvent

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBQ_EzioQuest3Script).FoeDied(GetActorReference())
EndEvent
