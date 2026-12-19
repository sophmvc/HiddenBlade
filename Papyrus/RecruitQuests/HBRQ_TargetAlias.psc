Scriptname HBRQ_TargetAlias extends ReferenceAlias
{HiddenBlade_Recruit.esp: one who must die - hits, combat, effects and the death go to the quest.}

HBRQ_RecruitQuest Function Q()
	Return GetOwningQuest() as HBRQ_RecruitQuest
EndFunction

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	Q().TargetHit(GetID(), akAggressor, akSource, akProjectile)
EndEvent

Event OnCombatStateChanged(Actor akTarget, Int aeCombatState)
	Q().TargetCombat(GetID(), aeCombatState, akTarget)
EndEvent

Event OnMagicEffectApply(ObjectReference akCaster, MagicEffect akEffect)
	If Wanted(akEffect)
		Q().TargetEffect(GetID(), akCaster, akEffect)
	EndIf
EndEvent

; 12-08: filter here - only the effects the quest looks at are passed on (FxMode: 1 frenzy, 2 the smoke, 4 the sleep needle); the
; forms are looked up once. Every other effect returns at once (it used to call into the quest: thousands of waiting stacks)
Int fx = -1
MagicEffect fxNeedle1
MagicEffect fxNeedle2
MagicEffect fxSleep
MagicEffect fxSmoke
Keyword fxFrenzy

Bool Function Wanted(MagicEffect e)
	If fx < 0
		fx = Q().FxMode()
		If fx < 0
			Return False   ; not begun yet
		EndIf
		fxNeedle1 = Game.GetFormFromFile(0x90F, "HiddenBlade.esp") as MagicEffect
		fxNeedle2 = Game.GetFormFromFile(0x910, "HiddenBlade.esp") as MagicEffect
		fxSleep = Game.GetFormFromFile(0x90E, "HiddenBlade.esp") as MagicEffect
		fxFrenzy = Game.GetFormFromFile(0x0C44B6, "Skyrim.esm") as Keyword
		Spell sm = Game.GetFormFromFile(0x90D, "HiddenBlade.esp") as Spell
		If sm
			fxSmoke = sm.GetNthEffectMagicEffect(0)
		EndIf
	EndIf
	If fx == 0 || !e
		Return False
	EndIf
	If Math.LogicalAnd(fx, 1) && (e == fxNeedle1 || e == fxNeedle2 || (fxFrenzy && e.HasKeyword(fxFrenzy)))
		Return True
	EndIf
	If Math.LogicalAnd(fx, 2) && fxSmoke && e == fxSmoke
		Return True
	EndIf
	Return Math.LogicalAnd(fx, 4) && fxSleep && e == fxSleep
EndFunction


Event OnDeath(Actor akKiller)
	Q().TargetDied(GetID(), akKiller)
EndEvent
