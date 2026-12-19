Scriptname HBMS_TargetAlias extends ReferenceAlias
{aliases 0-5 of a contract (HBMS_Contract): the target and the rest of his party.}

Int Property Idx Auto

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBMS_Contract).Died(Idx, akKiller)
EndEvent

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	If Idx == 0 && akAggressor == Game.GetPlayer()
		(GetOwningQuest() as HBMS_Contract).Hit(Idx)
	EndIf
EndEvent
