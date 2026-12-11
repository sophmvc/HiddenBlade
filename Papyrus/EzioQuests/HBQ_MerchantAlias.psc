Scriptname HBQ_MerchantAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp: the merchant (Protected - only the player can kill him). Killed by the player = the quest fails.}

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBQ_EzioQuestScript).MerchantDied(akKiller)
EndEvent
