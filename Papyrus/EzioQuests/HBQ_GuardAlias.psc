Scriptname HBQ_GuardAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp: the Imperial soldier. Under 25% health he gives up and runs; dead counts as gone too.}

Bool yielded = False

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	Actor me = GetActorReference()
	If yielded || me.IsDead()
		Return
	EndIf
	If me.GetActorValuePercentage("Health") < 0.25
		yielded = True
		(GetOwningQuest() as HBQ_EzioQuestScript).GuardYield()
	EndIf
EndEvent

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBQ_EzioQuestScript).GuardDown()
EndEvent
