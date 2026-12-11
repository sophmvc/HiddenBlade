Scriptname HBQ2_EzioAlias extends ReferenceAlias
{HiddenBlade_Ezio.esp: Ezio takes no harm (invulnerable in the plugin; health kept full on every hit as well). Only the player's
real attacks count - a weapon, fists, a bash, an arrow, an aimed spell; not an enchantment's or a cloak's touch, and one blow that
reports several hits counts once. Three of them within 30 s and he steps in front of the player and kills him with one blow.
Before that a fight with the player is called off (he does not strike on a fight alone). Off while quest three runs.}

; within 20 s, or any fight with the player at once (so one hit was enough: it starts the fight), every OnHit counted (an enchanted
; weapon's blow two or three times)
Int Property HitsNeeded = 3 AutoReadOnly
Float Property HitWindow = 30.0 AutoReadOnly
Float Property SameBlow = 0.4 AutoReadOnly

Bool striking = False
Int hits = 0
Float lastHit = 0.0
Float lastCalm = 0.0

Function KeepUp(Actor ezio)
	If ezio.GetBaseActorValue("Health") < 3000.0
		ezio.SetActorValue("Health", 3000.0)
	EndIf
	ezio.RestoreActorValue("Health", 10000.0)
EndFunction

; 11-17: quest three runs (its melees: a stray blow must not anger him) - this alias stands down
Bool Function Q3Runs()
	Quest q3 = Game.GetFormFromFile(0x000C40, "HiddenBlade_Ezio.esp") as Quest   ; 0 = not in this build
	Quest q4 = Game.GetFormFromFile(0x000844, "HiddenBlade_Ezio.esp") as Quest   ; 11-21: quest four (the dragon: shouts, area spells) - for good once it has begun
	Return (q3 && q3.GetStageDone(5) && !q3.GetStageDone(200)) || (q4 && q4.GetStageDone(10))
EndFunction

; a real attack: a weapon (fists and bows too) or a shield bash, or a spell that flew at him (a projectile) - not an enchantment, a
; cloak, a spell's area or a lingering effect
Bool Function RealAttack(Form akSource, Projectile akProjectile, Bool abBashAttack)
	If abBashAttack || akSource as Weapon
		Return True
	EndIf
	Return akProjectile && (akSource as Spell) && !(akSource as Enchantment)
EndFunction

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
	Actor ezio = GetActorReference()
	KeepUp(ezio)
	If akAggressor != Game.GetPlayer() || Q3Runs() || striking || !RealAttack(akSource, akProjectile, abBashAttack)
		Return
	EndIf
	Float t = Utility.GetCurrentRealTime()
	If t < lastHit || t - lastHit > HitWindow
		hits = 0
	ElseIf t - lastHit < SameBlow
		Return   ; the same blow, reported again (its enchantment, a second effect)
	EndIf
	lastHit = t
	hits += 1
	Debug.Trace("HBQ2: the player struck Ezio (" + hits + " of " + HitsNeeded + ", " + akSource + ")")
	If hits >= HitsNeeded
		Strike()
	Else
		Calm(ezio)
	EndIf
EndEvent

; a fight with the player (a blow is an assault; a crime nearby) is not enough by itself - called off, at most every 2 s
Event OnCombatStateChanged(Actor akTarget, Int aeCombatState)
	If akTarget == Game.GetPlayer() && aeCombatState != 0 && !Q3Runs() && !striking
		Calm(GetActorReference())
	EndIf
EndEvent

Function Calm(Actor ezio)
	Float t = Utility.GetCurrentRealTime()
	If ezio && ezio.IsInCombat() && (t - lastCalm > 2.0 || t < lastCalm)
		lastCalm = t
		ezio.StopCombat()
	EndIf
EndFunction

Event OnEnterBleedout()
	KeepUp(GetActorReference())
EndEvent

Function Strike()
	If striking
		Return
	EndIf
	striking = True
	Actor ezio = GetActorReference()
	Actor player = Game.GetPlayer()
	If !ezio || player.IsDead() || !ezio.Is3DLoaded() || ezio.IsDisabled()
		striking = False
		Return
	EndIf
	Debug.Trace("HBQ2: Ezio kills the player")
	KeepUp(ezio)
	ezio.StopCombat()
	; only Ezio moves: in front of the player, facing him
	Float a = player.GetAngleZ()
	ezio.MoveTo(player, 70.0 * Math.Sin(a), 70.0 * Math.Cos(a), 0.0)
	ezio.SetAngle(0.0, 0.0, a + 180.0)
	Utility.Wait(0.1)
	Bool ok = ezio.PlayIdleWithTarget(Game.GetFormFromFile(0x0F469A, "Skyrim.esm") as Idle, player)   ; pa_1HMKillMoveShortA
	If ok
		Utility.Wait(1.3)
	EndIf
	ezio.Say(Game.GetFormFromFile(0x000D0B, "HiddenBlade_Ezio.esp") as Topic)
	If !player.IsDead()
		player.Kill(ezio)
	EndIf
	Utility.Wait(3.0)
	hits = 0
	striking = False
EndFunction
