Scriptname HBTR_PlayerAlias extends ReferenceAlias
{HiddenBlade_Training.esp: every load - Laura's offer, and the cellar's watch goes on.}

Event OnPlayerLoadGame()
	(GetOwningQuest() as HBTR_Control).Loaded()
EndEvent

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	(GetOwningQuest() as HBTR_Control).Struck()
EndEvent
