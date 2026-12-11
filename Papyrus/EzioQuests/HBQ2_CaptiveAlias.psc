Scriptname HBQ2_CaptiveAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's second quest: one of the four in the shack died.}

Event OnDeath(Actor akKiller)
	HBQ_EzioQuest2Script q = GetOwningQuest() as HBQ_EzioQuest2Script
	q.Loot(GetActorRef())   ; 11-16: what he carried - only on the body
	q.Recount()
EndEvent
