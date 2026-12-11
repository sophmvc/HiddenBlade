Scriptname HBQ3_SolvarAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's third quest: Solvar Black-Briar - struck before the fight starts it, his death moves the quest on.}

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	If akAggressor == Game.GetPlayer()
		(GetOwningQuest() as HBQ_EzioQuest3Script).Provoked()
	EndIf
EndEvent

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBQ_EzioQuest3Script).SolvarDied(akKiller)
EndEvent
