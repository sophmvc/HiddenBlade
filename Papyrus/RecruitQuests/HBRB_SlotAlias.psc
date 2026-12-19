Scriptname HBRB_SlotAlias extends ReferenceAlias
{HiddenBlade_RecruitBounty.esp: a tax collector's / preacher's alias - its death, a talk, the purse leaving his pockets.}

Int Property Idx Auto

Event OnDeath(Actor akKiller)
	(GetOwningQuest() as HBRB_ControlScript).Died(Idx, akKiller)
EndEvent

Event OnActivate(ObjectReference akActionRef)
	If akActionRef == Game.GetPlayer()
		(GetOwningQuest() as HBRB_ControlScript).Talk(Idx)
	EndIf
EndEvent

Event OnItemRemoved(Form akBaseItem, Int aiItemCount, ObjectReference akItemReference, ObjectReference akDestContainer)
	If akDestContainer == Game.GetPlayer() && akBaseItem == Game.GetFormFromFile(0x000801, "HiddenBlade_RecruitBounty.esp")
		(GetOwningQuest() as HBRB_ControlScript).PurseTaken(Idx, aiItemCount)
	EndIf
EndEvent
