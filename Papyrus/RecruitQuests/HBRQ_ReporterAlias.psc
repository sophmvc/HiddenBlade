Scriptname HBRQ_ReporterAlias extends ReferenceAlias
{HiddenBlade_Recruit.esp (12-08 l): Solveig waiting at the camp with the news - in the Brotherhood robe. Put on again whenever she loads (an actor dressed while not loaded may come up in her own clothes).}

Event OnLoad()
	(GetOwningQuest() as HBRQ_ControlScript).SolveigDress(GetActorReference())
EndEvent
