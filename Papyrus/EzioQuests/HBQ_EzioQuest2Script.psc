Scriptname HBQ_EzioQuest2Script extends Quest
{HiddenBlade_Ezio.esp - Ezio's second quest "The Warm Wind of Windhelm". No stage fragments: every stage is set here.
Template: build_esp.py / q2.py fill the double-percent placeholders. Plan: _Ezio2_HiddenBlade.md}

; aliases (q2.py order)
Int Property AL_PLAYER = 0 AutoReadOnly
Int Property AL_EZIO = 1 AutoReadOnly
Int Property AL_WORKER = 2 AutoReadOnly
Int Property AL_HERALD = 3 AutoReadOnly
Int Property AL_FOREMAN = 4 AutoReadOnly
Int Property AL_NORD = 5 AutoReadOnly
Int Property AL_TRADER = 6 AutoReadOnly
Int Property AL_PAINTER = 7 AutoReadOnly
Int Property AL_ACTOR1 = 8 AutoReadOnly
Int Property AL_ACTOR2 = 9 AutoReadOnly
Int Property AL_BRACELET = 10 AutoReadOnly
Int Property AL_KEY = 11 AutoReadOnly
Int Property AL_EZIO_HOLD = 12 AutoReadOnly
Int Property AL_EZIO_LEAVECAMP = 13 AutoReadOnly
Int Property AL_EZIO_WALK = 14 AutoReadOnly
Int Property AL_EZIO_LEAVEDOCKS = 15 AutoReadOnly
Int Property AL_EZIO_LEAVESHACK = 16 AutoReadOnly
Int Property AL_WORKER_WALK = 17 AutoReadOnly
Int Property AL_WORKER_WORK = 18 AutoReadOnly
Int Property AL_BOUND0 = 19 AutoReadOnly
Int Property AL_DOOR = 23 AutoReadOnly   ; 11-16: the shack's inner door (HBQ2_DoorAlias)

; chain speaker codes (q2.SPK)
Int Property SPK_WALK = 100 AutoReadOnly
Int Property SPK_WORK = 101 AutoReadOnly

Bool ready = False
Float readyAt = 0.0
Bool greeted = False
Bool campSnapped = False
Float ezioLeaveT = 0.0
Bool ezioAtDocks = False
Bool docksSnapped = False
Bool painterIdled = False
Float walkT = 0.0
Int chain = 0            ; 0 none, 1 the worker (W), 2 the herald (Pz), 3 the shack (S)
Int chPos = 0
Float chNext = 0.0
Int amb = 0              ; ambient: 0 the actors' chant, 1 the onlookers
Int ambPos = 0
Float ambNext = 0.0
Float danceNext = 0.0
Bool castGone = False
Float daysAt = 0.0
Bool letterSent = False
Bool[] pinned
Bool[] tried
Float shackT = 0.0
Bool leftShack = False
Bool foremanTalk = False
Bool doorShut = False      ; 11-16: Ezio keeps the shack door shut (activation blocked)
Bool foremanSpot2 = False  ; 11-16: the foreman re-placed once (centred in front of the row)
Bool foremanPosed = False   ; 11-16: his kneeling pose played since his 3D last loaded
String waitWhy = "-"   ; 11-16: the start condition it last waited for (logged when it changes)
Bool outsideGreeted = False
Bool outsideSnapped = False
Int ezioOut = 0            ; 11-17 (user): after his lines in the shack Ezio leaves - 0 inside, 1 walking to the door, 2 outside
Float ezioOutT = 0.0
Bool cleanup = False
Bool ezioHome = False      ; 11-18 (user): a build without quest three - Ezio is back at his camp after the end

Int[] wTop
Int[] wSpk
Float[] wDur
Int[] pTop
Int[] pSpk
Float[] pDur
Int[] aTop
Int[] aSpk
Float[] aDur
Int[] yTop
Int[] ySpk
Float[] yDur
Int[] sTop
Int[] sSpk
Float[] sDur

; ------------------------------------------------------------------ helpers
Form Function F(Int id)
	Return Game.GetFormFromFile(id, "HiddenBlade_Ezio.esp")
EndFunction

Form Function V(Int id)
	Return Game.GetFormFromFile(id, "Skyrim.esm")
EndFunction

ObjectReference Function R(Int aliasId)
	Return (GetAlias(aliasId) as ReferenceAlias).GetReference()
EndFunction

Actor Function A(Int aliasId)
	Return (GetAlias(aliasId) as ReferenceAlias).GetActorReference()
EndFunction

ReferenceAlias Function RA(Int aliasId)
	Return GetAlias(aliasId) as ReferenceAlias
EndFunction

GlobalVariable Function G(Int id)
	Return F(id) as GlobalVariable
EndFunction

Float Function Now()
	Return Utility.GetCurrentRealTime()
EndFunction

Bool Function Busy()
	Return UI.IsMenuOpen("Dialogue Menu") || Utility.IsInMenuMode()
EndFunction

Bool Function PlayerFree(Actor player)
	Return Game.IsMovementControlsEnabled() && Game.IsFightingControlsEnabled() && !player.IsInCombat() && !Busy()
EndFunction

Cell Function ShackCell()
	Return V(0x050F1E) as Cell
EndFunction

Bool Function InShack(Actor player)
	Return player.GetParentCell() == ShackCell()
EndFunction

; the Dark Brotherhood is done with the shack: DB02 past the captives (or done), or the Brotherhood destroyed
Bool Function ShackFree()
	Quest db02 = V(0x01EA51) as Quest
	Quest dbd = V(0x0934FB) as Quest
	; 11-16 (user): stays at 50 = the player has entered the Sanctuary (40 = Astrid gave the password)
	If db02 && (db02.GetStageDone(50) || db02.GetStageDone(200) || db02.IsCompleted())
		Return True
	EndIf
	Return dbd && (dbd.IsRunning() || dbd.IsCompleted())
EndFunction

Bool Function FirstQuestDone()
	Quest q1 = F(0x000800) as Quest
	Return q1 && q1.GetStageDone(200)
EndFunction

ObjectReference Function CampAnchor()
	Return V(0x02027E) as ObjectReference
EndFunction

ObjectReference Function Gate()
	Return V(0x0A24CB) as ObjectReference
EndFunction

ObjectReference Function Plaza()
	Return V(0x0A24CC) as ObjectReference
EndFunction

ObjectReference Function ShackAnchor()
	Return V(0x050F29) as ObjectReference
EndFunction

ObjectReference Function IntDoor()
	Return V(0x050F28) as ObjectReference
EndFunction

ObjectReference Function ExtDoor()
	Return V(0x050F1F) as ObjectReference
EndFunction

Function Place(ObjectReference r, ObjectReference anchor, Float dx, Float dy, Float dz, Float ang)
	r.Enable()
	r.MoveTo(anchor, dx, dy, dz)
	r.SetAngle(0.0, 0.0, ang)
EndFunction

; Ezio is in at most one of the package aliases
Function EzioPkg(Int aliasId)
	Actor ezio = A(AL_EZIO)
	Int i = AL_EZIO_HOLD
	While i <= AL_EZIO_LEAVESHACK
		If i != aliasId
			RA(i).Clear()
		EndIf
		i += 1
	EndWhile
	If aliasId > 0
		RA(aliasId).ForceRefTo(ezio)
	EndIf
	ezio.EvaluatePackage()
EndFunction

; speaker of a chain step
ObjectReference Function Who(Int spk)
	If spk == 0
		Return R(AL_EZIO)
	ElseIf spk == 1
		Return R(AL_WORKER)
	ElseIf spk == 2
		Return R(AL_WORKER)   ; 11-14: the bracelet speaks through its wearer (a talking activator's subtitles piled up)
	ElseIf spk == 3
		Return R(AL_HERALD)
	ElseIf spk == 4
		Return R(AL_PAINTER)
	ElseIf spk == 5
		Return R(AL_ACTOR1)
	ElseIf spk == 6
		Return R(AL_ACTOR2)
	ElseIf spk == 7
		Return R(AL_NORD)
	ElseIf spk == 8
		Return R(AL_TRADER)
	ElseIf spk == 9
		Return R(AL_FOREMAN)
	EndIf
	Return None
EndFunction

; ------------------------------------------------------------------ start
Event OnInit()
	RegisterForSingleUpdate(10.0)
EndEvent

; called by HBQ2_PlayerAlias.OnPlayerLoadGame: real time starts again at 0 after a load
Function OnLoaded()
	LoadArrays()
	If readyAt > 0.0
		readyAt = Now() + 15.0
	EndIf
	chNext = Now() + 1.0
	ambNext = Now() + 2.0
	danceNext = 0.0
	ezioLeaveT = Now()
	walkT = Now()
	shackT = Now()
	painterIdled = False
	(GetAlias(AL_DOOR) as ReferenceAlias).ForceRefTo(IntDoor())   ; 11-16: new alias - not filled in a running quest
	If GetStageDone(70) && !GetStageDone(200) && !doorShut && IntDoor().IsLocked() && G(0x000C02).GetValueInt() == 0
		ShutDoor()   ; locked the old way (Lock only): shut it properly
	EndIf
	If GetStageDone(60) && !GetStageDone(200)
		Int k = 0
		While k < 4
			A(AL_HERALD + k).GetActorBase().SetEssential(False)
			k += 1
		EndWhile
	EndIf
	If !IsStopped()
		RegisterForSingleUpdate(2.0)
	EndIf
EndFunction

; ------------------------------------------------------------------ main loop
Event OnUpdate()
	If IsStopped()
		Return
	EndIf
	If GetStageDone(200)
		If cleanup && CleanupTick()
			RegisterForSingleUpdate(3.0)
		EndIf
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Float t = Now()
	Float wait = 2.0

	If !GetStageDone(5)
		; 11-16: which condition it waits for, logged when it changes (for "it does not start" reports)
		String why = ""
		If !FirstQuestDone()
			why = "quest one not done"
		ElseIf !ShackFree()
			why = "the Dark Brotherhood still has the shack (DB02 before stage 50)"
		ElseIf InShack(player)
			why = "the player is in the shack"
		ElseIf !PlayerFree(player)
			why = "the player is busy"
		ElseIf !player.IsInInterior() && player.GetDistance(CampAnchor()) < 4000.0
			why = "the player is near the camp (" + (player.GetDistance(CampAnchor()) as Int) + " < 4000)"
		EndIf
		If why != waitWhy
			waitWhy = why
			Debug.Trace("HBQ2: waiting - " + why)
		EndIf
		If why != ""
			readyAt = 0.0
			RegisterForSingleUpdate(10.0)
			Return
		EndIf
		If readyAt <= 0.0
			readyAt = t + 20.0
			LoadArrays()
		ElseIf t >= readyAt
			Begin()
		EndIf
		RegisterForSingleUpdate(5.0)
		Return
	EndIf

	Actor ezio = A(AL_EZIO)
	If !GetStageDone(10) && !IsObjectiveDisplayed(5) && !IsObjectiveCompleted(5)
		; 11-20: stage 5 set from outside (setstage in the console): do what Begin does - the arrays, Ezio at the camp, the objective
		Debug.Trace("HBQ2: stage 5 set from outside - starting it properly")
		LoadArrays()
		Begin()
	EndIf
	If !GetStageDone(10)
		If !campSnapped && ezio.Is3DLoaded()
			campSnapped = True
			PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
		EndIf
		If !greeted && ezio.Is3DLoaded() && player.GetDistance(ezio) < 450.0 && !Busy()
			greeted = True
			ezio.Say(F(0x000D07) as Topic)
		EndIf
		If player.GetDistance(CampAnchor()) > 8000.0
			wait = 5.0
		EndIf
	ElseIf !ezioAtDocks
		If (player.GetDistance(ezio) > 2500.0 && !player.HasLOS(ezio)) || (t - ezioLeaveT > 45.0 && !player.HasLOS(ezio)) || !ezio.Is3DLoaded()
			SetUpDocks()
		EndIf
		wait = 1.0
	ElseIf !GetStageDone(50)
		DocksTick(player, ezio, t)
		wait = 0.5
		If !R(AL_HERALD).Is3DLoaded() && !R(AL_WORKER).Is3DLoaded()
			wait = 3.0
		EndIf
	ElseIf !GetStageDone(60)
		AfterDocks(player, ezio, t)
		wait = 3.0
	Else
		ShackTick(player, ezio, t)
		wait = 1.0
		If GetStageDone(70)
			wait = 0.5
		EndIf
	EndIf
	RegisterForSingleUpdate(wait)
EndEvent

Function Begin()
	Debug.Trace("HBQ2: begin - Ezio back at the camp")
	SetStage(5)
	SetObjectiveDisplayed(5)
	Actor ezio = A(AL_EZIO)
	EzioPkg(0)
	Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
	(F(0x000C04) as Message).Show()
EndFunction

; ------------------------------------------------------------------ the docks
Function SetUpDocks()
	Debug.Trace("HBQ2: the docks set up")
	ezioAtDocks = True
	Actor ezio = A(AL_EZIO)
	EzioPkg(AL_EZIO_HOLD)
	Place(ezio, Gate(), 120.0, -40.0, 100.0, 321.3)
	Place(R(AL_WORKER), Gate(), 40.0, 60.0, 100.0, 141.3)
	Place(R(AL_HERALD), Plaza(), -90.0, -10.0, 100.0, 14.0)
	Place(R(AL_PAINTER), Plaza(), 60.0, -60.0, 100.0, 338.2)
	Place(R(AL_ACTOR1), Plaza(), -110.0, 170.0, 100.0, 143.5)
	Place(R(AL_ACTOR2), Plaza(), 30.0, 210.0, 100.0, 173.7)
	Place(R(AL_NORD), Plaza(), 190.0, -150.0, 100.0, 62.1)
	Place(R(AL_TRADER), Plaza(), 275.0, -105.0, 100.0, 242.1)
	Place(F(0x000C3E) as ObjectReference, Plaza(), 200.0, -180.0, 0.0, 0.0)
	Place(F(0x000C3F) as ObjectReference, Plaza(), 280.0, -260.0, 0.0, 0.0)
	R(AL_BRACELET).Enable()
	R(AL_BRACELET).MoveTo(R(AL_WORKER), 0.0, 0.0, 90.0)
	docksSnapped = False
EndFunction

; not in the anchor's worldspace (back in the holding cell) or far below it (fell through)
Bool Function Lost(Actor a, ObjectReference anchor)
	Return a.IsEnabled() && !a.IsDead() && (a.GetWorldSpace() != anchor.GetWorldSpace() || a.GetPositionZ() < anchor.GetPositionZ() - 1000.0)
EndFunction

; 11-16 test (the worker was found in the holding cell): put each lost, unloaded one of the cast back on his spot
Function ReplaceLost()
	ObjectReference g = Gate()
	ObjectReference p = Plaza()
	Actor a = A(AL_WORKER)
	If (Lost(a, p) || a.IsDisabled()) && !a.Is3DLoaded() && !GetStageDone(20)
		Debug.Trace("HBQ2: the worker was lost (" + a.GetWorldSpace() + ", z " + a.GetPositionZ() + ") - put back")
		Place(a, g, 40.0, 60.0, 100.0, 141.3)
		R(AL_BRACELET).MoveTo(a, 0.0, 0.0, 90.0)
		docksSnapped = False
	EndIf
	a = A(AL_EZIO)
	If (Lost(a, p) || a.IsDisabled()) && !a.Is3DLoaded() && !GetStageDone(20)
		Debug.Trace("HBQ2: Ezio was lost at the docks - put back")
		Place(a, g, 120.0, -40.0, 100.0, 321.3)
		docksSnapped = False
	EndIf
	Int k = AL_HERALD
	While k <= AL_ACTOR2
		a = A(k)
		If k != AL_FOREMAN && (Lost(a, p) || a.IsDisabled()) && !a.Is3DLoaded()
			Debug.Trace("HBQ2: " + a + " was lost at the docks - put back")
			If k == AL_HERALD
				Place(a, p, -90.0, -10.0, 100.0, 14.0)
			ElseIf k == AL_NORD
				Place(a, p, 190.0, -150.0, 100.0, 62.1)
			ElseIf k == AL_TRADER
				Place(a, p, 275.0, -105.0, 100.0, 242.1)
			ElseIf k == AL_PAINTER
				Place(a, p, 60.0, -60.0, 100.0, 338.2)
			ElseIf k == AL_ACTOR1
				Place(a, p, -110.0, 170.0, 100.0, 143.5)
			Else
				Place(a, p, 30.0, 210.0, 100.0, 173.7)
			EndIf
			docksSnapped = False
		EndIf
		k += 1
	EndWhile
EndFunction

Bool Function CastLost()
	Int[] ids = new Int[8]
	ids[0] = AL_EZIO
	ids[1] = AL_WORKER
	ids[2] = AL_HERALD
	ids[3] = AL_PAINTER
	ids[4] = AL_ACTOR1
	ids[5] = AL_ACTOR2
	ids[6] = AL_NORD
	ids[7] = AL_TRADER
	Int i = 0
	While i < 8
		If Lost(A(ids[i]), Plaza())
			Return True
		EndIf
		i += 1
	EndWhile
	Return False
EndFunction

; the cast is put on the navmesh once it is loaded (the offsets are guessed from the plugin data), then faced again
Function SnapDocks()
	docksSnapped = True
	Int[] ids = new Int[8]
	ids[0] = AL_EZIO
	ids[1] = AL_WORKER
	ids[2] = AL_HERALD
	ids[3] = AL_PAINTER
	ids[4] = AL_ACTOR1
	ids[5] = AL_ACTOR2
	ids[6] = AL_NORD
	ids[7] = AL_TRADER
	Int i = 0
	While i < 8
		Actor a = A(ids[i])
		Float ang = a.GetAngleZ()
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
		a.SetAngle(0.0, 0.0, ang)
		i += 1
	EndWhile
EndFunction

Function DocksTick(Actor player, Actor ezio, Float t)
	Actor w = A(AL_WORKER)
	; 11-16: before the player gets there - anyone of the cast lost (fallen through a raised boardwalk / landscape, or reset
	; to the holding cell)? set the scene up again while nobody can see it
	If !GetStageDone(20) && player.GetDistance(Plaza()) > 4000.0 && CastLost()
		Debug.Trace("HBQ2: the docks cast was lost - set up again")
		SetUpDocks()
	ElseIf !GetStageDone(50)
		ReplaceLost()   ; 11-16 test: one at a time, also while the player is at the docks
	EndIf
	If !docksSnapped && w.Is3DLoaded() && A(AL_HERALD).Is3DLoaded() && ezio.Is3DLoaded()
		SnapDocks()
	EndIf
	If !GetStageDone(20)
		String why = ""
		If !w.IsEnabled()
			why = "the worker is disabled"
		ElseIf !w.Is3DLoaded()
			why = "the worker not loaded"
		ElseIf player.GetDistance(w) >= 700.0
			why = "the player " + (player.GetDistance(w) as Int) + " from the worker (700)"
		ElseIf Busy()
			why = "a menu / dialogue is open"
		EndIf
		If why != waitWhy
			waitWhy = why
			Debug.Trace("HBQ2: docks waiting - " + why + " | worker at " + w.GetPositionX() + "," + w.GetPositionY() + "," + w.GetPositionZ() + " | Ezio " + player.GetDistance(ezio))
		EndIf
		If why == ""
			Debug.Trace("HBQ2: the worker's scene starts")
			SetStage(20)
			If IsObjectiveDisplayed(10)
				SetObjectiveCompleted(10)
			EndIf
			chain = 1
			chPos = 0
			chNext = t
		EndIf
	EndIf
	If chain == 1
		If ChainTick(wTop, wSpk, wDur, player, t)
			If player.GetDistance(Plaza()) < 1500.0 && (w.GetDistance(F(0x000C3E) as ObjectReference) < 400.0 || t - walkT > 40.0)
				SetStage(30)
				If IsObjectiveDisplayed(20)
					SetObjectiveCompleted(20)
				EndIf
				chain = 2
				chPos = 0
				chNext = t + 1.0
			EndIf
		EndIf
	ElseIf chain == 2
		If ChainTick(pTop, pSpk, pDur, player, t)
			chain = 0
			SetStage(40)
			SetObjectiveDisplayed(30)
			amb = 1
			ambPos = 0
			ambNext = t + 3.0
		EndIf
	EndIf
	If player.GetDistance(Plaza()) < 3000.0
		Ambient(player, t)
	EndIf
EndFunction

; one step of a Say() chain; True once it is finished
Bool Function ChainTick(Int[] tops, Int[] spks, Float[] durs, Actor player, Float t)
	If chPos >= tops.Length
		Return True
	EndIf
	If t < chNext
		Return False
	EndIf
	Int spk = spks[chPos]
	If spk == SPK_WALK
		StartWalk()
		chPos += 1
		chNext = t + durs[chPos - 1]
		Return False
	ElseIf spk == SPK_WORK
		WorkerToWork()
		chPos += 1
		chNext = t + durs[chPos - 1]
		Return False
	EndIf
	ObjectReference who = Who(spk)
	ObjectReference near = who
	If spk == 2
		near = R(AL_WORKER)
	EndIf
	If !who || Busy() || player.GetDistance(near) > 1500.0
		chNext = t + 1.0
		Return False
	EndIf
	If !who.Is3DLoaded()
		chNext = t + 1.0
		Return False
	EndIf
	who.Say(F(tops[chPos]) as Topic)
	chNext = t + durs[chPos]
	chPos += 1
	Return False
EndFunction

Function StartWalk()
	walkT = Now()
	SetObjectiveDisplayed(20)
	Actor w = A(AL_WORKER)
	RA(AL_WORKER_WALK).ForceRefTo(w)
	w.EvaluatePackage()
	EzioPkg(AL_EZIO_WALK)
EndFunction

Function WorkerToWork()
	Actor w = A(AL_WORKER)
	RA(AL_WORKER_WALK).Clear()
	RA(AL_WORKER_WORK).ForceRefTo(w)
	w.EvaluatePackage()
EndFunction

; the actors' chant (and their dance), the painter, and after the herald's scene the two onlookers
Function Ambient(Actor player, Float t)
	Actor a1 = A(AL_ACTOR1)
	Actor a2 = A(AL_ACTOR2)
	Actor pa = A(AL_PAINTER)
	If !pa.Is3DLoaded()
		painterIdled = False
	ElseIf !painterIdled && !pa.IsInDialogueWithPlayer()
		painterIdled = pa.PlayIdle(V(0x0EB5C4) as Idle)          ; IdleWriteLedgerEnter
	EndIf
	If t >= danceNext
		danceNext = t + 10.0
		Dance(a1)
		Dance(a2)
	EndIf
	If chain != 0 || t < ambNext || Busy()
		Return
	EndIf
	If amb == 0
		If ambPos >= aTop.Length
			ambPos = 0
			ambNext = t + 6.0
			If GetStageDone(40)
				amb = 1
			EndIf
			Return
		EndIf
		If AmbSay(aTop[ambPos], aSpk[ambPos], player)
			If aSpk[ambPos] == 3
				A(AL_HERALD).PlayIdle(V(0x066375) as Idle)        ; SpectatorClap
			EndIf
			ambNext = t + aDur[ambPos]
		Else
			ambNext = t + 1.0
		EndIf
		ambPos += 1
	Else
		If ambPos >= yTop.Length
			ambPos = 0
			ambNext = t + 6.0
			amb = 0
			Return
		EndIf
		If AmbSay(yTop[ambPos], ySpk[ambPos], player)
			ambNext = t + yDur[ambPos]
		Else
			ambNext = t + 1.0
		EndIf
		ambPos += 1
	EndIf
EndFunction

Bool Function AmbSay(Int topicId, Int spk, Actor player)
	Actor who = Who(spk) as Actor
	If !who || !who.Is3DLoaded() || who.IsDisabled() || who.IsInDialogueWithPlayer() || player.GetDistance(who) > 1500.0
		Return False
	EndIf
	who.Say(F(topicId) as Topic)
	Return True
EndFunction

Function Dance(Actor a)
	If !a.Is3DLoaded() || a.IsInDialogueWithPlayer()
		Return
	EndIf
	Int k = Utility.RandomInt(0, 2)
	If k == 0
		a.PlayIdle(V(0x0F7C8A) as Idle)         ; IdleCiceroDance1
	ElseIf k == 1
		a.PlayIdle(V(0x0F7C8B) as Idle)         ; IdleCiceroDance2
	Else
		a.PlayIdle(V(0x103653) as Idle)         ; IdleCiceroDance3
	EndIf
EndFunction

; Ezio: "Let us go" (stage 40 topic)
Function DocksDone()
	If GetStageDone(50)
		Return
	EndIf
	SetObjectiveCompleted(30)
	ezioLeaveT = Now()   ; 11-16 QA: before the stage (OnUpdate reads it as soon as the stage is set)
	SetStage(50)
	SetObjectiveDisplayed(40)
	EzioPkg(AL_EZIO_LEAVEDOCKS)
	daysAt = Utility.GetCurrentGameTime() + 1.0
EndFunction

; Ezio walks off; the docks cast is gone once the player has left; a day later the courier brings the letter
Function AfterDocks(Actor player, Actor ezio, Float t)
	If ezio.IsEnabled() && ((player.GetDistance(ezio) > 2500.0 && !player.HasLOS(ezio)) || (t - ezioLeaveT > 45.0 && !player.HasLOS(ezio)) || !ezio.Is3DLoaded())
		ezio.Disable()
		EzioPkg(0)
	EndIf
	If !castGone && (!A(AL_HERALD).Is3DLoaded() || player.GetDistance(Plaza()) > 6000.0)
		castGone = True
		Int i = AL_WORKER
		While i <= AL_ACTOR2
			A(i).Disable()
			i += 1
		EndWhile
		RA(AL_WORKER_WALK).Clear()
		RA(AL_WORKER_WORK).Clear()
		R(AL_BRACELET).Disable()
	EndIf
	If castGone && !letterSent   ; 11-16 test: no extra day - the courier brings it on his next round
		letterSent = True
		(V(0x039F82) as WICourierScript).AddItemToContainer(F(0x000C09), 1)
	EndIf
EndFunction

; HBQ2_PlayerAlias: the letter came into the backpack
Function GotLetter()
	If !GetStageDone(50) || GetStageDone(60)
		Return
	EndIf
	SetStage(60)   ; 11-16 QA: before SetUpShack - OnUpdate would still run AfterDocks and disable the Ezio just placed
	SetUpShack()
	If IsObjectiveDisplayed(40)
		SetObjectiveCompleted(40)
	EndIf
	SetObjectiveDisplayed(50)
	RegisterForSingleUpdate(1.0)
EndFunction

; ------------------------------------------------------------------ the shack
Function SetUpShack()
	ExtDoor().Lock(False)
	ClearVanilla()
	ObjectReference sa = ShackAnchor()   ; 11-16 test: the seats are the shack's own (furniture cannot be moved by script)
	Int k = 0
	While k < 4
		Actor c = A(AL_HERALD + k)
		c.GetActorBase().SetEssential(False)
		c.Enable()
		PutOnSeat(k, c)
		RA(AL_BOUND0 + k).ForceRefTo(c)
		c.EvaluatePackage()
		k += 1
	EndWhile
	Actor ezio = A(AL_EZIO)
	EzioPkg(AL_EZIO_HOLD)
	Place(ezio, sa, 345.0, -61.0, 1.0, 230.3)
	Place(R(AL_KEY), sa, -97.0, 463.0, 117.0, 0.0)
	Frail()
	shackT = Now()
EndFunction

; like DB02's captives: 1 health, one blow kills
Function Frail()
	Int k = 0
	While k < 4
		Actor c = A(AL_HERALD + k)
		If !c.IsDead()
			c.GetActorBase().SetEssential(False)
			c.SetActorValue("Health", 1.0)
		EndIf
		k += 1
	EndWhile
EndFunction

; 11-16 test: the shack's own seats (Skyrim.esm): DB02's three bound markers, the foreman on the chair at the row's end
ObjectReference Function Marker(Int k)
	If k == 0
		Return V(0x0C027E) as ObjectReference
	ElseIf k == 1
		Return V(0x0C027E) as ObjectReference
	ElseIf k == 2
		Return V(0x0C027D) as ObjectReference
	EndIf
	Return V(0x0C027C) as ObjectReference
EndFunction

; DB02's captives (dead or still kneeling) and Astrid's body, if she died here
Function ClearVanilla()
	Int[] ids = new Int[3]
	ids[0] = 0x02E3F1
	ids[1] = 0x02E3F2
	ids[2] = 0x02E3F3
	Int i = 0
	While i < 3
		Actor a = V(ids[i]) as Actor
		If a && a.IsEnabled()
			a.Disable()
		EndIf
		i += 1
	EndWhile
	Actor astrid = V(0x01BDE8) as Actor
	If astrid && astrid.IsDead() && astrid.GetParentCell() == ShackCell()
		astrid.Disable()
	EndIf
EndFunction

; 11-16 test: one of the four not in the shack (an older version left them in the holding cell) -> onto his seat
; the three on the shack's bound markers; the foreman (k = 1) in front of the row, kneeling by animation
Function PutOnSeat(Int k, Actor c)
	If k == 1
		c.MoveTo(ShackAnchor(), 625.0, 174.0, 1.0)
		c.SetAngle(0.0, 0.0, 270.0)
		foremanPosed = False
	Else
		ObjectReference m = Marker(k)
		c.MoveTo(m)
		c.SetAngle(0.0, 0.0, m.GetAngleZ())
	EndIf
EndFunction

Function ShackFix()
	If !foremanSpot2
		foremanSpot2 = True
		Actor f = A(AL_FOREMAN)
		If !f.IsDead() && f.GetParentCell() == ShackCell()
			PutOnSeat(1, f)
		EndIf
	EndIf
	Int k = 0
	While k < 4
		Actor c = A(AL_HERALD + k)
		If !c.IsDead() && c.GetParentCell() != ShackCell()
			Debug.Trace("HBQ2: " + c + " was not in the shack - put on his seat")
			c.Enable()
			PutOnSeat(k, c)
			RA(AL_BOUND0 + k).ForceRefTo(c)
			c.EvaluatePackage()
		EndIf
		k += 1
	EndWhile
EndFunction

Function ShackTick(Actor player, Actor ezio, Float t)
	Bool inside = InShack(player)
	If !GetStageDone(80)
		ShackFix()
	EndIf
	If !GetStageDone(70)
		If inside
			ClearVanilla()
			ShutDoor()
			If IsObjectiveDisplayed(50)
				SetObjectiveCompleted(50)
			EndIf
			SetStage(70)
			SetObjectiveDisplayed(60)
			Frail()
			Recount()
			chain = 3
			chPos = 0
			chNext = t + 2.0
			shackT = t
		EndIf
		Return
	EndIf
	If inside
		SeatTick(t)
	EndIf
	If chain == 3
		If !inside
			chain = 0
		ElseIf ChainTick(sTop, sSpk, sDur, player, t)
			chain = 0
		EndIf
	EndIf
	If !GetStageDone(80) && !leftShack && ezioOut < 2
		EzioOutTick(ezio, inside, t)
	EndIf
	If !GetStageDone(80) && !inside && !leftShack
		leftShack = True
		chain = 0
		G(0x000C02).SetValueInt(1)
		Recount()
		If ezioOut < 2   ; (11-17: normally he is already waiting outside)
			EzioOutside(ezio)
		EndIf
	EndIf
	If leftShack && !inside && ezio.IsEnabled()
		If Lost(ezio, ExtDoor()) && !ezio.Is3DLoaded()   ; 11-16: fell through / reset to the holding cell
			Place(ezio, ExtDoor(), 110.0, -120.0, 150.0, 317.5)
			outsideSnapped = False
			Debug.Trace("HBQ2: Ezio outside the shack was lost - put back")
		EndIf
		If !outsideSnapped && ezio.Is3DLoaded()
			outsideSnapped = True
			PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
		EndIf
		If !outsideGreeted && ezio.Is3DLoaded() && player.GetDistance(ezio) < 800.0 && !Busy()
			outsideGreeted = True
			ezio.Say(F(0x000D09) as Topic)
		EndIf
	EndIf
EndFunction

; 11-17 (user): once his lines are over ("Go and hear them out") Ezio walks to the door and waits outside - the player
; is left locked in with the four. The door stays shut for the player; Ezio is moved out by script when he reaches it
; (or after 20 s, should he not find the way)
Function EzioOutTick(Actor ezio, Bool inside, Float t)
	If ezioOut == 0
		If chain != 0 || !inside
			Return
		EndIf
		ezioOut = 1
		ezioOutT = t
		Place(F(0x000C3F) as ObjectReference, ShackAnchor(), 227.0, -159.0, 0.0, 0.0)
		EzioPkg(AL_EZIO_WALK)   ; (the docks' walk package: travel to that marker, now just inside the door)
		Debug.Trace("HBQ2: Ezio walks to the shack door")
		Return
	EndIf
	If t < ezioOutT   ; (real time restarts at 0 after a load)
		ezioOutT = t
	EndIf
	If !ezio.Is3DLoaded() || ezio.GetParentCell() != ShackCell() || ezio.GetDistance(IntDoor()) < 170.0 || ezio.GetDistance(F(0x000C3F) as ObjectReference) < 90.0 || t - ezioOutT > 20.0
		EzioOutside(ezio)
	EndIf
EndFunction

Function EzioOutside(Actor ezio)
	ezioOut = 2
	EzioPkg(AL_EZIO_HOLD)
	Place(ezio, ExtDoor(), 110.0, -120.0, 150.0, 317.5)
	outsideSnapped = False
	Debug.Trace("HBQ2: Ezio waits outside the shack")
EndFunction

; kneeling (sit state 3) -> pinned with SetDontMove so a hit cannot make them flee; anyone still standing 4 s after
; the player came in is put on his marker once
Function SeatTick(Float t)
	If !pinned
		pinned = new Bool[4]
		tried = new Bool[4]
	EndIf
	Armor hood = V(0x05A9E3) as Armor   ; ExecutionHoodDB, as DB02's captives
	Int k = 0
	While k < 4
		Actor c = A(AL_HERALD + k)
		If !c.IsDead() && c.Is3DLoaded() && hood && !c.IsEquipped(hood)   ; 11-16: hooded
			If c.GetItemCount(hood) == 0
				c.AddItem(hood, 1, True)
			EndIf
			c.EquipItem(hood, True, True)
		EndIf
		If k == 1
			If !c.IsDead() && c.Is3DLoaded()
				If c.IsInDialogueWithPlayer()
					foremanTalk = True
				ElseIf foremanTalk
					foremanTalk = False
					foremanPosed = False   ; a conversation can leave the pose: kneel again after it
				EndIf
				If !foremanPosed && !foremanTalk && t - shackT > 1.0
					foremanPosed = True
					c.SetDontMove(True)
					; IdleBoundKneesEnterInstant: the bound captives' kneeling pose. 11-16 test: PlayIdle alone left him standing
					; (the idle's conditions) - the animation event directly as well
					Bool ok = c.PlayIdle(V(0x0A19E3) as Idle)
					If !ok
						Debug.SendAnimationEvent(c, "IdleBoundKneesEnterInstant")   ; (returns nothing)
						Debug.Trace("HBQ2: the foreman kneels by animation event (PlayIdle refused)")
					Else
						Debug.Trace("HBQ2: the foreman kneels (PlayIdle)")
					EndIf
				EndIf
			Else
				foremanPosed = False   ; played again the next time he loads
			EndIf
		ElseIf !c.IsDead() && c.Is3DLoaded()
			Int st = c.GetSitState()
			If st == 3 && !pinned[k]
				pinned[k] = True
				c.SetDontMove(True)
			ElseIf st == 0 && !tried[k] && t - shackT > 4.0
				tried[k] = True
				ObjectReference m = Marker(k)
				c.MoveTo(m)
				c.SetAngle(0.0, 0.0, m.GetAngleZ())
				m.Activate(c)
			EndIf
		EndIf
		k += 1
	EndWhile
EndFunction

; HBQ2_PlayerAlias: the key from the shelf opens the shack door
Function GotKey()
	If GetStageDone(70)
		OpenDoor()
	EndIf
EndFunction

; 11-16 test: the vanilla door has no lock; a "requires key" lock without a key let the player out -> blocked activation
Function ShutDoor()
	ObjectReference d = IntDoor()
	(GetAlias(AL_DOOR) as ReferenceAlias).ForceRefTo(d)
	d.Lock(True)
	d.SetLockLevel(255)
	d.BlockActivation(True)
	doorShut = True
EndFunction

Function OpenDoor()
	ObjectReference d = IntDoor()
	doorShut = False
	d.BlockActivation(False)
	d.Lock(False)
EndFunction

; HBQ2_DoorAlias.OnActivate (the activation itself is blocked while shut)
Function DoorUsed(ObjectReference who)
	If doorShut && who == Game.GetPlayer()
		(F(0x000C03) as Message).Show()
	EndIf
EndFunction

; HBQ2_CaptiveAlias.OnDeath, and when the player walks out: which ending Ezio talks about
Function Recount()
	Int bosses = 0
	Int talkers = 0
	If A(AL_HERALD).IsDead()
		bosses += 1
	EndIf
	If A(AL_FOREMAN).IsDead()
		bosses += 1
	EndIf
	If A(AL_NORD).IsDead()
		talkers += 1
	EndIf
	If A(AL_TRADER).IsDead()
		talkers += 1
	EndIf
	Int o = 4
	If leftShack && bosses + talkers == 0
		o = 5
	ElseIf bosses + talkers == 4
		o = 1
	ElseIf bosses + talkers == 0
		o = 0
	ElseIf bosses == 2 && talkers == 0   ; 11-16 QA: both of them, not one
		o = 2
	ElseIf talkers == 2 && bosses == 0
		o = 3
	EndIf
	G(0x000C01).SetValueInt(o)
	; 11-16: a kill decides it - the door opens by itself (no kill: the key from the shelf)
	If bosses + talkers > 0 && GetStageDone(70) && !GetStageDone(200)
		OpenDoor()
	EndIf
EndFunction

; 11-16 (HBQ2_CaptiveAlias.OnDeath): what each of the four carried, found only on the body
Function Loot(Actor c)
	If !c || c.GetItemCount(F(0x000C18)) + c.GetItemCount(F(0x000C1A)) + c.GetItemCount(F(0x000C1C)) + c.GetItemCount(F(0x000C1D)) > 0
		Return
	EndIf
	If c == A(AL_HERALD)
		c.AddItem(F(0x000C18), 1, True)
		c.AddItem(F(0x000C19), 1, True)
	ElseIf c == A(AL_FOREMAN)
		c.AddItem(F(0x000C1A), 5, True)
		c.AddItem(F(0x000C1B), 1, True)
	ElseIf c == A(AL_NORD)
		c.AddItem(F(0x000C1C), 1, True)
	ElseIf c == A(AL_TRADER)
		c.AddItem(F(0x000C1D), 1, True)
	EndIf
EndFunction

; ------------------------------------------------------------------ dialogue fragments (HBQ2_TIF)
Function Act(String name, ObjectReference speaker)
	Actor player = Game.GetPlayer()
	If name == "Accept"
		Accept()
	ElseIf name == "DocksDone"
		DocksDone()
	ElseIf name == "End"
		If !GetStageDone(80)
			Recount()
			SetStage(80)
		EndIf
	ElseIf name == "Take"
		player.AddItem(V(0x00000F), 300)
		Finish()
	ElseIf name == "Refuse"
		Finish()
	EndIf
EndFunction

Function Accept()
	If GetStageDone(10)
		Return
	EndIf
	If IsObjectiveDisplayed(5)
		SetObjectiveCompleted(5)
	EndIf
	ezioLeaveT = Now()   ; 11-16 QA: before the stage
	SetStage(10)
	SetObjectiveDisplayed(10)
	EzioPkg(AL_EZIO_LEAVECAMP)
	RegisterForSingleUpdate(1.0)
EndFunction

Function Finish()
	If GetStageDone(200)
		Return
	EndIf
	If IsObjectiveDisplayed(60)
		SetObjectiveCompleted(60)
	EndIf
	SetStage(200)   ; also unlocks the gadgets' recipes (their COBJ conditions)
	OpenDoor()
	Actor player = Game.GetPlayer()
	If player.GetItemCount(F(0x000C1E)) == 0   ; 11-16: Ezio's second drawings
		player.AddItem(F(0x000C1E), 1)
	EndIf
	chain = 0
	ezioLeaveT = Now()
	EzioPkg(AL_EZIO_LEAVESHACK)
	cleanup = True
	RegisterForSingleUpdate(2.0)
EndFunction

; after the end: Ezio walks out and, out of sight, is disabled (quest three places him) or, without quest three, put back at the camp; the four (dead or alive) and the key are cleared once the
; player is out of the shack. True = keep polling
Bool Function CleanupTick()
	Actor player = Game.GetPlayer()
	Bool more = False
	Actor ezio = A(AL_EZIO)
	Quest q3 = F(0x000C40) as Quest   ; 11-17 review: quest three has him (0 = not in this build) - hands off
	Bool gone = !ezio.IsEnabled() || (player.GetDistance(ezio) > 2500.0 && !player.HasLOS(ezio)) || (Now() - ezioLeaveT > 45.0 && !player.HasLOS(ezio)) || !ezio.Is3DLoaded() || ezio.IsInInterior() != player.IsInInterior()
	If !q3
		; 11-18 (user): no quest three in this build (the release) - out of sight, Ezio goes back to his table at the camp,
		; not while the player is at the camp (also mends a 1.1.0 save, where he was disabled for good)
		If !ezioHome
			ObjectReference camp = CampAnchor()
			If gone && (player.IsInInterior() || player.GetWorldSpace() != camp.GetWorldSpace() || player.GetDistance(camp) > 4000.0)
				EzioPkg(0)
				Place(ezio, camp, -235.0, -592.0, 99.0, 0.0)
				ezioHome = True
				Debug.Trace("HBQ2: Ezio back at the camp")
			Else
				more = True
			EndIf
		EndIf
	ElseIf ezio.IsEnabled() && !q3.GetStageDone(5)
		If gone
			ezio.Disable()
			EzioPkg(0)
		Else
			more = True
		EndIf
	EndIf
	If InShack(player) || (player.GetWorldSpace() == ExtDoor().GetWorldSpace() && player.GetDistance(ExtDoor()) < 4000.0)
		Return True   ; 11-16 QA: the four's loot - their bodies stay until the player is well away
	EndIf
	Int k = 0
	While k < 4
		Actor c = A(AL_HERALD + k)
		RA(AL_BOUND0 + k).Clear()
		c.SetDontMove(False)
		c.Disable()   ; (the seats are vanilla: left alone)
		k += 1
	EndWhile
	If player.GetItemCount(F(0x000C08)) == 0
		R(AL_KEY).Disable()
	EndIf
	Return more
EndFunction

; ------------------------------------------------------------------ generated tables
Function LoadArrays()
	wTop = new Int[16]
	wTop[0] = 0x000D42
	wTop[1] = 0x000D44
	wTop[2] = 0x000D46
	wTop[3] = 0x000D48
	wTop[4] = 0x000D4A
	wTop[5] = 0x000D4C
	wTop[6] = 0x000D4E
	wTop[7] = 0x000D50
	wTop[8] = 0x000D52
	wTop[9] = 0x000D54
	wTop[10] = 0
	wTop[11] = 0x000D56
	wTop[12] = 0x000D58
	wTop[13] = 0x000D5A
	wTop[14] = 0x000D5C
	wTop[15] = 0x000D5E
	wSpk = new Int[16]
	wSpk[0] = 0
	wSpk[1] = 1
	wSpk[2] = 1
	wSpk[3] = 0
	wSpk[4] = 1
	wSpk[5] = 0
	wSpk[6] = 1
	wSpk[7] = 1
	wSpk[8] = 2
	wSpk[9] = 1
	wSpk[10] = 100
	wSpk[11] = 1
	wSpk[12] = 1
	wSpk[13] = 1
	wSpk[14] = 2
	wSpk[15] = 1
	wDur = new Float[16]
	wDur[0] = 5.8
	wDur[1] = 3.8
	wDur[2] = 7.8
	wDur[3] = 3.0
	wDur[4] = 3.8
	wDur[5] = 8.2
	wDur[6] = 10.9
	wDur[7] = 7.4
	wDur[8] = 4.1
	wDur[9] = 5.4
	wDur[10] = 0.5
	wDur[11] = 6.3
	wDur[12] = 6.2
	wDur[13] = 9.0
	wDur[14] = 4.1
	wDur[15] = 5.0
	pTop = new Int[8]
	pTop[0] = 0x000D60
	pTop[1] = 0x000D62
	pTop[2] = 0x000D64
	pTop[3] = 0x000D66
	pTop[4] = 0x000D68
	pTop[5] = 0x000D6A
	pTop[6] = 0x000D6C
	pTop[7] = 0
	pSpk = new Int[8]
	pSpk[0] = 3
	pSpk[1] = 3
	pSpk[2] = 0
	pSpk[3] = 1
	pSpk[4] = 3
	pSpk[5] = 3
	pSpk[6] = 2
	pSpk[7] = 101
	pDur = new Float[8]
	pDur[0] = 8.6
	pDur[1] = 7.8
	pDur[2] = 5.0
	pDur[3] = 7.8
	pDur[4] = 6.6
	pDur[5] = 7.4
	pDur[6] = 4.1
	pDur[7] = 0.5
	aTop = new Int[6]
	aTop[0] = 0x000D6E
	aTop[1] = 0x000D70
	aTop[2] = 0x000D72
	aTop[3] = 0x000D74
	aTop[4] = 0x000D76
	aTop[5] = 0x000D78
	aSpk = new Int[6]
	aSpk[0] = 5
	aSpk[1] = 6
	aSpk[2] = 4
	aSpk[3] = 5
	aSpk[4] = 6
	aSpk[5] = 3
	aDur = new Float[6]
	aDur[0] = 3.8
	aDur[1] = 4.6
	aDur[2] = 4.6
	aDur[3] = 3.8
	aDur[4] = 4.6
	aDur[5] = 3.8
	yTop = new Int[7]
	yTop[0] = 0x000D7A
	yTop[1] = 0x000D7C
	yTop[2] = 0x000D7E
	yTop[3] = 0x000D80
	yTop[4] = 0x000D82
	yTop[5] = 0x000D84
	yTop[6] = 0x000D86
	ySpk = new Int[7]
	ySpk[0] = 7
	ySpk[1] = 7
	ySpk[2] = 7
	ySpk[3] = 8
	ySpk[4] = 8
	ySpk[5] = 7
	ySpk[6] = 8
	yDur = new Float[7]
	yDur[0] = 8.2
	yDur[1] = 7.0
	yDur[2] = 7.8
	yDur[3] = 9.0
	yDur[4] = 8.6
	yDur[5] = 4.6
	yDur[6] = 5.8
	sTop = new Int[5]
	sTop[0] = 0x000D88
	sTop[1] = 0x000D8A
	sTop[2] = 0x000D8C
	sTop[3] = 0x000D8E
	sTop[4] = 0x000D90
	sSpk = new Int[5]
	sSpk[0] = 0
	sSpk[1] = 0
	sSpk[2] = 0
	sSpk[3] = 0
	sSpk[4] = 0
	sDur = new Float[5]
	sDur[0] = 3.8
	sDur[1] = 10.6
	sDur[2] = 12.6
	sDur[3] = 3.8
	sDur[4] = 6.2
EndFunction
