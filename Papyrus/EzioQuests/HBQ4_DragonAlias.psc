Scriptname HBQ4_DragonAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp, Ezio's fourth quest: the dragon that cuts Ezio off.}

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBQ_EzioQuest4Script).DragonDied()
EndEvent
