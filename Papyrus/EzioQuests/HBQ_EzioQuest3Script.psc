Scriptname HBQ_EzioQuest3Script extends Quest
{HiddenBlade_Ezio.esp - Ezio's third quest "Thorns and the Cross". No stage fragments: every stage is set here.
Template: build_esp.py / q3.py fill the double-percent placeholders. Plan: _Ezio3_HiddenBlade.md}

; aliases (q3.py order)
Int Property AL_PLAYER = 0 AutoReadOnly
Int Property AL_EZIO = 1 AutoReadOnly
Int Property AL_SOLVAR = 2 AutoReadOnly
Int Property AL_THUG1 = 3 AutoReadOnly
Int Property AL_THUG2 = 4 AutoReadOnly
Int Property AL_T0 = 5 AutoReadOnly          ; the captain; 6-9 the four Templars
Int Property AL_LAURA = 10 AutoReadOnly
Int Property AL_CUFFS = 11 AutoReadOnly
Int Property AL_CRATE = 12 AutoReadOnly
Int Property AL_MEET = 13 AutoReadOnly
Int Property AL_EZIO_HOLD = 14 AutoReadOnly
Int Property AL_EZIO_LEAVECAMP = 15 AutoReadOnly
Int Property AL_EZIO_LEDGE = 16 AutoReadOnly
Int Property AL_EZIO_WALK = 17 AutoReadOnly
Int Property AL_EZIO_HOME = 18 AutoReadOnly
Int Property AL_SOLVAR_STAY = 19 AutoReadOnly
Int Property AL_SOLVAR_BACK = 20 AutoReadOnly
Int Property AL_SOLVAR_W1 = 21 AutoReadOnly
Int Property AL_SOLVAR_W2 = 22 AutoReadOnly
Int Property AL_SOLVAR_END = 23 AutoReadOnly
Int Property AL_T_COME = 24 AutoReadOnly     ; 24-28
Int Property AL_T_HOLD = 29 AutoReadOnly     ; 29-33
Int Property AL_LAURA_COME = 34 AutoReadOnly
Int Property AL_LAURA_HOME = 35 AutoReadOnly
Int Property AL_LAURA_CAMP = 36 AutoReadOnly
Int Property AL_ASSASSIN = 37 AutoReadOnly   ; 37-39 (11-19): the three assassins waiting far off till the eagle

Float readyAt = 0.0
Float q2DoneAt = 0.0
String waitWhy = "-"
Bool greeted = False
Float ezioLeaveT = 0.0
Bool ezioGone = False
Bool castUp = False
Bool castSnapped = False
Bool msgShown = False
Bool engaged = False
Float chainEndT = 0.0
Int backIdx = 0           ; the thugs' fight: 0 the back spot, 1 the first waypoint
Float backSayT = 0.0
Int leg = 0               ; the chase: 1 to W1, 2 to W2, 3 to the end
Bool waiting = False
Float waitSayT = 0.0
Int tauntIdx = 0
Float tauntT = 0.0
Bool atEnd = False
Bool airStarted = False
Float airT = 0.0
Bool airDone = False
Bool fallbackTried = False
Bool ezioOnLedge = False
Bool ezioWalking = False
Float ezioBestD = 999999.0  ; 11-20 test: Ezio coming over to the body - the closest he came, and when (stuck: a hop on)
Float ezioGainT = 0.0
Bool solvarDown = False
Bool spokeDone = False
Bool lastWin = False
Float strikeT = 0.0
Bool[] tSnapped
Float saidT = 0.0
Bool gotLedger = False
Float sixtyT = 0.0
Int tState = 0            ; the Templars: 0 not yet, 1 coming, 2 the speech, 3 the eagle, 4 the strike done
Float tT = 0.0
Int foesDead = 0
Bool lauraCame = False
Bool lauraSpoke = False
Bool cleanup = False
Int chain = 0             ; 1 Solvar's first words, 2 Ezio after the air kill, 3 Ezio after the player's kill, 4 the Templars, 5 Laura
Bool midSaid = False      ; 11-19: Solvar's last taunt, once, halfway along the road
Int lookUp = 0            ; 11-19: Ezio looks up before his line in the Templars' chain - 0 not yet, 1 done
Float featherAt = 0.0     ; 11-19: the hawk feather after "Hold out your hand" (real time; 0 = none due)
Float curSpeed = 100.0    ; 11-19 test: Solvar's SpeedMult on the run (faster as the player closes in)
Float legBestD = 999999.0 ; 11-19 test: the run - the closest he came to this leg's marker, and when (stuck: a jump ahead)
Float legGainT = 0.0
Float moveX = 0.0          ; 11-20 test: where he was when he last got anywhere (stuck = not 120 on in 1.5 s), and when
Float moveY = 0.0
Float moveT = 0.0
Float burstUntil = 0.0     ; 11-20 test: a sprint just after a hop (no standing about)
Float heldUntil = 0.0      ; 11-20 test: in a kill move / held by the DLL - the run waits (no hop, no speed, no package)
Int solvarCombat = -1      ; 11-20 test: his combat state last tick (traced when it changes - the subtitle spam)
Float calmT = 0.0          ; 11-20 night: the last time he was taken out of a fight on the run
Bool runOn = False        ; 11-20 night: HiddenBlade.dll's QuestRunRoute has him (StartRun); runFrom = the route point it began at
Int runFrom = 0
Float fightAskT = 0.0
Actor[] assassins        ; 11-19 test: the two stand-in recruits and Laura, placed far off as the Templars come
Float stage70T = 0.0      ; 11-19 test: when the Templars were down (Laura's part has a time limit - the farewell never waits forever)
String lauraWhy = "-"
Int chPos = 0
Float chNext = 0.0
Actor[] helpers           ; fallback recruits placed by this script (no DLL)

Int[] vmTop
Int[] vmSpk
Float[] vmDur
Int[] eaTop
Int[] eaSpk
Float[] eaDur
Int[] eqTop
Int[] eqSpk
Float[] eqDur
Int[] tcTop
Int[] tcSpk
Float[] tcDur
Int[] lcTop
Int[] lcSpk
Float[] lcDur
Int[] vBack
Int[] vTaunt
Int[] vWait
Float[] wpX               ; 11-19 test: the run's legs (off the meeting anchor; q3.py WAYPOINTS)
Float[] wpY
Float[] wpZ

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

ObjectReference Function CampAnchor()
	Return V(0x02027E) as ObjectReference
EndFunction

ObjectReference Function MeetAnchor()
	Return V(0x0A27A1) as ObjectReference
EndFunction

ObjectReference Function Mk(Int id)
	Return F(id) as ObjectReference
EndFunction

Function Place(ObjectReference r, ObjectReference anchor, Float dx, Float dy, Float dz, Float ang)
	r.Enable()
	r.MoveTo(anchor, dx, dy, dz)
	r.SetAngle(0.0, 0.0, ang)
EndFunction

; the player's distance to r; huge when they are not in the same worldspace / interior
Float Function Dist(Actor player, ObjectReference r)
	If !r || player.GetWorldSpace() != r.GetWorldSpace() || player.IsInInterior()
		Return 999999.0
	EndIf
	Return player.GetDistance(r)
EndFunction

; not in the anchor's worldspace (back in the holding cell) or far below it (fell through)
Bool Function Lost(Actor a, ObjectReference anchor)
	Return a.IsEnabled() && !a.IsDead() && (a.GetWorldSpace() != anchor.GetWorldSpace() || a.GetPositionZ() < anchor.GetPositionZ() - 700.0)
EndFunction

; 11-17 review: on the ground plane (a raised ground under a marker must not stop the arrival)
Float Function Dist2D(ObjectReference a, ObjectReference b)
	Float dx = a.GetPositionX() - b.GetPositionX()
	Float dy = a.GetPositionY() - b.GetPositionY()
	Return Math.Sqrt(dx * dx + dy * dy)
EndFunction

Bool Function Unseen(Actor player, ObjectReference r)
	Return !r.Is3DLoaded() || (player.GetDistance(r) > 2500.0 && !player.HasLOS(r))
EndFunction

; Ezio is in at most one of the package aliases
Function EzioPkg(Int aliasId)
	Actor ezio = A(AL_EZIO)
	Int i = AL_EZIO_HOLD
	While i <= AL_EZIO_HOME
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

Function SolvarPkg(Int aliasId)
	Actor s = A(AL_SOLVAR)
	Int i = AL_SOLVAR_STAY
	While i <= AL_SOLVAR_END
		If i != aliasId
			RA(i).Clear()
		EndIf
		i += 1
	EndWhile
	If aliasId > 0 && !s.IsDead()
		RA(aliasId).ForceRefTo(s)
	EndIf
	s.EvaluatePackage()
EndFunction

Function LauraPkg(Int aliasId)
	Actor l = A(AL_LAURA)
	Int i = AL_LAURA_COME
	While i <= AL_LAURA_CAMP
		If i != aliasId
			RA(i).Clear()
		EndIf
		i += 1
	EndWhile
	If aliasId > 0
		RA(aliasId).ForceRefTo(l)
	EndIf
	l.EvaluatePackage()
EndFunction

; speaker of a chain step (q3.SPK)
ObjectReference Function Who(Int spk)
	If spk == 0
		Return R(AL_EZIO)
	ElseIf spk == 1
		Return R(AL_SOLVAR)
	ElseIf spk == 2
		Return R(AL_THUG1)
	ElseIf spk == 3
		Return R(AL_T0)
	ElseIf spk == 4
		Return R(AL_LAURA)
	EndIf
	Return None
EndFunction

Function SayOne(ObjectReference who, Int topicId)
	If who && who.Is3DLoaded() && !(who as Actor).IsDead()
		who.Say(F(topicId) as Topic)
	EndIf
EndFunction

; ------------------------------------------------------------------ start
Event OnInit()
	RegisterForSingleUpdate(10.0)
EndEvent

; called by HBQ3_PlayerAlias.OnPlayerLoadGame: real time starts again at 0 after a load
Function OnLoaded()
	LoadArrays()
	RegisterForModEvent("HB_Warded", "OnWarded")
	RegisterForModEvent("HB_QuestKillDone", "OnQuestKillDone")
		RegisterForModEvent("HB_RunPoint", "OnRunPoint")   ; 11-20 night: the DLL's run
		RegisterForModEvent("HB_RunDone", "OnRunDone")
	If readyAt > 0.0
		readyAt = Now() + 15.0
	EndIf
	chNext = Now() + 1.0
	ezioLeaveT = Now()
	backSayT = 0.0
	waitSayT = 0.0
	tauntT = 0.0
	tT = Now()
	saidT = Now()
	sixtyT = Now()
	If airStarted && !airDone
		airT = Now()
	EndIf
	If chainEndT > 0.0
		chainEndT = Now()
	EndIf
	If featherAt > 0.0
		featherAt = Now()
	EndIf
	If stage70T > 0.0
		stage70T = Now()
	EndIf
	legGainT = Now()
	moveT = Now()
	burstUntil = 0.0
	heldUntil = 0.0
	ezioGainT = Now()
	If GetStageDone(20) && !GetStageDone(40) && !solvarDown && castUp
		SolvarGuard(True)
	EndIf
	; 11-20 test: a save from an older build in the fight or on the run - the markers where this build has them
	If GetStageDone(35) && !GetStageDone(50) && !atEnd && !solvarDown
		PlaceRoute()
		If leg > 0 && wpX && leg <= wpX.Length
			Place(LegMarker(), MeetAnchor(), wpX[leg - 1], wpY[leg - 1], wpZ[leg - 1], 0.0)
		EndIf
	EndIf
	If GetStageDone(40) && !GetStageDone(60) && !solvarDown && !A(AL_SOLVAR).IsDead()
		; 11-20 (12:25 test): no longer the player's enemy on the run (1120hostile set -4: he stood in combat / search, hopped
		; every 3 s) - a save from then put back
		If A(AL_SOLVAR).GetRelationshipRank(Game.GetPlayer()) < 0
			A(AL_SOLVAR).SetRelationshipRank(Game.GetPlayer(), 0)
			A(AL_SOLVAR).StopCombat()
		EndIf
		A(AL_SOLVAR).SetActorValue("Confidence", 3.0)
		A(AL_SOLVAR).SetActorValue("Aggression", 0.0)
		If !atEnd && leg > 0
			runOn = False
			StartRun()   ; 11-20 night: the DLL's run is not in the save - again from his current leg
		EndIf
	EndIf
	If !IsStopped()
		If tState >= 1 && tState <= 3 && !GetStageDone(70)
			; 11-20 night: an alpha is not saved - the hidden assassins hidden again at once (their 3D may come a little later: the
			; next tick, 0.2 s on, again)
			KeepAssassinsHidden(Game.GetPlayer())
			RegisterForSingleUpdate(0.2)
		Else
			RegisterForSingleUpdate(2.0)
		EndIf
	EndIf
EndFunction

Bool Function SecondQuestDone()
	Quest q2 = F(0x000C00) as Quest
	Return q2 && q2.GetStageDone(200)
EndFunction

Event OnUpdate()
	If IsStopped()
		Return
	EndIf
	RegisterForSingleUpdate(5.0)   ; 11-19 test: a watchdog - an error further down must not end the loop (set again below)
	If GetStageDone(200)
		Bool more = cleanup && CleanupTick()
		If featherAt > 0.0
			If Now() >= featherAt
				featherAt = 0.0
				Game.GetPlayer().AddItem(V(0x0E7ED0), 1)
				Debug.Trace("HBQ3: the hawk feather")
			Else
				RegisterForSingleUpdate(0.5)
				Return
			EndIf
		EndIf
		If more
			RegisterForSingleUpdate(3.0)
		Else
			UnregisterForUpdate()
		EndIf
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Float t = Now()
	Float wait = 2.0

	If !GetStageDone(5)
		String why = ""
		If !SecondQuestDone()
			why = "quest two not done"
		Else
			If q2DoneAt <= 0.0
				q2DoneAt = Utility.GetCurrentGameTime()
				LoadArrays()
				RegisterForModEvent("HB_Warded", "OnWarded")
				RegisterForModEvent("HB_QuestKillDone", "OnQuestKillDone")
		RegisterForModEvent("HB_RunPoint", "OnRunPoint")   ; 11-20 night: the DLL's run
		RegisterForModEvent("HB_RunDone", "OnRunDone")
			EndIf
			If Utility.GetCurrentGameTime() < q2DoneAt + 1.0
				why = "a day after quest two (" + (q2DoneAt + 1.0 - Utility.GetCurrentGameTime()) + " days left)"
			ElseIf !PlayerFree(player)
				why = "the player is busy"
			ElseIf !player.IsInInterior() && player.GetDistance(CampAnchor()) < 4000.0
				why = "the player is near the camp"
			EndIf
		EndIf
		If why != waitWhy
			waitWhy = why
			Debug.Trace("HBQ3: waiting - " + why)
		EndIf
		If why != ""
			readyAt = 0.0
			RegisterForSingleUpdate(15.0)
			Return
		EndIf
		If readyAt <= 0.0
			readyAt = t + 20.0
		ElseIf t >= readyAt
			Begin()
		EndIf
		RegisterForSingleUpdate(5.0)
		Return
	EndIf

	Actor ezio = A(AL_EZIO)
	If !GetStageDone(20) && !IsObjectiveDisplayed(5) && !IsObjectiveCompleted(5)
		; 11-20: stage 5 set from outside (setstage in the console): do what Begin does - the arrays, Ezio at the camp, the objective
		Debug.Trace("HBQ3: stage 5 set from outside - starting it properly")
		LoadArrays()
		RegisterForModEvent("HB_Warded", "OnWarded")
		RegisterForModEvent("HB_QuestKillDone", "OnQuestKillDone")
		RegisterForModEvent("HB_RunPoint", "OnRunPoint")   ; 11-20 night: the DLL's run
		RegisterForModEvent("HB_RunDone", "OnRunDone")
		Begin()
	EndIf
	If !GetStageDone(20)
		If Lost(ezio, CampAnchor()) && !ezio.Is3DLoaded()   ; 11-17 QA: fell through at the camp - back by the table
			Debug.Trace("HBQ3: Ezio was lost at the camp - put back")
			Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
		EndIf
		If !greeted && ezio.Is3DLoaded() && player.GetDistance(ezio) < 450.0 && !Busy()
			greeted = True
			ezio.Say(F(0x000E92) as Topic)
		EndIf
		If player.GetDistance(CampAnchor()) > 8000.0
			wait = 5.0
		EndIf
	ElseIf !GetStageDone(35)
		MeetTick(player, ezio, t)
		wait = 1.0
		If !castUp || !R(AL_SOLVAR).Is3DLoaded()
			wait = 3.0
		EndIf
		If fightAskT > 0.0
			wait = 0.3   ; 11-21: the fight right as his talk ends
		EndIf
	ElseIf !GetStageDone(40) && !solvarDown
		ThugTick(player, t)
		wait = 0.5
	ElseIf !GetStageDone(60)
		ChaseTick(player, ezio, t)
		wait = 0.5
	ElseIf !GetStageDone(70)
		TemplarTick(player, ezio, t)
		wait = 0.5
	Else
		LauraTick(player, ezio, t)
		wait = 0.5
	EndIf
	RegisterForSingleUpdate(wait)
EndEvent

Function Begin()
	Debug.Trace("HBQ3: begin - Ezio back at the camp, the shackles on the table")
	; the docks since quest two: the herald (0xC31) / the foreman (0xC37) dead?
	Int news = 0
	Actor h = F(0x000C31) as Actor
	Actor f = F(0x000C37) as Actor
	If h && h.IsDead()
		news += 1
	EndIf
	If f && f.IsDead()
		news += 2
	EndIf
	G(0x000C41).SetValueInt(news)
	SetStage(5)
	SetObjectiveDisplayed(5)
	Actor ezio = A(AL_EZIO)
	EzioPkg(0)
	Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
	Place(R(AL_CUFFS), CampAnchor(), -345.0, -662.0, 71.0, 17.2)
	R(AL_CUFFS).BlockActivation(True)
	(F(0x000C44) as Message).Show()
EndFunction

; ------------------------------------------------------------------ dialogue fragments (HBQ3_TIF)
Function Act(String name, ObjectReference speaker)
	Debug.Trace("HBQ3: act " + name)
	If name == "Heard"
		If !GetStageDone(10)
			SetStage(10)
		EndIf
	ElseIf name == "Accept"
		Accept()
	ElseIf name == "Fight"
		; MeetTick starts the fight once the dialogue is closed
		If fightAskT <= 0.0 && !GetStageDone(35)
			fightAskT = Now()
		EndIf
	ElseIf name == "EndTalk"
		If !GetStageDone(80)
			SetStage(80)
		EndIf
	ElseIf name == "Join"
		G(0x000C42).SetValueInt(1)
		featherAt = Now() + 5.4
		Finish()
	ElseIf name == "NoJoin"
		G(0x000C42).SetValueInt(2)
		Finish()
	EndIf
EndFunction

Function Accept()
	If GetStageDone(20)
		Return
	EndIf
	If !GetStageDone(10)
		SetStage(10)
	EndIf
	If IsObjectiveDisplayed(5)
		SetObjectiveCompleted(5)
	EndIf
	ObjectReference m = MeetAnchor()
	Place(Mk(0x000CA0), m, 182.0, -704.0, 141.0, 0.0)
	ezioLeaveT = Now()
	SetStage(20)
	SetObjectiveDisplayed(20)
	EzioPkg(AL_EZIO_LEAVECAMP)
	RegisterForSingleUpdate(1.0)
EndFunction

; ------------------------------------------------------------------ the crossroads
Bool Function InWindow()
	Float h = (V(0x000038) as GlobalVariable).GetValue()   ; GameHour
	Return h >= 12.0 && h < 15.0
EndFunction

Function SetUpMeet()
	Debug.Trace("HBQ3: the crossroads set up")
	castUp = True
	castSnapped = False
	ObjectReference m = MeetAnchor()
	Revive(A(AL_SOLVAR))
	Revive(A(AL_THUG1))
	Revive(A(AL_THUG2))
	Place(R(AL_SOLVAR), m, 182.0, -704.0, 141.0, 345.5)
	Place(R(AL_THUG1), m, 62.0, -644.0, 132.0, 354.5)
	Place(R(AL_THUG2), m, 282.0, -594.0, 138.0, 334.6)
	Place(R(AL_CRATE), m, 232.0, -784.0, -12.0, 0.0)
	PlaceRoute()
	SolvarPkg(AL_SOLVAR_STAY)
	SolvarGuard(True)
EndFunction

; 11-20 test (the run went back 12000 to the old end): the run's markers - again at the fight and at the run, since a crossroads
; set up by an older build keeps the markers where that one put them
Function PlaceRoute()
	ObjectReference m = MeetAnchor()
	Place(Mk(0x000CA1), m, -530.0, -1275.0, 259.0, 0.0)
	Place(Mk(0x000CA2), m, -1279.0, -1882.0, 357.0, 0.0)
	Place(Mk(0x000CA3), m, -1906.0, -2568.0, 432.0, 0.0)
	Place(Mk(0x000CA4), m, -9106.0, -9104.0, 1075.0, 0.0)
	Place(Mk(0x000CA5), m, -8893.0, -8969.0, 1544.0, 237.6)
EndFunction

; one alone) and taking no harm; off as he runs. A base form's flags: put back on a load (OnLoaded)
Function SolvarGuard(Bool on)
	ActorBase b = A(AL_SOLVAR).GetActorBase()
	b.SetEssential(on)
	b.SetInvulnerable(on)
EndFunction

Function TearDownMeet()
	Debug.Trace("HBQ3: the window passed - the crossroads cleared until tomorrow")
	castUp = False
	SolvarPkg(0)
	A(AL_SOLVAR).Disable()
	A(AL_THUG1).Disable()
	A(AL_THUG2).Disable()
	R(AL_CRATE).Disable()
EndFunction

Function SnapMeet()
	castSnapped = True
	Int i = AL_SOLVAR
	While i <= AL_THUG2
		Actor a = A(i)
		Float ang = a.GetAngleZ()
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
		a.SetAngle(0.0, 0.0, ang)
		i += 1
	EndWhile
EndFunction

Function MeetTick(Actor player, Actor ezio, Float t)
	; Ezio walks off the camp and is gone once out of sight ("I will be close")
	If !ezioGone && ezio.IsEnabled() && ((player.GetDistance(ezio) > 2500.0 && !player.HasLOS(ezio)) || (t - ezioLeaveT > 45.0 && !player.HasLOS(ezio)) || !ezio.Is3DLoaded())
		ezioGone = True
		ezio.Disable()
		EzioPkg(0)
	EndIf
	If fightAskT > 0.0
		; (60 s: never stuck should the dialogue menu stay open)
		If !Busy() || t - fightAskT > 60.0
			Debug.Trace("HBQ3: Solvar is done talking - the fight (" + (t - fightAskT) + " s after his last topic began)")
			Fight()
		EndIf
		Return
	EndIf
	ObjectReference meet = Mk(0x000CA0)
	Float d = Dist(player, meet)
	Actor s = A(AL_SOLVAR)
	Bool win = InWindow()
	Bool justOpened = win && !lastWin
	lastWin = win
	If !castUp
		If win && d < 6000.0 && (d > 2500.0 || (d > 900.0 && Math.Abs(player.GetHeadingAngle(meet)) > 70.0) || justOpened)
			SetUpMeet()   ; (11-17 review: !lastWin = the window just opened - waited there with the Wait menu)
		EndIf
		Return
	EndIf
	If !engaged && !win && d > 4000.0 && Unseen(player, s)
		TearDownMeet()
		Return
	EndIf
	; lost (a raised ground buried them, back in the holding cell): put back while nobody sees
	Int i = AL_SOLVAR
	While i <= AL_THUG2
		Actor a = A(i)
		If Lost(a, MeetAnchor()) && !a.Is3DLoaded()
			Debug.Trace("HBQ3: " + a + " was lost at the crossroads - set up again")
			SetUpMeet()
			Return
		EndIf
		i += 1
	EndWhile
	If !castSnapped && s.Is3DLoaded() && A(AL_THUG1).Is3DLoaded() && !player.HasLOS(s)
		SnapMeet()
	EndIf
	If !engaged
		If s.Is3DLoaded() && player.GetDistance(s) < 800.0 && !Busy()
			engaged = True
			Debug.Trace("HBQ3: Solvar sees the player")
			SetStage(30)
			chain = 1
			chPos = 0
			chNext = t
		EndIf
		Return
	EndIf
	If chain == 1
		If ChainTick(vmTop, vmSpk, vmDur, player, t)
			chain = 0
			chainEndT = t
		EndIf
	ElseIf chainEndT > 0.0 && t - chainEndT > 40.0 && !Busy()
		Debug.Trace("HBQ3: the player said nothing - the thugs come")
		Fight()
	EndIf
EndFunction

; an alias OnHit (the player struck one of them) / the dialogue's answer
Function Provoked()
	If GetStageDone(20) && !GetStageDone(35) && castUp
		Fight()
	EndIf
EndFunction

Function Fight()
	If GetStageDone(35)
		Return
	EndIf
	Debug.Trace("HBQ3: the thugs fight, Solvar stands back")
	fightAskT = 0.0
	chain = 0
	SetStage(35)
	If IsObjectiveDisplayed(20)
		SetObjectiveCompleted(20)
	EndIf
	SetObjectiveDisplayed(35)
	Actor player = Game.GetPlayer()
	Int i = AL_THUG1
	While i <= AL_THUG2
		Actor a = A(i)
		If !a.IsDead()
			a.SetRelationshipRank(player, -4)
			a.SetActorValue("Aggression", 1.0)
			a.StartCombat(player)
		EndIf
		i += 1
	EndWhile
	SayOne(R(AL_THUG1), 0x000EEC)
	backIdx = 0
	PlaceRoute()
	SolvarPkg(AL_SOLVAR_BACK)
	PlaceEzioOnLedge()
EndFunction

; Ezio waits on the ledge above the end of the chase (put there unseen)
Function PlaceEzioOnLedge()
	Actor ezio = A(AL_EZIO)
	ObjectReference l = Mk(0x000CA5)
	If ezioOnLedge
		; 11-20 test: put there by an older build (the old ledge) - over to the new one, unseen
		If Dist2D(ezio, l) > 600.0 && !Game.GetPlayer().HasLOS(ezio)
			Debug.Trace("HBQ3: Ezio was on an old ledge - moved")
			ezio.MoveTo(l)
			ezio.SetAngle(0.0, 0.0, 237.6)
			EzioPkg(AL_EZIO_LEDGE)
		EndIf
		Return
	EndIf
	ezioOnLedge = True
	ezio.Enable()
	ezio.MoveTo(l)
	ezio.SetAngle(0.0, 0.0, 237.6)
	EzioPkg(AL_EZIO_LEDGE)
	Debug.Trace("HBQ3: Ezio on the ledge at " + l.GetPositionX() + "," + l.GetPositionY() + "," + l.GetPositionZ())
EndFunction

Function ThugTick(Actor player, Float t)
	Actor s = A(AL_SOLVAR)
	; thugs run off far: as good as dealt with
	Int down = 0
	Int i = AL_THUG1
	While i <= AL_THUG2
		Actor a = A(i)
		If a.IsDead() || a.IsDisabled()
			down += 1
		ElseIf Dist(player, a) > 4000.0 && Unseen(player, a)
			a.Disable()
			down += 1
		EndIf
		i += 1
	EndWhile
	If s.IsDead()
		Return   ; SolvarDied() took over
	EndIf
	If down >= 2
		Chase()
		Return
	EndIf
	If !s.Is3DLoaded()
		Return
	EndIf
	; the player at him: one spot further back (never the real run)
	If player.GetDistance(s) < 300.0 && backIdx == 0
		backIdx = 1
		SolvarPkg(AL_SOLVAR_W1)
	EndIf
	If player.GetDistance(s) < 600.0 && t - backSayT > 10.0
		backSayT = t
		s.Say(F(vBack[Utility.RandomInt(0, vBack.Length - 1)]) as Topic)
	EndIf
	If backIdx == 1 && Dist2D(s, Mk(0x000CA2)) < 200.0
		SolvarPkg(AL_SOLVAR_STAY)
	EndIf
EndFunction

; ------------------------------------------------------------------ the chase
Function Chase()
	If GetStageDone(40)
		Return
	EndIf
	Debug.Trace("HBQ3: the thugs are down - Solvar runs")
	SolvarGuard(False)
	; 11-20 (12:25 test): NOT the player's enemy (an enemy stood in combat / search states, his run broken); the DLL takes the
	; ring's wearer (HBQ3_RangedWard, his outfit) for a standing assassination instead
	; (Confidence 0, a citizen) with an enemy about flees / cowers and says so each time; brave now, still unaggressive (no fight
	; started) and his run packages ignore combat (no fighting back)
	A(AL_SOLVAR).SetActorValue("Confidence", 3.0)
	A(AL_SOLVAR).SetActorValue("Aggression", 0.0)
	A(AL_SOLVAR).SetActorValue("Assistance", 0.0)   ; 11-20 night: no joining a fight of his thugs' / faction's
	A(AL_SOLVAR).StopCombat()
	SetStage(40)
	If IsObjectiveDisplayed(35)
		SetObjectiveCompleted(35)
	EndIf
	SetObjectiveDisplayed(40)
	SayOne(R(AL_SOLVAR), 0x000EE4)
	PlaceRoute()
	SolvarPkg(0)   ; 11-20: he may be on the W1 package already (stepped back in the fight) - a fresh start on the moved marker
	SetLeg(1)
	SetOff(A(AL_SOLVAR))
	StartRun()
	PlaceEzioOnLedge()
EndFunction

; HiddenBlade.dll's QuestRunRoute puts him along the route every frame (the spots = the legs' markers: wp 0..n-1, then the end),
; from his current leg's spot; his run package goes on for the running animation. Not in a save: again on a load (OnLoaded)
Function StartRun()
	Actor s = A(AL_SOLVAR)
	If !wpX || s.IsDead() || atEnd
		Return
	EndIf
	Int n = wpX.Length + 1
	Float[] rx = Utility.CreateFloatArray(n)
	Float[] ry = Utility.CreateFloatArray(n)
	Float[] rz = Utility.CreateFloatArray(n)
	ObjectReference m = MeetAnchor()
	Int i = 0
	While i < wpX.Length
		rx[i] = m.GetPositionX() + wpX[i]
		ry[i] = m.GetPositionY() + wpY[i]
		rz[i] = m.GetPositionZ() + wpZ[i]
		i += 1
	EndWhile
	ObjectReference e = Mk(0x000CA4)
	rx[n - 1] = e.GetPositionX()
	ry[n - 1] = e.GetPositionY()
	rz[n - 1] = e.GetPositionZ()
	runFrom = leg - 1
	If runFrom < 0
		runFrom = 0
	ElseIf runFrom > n - 1
		runFrom = n - 1
	EndIf
	runOn = HiddenBladeBH.QuestRunRoute(s, rx, ry, rz, runFrom)
	SolvarSpeed(s, 130.0)   ; one pace for the running animation (the DLL sets where he is)
	If runOn
		; 11-21 (the DLL's carrot: he stood once his package "arrived" - his own graph Speed 0, ours never seen): one travel package
		; for the whole run (W1's), its marker kept 500 ahead of him along the route by HiddenBlade.dll - he never arrives, never stands
		ObjectReference c = Mk(0x000CA2)
		If runFrom < wpX.Length
			Place(c, m, wpX[runFrom], wpY[runFrom], wpZ[runFrom], 0.0)
		Else
			c.MoveTo(e)
		EndIf
		SolvarPkg(0)
		SolvarPkg(AL_SOLVAR_W1)
		HiddenBladeBH.QuestRunCarrot(s, c)
	EndIf
	legGainT = Now()
	Debug.Trace("HBQ3: the DLL's run from point " + runFrom + " of " + n + ": " + runOn + " (the W1 package, its marker the DLL's carrot)")
EndFunction

Function StopRun()
	If runOn
		runOn = False
		HiddenBladeBH.QuestRunStop(A(AL_SOLVAR))
	EndIf
EndFunction

; HB_RunPoint: numArg points from runFrom passed (1 = runFrom's) - the legs up to it done, one by one (each leg's own work: the
; next marker / package, the halfway taunt; the last = the end)
Event OnRunPoint(String eventName, String strArg, Float numArg, Form sender)
	Actor s = A(AL_SOLVAR)
	If !runOn || sender != s || solvarDown || atEnd
		Return
	EndIf
	Int passed = runFrom + (numArg as Int) - 1   ; its index in the route = the leg (passed + 1) reached
	Int guard = 0
	While !atEnd && leg <= passed + 1 && guard < 40
		Arrived(s, Now())
		guard += 1
	EndWhile
	legBestD = 999999.0
	legGainT = Now()
EndEvent

Event OnRunDone(String eventName, String strArg, Float numArg, Form sender)
	Actor s = A(AL_SOLVAR)
	If sender != s || solvarDown
		Return
	EndIf
	Int guard = 0
	While !atEnd && guard < 40
		Arrived(s, Now())
		guard += 1
	EndWhile
	runOn = False
EndEvent

; turn, moved onto it (a new package each leg) - and the last one to the end below the tower
ObjectReference Function LegMarker()
	If runOn && !atEnd
		Return Mk(0x000CA2)   ; 11-21: the DLL's carrot (W1's marker) for the whole run
	ElseIf !wpX || leg > wpX.Length
		Return Mk(0x000CA4)
	ElseIf leg % 2 == 1
		Return Mk(0x000CA2)
	EndIf
	Return Mk(0x000CA3)
EndFunction

Function LegPkg()
	If runOn && !atEnd
		SolvarPkg(AL_SOLVAR_W1)   ; 11-21: one package for the whole DLL run (its marker the carrot)
	ElseIf !wpX || leg > wpX.Length
		SolvarPkg(AL_SOLVAR_END)
	ElseIf leg % 2 == 1
		SolvarPkg(AL_SOLVAR_W1)
	Else
		SolvarPkg(AL_SOLVAR_W2)
	EndIf
EndFunction

Function SetLeg(Int n)
	leg = n
	legBestD = 999999.0
	legGainT = Now()
	MoveMark(A(AL_SOLVAR))
	If runOn
		Return   ; 11-21: the DLL keeps his one package's marker ahead of him (QuestRunCarrot) - no marker, no package change here
	EndIf
	If wpX && leg <= wpX.Length
		Place(LegMarker(), MeetAnchor(), wpX[leg - 1], wpY[leg - 1], wpZ[leg - 1], 0.0)
	EndIf
	LegPkg()
EndFunction

; 11-20: in a kill move (the hidden blade's assassination too), bleeding out / down, or held by HiddenBlade.dll (HoldOn takes his
; SpeedMult down to 0 - a SetActorValue now would undo that)
Bool Function SolvarHeld(Actor s)
	Return s.IsDead() || s.IsInKillMove() || s.IsBleedingOut() || s.IsUnconscious() || s.GetActorValue("SpeedMult") < 5.0
EndFunction

Function MoveMark(Actor s)
	moveX = s.GetPositionX()
	moveY = s.GetPositionY()
	moveT = Now()
EndFunction

; 11-20 (12:25 test: 18 hops in 60 s - each hop's standing still read as stuck again): setting off (the run's start, after a
; wait, after a hop) - 3.5 s before "not 120 on in 1.5 s" counts (the 6 s no-nearer rule stays)
Function SetOff(Actor s)
	MoveMark(s)
	moveT = Now() + 2.0
EndFunction

; player cannot see him, put quietly onto that spot (on the navmesh) and on to the next leg; never while seen
Function CatchUp(Actor s)
	ObjectReference m = LegMarker()
	Debug.Trace("HBQ3: Solvar no nearer to leg " + leg + "'s spot for 8 s, unseen - put on it (" + (Dist2D(s, m) as Int) + " short, at " + (s.GetPositionX() as Int) + "," + (s.GetPositionY() as Int) + "," + (s.GetPositionZ() as Int) + ")")
	s.SetPosition(m.GetPositionX(), m.GetPositionY(), m.GetPositionZ() + 30.0)
	If Arrived(s, Now())
		Return
	EndIf
	s.SetAngle(0.0, 0.0, s.GetAngleZ() + s.GetHeadingAngle(LegMarker()))
	s.EvaluatePackage()
	legBestD = 999999.0
	legGainT = Now()
	SetOff(s)
EndFunction

; at his leg's marker: on to the next leg (True: that was the end - he stops there)
Bool Function Arrived(Actor s, Float t)
	If !wpX || leg > wpX.Length
		atEnd = True
		waiting = False
		StopRun()
		SolvarSpeed(s, 100.0)
		SetStage(50)
		SolvarPkg(AL_SOLVAR_STAY)
		SayOne(s, 0x000EE6)
		Debug.Trace("HBQ3: Solvar at the foot of the slope")
		Return True
	EndIf
	SetLeg(leg + 1)
	If leg == wpX.Length / 2 + 1 && !midSaid
		midSaid = True
		tauntT = t
		SayOne(s, 0x000EDE)
	EndIf
	Return False
EndFunction

Function SolvarSpeed(Actor s, Float v)
	If v != curSpeed
		curSpeed = v
		s.SetActorValue("SpeedMult", v)
		s.ModActorValue("CarryWeight", 1.0)
		s.ModActorValue("CarryWeight", -1.0)
	EndIf
EndFunction

Function ChaseTick(Actor player, Actor ezio, Float t)
	Actor s = A(AL_SOLVAR)
	If solvarDown
		AfterSolvar(player, ezio, t)
		Return
	EndIf
	If s.IsDead()
		Return
	EndIf
	Int cs = s.GetCombatState()
	If cs != solvarCombat
		Debug.Trace("HBQ3: Solvar's combat state " + solvarCombat + " -> " + cs + " (player " + (Game.GetPlayer().GetDistance(s) as Int) + " off, target " + s.GetCombatTarget() + ")")
		solvarCombat = cs
	EndIf
	; he stands with his fists up whatever his run package says - out of it at once (unaggressive, helping nobody: he does not start
	; one again by himself), the fists down; every 2 s at most
	If cs != 0 && !atEnd && t - calmT > 2.0 && !SolvarHeld(s)   ; (not while being killed)
		calmT = t
		s.SetActorValue("Aggression", 0.0)
		s.SetActorValue("Assistance", 0.0)
		s.StopCombat()
		s.SheatheWeapon()
		s.EvaluatePackage()
	EndIf
	; 11-20 (HiddenBlade.log: a hop 0.8 s into his assassination took him 600 off the paired spot): being killed / held / down -
	; the run waits, and 1.5 s after it (no stuck from the standing still)
	If SolvarHeld(s)
		heldUntil = t + 1.5
	EndIf
	If t < heldUntil
		legBestD = 999999.0
		legGainT = t
		MoveMark(s)
		Return
	EndIf
	If Lost(s, MeetAnchor()) && !s.Is3DLoaded()
		Debug.Trace("HBQ3: Solvar was lost on the run - put on his waypoint")
		s.MoveTo(LegMarker(), 0.0, 0.0, 150.0)
	EndIf
	If !atEnd
		Float dl = Dist2D(s, LegMarker())
		If dl < 220.0 && !runOn   ; (with the DLL's run its HB_RunPoint moves the legs on - one way only, no leg skipped)
			Arrived(s, t)
			Return
		EndIf
		Float pd = player.GetDistance(s)
		If !waiting && pd > 1500.0
			waiting = True
			SolvarSpeed(s, 100.0)
			SolvarPkg(AL_SOLVAR_STAY)
			If t - waitSayT > 10.0 && s.Is3DLoaded()
				waitSayT = t
				s.Say(F(vWait[Utility.RandomInt(0, vWait.Length - 1)]) as Topic)
			EndIf
		ElseIf waiting && pd < 900.0
			waiting = False
			legBestD = 999999.0
			legGainT = t
			SetOff(s)
			burstUntil = t + 2.0   ; 11-20 test: off at once
			LegPkg()
		EndIf
		If waiting
			Return
		EndIf
		If dl < legBestD - 40.0
			legBestD = dl
			legGainT = t
		EndIf
		If runOn
			; 11-20 night: the DLL puts him along the route at the player's pace (QuestRunRoute) - no SpeedMult, no CatchUp here. Not
			; a point passed nor nearer to his spot in 12 s (the DLL lost him): the script's own run again
			If t - legGainT > 12.0
				Debug.Trace("HBQ3: the DLL's run got him nowhere for 12 s (leg " + leg + ") - the script's own run")
				runOn = False
				HiddenBladeBH.QuestRunStop(s)
				SetLeg(leg)   ; 11-21: the legs' own markers and packages again (the run had one carrot)
			EndIf
			Return
		EndIf
		If t < burstUntil || pd < 500.0
			SolvarSpeed(s, 200.0)
		ElseIf pd < 900.0
			SolvarSpeed(s, 165.0)
		ElseIf pd < 1300.0
			SolvarSpeed(s, 135.0)
		Else
			SolvarSpeed(s, 115.0)
		EndIf
		Float mx = s.GetPositionX() - moveX
		Float my = s.GetPositionY() - moveY
		If mx * mx + my * my > 14400.0   ; 120 on
			MoveMark(s)
		EndIf
		; stuck: no nearer to the leg's spot for 8 s and out of the player's sight - put on it quietly (CatchUp); seen, never
		If t - legGainT > 8.0 && !player.HasLOS(s)
			CatchUp(s)
		EndIf
		Return
	EndIf
	; at the end: Ezio's leap once the player is near enough to see it
	If !airStarted && player.GetDistance(s) < 1500.0 && !Busy()
		EzioAirKill()
	ElseIf airStarted && !airDone && t - airT > 30.0
		AirFallback()
	EndIf
EndFunction

; the ring's look: the shimmer (EFSH InvisFXShaderNightingale, 0.4 s) and the ward's deflect sound - a deflected hit, and (11-20)
; Solvar's hops
Function RingFx(ObjectReference who)
	If who && who.Is3DLoaded()
		(V(0x000E5C) as EffectShader).Play(who, 0.4)
		(V(0x0225AD) as Sound).Play(who)
	EndIf
EndFunction

; ---- the ring turned a hit aside (HiddenBlade.dll: HB_Warded, sender = the one who wears it)
Event OnWarded(String eventName, String strArg, Float numArg, Form sender)
	Actor who = sender as Actor
	If !who
		Return
	EndIf
	RingFx(who)
	Actor s = A(AL_SOLVAR)
	If who != s || s.IsDead() || !GetStageDone(35) || GetStageDone(60)
		Return
	EndIf
	Float t = Now()
	If t - tauntT > 6.0 && s.Is3DLoaded()
		tauntT = t
		s.Say(F(vTaunt[tauntIdx % vTaunt.Length]) as Topic)
		tauntIdx += 1
	EndIf
EndEvent

; ---- Ezio's air assassination: the DLL's quest kill (the recruits' leap off a ledge), else a scripted one
Function EzioAirKill()
	airStarted = True
	airT = Now()
	Actor ezio = A(AL_EZIO)
	Actor s = A(AL_SOLVAR)
	Bool ok = HiddenBladeBH.QuestKill(ezio, s, Mk(0x000CA5))
	Debug.Trace("HBQ3: Ezio's air kill asked of the DLL: " + ok)
	If !ok
		AirFallback()
	EndIf
EndFunction

Event OnQuestKillDone(String eventName, String strArg, Float numArg, Form sender)
	If sender == A(AL_SOLVAR) && airStarted && !airDone
		Debug.Trace("HBQ3: the DLL's air kill done, ok " + numArg)
		If numArg < 0.5
			AirFallback()
		EndIf
	EndIf
EndEvent

; no DLL kill: Ezio behind him (only he moves), the vanilla killmove, else plain death
Function AirFallback()
	If fallbackTried || airDone
		Return
	EndIf
	fallbackTried = True
	Actor ezio = A(AL_EZIO)
	Actor s = A(AL_SOLVAR)
	If s.IsDead()
		Return
	EndIf
	Debug.Trace("HBQ3: Ezio's air kill - the scripted fallback")
	EzioPkg(AL_EZIO_HOLD)
	Float a = s.GetAngleZ()
	ezio.MoveTo(s, -70.0 * Math.Sin(a), -70.0 * Math.Cos(a), 0.0)
	ezio.SetAngle(0.0, 0.0, a)
	Utility.Wait(0.1)
	Bool ok = ezio.PlayIdleWithTarget(V(0x0F469A) as Idle, s)   ; pa_1HMKillMoveShortA
	If ok
		Utility.Wait(2.0)
	EndIf
	If !s.IsDead()
		s.Kill(ezio)
	EndIf
EndFunction

; HBQ3_SolvarAlias.OnDeath
Function SolvarDied(Actor killer)
	If solvarDown
		Return
	EndIf
	solvarDown = True
	StopRun()   ; 11-20 night: the DLL's run off him
	SolvarPkg(0)
	Actor ezio = A(AL_EZIO)
	saidT = Now()
	If airStarted || killer == ezio
		airDone = True
		G(0x000C43).SetValueInt(0)
		If !GetStageDone(50)
			SetStage(50)
		EndIf
		Debug.Trace("HBQ3: Ezio killed Solvar")
		EzioPkg(AL_EZIO_HOLD)
		SayOne(ezio, 0x000EE8)
		chain = 2
		chPos = 0
		chNext = Now() + 3.0
	Else
		G(0x000C43).SetValueInt(1)
		SetStage(45)
		Debug.Trace("HBQ3: the player got Solvar first (" + killer + ") - Ezio comes down")
		If !GetStageDone(35)
			Fight()
		EndIf
		EzioNear(Game.GetPlayer())
		ezioWalking = True
		ezioBestD = 999999.0
		ezioGainT = Now()
		EzioPkg(AL_EZIO_WALK)
		chain = 0
	EndIf
	If IsObjectiveDisplayed(40)
		SetObjectiveCompleted(40)
	EndIf
	If ezioWalking
		SetObjectiveDisplayed(45)
	EndIf
EndFunction

Function EzioHop(Actor ezio, ObjectReference body, Float maxStep)
	Float dx = body.GetPositionX() - ezio.GetPositionX()
	Float dy = body.GetPositionY() - ezio.GetPositionY()
	Float dl = Math.Sqrt(dx * dx + dy * dy)
	Float step = maxStep
	If dl - 250.0 < step
		step = dl - 250.0
	EndIf
	If step < 50.0
		Return
	EndIf
	Debug.Trace("HBQ3: Ezio stuck on his way over (" + (dl as Int) + " to go) - a hop of " + (step as Int))
	ezio.SetPosition(ezio.GetPositionX() + step * dx / dl, ezio.GetPositionY() + step * dy / dl, ezio.GetPositionZ() + 60.0)
	PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
	ezio.SetAngle(0.0, 0.0, ezio.GetAngleZ() + ezio.GetHeadingAngle(body))
	ezio.EvaluatePackage()
EndFunction

; walks over to the body
Function EzioNear(Actor player)
	ezioOnLedge = True
	Actor ezio = A(AL_EZIO)
	Float a = player.GetAngleZ() + 180.0
	ezio.Enable()
	ezio.MoveTo(player, 1100.0 * Math.Sin(a), 1100.0 * Math.Cos(a), 150.0)
	PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
	Debug.Trace("HBQ3: Ezio put near the player, walks over")
EndFunction

; Ezio's words over the body (and the thugs, if the player went for Solvar first), then the Templars
Function AfterSolvar(Actor player, Actor ezio, Float t)
	If ezioWalking
		Float d = ezio.GetDistance(A(AL_SOLVAR))
		If d < ezioBestD - 50.0
			ezioBestD = d
			ezioGainT = t
		ElseIf d >= 400.0 && ezio.Is3DLoaded() && t - ezioGainT > 4.0 && (!player.HasLOS(ezio) || t - ezioGainT > 12.0)
			; 11-20 test: no nearer in 4 s (unseen) / 12 s (seen) - a hop on
			EzioHop(ezio, A(AL_SOLVAR), 500.0)
			ezioBestD = 999999.0
			ezioGainT = t
		EndIf
		If ezio.GetDistance(A(AL_SOLVAR)) < 400.0 || (t - saidT > 40.0 && !player.HasLOS(ezio)) || t - saidT > 60.0
			ezioWalking = False
			If ezio.GetDistance(A(AL_SOLVAR)) >= 400.0
				ezio.MoveTo(A(AL_SOLVAR), 250.0, 0.0, 50.0)
			EndIf
			If IsObjectiveDisplayed(45) && !IsObjectiveCompleted(45)
				SetObjectiveCompleted(45)
			EndIf
			EzioPkg(AL_EZIO_HOLD)
			chain = 3
			chPos = 0
			chNext = t
		EndIf
		Return
	EndIf
	If chain == 2
		If ChainTick(eaTop, eaSpk, eaDur, player, t)
			chain = 0
			spokeDone = True
		EndIf
	ElseIf chain == 3
		If ChainTick(eqTop, eqSpk, eqDur, player, t)
			chain = 0
			spokeDone = True
		EndIf
	ElseIf spokeDone
		ToSixty(t)
	EndIf
EndFunction

Function ToSixty(Float t)
	; the thugs too (the player went straight for Solvar)
	Actor player = Game.GetPlayer()
	Int i = AL_THUG1
	While i <= AL_THUG2
		Actor a = A(i)
		If !a.IsDead() && a.IsEnabled() && (Lost(a, MeetAnchor()) || (Dist(player, a) > 4000.0 && Unseen(player, a)))
			a.Disable()   ; ran off / fell out of the world: dealt with
		EndIf
		i += 1
	EndWhile
	If (!A(AL_THUG1).IsDead() && A(AL_THUG1).IsEnabled()) || (!A(AL_THUG2).IsDead() && A(AL_THUG2).IsEnabled())
		Return
	EndIf
	If IsObjectiveDisplayed(35) && !IsObjectiveCompleted(35)
		SetObjectiveCompleted(35)
	EndIf
	SetStage(60)
	SetObjectiveDisplayed(60)
	sixtyT = t
	tState = 0
EndFunction

; HBQ3_PlayerAlias: the ledger came into the backpack
Function GotLedger()
	gotLedger = True
	If IsObjectiveDisplayed(60) && !IsObjectiveCompleted(60)
		SetObjectiveCompleted(60)
	EndIf
EndFunction

; ------------------------------------------------------------------ the Templars
Function TemplarTick(Actor player, Actor ezio, Float t)
	If tState >= 1 && tState <= 3
		KeepAssassinsHidden(player)   ; 11-20: unseen till the eagle's strike
	EndIf
	If tState == 0
		If gotLedger || t - sixtyT > 20.0
			TemplarsCome(player, ezio)
			tState = 1
			tT = t
		EndIf
	ElseIf tState == 1
		Int near = 0
		Int k = 0
		While k < 5
			Actor a = A(AL_T0 + k)
			If !a.IsDead() && (Lost(a, MeetAnchor()) || (!a.Is3DLoaded() && t - tT > 8.0))
				Debug.Trace("HBQ3: Templar " + k + " lost / not loaded - put near Ezio")
				Float ang = player.GetAngleZ() + 180.0 + (k - 2) * 32.0
				a.MoveTo(ezio, 700.0 * Math.Sin(ang), 700.0 * Math.Cos(ang), 200.0)
				tSnapped[k] = False
			EndIf
			If !tSnapped[k] && a.Is3DLoaded()
				tSnapped[k] = True
				PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
			EndIf
			If a.Is3DLoaded() && a.GetDistance(ezio) < 700.0
				near += 1
			EndIf
			k += 1
		EndWhile
		If near >= 5 || t - tT > 25.0
			k = 0
			While k < 5
				Actor a = A(AL_T0 + k)
				RA(AL_T_COME + k).Clear()
				RA(AL_T_HOLD + k).ForceRefTo(a)
				a.EvaluatePackage()
				k += 1
			EndWhile
			tState = 2
			chain = 4
			chPos = 0
			chNext = t + 0.5
		EndIf
	ElseIf tState == 2
		Actor cap = A(AL_T0)
		If !cap.IsDead() && (Lost(cap, MeetAnchor()) || !cap.Is3DLoaded())
			cap.MoveTo(ezio, 500.0 * Math.Sin(player.GetAngleZ() + 180.0), 500.0 * Math.Cos(player.GetAngleZ() + 180.0), 200.0)
		EndIf
		If lookUp == 0 && chPos == tcTop.Length - 1 && t >= chNext && !Busy()
			lookUp = 1
			LookUp(ezio)
			chNext = t + 2.0
		EndIf
		If ChainTick(tcTop, tcSpk, tcDur, player, t)
			ezio.ClearLookAt()
			chain = 0
			tState = 3
			tT = t
			(F(0x000C58) as Sound).Play(ezio)
			Debug.Trace("HBQ3: the eagle")
		EndIf
	ElseIf tState == 3
		If t - tT > 1.2
			Strike(player)
			tState = 4
			tT = t
			strikeT = t
		EndIf
	ElseIf tState == 4 && strikeT > 0.0 && t - strikeT > 20.0
		strikeT = 0.0
		Int j = 1
		While j <= 3
			Actor x = A(AL_T0 + j)
			If !x.IsDead() && !x.IsInCombat()
				Debug.Trace("HBQ3: Templar " + j + " still standing 20 s after the strike - it fights")
				If Lost(x, MeetAnchor()) || !x.Is3DLoaded()
					x.MoveTo(ezio, 600.0, 0.0, 200.0)
				EndIf
				x.SetRelationshipRank(player, -4)
				x.SetActorValue("Aggression", 1.0)
				x.StartCombat(player)
			EndIf
			j += 1
		EndWhile
	ElseIf tState == 4 && strikeT <= 0.0 && t - tT > 90.0
		; 11-19 test: one still alive 90 s after the strike, far off and unseen (ran off, lost) - put away, or the fight never ends
		Int q = 0
		While q < 5
			Actor y = A(AL_T0 + q)
			If !y.IsDead() && y.IsEnabled() && (Lost(y, MeetAnchor()) || (Dist(player, y) > 4000.0 && Unseen(player, y)))
				Debug.Trace("HBQ3: Templar " + q + " far off and unseen 90 s after the strike - put away")
				y.Disable()
			EndIf
			q += 1
		EndWhile
	EndIf
	If tState >= 1
		; recruits / Laura: the two left fight; all five dead -> stage 70
		If foesDead >= 7 || AllTemplarsDead()
			TemplarsDone(t)
		EndIf
	EndIf
EndFunction

Bool Function AllTemplarsDead()
	Int k = 0
	While k < 5
		Actor a = A(AL_T0 + k)
		If !a.IsDead() && a.IsEnabled()   ; 11-19 test: one put away (ran off, fell out) is done with
			Return False
		EndIf
		k += 1
	EndWhile
	Return True
EndFunction

Function LookUp(Actor ezio)
	ObjectReference m = Mk(0x000CA6)
	Float a = ezio.GetAngleZ() + 40.0
	m.Enable()
	m.MoveTo(ezio, 400.0 * Math.Sin(a), 400.0 * Math.Cos(a), 600.0)
	ezio.SetLookAt(m, False)
	Debug.Trace("HBQ3: Ezio looks up")
EndFunction

; five from the trees around, where the player is not looking, walking in to Ezio
Function TemplarsCome(Actor player, Actor ezio)
	Debug.Trace("HBQ3: the Templars come")
	tSnapped = new Bool[5]
	Float back = player.GetAngleZ() + 180.0
	Int k = 0
	While k < 5
		Actor a = A(AL_T0 + k)
		Float ang = back + (k - 2) * 32.0
		Revive(a)
		a.Enable()
		a.MoveTo(ezio, 1300.0 * Math.Sin(ang), 1300.0 * Math.Cos(ang), 150.0)
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)   ; 11-21: onto the ground at once (below the drop the slope falls away)
		a.SetAngle(0.0, 0.0, ang + 180.0)
		RA(AL_T_COME + k).ForceRefTo(a)
		a.EvaluatePackage()
		k += 1
	EndWhile
	SpawnAssassins(player, ezio)
EndFunction

; 0xA0E) and Laura, 1800 off behind the player (where the Templars come from too), waiting (stay, ignore combat) till the eagle
Function SpawnAssassins(Actor player, Actor ezio)
	assassins = new Actor[3]
	Form base = Game.GetFormFromFile(0x000A0E, "HiddenBlade.esp")
	Float back = player.GetAngleZ() + 180.0
	Int k = 0
	While k < 3
		Actor a = None
		If k == 1
			a = A(AL_LAURA)
			Revive(a)   ; 11-21
		ElseIf base
			a = ezio.PlaceAtMe(base, 1, True, True) as Actor
		EndIf
		If a
			Float ang = back + (k - 1) * 50.0
			a.MoveTo(ezio, 1800.0 * Math.Sin(ang), 1800.0 * Math.Cos(ang), 150.0)
			a.SetAngle(0.0, 0.0, ang + 180.0)
			a.Enable()
			PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
			RA(AL_ASSASSIN + k).ForceRefTo(a)
			a.EvaluatePackage()
			HideAssassin(a, True)
		EndIf
		assassins[k] = a
		k += 1
	EndWhile
	; 11-20 night: SetAlpha before the 3D is there does nothing - each one's alpha 0 the moment its 3D comes (up to 2 s; then the
	; tick's KeepAssassinsHidden)
	Int seen = 0
	Int tries = 0
	While seen < 3 && tries < 40
		seen = 0
		k = 0
		While k < 3
			Actor b = assassins[k]
			If !b || b.Is3DLoaded()
				If b
					b.SetAlpha(0.0)
				EndIf
				seen += 1
			EndIf
			k += 1
		EndWhile
		If seen < 3
			Utility.Wait(0.05)
		EndIf
		tries += 1
	EndWhile
	Debug.Trace("HBQ3: the assassins wait 1800 off, hidden (" + seen + " of 3 with their 3D after " + tries + " looks)")
EndFunction

; and Invisibility 1 (the detection maths drops sight), no activation; the DLL shows them (alpha 1, its own Invisibility on the
; run) as each sets off at the eagle. Put on again each tick till then (a 3D just loaded, a load)
Function HideAssassin(Actor a, Bool hide)
	If !a || a.IsDead()
		Return
	EndIf
	If hide
		a.SetAlpha(0.0)
		a.SetActorValue("Invisibility", 1.0)
		a.BlockActivation(True)
	Else
		a.SetActorValue("Invisibility", 0.0)
		a.BlockActivation(False)
	EndIf
EndFunction

; till the eagle: the three kept hidden; one the player walks up to (in the way, a name under the crosshair) moved off 700
Function KeepAssassinsHidden(Actor player)
	If !assassins
		Return
	EndIf
	Int k = 0
	While k < assassins.Length
		Actor a = assassins[k]
		If a && a.IsEnabled() && !a.IsDead()
			If a.Is3DLoaded()
				a.SetAlpha(0.0)
			EndIf
			If player.GetDistance(a) < 500.0
				Float dx = a.GetPositionX() - player.GetPositionX()
				Float dy = a.GetPositionY() - player.GetPositionY()
				Float dl = Math.Sqrt(dx * dx + dy * dy)
				If dl > 1.0
					a.SetPosition(a.GetPositionX() + 700.0 * dx / dl, a.GetPositionY() + 700.0 * dy / dl, a.GetPositionZ() + 60.0)
					PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
					Debug.Trace("HBQ3: the player came by hidden assassin " + k + " - moved off")
				EndIf
			EndIf
		EndIf
		k += 1
	EndWhile
EndFunction

; the eagle's cry: three come out of nowhere, each kills one (Laura is the second); the captain and the last one fight
Function Strike(Actor player)
	Actor laura = A(AL_LAURA)
	laura.Enable()
	Int k = 1
	While k <= 3
		Actor tgt = A(AL_T0 + k)
		RA(AL_T_HOLD + k).Clear()
		tgt.EvaluatePackage()
		Actor who = None
		If assassins
			who = assassins[k - 1]
		EndIf
		If !who && k == 2
			who = laura
		EndIf
		Bool isLaura = who == laura
		RA(AL_ASSASSIN + k - 1).Clear()
		Bool ok = False
		If who
			who.Enable()
			HideAssassin(who, False)   ; 11-20: the DLL shows it as it sets off (still alpha 0 till then)
			who.EvaluatePackage()
			ok = HiddenBladeBH.QuestSummonEx(tgt, who, isLaura, who, isLaura)
		Else
			ok = HiddenBladeBH.QuestSummon(tgt, None)
		EndIf
		Debug.Trace("HBQ3: assassin " + who + " on " + tgt + " (Laura " + isLaura + "): DLL " + ok)
		If !ok && who
			who.SetAlpha(1.0)   ; 11-20: no DLL run - seen again for the fallback
		EndIf
		If !ok
			StrikeFallback(tgt, who, player)
			If who && !isLaura
				KeepHelper(who)
			EndIf
		EndIf
		k += 1
	EndWhile
	Int[] fighters = new Int[2]
	fighters[0] = AL_T0
	fighters[1] = AL_T0 + 4
	Int i = 0
	While i < 2
		Actor a = A(fighters[i])
		RA(AL_T_HOLD + fighters[i] - AL_T0).Clear()
		a.SetRelationshipRank(player, -4)
		a.SetActorValue("Aggression", 1.0)
		a.StartCombat(player)
		i += 1
	EndWhile
	SayOne(R(AL_T0), 0x000EEA)
EndFunction

; 11-19: one of the script's own to be put away once unseen (LauraTick)
Function KeepHelper(Actor who)
	If !helpers
		helpers = new Actor[3]
	EndIf
	Int i = 0
	While i < 3 && helpers[i]
		i += 1
	EndWhile
	If i < 3
		helpers[i] = who
	EndIf
EndFunction

; no DLL: a recruit (or Laura) put behind the Templar, the vanilla killmove, else plain death
Function StrikeFallback(Actor tgt, Actor who, Actor player)
	If !who
		who = tgt.PlaceAtMe(Game.GetFormFromFile(0x000A0E, "HiddenBlade.esp"), 1, False, True) as Actor
		If !who
			tgt.Kill()
			Return
		EndIf
		If !helpers
			helpers = new Actor[3]
		EndIf
		Int i = 0
		While i < 3 && helpers[i]
			i += 1
		EndWhile
		If i < 3
			helpers[i] = who
		EndIf
	EndIf
	Float a = tgt.GetAngleZ()
	who.MoveTo(tgt, -70.0 * Math.Sin(a), -70.0 * Math.Cos(a), 0.0)
	who.SetAngle(0.0, 0.0, a)
	who.Enable()
	Utility.Wait(0.2)
	Bool ok = who.PlayIdleWithTarget(V(0x0F469A) as Idle, tgt)
	If ok
		Utility.Wait(1.5)
	EndIf
	If !tgt.IsDead()
		tgt.Kill(who)
	EndIf
EndFunction

; 11-21: the quest's own people are persistent references - one killed in an earlier go of the quest (a test, a restart, the
; console) stays dead, and came back as a body ("a Templar dead as they come"; the DLL: "quest call refused (no target)"). Alive
; and whole again before they are placed
Function Revive(Actor a)
	If !a
		Return
	EndIf
	If a.IsDead()
		Debug.Trace("HBQ3: " + a + " was dead from an earlier go - brought back")
		a.Resurrect()
	EndIf
	a.RestoreActorValue("Health", 10000.0)
EndFunction

; HBQ3_FoeAlias.OnDeath (thugs and Templars)
Function FoeDied(Actor a)
	foesDead += 1
	Debug.Trace("HBQ3: " + a + " died (" + foesDead + ")")
EndFunction

Function TemplarsDone(Float t)
	If GetStageDone(70)
		Return
	EndIf
	Debug.Trace("HBQ3: the Templars are dead")
	SetStage(70)
	stage70T = t
	A(AL_EZIO).StopCombat()   ; 11-19 test: nobody left in a fight with nobody
	A(AL_LAURA).StopCombat()
	A(AL_LAURA).SetAlpha(1.0)   ; 11-20: hidden for the ambush - surely seen again now (the DLL shows her as she sets off)
	HideAssassin(A(AL_LAURA), False)
	If IsObjectiveDisplayed(60) && !IsObjectiveCompleted(60)
		SetObjectiveCompleted(60)
	EndIf
	tT = t
	lauraCame = False
	; the script's own recruits (no DLL): off they go
	If helpers
		Int i = 0
		While i < 3
			If helpers[i]
				helpers[i].StopCombat()
			EndIf
			i += 1
		EndWhile
	EndIf
EndFunction

; ------------------------------------------------------------------ Laura
Function LauraTick(Actor player, Actor ezio, Float t)
	Actor l = A(AL_LAURA)
	If helpers
		Int i = 0
		While i < 3
			If helpers[i] && Unseen(player, helpers[i])
				helpers[i].Disable()
				helpers[i].Delete()
				helpers[i] = None
			EndIf
			i += 1
		EndWhile
	EndIf
	If lauraSpoke
		Return
	EndIf
	; 11-19 test: whatever holds her up, the farewell comes - 120 s after the fight, or Laura dead / gone
	If t - stage70T > 120.0 || l.IsDead() || (lauraCame && !l.IsEnabled())
		LauraWhyIs("given up waiting (" + ((t - stage70T) as Int) + " s, dead " + l.IsDead() + ", enabled " + l.IsEnabled() + ") - on to the farewell")
		LauraDone()
		Return
	EndIf
	If !lauraCame
		If t - tT <= 3.0
			LauraWhyIs("the fight just ended")
		ElseIf l.IsInCombat() && t - tT < 20.0
			LauraWhyIs("Laura still in combat")
			If t - tT > 8.0
				l.StopCombat()
			EndIf
		Else
			lauraCame = True
			LauraWhyIs("Laura comes to Ezio (in combat " + l.IsInCombat() + ")")
			If !l.IsEnabled() || l.GetDistance(ezio) > 3000.0
				l.Enable()
				l.MoveTo(ezio, 600.0, 0.0, 100.0)
			EndIf
			LauraPkg(AL_LAURA_COME)
			tT = t
		EndIf
		Return
	EndIf
	If chain == 5
		If player.GetDistance(l) > 2000.0 || !l.Is3DLoaded()
			LauraWhyIs("her words wait for the player (" + (player.GetDistance(l) as Int) + " off)")
		Else
			LauraWhyIs("Laura speaks")
		EndIf
		If ChainTick(lcTop, lcSpk, lcDur, player, t)
			LauraDone()
		EndIf
	ElseIf l.GetDistance(ezio) < 300.0 || t - tT > 30.0
		If l.GetDistance(ezio) >= 300.0
			l.MoveTo(ezio, 150.0, 0.0, 50.0)
		EndIf
		chain = 5
		chPos = 0
		chNext = t
	EndIf
EndFunction

Function LauraDone()
	chain = 0
	lauraSpoke = True
	LauraPkg(0)
	If !GetStageDone(75)
		SetStage(75)
	EndIf
	SetObjectiveDisplayed(70)
	Debug.Trace("HBQ3: Laura's part done - the farewell is open")
EndFunction

Function LauraWhyIs(String why)
	If why != lauraWhy
		lauraWhy = why
		Debug.Trace("HBQ3: Laura - " + why)
	EndIf
EndFunction

; ------------------------------------------------------------------ the end
Function Finish()
	If GetStageDone(200)
		Return
	EndIf
	If IsObjectiveDisplayed(70)
		SetObjectiveCompleted(70)
	EndIf
	Actor player = Game.GetPlayer()
	If player.GetItemCount(F(0x000C55)) == 0
		player.AddItem(F(0x000C55), 1)
	EndIf
	SetStage(200)
	Debug.Trace("HBQ3: done (join " + G(0x000C42).GetValueInt() + ")")
	ezioLeaveT = Now()
	EzioPkg(AL_EZIO_HOME)
	LauraPkg(AL_LAURA_HOME)
	ObjectReference n = Mk(0x000C9C)
	Place(n, CampAnchor(), -295.0, -712.0, 71.0, 75.0)
	n.BlockActivation(True)
	cleanup = True
	RegisterForSingleUpdate(2.0)
EndFunction

; after the end: Ezio and Laura go back to the camp (put there once out of sight); the bodies and the barrel are cleared
; once the player is well away. True = keep polling
Bool Function CleanupTick()
	Actor player = Game.GetPlayer()
	Bool more = False
	Actor ezio = A(AL_EZIO)
	Actor l = A(AL_LAURA)
	ObjectReference camp = CampAnchor()
	Quest q4 = F(0x000844) as Quest   ; 11-21: quest four has them both (0 = not in this build) - hands off
	If q4 && q4.GetStageDone(10)
		RA(AL_EZIO_HOME).Clear()
		RA(AL_LAURA_HOME).Clear()
	EndIf
	If RA(AL_EZIO_HOME).GetReference()
		If ezio.GetDistance(camp) < 1500.0 && ezio.GetWorldSpace() == camp.GetWorldSpace()
			EzioPkg(0)
		ElseIf Unseen(player, ezio)
			ezio.MoveTo(camp, -235.0, -592.0, 99.0)
			EzioPkg(0)
		Else
			more = True
		EndIf
	EndIf
	If RA(AL_LAURA_HOME).GetReference()
		If l.GetDistance(camp) < 1500.0 && l.GetWorldSpace() == camp.GetWorldSpace()
			LauraPkg(AL_LAURA_CAMP)
		ElseIf Unseen(player, l)
			l.MoveTo(camp, 200.0, -150.0, 150.0)
			LauraPkg(AL_LAURA_CAMP)
		Else
			more = True
		EndIf
	EndIf
	If Dist(player, MeetAnchor()) < 5000.0 || Dist(player, Mk(0x000CA4)) < 5000.0
		Return True
	EndIf
	Int i = AL_SOLVAR
	While i <= AL_T0 + 4
		A(i).Disable()
		i += 1
	EndWhile
	R(AL_CRATE).Disable()
	Return more
EndFunction

; ------------------------------------------------------------------ Say() chains
; one step of a chain; True once it is finished
Bool Function ChainTick(Int[] tops, Int[] spks, Float[] durs, Actor player, Float t)
	If chPos >= tops.Length
		Return True
	EndIf
	If t < chNext
		Return False
	EndIf
	ObjectReference who = Who(spks[chPos])
	If !who || Busy() || player.GetDistance(who) > 2000.0 || !who.Is3DLoaded()
		chNext = t + 1.0
		Return False
	EndIf
	If (who as Actor).IsDead()
		chPos += 1
		Return False
	EndIf
	who.Say(F(tops[chPos]) as Topic)
	chNext = t + durs[chPos]
	chPos += 1
	Return False
EndFunction

; ------------------------------------------------------------------ generated tables
Function LoadArrays()
	vmTop = new Int[3]
	vmTop[0] = 0x000EB0
	vmTop[1] = 0x000EB2
	vmTop[2] = 0x000EB4
	vmSpk = new Int[3]
	vmSpk[0] = 1
	vmSpk[1] = 1
	vmSpk[2] = 1
	vmDur = new Float[3]
	vmDur[0] = 4.2
	vmDur[1] = 9.0
	vmDur[2] = 5.4
	eaTop = new Int[2]
	eaTop[0] = 0x000EB6
	eaTop[1] = 0x000EB8
	eaSpk = new Int[2]
	eaSpk[0] = 0
	eaSpk[1] = 0
	eaDur = new Float[2]
	eaDur[0] = 5.8
	eaDur[1] = 4.6
	eqTop = new Int[3]
	eqTop[0] = 0x000EBA
	eqTop[1] = 0x000EBC
	eqTop[2] = 0x000EBE
	eqSpk = new Int[3]
	eqSpk[0] = 0
	eqSpk[1] = 0
	eqSpk[2] = 0
	eqDur = new Float[3]
	eqDur[0] = 6.2
	eqDur[1] = 4.2
	eqDur[2] = 4.6
	tcTop = new Int[4]
	tcTop[0] = 0x000EC0
	tcTop[1] = 0x000EC4
	tcTop[2] = 0x000EC6
	tcTop[3] = 0x000EC8
	tcSpk = new Int[4]
	tcSpk[0] = 3
	tcSpk[1] = 3
	tcSpk[2] = 3
	tcSpk[3] = 0
	tcDur = new Float[4]
	tcDur[0] = 7.0
	tcDur[1] = 9.0
	tcDur[2] = 5.0
	tcDur[3] = 5.4
	lcTop = new Int[5]
	lcTop[0] = 0x000ECA
	lcTop[1] = 0x000ECC
	lcTop[2] = 0x000ECE
	lcTop[3] = 0x000ED0
	lcTop[4] = 0x000ED2
	lcSpk = new Int[5]
	lcSpk[0] = 4
	lcSpk[1] = 4
	lcSpk[2] = 4
	lcSpk[3] = 0
	lcSpk[4] = 0
	lcDur = new Float[5]
	lcDur[0] = 4.2
	lcDur[1] = 7.0
	lcDur[2] = 3.0
	lcDur[3] = 5.4
	lcDur[4] = 5.8
	vBack = new Int[1]
	vBack[0] = 0x000ED6
	vTaunt = new Int[3]
	vTaunt[0] = 0x000ED8
	vTaunt[1] = 0x000EDA
	vTaunt[2] = 0x000EDC
	vWait = new Int[1]
	vWait[0] = 0x000EE0
	wpX = new Float[26]
	wpX[0] = -1625.0
	wpX[1] = -2061.0
	wpX[2] = -2642.0
	wpX[3] = -3197.0
	wpX[4] = -3559.0
	wpX[5] = -3794.0
	wpX[6] = -4029.0
	wpX[7] = -4498.0
	wpX[8] = -4605.0
	wpX[9] = -4904.0
	wpX[10] = -5202.0
	wpX[11] = -5778.0
	wpX[12] = -5991.0
	wpX[13] = -6311.0
	wpX[14] = -6769.0
	wpX[15] = -7702.0
	wpX[16] = -7890.0
	wpX[17] = -8245.0
	wpX[18] = -8522.0
	wpX[19] = -8826.0
	wpX[20] = -8734.0
	wpX[21] = -8453.0
	wpX[22] = -8568.0
	wpX[23] = -8635.0
	wpX[24] = -8936.0
	wpX[25] = -9149.0
	wpY = new Float[26]
	wpY[0] = -1958.0
	wpY[1] = -2208.0
	wpY[2] = -1765.0
	wpY[3] = -2000.0
	wpY[4] = -2085.0
	wpY[5] = -2619.0
	wpY[6] = -3045.0
	wpY[7] = -3323.0
	wpY[8] = -3429.0
	wpY[9] = -3846.0
	wpY[10] = -4091.0
	wpY[11] = -3963.0
	wpY[12] = -4005.0
	wpY[13] = -4368.0
	wpY[14] = -4679.0
	wpY[15] = -4899.0
	wpY[16] = -5349.0
	wpY[17] = -5749.0
	wpY[18] = -6147.0
	wpY[19] = -6384.0
	wpY[20] = -6854.0
	wpY[21] = -7388.0
	wpY[22] = -7867.0
	wpY[23] = -8339.0
	wpY[24] = -8708.0
	wpY[25] = -9019.0
	wpZ = new Float[26]
	wpZ[0] = 346.0
	wpZ[1] = 406.0
	wpZ[2] = 430.0
	wpZ[3] = 480.0
	wpZ[4] = 403.0
	wpZ[5] = 400.0
	wpZ[6] = 463.0
	wpZ[7] = 459.0
	wpZ[8] = 456.0
	wpZ[9] = 478.0
	wpZ[10] = 597.0
	wpZ[11] = 633.0
	wpZ[12] = 631.0
	wpZ[13] = 648.0
	wpZ[14] = 666.0
	wpZ[15] = 558.0
	wpZ[16] = 580.0
	wpZ[17] = 593.0
	wpZ[18] = 654.0
	wpZ[19] = 713.0
	wpZ[20] = 767.0
	wpZ[21] = 793.0
	wpZ[22] = 876.0
	wpZ[23] = 916.0
	wpZ[24] = 1002.0
	wpZ[25] = 1062.0
EndFunction
