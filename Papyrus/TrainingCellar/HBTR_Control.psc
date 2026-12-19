Scriptname HBTR_Control extends Quest
{HiddenBlade_Training.esp 0x800 (start game enabled): the training cellar Laura lets the player into once Ezio's quest four is done.
Enter(): what the player carries of the hidden blade's consumables, her health / magicka / stamina and her invulnerable flag are
noted; 300 of each consumable handed out; she is made invulnerable (struck, staggered, never hurt) and moved into the cellar.
There: 3-6 bandits at all times (a dead one cannot be looted, is gone 5 s later, another comes in at the spawn point furthest
from her). Leave(): the bandits gone, the consumables and the three values back to what they were, back to where she stood.}

Int Property MAXFOES = 6 AutoReadOnly
Int Property GIVE = 300 AutoReadOnly
Float Property TICK = 2.0 AutoReadOnly
Float Property CORPSE = 5.0 AutoReadOnly   ; seconds a body lies

Bool active = False
Bool arrived = False
Bool busy = False            ; Enter() / Leave() at work
Bool lauraIn = False
Int want = 4
Int away = 0
Float hp0 = 0.0
Float mp0 = 0.0
Float sp0 = 0.0
Actor[] foes
Float[] deadAt
Form[] items
Int[] had


String Function PLUGIN()
	Return "HiddenBlade_Training.esp"
EndFunction

ObjectReference Function Ref(Int aiID)
	Return Game.GetFormFromFile(aiID, "HiddenBlade_Training.esp") as ObjectReference
EndFunction

Function Say(Int aiID)
	Message m = Game.GetFormFromFile(aiID, "HiddenBlade_Training.esp") as Message
	If m
		m.Show()
	EndIf
EndFunction

Function SetIn(Bool abIn)
	GlobalVariable g = Game.GetFormFromFile(0x000802, "HiddenBlade_Training.esp") as GlobalVariable
	If g
		g.SetValue(abIn as Float)
	EndIf
EndFunction

Event OnInit()
	RegisterForSingleUpdate(5.0)
EndEvent

; HBTR_PlayerAlias.OnPlayerLoadGame
Function Loaded()
	Laura()
	RegisterForSingleUpdate(3.0)
EndFunction

; Laura offers the cellar once quest four is done and the Brotherhood is open (the recruit quests' own condition for her talk)
Function Laura()
	If lauraIn || !Game.IsPluginInstalled("HiddenBlade_Ezio.esp")
		Return
	EndIf
	Quest q4 = Game.GetFormFromFile(0x000844, "HiddenBlade_Ezio.esp") as Quest
	Actor la = Game.GetFormFromFile(0x000C98, "HiddenBlade_Ezio.esp") as Actor   ; her reference (0xC68 is her base)
	Faction f = Game.GetFormFromFile(0x000801, "HiddenBlade_Training.esp") as Faction
	If q4 && la && f && q4.GetStageDone(200)
		la.AddToFaction(f)
		lauraIn = True
		Debug.Trace("HBTR: Laura offers the cellar")
	EndIf
EndFunction

Bool Function InCellar()
	ObjectReference a = Ref(0x000811)
	Return a && Game.GetPlayer().GetParentCell() == a.GetParentCell()
EndFunction

; ---------------------------------------------------------------- in
Form Function Item(Int i)
	If i == 0
		Return Game.GetFormFromFile(0x000900, "HiddenBlade.esp")   ; throwing knife
	ElseIf i == 1
		Return Game.GetFormFromFile(0x000901, "HiddenBlade.esp")   ; smoke bomb
	ElseIf i == 2
		Return Game.GetFormFromFile(0x000902, "HiddenBlade.esp")   ; sleep needle
	ElseIf i == 3
		Return Game.GetFormFromFile(0x000903, "HiddenBlade.esp")   ; frenzy needle
	ElseIf i == 4
		Return Game.GetFormFromFile(0x0008AB, "HiddenBlade.esp")   ; throwing star
	ElseIf i == 5
		Return Game.GetFormFromFile(0x000917, "HiddenBlade.esp")   ; bullet
	ElseIf i == 6
		Return Game.GetFormFromFile(0x000E28, "HiddenBlade.esp")   ; hot-air bomb
	ElseIf i == 7 && Game.IsPluginInstalled("Dawnguard.esm")
		Return Game.GetFormFromFile(0x000BB3, "Dawnguard.esm")     ; steel bolt (the wrist crossbow shoots her own bolts)
	EndIf
	Return None
EndFunction

Function Enter()
	If active || busy
		Return
	EndIf
	busy = True
	ObjectReference arrive = Ref(0x000811)
	ObjectReference back = Ref(0x00081B)
	If !arrive || !back || !Game.IsPluginInstalled("HiddenBlade.esp")
		Debug.Trace("HBTR: the cellar is not there")
		busy = False
		Return
	EndIf
	Actor pc = Game.GetPlayer()
	Int w = 0   ; her line is heard out, the talk closes (the Dialogue Menu is not menu mode: a plain Wait would run on)
	While UI.IsMenuOpen("Dialogue Menu") && w < 150
		Utility.Wait(0.2)
		w += 1
	EndWhile
	Utility.Wait(0.3)
	back.MoveTo(pc)
	Form[] ti = new Form[8]
	Int[] th = new Int[8]
	Int i = 0
	While i < 8
		Form f = Item(i)
		If f
			ti[i] = f
			th[i] = pc.GetItemCount(f)
			pc.AddItem(f, GIVE, True)
		EndIf
		i += 1
	EndWhile
	items = ti
	had = th
	hp0 = pc.GetActorValue("Health")
	mp0 = pc.GetActorValue("Magicka")
	sp0 = pc.GetActorValue("Stamina")
	pc.GetActorBase().SetInvulnerable(True)
	pc.ModActorValue("CarryWeight", 400.0)   ; 300 of each weigh 345
	foes = new Actor[6]
	deadAt = new Float[6]
	want = Utility.RandomInt(3, MAXFOES)
	away = 0
	arrived = False
	active = True
	SetIn(True)
	pc.MoveTo(arrive)
	busy = False
	Say(0x000804)
	Debug.Trace("HBTR: in (health " + hp0 + ")")
	RegisterForSingleUpdate(TICK)
EndFunction

; ---------------------------------------------------------------- the watch
Event OnUpdate()
	If !active
		If !lauraIn
			Laura()
			RegisterForSingleUpdate(10.0)
		EndIf
		Return
	EndIf
	If busy
		RegisterForSingleUpdate(TICK)
		Return
	EndIf
	Actor pc = Game.GetPlayer()
	If InCellar()
		arrived = True
		away = 0
	ElseIf arrived
		away += 1
		If away >= 2   ; she left some other way: everything is put back, she stays where she is
			Leave(False)
			Return
		EndIf
	Else
		away += 1
		If away >= 15   ; never got there
			Leave(False)
			Return
		EndIf
	EndIf
	If arrived && away == 0 && active && !busy
		pc.GetActorBase().SetInvulnerable(True)
		pc.RestoreActorValue("Health", 100000.0)
		Float now = Utility.GetCurrentRealTime()
		Int alive = 0
		Int free = -1
		Int i = 0
		While i < MAXFOES
			Actor a = foes[i]
			If a
				If a.IsDead()
					If deadAt[i] <= 0.0 || deadAt[i] > now   ; (a reload: real time starts over)
						deadAt[i] = now
					ElseIf now - deadAt[i] >= CORPSE
						a.Disable()
						a.Delete()
						foes[i] = None
						deadAt[i] = 0.0
						free = i
					EndIf
				Else
					alive += 1
				EndIf
			ElseIf free < 0
				free = i
			EndIf
			i += 1
		EndWhile
		If alive < want && free >= 0
			Spawn(free, pc)
		EndIf
	EndIf
	RegisterForSingleUpdate(TICK)
EndEvent

Function Spawn(Int aiSlot, Actor pc)
	; the spawn point furthest from her
	ObjectReference best
	Float bestD = -1.0
	Int i = 0
	While i < 8
		ObjectReference m = Ref(0x000812 + i)
		If m
			Float d = m.GetDistance(pc)
			If d > bestD
				bestD = d
				best = m
			EndIf
		EndIf
		i += 1
	EndWhile
	If !best
		Return
	EndIf
	Int r = Utility.RandomInt(0, 9)
	Int id = 0x03DECB        ; LvlBanditMelee1H
	If r >= 8
		id = 0x015BE5        ; LvlBanditMeleeTank (a shield)
	ElseIf r >= 6
		id = 0x01E79D        ; LvlBanditMelee2H
	ElseIf r >= 3
		id = 0x01E79E        ; LvlBanditMissile
	EndIf
	ActorBase ab = Game.GetFormFromFile(id, "Skyrim.esm") as ActorBase
	If !ab
		Return
	EndIf
	Actor a = best.PlaceActorAtMe(ab)
	If a && (!active || busy)   ; she pulled the chain meanwhile
		a.Disable()
		a.Delete()
	ElseIf a
		foes[aiSlot] = a
		deadAt[aiSlot] = 0.0
		a.BlockActivation(True)   ; no looting, no pickpocketing: nothing is carried out (they find her themselves: room for a quiet kill)
		want = Utility.RandomInt(3, MAXFOES)
	EndIf
EndFunction

; ---------------------------------------------------------------- out (HBTR_Exit: the chain; OnUpdate: she is gone)
Function Leave(Bool abMove)
	If !active || busy
		Return
	EndIf
	busy = True
	UnregisterForUpdate()
	Actor pc = Game.GetPlayer()
	Int i = 0
	While i < MAXFOES
		Actor a = foes[i]
		If a
			a.Disable()
			a.Delete()
			foes[i] = None
		EndIf
		i += 1
	EndWhile
	pc.StopCombatAlarm()
	If abMove
		ObjectReference back = Ref(0x00081B)
		If back
			pc.MoveTo(back)
		EndIf
	EndIf
	i = 0
	While i < 8
		Form f = items[i]
		If f
			Int n = pc.GetItemCount(f)
			If n > had[i]
				pc.RemoveItem(f, n - had[i], True)
			ElseIf n < had[i]
				pc.AddItem(f, had[i] - n, True)
			EndIf
		EndIf
		i += 1
	EndWhile
	pc.GetActorBase().SetInvulnerable(False)   ; the player is never invulnerable outside
	pc.ModActorValue("CarryWeight", -400.0)
	Level("Health", hp0)
	Level("Magicka", mp0)
	Level("Stamina", sp0)
	active = False
	arrived = False
	SetIn(False)
	busy = False
	Say(0x000805)
	Debug.Trace("HBTR: out (moved " + abMove + ")")
	If !lauraIn
		RegisterForSingleUpdate(10.0)
	EndIf
EndFunction

; HBTR_PlayerAlias.OnHit: struck, never hurt (the invulnerable flag should already do it; this is the second line)
Function Struck()
	If active && arrived && !busy
		Actor pc = Game.GetPlayer()
		Float pct = pc.GetActorValuePercentage("Health")
		If pct < 0.999
			Debug.Trace("HBTR: a hit got through, health at " + pct)   ; the invulnerable flag did not hold
			pc.RestoreActorValue("Health", 100000.0)
		EndIf
	EndIf
EndFunction

Function Level(String asAV, Float afTo)
	Actor pc = Game.GetPlayer()
	Float d = pc.GetActorValue(asAV) - afTo
	If d > 0.5
		pc.DamageActorValue(asAV, d)
	ElseIf d < -0.5
		pc.RestoreActorValue(asAV, -d)
	EndIf
EndFunction
