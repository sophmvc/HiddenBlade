Scriptname HBMS_Contract extends Quest
{HiddenBlade_Missives.esp: one assassination contract (six quests, one per Kind). Posted as a note in a Missives board by
HBMS_Control; the note taken = accepted (stage 20: the targets are placed then); 100 paid, 105 failed, 110 shut down.
Kind 0 a corrupt official in the hold's capital (unseen: a bonus) - 1 a runner in the wild (flees when he sees the player) -
2 a rider on the road to another capital - 3 a patrol of five in the wild - 4 steal a thing off a man in the capital - 5 a bandit camp.
Aliases: 0 Target, 1-5 Guard, 6 Marker, 7 Horse, 8-16 Go0-8 (kinds 1 / 2: the run / ride package to capital 0-8),
17-25 Run0-8 (kind 2: the rider on foot).}

Int Property Kind Auto
Float Property LIFT = 120.0 AutoReadOnly   ; placed this far above the spot, to drop onto the ground (a raised ground does not bury him)
Int Property FALLTICKS = 5 AutoReadOnly    ; updates (3 s) after the first one loaded: one that fell through the ground is put back

ObjectReference Board
Int Hold = 0
Float Property PostedAt = 0.0 Auto Hidden
Float acceptedAt = 0.0
Bool fleeing = False
Bool unhorsed = False
Bool afoot = False          ; kind 2: he runs for it (struck off the horse, the horse dead, or he could not mount)
Int noMount = 0
Bool markDead = False
Bool over = False          ; paid or failed: the next update shuts it down
Bool settling = False      ; Done() is at work (it waits): nothing else ends the contract meanwhile
Bool Property Accepting = False Auto Hidden   ; Taken() is placing the targets
Int linger = 0
Int dest = -1
Int snapMask = 0           ; per target: seen loaded once (moved onto the navmesh then, if powerofthree's Papyrus Extender is there)
Int fallWatch = 0          ; updates with a target loaded since then (the fall check runs for FALLTICKS of them)
ObjectReference spotAt     ; where the targets were placed: the city anchor / the road point (Put's akAt)
Int spotK = -1             ; kinds 0 / 4: the city spot (HBMS_Control CityX/Y/Z index); -1 in the wild
Int campIdx = -1
Float gold0 = 0.0          ; kind 0: the hold's bounty at the last two polls with the official alive
Float gold1 = 0.0
Form stolen                ; kind 4: the thing to steal

HBMS_Control Function Ctl()
	Return Game.GetFormFromFile(0x000800, "HiddenBlade_Missives.esp") as HBMS_Control
EndFunction

ReferenceAlias Function Al(Int i)
	Return GetAlias(i) as ReferenceAlias
EndFunction

Form Function Note()
	Return Ctl().NoteOf(Kind)
EndFunction

; ---------------------------------------------------------------- posted / taken
Function Post(ObjectReference akBoard, Int aiHold)
	Board = akBoard
	Hold = aiHold
	PostedAt = Utility.GetCurrentGameTime()
	fleeing = False
	unhorsed = False
	afoot = False
	noMount = 0
	markDead = False
	over = False
	settling = False
	Accepting = False
	linger = 0
	dest = -1
	snapMask = 0
	fallWatch = 0
	spotAt = None
	spotK = -1
	campIdx = -1
	stolen = None
	akBoard.AddItem(Note(), 1, True)
	Debug.Trace("HBMS: kind " + Kind + " posted in " + akBoard + " (hold " + aiHold + ")")
EndFunction

; the note went into the player's pack (HBMS_Control.Got)
Bool Function FromBoard(ObjectReference akFrom)
	Return akFrom && akFrom == Board
EndFunction

Function Taken()
	If GetStage() >= 20 || Accepting
		Return
	EndIf
	Accepting = True
	If !Setup()
		Ctl().Say(8)
		Game.GetPlayer().RemoveItem(Note(), 99, True)
		Shut()
		Return
	EndIf
	If GetStage() >= 100   ; taken down from outside while the targets were being placed
		Shut()
		Game.GetPlayer().RemoveItem(Note(), 99, True)
		Return
	EndIf
	acceptedAt = Utility.GetCurrentGameTime()
	SetStage(20)
	Accepting = False
	SetObjectiveDisplayed(20)
	SetActive(True)
	RegisterForSingleUpdate(3.0)
	Debug.Trace("HBMS: kind " + Kind + " accepted")
EndFunction

Actor Function Put(ObjectReference akAt, Int aiBase, String asFile, Float dx, Float dy, Float dz)
	ActorBase ab = Game.GetFormFromFile(aiBase, asFile) as ActorBase
	If !akAt || !ab
		Debug.Trace("HBMS: cannot place 0x" + aiBase + " at " + akAt)
		Return None
	EndIf
	Actor a = akAt.PlaceActorAtMe(ab)
	If a && (dx != 0.0 || dy != 0.0 || dz != 0.0)
		a.MoveTo(akAt, dx, dy, dz, True)
	EndIf
	Return a
EndFunction

Bool Function Setup()
	HBMS_Control c = Ctl()
	Actor pc = Game.GetPlayer()
	If Kind == 0 || Kind == 4
		Int k = Hold
		Int[] pool = c.PoolOff
		If Kind == 4
			k = 9 + Hold
			pool = c.PoolMark
		EndIf
		ObjectReference an = Game.GetFormFromFile(c.CityAnc[k], "Skyrim.esm") as ObjectReference
		Actor a = Put(an, pool[Utility.RandomInt(0, pool.Length - 1)], c.PLUGIN(), c.CityX[k], c.CityY[k], c.CityZ[k])   ; CityZ: LIFT above
		If !a
			Return False
		EndIf
		spotAt = an
		spotK = k
		Faction cf = c.Crime(Hold)
		a.SetCrimeFaction(cf)
		a.AddToFaction(cf)
		Al(0).ForceRefTo(a)
		If Kind == 0
			gold0 = cf.GetCrimeGold() as Float
			gold1 = gold0
		Else
			stolen = c.Loot(Utility.RandomInt(0, 1))
			a.AddItem(stolen, 1, True)
		EndIf
		a.EvaluatePackage()
		Return True
	EndIf
	If Kind == 5
		campIdx = c.PickCamp(Hold)
		If campIdx < 0
			Return False
		EndIf
		ObjectReference mk = Game.GetFormFromFile(c.CampMark[campIdx], "Skyrim.esm") as ObjectReference
		If !mk
			Return False
		EndIf
		mk.AddToMap(False)
		Al(6).ForceRefTo(mk)
		Return True
	EndIf
	; in the wild: a road encounter point of the hold, away from the player
	ObjectReference we = c.PickWild(Hold, pc)
	If !we
		Return False
	EndIf
	spotAt = we
	spotK = -1
	If Kind == 3
		Faction hf = c.Hostile()
		Int i = 0
		While i < 5
			Float ang = 72.0 * i
			Actor g = Put(we, c.PoolGroup[i], c.PLUGIN(), 140.0 * Math.Sin(ang), 140.0 * Math.Cos(ang), LIFT)
			If g
				g.AddToFaction(hf)
				g.SetAV("Aggression", 1.0)
				Al(i).ForceRefTo(g)
			EndIf
			i += 1
		EndWhile
		Return Al(0).GetReference() != None
	EndIf
	Int[] rp = c.PoolRun
	If Kind == 2
		rp = c.PoolRide
	EndIf
	Actor r = Put(we, rp[Utility.RandomInt(0, rp.Length - 1)], c.PLUGIN(), 0.0, 0.0, LIFT)
	If !r
		Return False
	EndIf
	Al(0).ForceRefTo(r)
	If Kind == 2
		Actor h = Put(we, 0x023AB2, "Skyrim.esm", 90.0, 0.0, LIFT)   ; EncHorseSaddledBrown
		If h
			h.SetActorOwner(r.GetActorBase())
			Al(7).ForceRefTo(h)
		EndIf
	EndIf
	r.EvaluatePackage()
	Return True
EndFunction

; ---------------------------------------------------------------- the watch
Event OnUpdate()
	If settling
		RegisterForSingleUpdate(3.0)
		Return
	EndIf
	If over
		; the man robbed is not taken away before the player's eyes
		Actor m = Al(0).GetActorRef()
		If Kind == 4 && linger < 20 && m && !m.IsDead() && m.Is3DLoaded()
			linger += 1
			RegisterForSingleUpdate(30.0)
			Return
		EndIf
		Shut()
		Return
	EndIf
	If GetStage() != 20
		Return
	EndIf
	HBMS_Control c = Ctl()
	Actor pc = Game.GetPlayer()
	Float now = Utility.GetCurrentGameTime()
	If now - acceptedAt > c.DAYS
		Fail(5)
		Return
	EndIf
	Snap()
	Actor t = Al(0).GetActorRef()
	If Kind <= 4 && t && t.IsDead()
		Died(0, None)   ; in case OnDeath never came
		If over
			RegisterForSingleUpdate(20.0)
			Return
		EndIf
	EndIf
	If Kind == 0
		If t && !t.IsDead() && !t.IsInKillMove() && !t.IsBleedingOut()
			gold1 = gold0
			gold0 = c.Crime(Hold).GetCrimeGold() as Float
		EndIf
	ElseIf Kind == 1
		If t && !t.IsDead()
			If !fleeing
				If t.Is3DLoaded() && !pc.IsDead()
					Float d = pc.GetDistance(t)
					If d < 450.0 || (d < 1500.0 && t.HasLOS(pc) && !pc.IsSneaking()) || (d < 900.0 && pc.IsDetectedBy(t))
						Flee(t, pc)
					EndIf
				EndIf
			ElseIf Arrived(t) || (!t.Is3DLoaded() && pc.GetDistance(t) > 14000.0)
				Fail(6)
				Return
			EndIf
		EndIf
	ElseIf Kind == 2
		If t && !t.IsDead()
			If dest < 0
				If t.Is3DLoaded()   ; he sets off once the player has found him
					dest = c.FarCapital(t, None, Hold)
					Al(8 + dest).ForceRefTo(t)
					t.EvaluatePackage()
					Debug.Trace("HBMS: the rider sets off for capital " + dest)
				EndIf
			ElseIf Arrived(t)
				Fail(7)
				Return
			EndIf
			Actor h = Al(7).GetActorRef()
			If afoot
				; on foot for good
			ElseIf unhorsed || !h || h.IsDead()
				If dest >= 0
					Afoot(t)
				EndIf
			ElseIf t.IsOnMount()
				noMount = 0
			ElseIf t.Is3DLoaded() && !t.IsInCombat() && t.GetSitState() == 0
				noMount += 1
				If noMount > 8 && dest >= 0   ; some 25 s and still not in the saddle
					Afoot(t)
				ElseIf !h.Is3DLoaded() || h.GetDistance(t) > 400.0
					h.MoveTo(t, 80.0, 0.0, 10.0, True)
				Else
					h.Activate(t)   ; he mounts
				EndIf
			EndIf
		EndIf
	ElseIf Kind == 5
		Location l = Game.GetFormFromFile(c.CampLoc[campIdx], "Skyrim.esm") as Location
		If l && l.IsCleared()
			Done()
			Return
		EndIf
	EndIf
	RegisterForSingleUpdate(3.0)
EndEvent

; the newly loaded ones onto the live navmesh, once each (only with powerofthree's Papyrus Extender); then, for FALLTICKS updates
; with one of them loaded, one that fell through the ground (far below his spot) is put back at it
Function Snap()
	Bool seen = False
	Int i = 0
	Int bit = 1
	While i < 6
		Bool once = Math.LogicalAnd(snapMask, bit) != 0
		If !once || fallWatch < FALLTICKS
			Actor a = Al(i).GetActorRef()
			If a && a.Is3DLoaded() && !a.IsDead()
				If !once
					OntoNavmesh(a)
					snapMask = Math.LogicalOr(snapMask, bit)
				Else
					Fell(a, i)
				EndIf
				seen = True
			EndIf
		EndIf
		bit *= 2
		i += 1
	EndWhile
	If seen && fallWatch < FALLTICKS
		fallWatch += 1
	EndIf
EndFunction

Function OntoNavmesh(Actor a)
	If Ctl().HasPO3()
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
	Else
		Debug.Trace("HBMS: kind " + Kind + " - " + a + " not moved onto the navmesh: powerofthree's Papyrus Extender is missing")
	EndIf
EndFunction

; target i (alias i) 700 below where Put placed him and still about above that spot: he fell through - back to the spot
Function Fell(Actor a, Int i)
	If !spotAt || a.GetWorldSpace() != spotAt.GetWorldSpace()
		Return
	EndIf
	HBMS_Control c = Ctl()
	Float dx = 0.0
	Float dy = 0.0
	Float dz = LIFT
	If spotK >= 0
		dx = c.CityX[spotK]
		dy = c.CityY[spotK]
		dz = c.CityZ[spotK]
	ElseIf Kind == 3
		dx = 140.0 * Math.Sin(72.0 * i)
		dy = 140.0 * Math.Cos(72.0 * i)
	EndIf
	Float ex = a.GetPositionX() - spotAt.GetPositionX() - dx
	Float ey = a.GetPositionY() - spotAt.GetPositionY() - dy
	If a.GetPositionZ() < spotAt.GetPositionZ() + dz - 700.0 && ex * ex + ey * ey < 1500.0 * 1500.0
		a.MoveTo(spotAt, dx, dy, dz, True)
		OntoNavmesh(a)
		Debug.Trace("HBMS: kind " + Kind + " - target " + i + " fell through the ground, put back at his spot")
	EndIf
EndFunction

Function Flee(Actor t, Actor pc)
	fleeing = True
	dest = Ctl().FarCapital(t, pc, -1)
	Al(8 + dest).ForceRefTo(t)
	t.SetAV("SpeedMult", 125.0)
	t.ModAV("CarryWeight", 0.1)   ; the speed takes hold
	t.EvaluatePackage()
	Ctl().Say(9)
	Debug.Trace("HBMS: the runner flees to capital " + dest)
EndFunction

; kind 2: no horse any more - the run package to the same capital, and fast
Function Afoot(Actor t)
	afoot = True
	If t.IsOnMount()
		t.Dismount()
	EndIf
	Al(8 + dest).Clear()
	Al(17 + dest).ForceRefTo(t)
	t.SetAV("SpeedMult", 130.0)
	t.ModAV("CarryWeight", 0.1)   ; the speed takes hold
	t.EvaluatePackage()
	Debug.Trace("HBMS: the rider goes on foot to capital " + dest)
EndFunction

Bool Function Arrived(Actor t)
	If dest < 0
		Return False
	EndIf
	HBMS_Control c = Ctl()
	Float dx = t.GetPositionX() - c.DestX[dest]
	Float dy = t.GetPositionY() - c.DestY[dest]
	Return !t.IsInInterior() && dx * dx + dy * dy < 1800.0 * 1800.0
EndFunction

; ---------------------------------------------------------------- HBMS_TargetAlias
Function Died(Int aiIdx, Actor akKiller)
	If GetStage() != 20 || over || settling
		Return
	EndIf
	If Kind == 4
		If aiIdx == 0
			markDead = True
		EndIf
	ElseIf Kind == 3
		Int i = 0
		While i < 5
			Actor a = Al(i).GetActorRef()
			If a && !a.IsDead()
				Return
			EndIf
			i += 1
		EndWhile
		Done()
	ElseIf Kind <= 2 && aiIdx == 0
		Done()
	EndIf
EndFunction

Function Hit(Int aiIdx)
	If Kind == 2 && aiIdx == 0 && !unhorsed
		unhorsed = True   ; struck: he does not get back on
		Actor t = Al(0).GetActorRef()
		If t && t.IsOnMount()
			t.Dismount()
		EndIf
	ElseIf Kind == 1 && aiIdx == 0 && !fleeing && !over && !settling && GetStage() == 20
		Actor r = Al(0).GetActorRef()
		If r && !r.IsDead()
			Flee(r, Game.GetPlayer())   ; struck from afar: he runs for a town all the same
		EndIf
	EndIf
EndFunction

; kind 4: the thing is in the player's pack (HBMS_Control.Got)
Function GotLoot(Form akItem)
	If Kind == 4 && GetStage() == 20 && !over && !settling && akItem == stolen
		Done()
	EndIf
EndFunction

; ---------------------------------------------------------------- paid / failed / shut down
Function Done()
	If over || settling
		Return
	EndIf
	settling = True
	HBMS_Control c = Ctl()
	Actor pc = Game.GetPlayer()
	Int pay = c.Pay[Kind]
	Int note = 0
	If Kind == 0
		Float before = gold0
		If gold1 < before
			before = gold1
		EndIf
		Utility.Wait(4.5)   ; a witness's bounty is in by now
		If c.Crime(Hold).GetCrimeGold() as Float <= before + 0.5
			pay += c.BONUS
			note = 1
		EndIf
	ElseIf Kind == 4
		pc.RemoveItem(stolen, 99, True)
		If markDead
			pay = (pay * 6) / 10
			note = 2
		EndIf
	EndIf
	SetObjectiveCompleted(20)
	pc.RemoveItem(Note(), 99, True)
	pc.AddItem(Game.GetFormFromFile(0x00000F, "Skyrim.esm"), pay, False)
	SetStage(100)
	over = True
	settling = False
	c.Paid(note, pay)
	Debug.Trace("HBMS: kind " + Kind + " done - " + pay + " gold (note " + note + ")")
	RegisterForSingleUpdate(20.0)
EndFunction

Function Fail(Int aiSay)
	If over || settling
		Return
	EndIf
	over = True
	SetObjectiveFailed(20)
	Game.GetPlayer().RemoveItem(Note(), 99, True)
	SetStage(105)
	Ctl().Say(aiSay)
	Debug.Trace("HBMS: kind " + Kind + " failed (" + aiSay + ")")
	RegisterForSingleUpdate(5.0)
EndFunction

; somebody else ended it (the Adventurers Guild takes a posting above the player's rank down: stage 110 with nothing of ours run)
Function Withdrawn()
	If over || settling || Accepting
		Return
	EndIf
	Debug.Trace("HBMS: kind " + Kind + " taken down from outside (stage " + GetStage() + ")")
	Shut()   ; first: once it is stopped, a note taken off the board is thrown away by HBMS_Control.Got
	Game.GetPlayer().RemoveItem(Note(), 99, True)
EndFunction

; off the board (HBMS_Control: never taken), or over
Function Shut()
	If !IsRunning()
		Return
	EndIf
	UnregisterForUpdate()
	If Board
		Board.RemoveItem(Note(), 99, True)
	EndIf
	Actor pc = Game.GetPlayer()
	Int i = 0
	While i < 26
		ReferenceAlias ra = Al(i)
		If i <= 5 || i == 7
			Actor a = ra.GetActorRef()
			If a && !a.IsDead() && a != pc
				If a.IsOnMount()
					a.Dismount()
				EndIf
				If i != 7 || !a.Is3DLoaded()
					a.Disable(a.Is3DLoaded())
					a.Delete()
				Else   ; a horse in sight stays where it is, nobody's - and goes once out of sight (HBMS_Control.Poll)
					a.SetActorOwner(None)
					Ctl().Stray(a)
				EndIf
			EndIf
		EndIf
		ra.Clear()
		i += 1
	EndWhile
	Board = None
	Ctl().Ended(Kind)
	SetStage(110)
	Stop()
	Debug.Trace("HBMS: kind " + Kind + " shut down")
EndFunction
