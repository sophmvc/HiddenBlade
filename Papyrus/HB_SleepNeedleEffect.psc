Scriptname HB_SleepNeedleEffect extends ActiveMagicEffect
{The sleep needle: the way JeffyJay's Spell Compendium's Slumber does it, down, paralysed, unconscious, off the stealth meter, until the effect ends}

Event OnEffectStart(Actor akTarget, Actor akCaster)
	Debug.Trace("HiddenBlade: sleep needle on " + akTarget + " for " + GetDuration() + " s")
	If akCaster
		akCaster.PushActorAway(akTarget, 2.0)
	EndIf
	Utility.Wait(0.5)
	akTarget.SetAV("Paralysis", 1.0)
	akTarget.SetUnconscious(True)
	akTarget.SetNotShowOnStealthMeter(True)
EndEvent

Event OnEffectFinish(Actor akTarget, Actor akCaster)
	akTarget.SetAV("Paralysis", 0.0)
	akTarget.SetUnconscious(False)
	akTarget.SetNotShowOnStealthMeter(False)
EndEvent

Event OnDying(Actor akKiller)
	Dispel()
EndEvent
