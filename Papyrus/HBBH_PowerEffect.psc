Scriptname HBBH_PowerEffect extends ActiveMagicEffect
{11-19 the lesser power HB_BhPower: opens the Brotherhood roster}

Event OnEffectStart(Actor akTarget, Actor akCaster)
	HBBH_Roster r = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	If r
		r.OpenMenu()
	EndIf
EndEvent
