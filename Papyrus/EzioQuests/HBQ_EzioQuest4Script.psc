Scriptname HBQ_EzioQuest4Script extends Quest
{HiddenBlade_Ezio.esp - Ezio's fourth quest "The Not So Dark Brotherhood". No stage fragments: every stage is set here.
Template: build_esp.py / q4.py fill the double-percent placeholders (the dev build only). Plan: _Ezio4_HiddenBlade.md}

; aliases (q4.py order)
Int Property AL_PLAYER = 0 AutoReadOnly
Int Property AL_EZIO = 1 AutoReadOnly
Int Property AL_LAURA = 2 AutoReadOnly
Int Property AL_APPLE = 3 AutoReadOnly
Int Property AL_DRAGON = 4 AutoReadOnly
Int Property AL_TIP = 5 AutoReadOnly
Int Property AL_EZIO_STILL = 6 AutoReadOnly
Int Property AL_LAURA_STILL = 7 AutoReadOnly
Int Property AL_LAURA_HOME = 8 AutoReadOnly
Int Property AL_LAURA_CAMP = 9 AutoReadOnly

Float q3DoneAt = 0.0      ; game days: quest three done (the letter goes to the courier once the player is away)
Float letterAt = 0.0      ; game days: the letter given to the courier (four days on and nothing: straight into the pack)
String waitWhy = "-"
Bool greeted = False
Bool dragonPlaced = False
Float dragonT = 0.0       ; real time: the dragon placed / died
Bool dragonDead = False
Float soulsBefore = 0.0
Int chain = 0             ; 1 the interruption (D), 2 the ceremony (CER)
Int chPos = 0
Float chNext = 0.0
Bool ezioUp = False       ; at the board (placed out of sight)
Bool lauraUp = False
Bool tipPlaced = False    ; the board's tip (the objective) and the pool (Laura's landing, the player's leap check) placed
Float upT = 0.0
Int leapState = 0         ; Laura: 0 waiting, 1 said her line, 2 falling, 3 gone
Float leapT = 0.0
Bool readySaid = False
Bool musicOn = False      ; 11-23 "Ezio's Family" pushed (HBQ4_MusEziosFamily) / taken off again
Bool musicOff = False
Float musicT = 0.0
Float highT = -100.0      ; real time the player was last up on the summit by the board
Bool eagleDone = False
Bool jumpReg = False       ; 11-23 JumpUp registered (the eagle as the player jumps off the board)
Bool heyDue = False
Float heyT = 0.0
Float declineDay = 0.0
Bool after = False        ; quest done: the slow tick (Laura at the camp / following; or both leaving after a no)
String lauraWhy = "-"
; 11-21 Laura the follower
String pendAct = ""       ; a menu action done once the dialogue has closed (FTrade / FFavor / Joined)
Float pendT = 0.0
Bool assistOn = False     ; her follow-up kill (the player's assassination - HiddenBlade.dll's HB_PlayerKill)
Actor assistTgt = None
Float assistT = 0.0
Float assistDeadT = 0.0
Float lastZ = 0.0          ; 11-21 the player's height last LeapTick (standing still: stillN ticks)
Int stillN = 0
Bool assistStabbed = False ; the DLL's HB_RecruitKill with her as the sender (11-21 QA: "rest in peace" only over her own kill)
Actor[] held               ; the player's followers we told to wait (back to following once the leap is done)
Int heldN = 0
Float keepT = -100.0       ; real time: the last KeepAway pass (one a second)
Float innerT = 0.0         ; real time: someone of the player's first seen too near the board (in view: moved after 3 s)
Bool forceAway = False     ; 11-23: right after a fast travel - moved at once, in view or not
Int ezioSpot = 0           ; 11-23 the version of Ezio's spot he was put on (2: on the navmesh right of the board)

Int[] dcTop
Int[] dcSpk
Float[] dcDur
Int[] ccTop
Int[] ccSpk
Float[] ccDur

; ------------------------------------------------------------------ helpers
Form Function F(Int id)
	Return Game.GetFormFromFile(id, "HiddenBlade_Ezio.esp")
EndFunction

Form Function V(Int id)
	Return Game.GetFormFromFile(id, "Skyrim.esm")
EndFunction

Form Function HBF(Int id)
	Return Game.GetFormFromFile(id, "HiddenBlade.esp")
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

Float Function Days()
	Return Utility.GetCurrentGameTime()
EndFunction

Bool Function Busy()
	Return UI.IsMenuOpen("Dialogue Menu") || Utility.IsInMenuMode()
EndFunction

ObjectReference Function CampAnchor()
	Return V(0x02027E) as ObjectReference
EndFunction

ObjectReference Function SummitAnchor()
	Return V(0x104B14) as ObjectReference
EndFunction

ObjectReference Function Mk(Int id)
	Return F(id) as ObjectReference
EndFunction

Function Place(ObjectReference r, ObjectReference anchor, Float dx, Float dy, Float dz, Float ang)
	r.Enable()
	r.MoveTo(anchor, dx, dy, dz)
	r.SetAngle(0.0, 0.0, ang)
EndFunction

Float Function Dist(Actor player, ObjectReference r)
	If !r || player.GetWorldSpace() != r.GetWorldSpace() || player.IsInInterior()
		Return 999999.0
	EndIf
	Return player.GetDistance(r)
EndFunction

Float Function Dist2D(ObjectReference a, ObjectReference b)
	Float dx = a.GetPositionX() - b.GetPositionX()
	Float dy = a.GetPositionY() - b.GetPositionY()
	Return Math.Sqrt(dx * dx + dy * dy)
EndFunction

Bool Function Unseen(Actor player, ObjectReference r)
	Return !r.Is3DLoaded() || (player.GetDistance(r) > 2500.0 && !player.HasLOS(r))
EndFunction

Bool Function Lost(Actor a, ObjectReference anchor)
	Return a.IsEnabled() && !a.IsDead() && (a.GetWorldSpace() != anchor.GetWorldSpace() || a.GetPositionZ() < anchor.GetPositionZ() - 700.0)
EndFunction

Function Pkg(Int aliasId, Actor who, Int first, Int last)
	Int i = first
	While i <= last
		If i != aliasId
			RA(i).Clear()
		EndIf
		i += 1
	EndWhile
	If aliasId > 0
		RA(aliasId).ForceRefTo(who)
	EndIf
	who.EvaluatePackage()
EndFunction

Function LauraPkg(Int aliasId)
	Pkg(aliasId, A(AL_LAURA), AL_LAURA_STILL, AL_LAURA_CAMP)
EndFunction

ObjectReference Function Who(Int spk)
	If spk == 0
		Return R(AL_EZIO)
	EndIf
	Return R(AL_LAURA)
EndFunction

Function SayOne(ObjectReference who, Int topicId)
	If who && who.Is3DLoaded() && !(who as Actor).IsDead()
		who.Say(F(topicId) as Topic)
	EndIf
EndFunction

Function Objective(Int done, Int shown)
	If done > 0 && IsObjectiveDisplayed(done) && !IsObjectiveCompleted(done)
		SetObjectiveCompleted(done)
	EndIf
	If shown > 0
		SetObjectiveDisplayed(shown)
	EndIf
EndFunction

; quest three's own hold on Laura at the camp (its alias 36, a sandbox) - ours from now on
Function TakeLaura()
	Quest q3 = F(0x000C40) as Quest
	If q3
		ReferenceAlias a = q3.GetAlias(36) as ReferenceAlias
		If a && a.GetReference()
			a.Clear()
			Debug.Trace("HBQ4: quest three's camp alias let go of Laura")
		EndIf
	EndIf
EndFunction

; ------------------------------------------------------------------ start
Event OnInit()
	RegisterForSingleUpdate(10.0)
EndEvent

; HBQ4_PlayerAlias.OnPlayerLoadGame: real time starts again at 0 after a load
Function OnLoaded()
	LoadArrays()
	LauraRank()
	chNext = Now() + 1.0
	upT = Now()
	leapT = Now()
	heyT = Now()
	highT = -100.0
	If dragonT > 0.0
		dragonT = Now()
	EndIf
	If GetStageDone(55) && !GetStageDone(70) && Game.GetPlayer().HasSpell(F(0x000849) as Spell)
		highT = Now()   ; 11-21 QA: saved mid-leap - the landing after this load still counts (else highT -100: not)
	EndIf
	If GetStageDone(40) && !GetStageDone(70)
		If ezioUp
			A(AL_EZIO).SetDontMove(True)
		EndIf
		If lauraUp && leapState == 0
			A(AL_LAURA).SetDontMove(True)
		EndIf
	EndIf
	If leapState == 2   ; saved in mid-air: she is down
		LauraLanded()
	EndIf
	keepT = -100.0      ; 11-22
	If musicOn && !musicOff
		MusicStop("a load")
	EndIf
	jumpReg = False
	innerT = 0.0
	pendAct = ""        ; 11-21: nothing of a dialogue or a kill carried over a load
	If assistOn
		AssistLoadCleanup()
	EndIf
	assistOn = False
	assistTgt = None
	If GetStageDone(200)
		RegisterFollowUp()
	EndIf
	If !IsStopped()
		RegisterForSingleUpdate(2.0)
	EndIf
EndFunction

;   1 Friend    quest three done (she has met the player)
;   2 Confidant quest four done, joined (HBQ4_Join 1) - was 3 at once until 12-09
;   3 Ally      and the recruits' last quest done (HiddenBlade_Recruit.esp: R12 0xB00 stage 100 / 190, or HBRQ_Kidnap 5 = she is back)
; a save from before 12-09 (rank 3 from quest four, R12 not done): once down to 2, the rank this progress has
Int relMig = 0
Int relLast = -9

Bool Function RecruitFinalDone()
	If Game.GetModByName("HiddenBlade_Recruit.esp") == 255
		Return False
	EndIf
	Quest r12 = Game.GetFormFromFile(0x000B00, "HiddenBlade_Recruit.esp") as Quest
	If r12 && (r12.GetStageDone(100) || r12.GetStageDone(190))
		Return True
	EndIf
	GlobalVariable k = Game.GetFormFromFile(0x00081E, "HiddenBlade_Recruit.esp") as GlobalVariable
	Return k && k.GetValueInt() == 5
EndFunction

Function LauraRank()
	Actor l = A(AL_LAURA)
	If !l || l.IsDead()
		Return
	EndIf
	If relMig >= 1 && relLast >= 3
		Return   ; (12-09 QA: at the top already - no checks every update)
	EndIf
	Actor player = Game.GetPlayer()
	Int cur = l.GetRelationshipRank(player)
	Int target = 0
	If ThirdQuestDone()
		target = 1
		If GetStageDone(200) && G(0x000845).GetValueInt() == 1
			target = 2
			If (cur < 3 || relMig < 1) && RecruitFinalDone()   ; (before the migration a 3 must be checked, else it would be taken down)
				target = 3
			EndIf
		EndIf
	EndIf
	If relMig < 1
		If cur == 3 && target == 2
			l.SetRelationshipRank(player, 2)
			Debug.Trace("HBQ4: Laura's rank 3 -> 2 (a save from before 12-09: 3 waits for the recruits' last quest)")
			cur = 2
			relMig = 1
		ElseIf GetStageDone(200) || !GetStageDone(85)
			; (12-09 QA: a save between Gift (85, the old 3) and Finish (200) keeps the check for after Finish)
			relMig = 1
		EndIf
	EndIf
	If cur < target
		l.SetRelationshipRank(player, target)
		Debug.Trace("HBQ4: Laura's rank " + cur + " -> " + target)
		cur = target
	EndIf
	relLast = cur
EndFunction

Bool Function ThirdQuestDone()
	Quest q3 = F(0x000C40) as Quest
	Return q3 && q3.GetStageDone(200)
EndFunction

Event OnUpdate()
	If IsStopped()
		Return
	EndIf
	LauraRank()
	RegisterForSingleUpdate(5.0)   ; a watchdog (set again below)
	If musicOn && !musicOff && Now() - musicT > 300.0   ; (237 s long, it starts at once: a safety only)
		MusicStop("it has played")
	EndIf
	If GetStageDone(190) || GetStageDone(200)
		If heldN > 0
			LetGo(Game.GetPlayer(), "the quest is over")
		EndIf
		Bool more = True
		If pendAct != ""
			DoPending()
		EndIf
		If assistOn
			AssistTick()            ; (Laura is the DLL's while it runs: the camp / follow handling waits)
		Else
			more = AfterTick()
		EndIf
		If pendAct != "" || assistOn
			RegisterForSingleUpdate(0.3)
		ElseIf more
			RegisterForSingleUpdate(10.0)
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
		If !ThirdQuestDone()
			why = "quest three not done"
		Else
			If q3DoneAt <= 0.0
				q3DoneAt = Days()
				LoadArrays()
			EndIf
			If !player.IsInInterior() && player.GetDistance(CampAnchor()) < 4000.0
				why = "the player is near the camp"
			EndIf
		EndIf
		If why != waitWhy
			waitWhy = why
			Debug.Trace("HBQ4: waiting - " + why)
		EndIf
		If why == ""
			SendLetter()
		EndIf
		RegisterForSingleUpdate(15.0)
		Return
	EndIf
	If !GetStageDone(10)
		; the courier has not come in four days: the letter straight into the pack (a message says where it came from)
		If Days() > letterAt + 4.0 && player.GetItemCount(F(0x00084D)) == 0
			Debug.Trace("HBQ4: no courier in four days - the letter given directly")
			WICourierScript wc = V(0x039F82) as WICourierScript   ; (11-21 QA) the courier's copy back: no second letter later
			If wc && wc.pCourierContainer && wc.pCourierContainer.GetItemCount(F(0x00084D)) > 0
				wc.pCourierContainer.RemoveItem(F(0x00084D), 1)
				wc.decrementItemCount()
			EndIf
			player.AddItem(F(0x00084D), 1)
		EndIf
		RegisterForSingleUpdate(30.0)
		Return
	EndIf
	If !GetStageDone(20)
		CampTick(player, t)
		wait = 1.0
		If player.GetDistance(CampAnchor()) > 8000.0
			wait = 5.0
		EndIf
	ElseIf !GetStageDone(30)
		DragonTick(player, t)
		wait = 0.5
	ElseIf !GetStageDone(40)
		wait = 3.0
	ElseIf !GetStageDone(50)
		SummitTick(player, t)
		KeepAway(player, t)
		wait = 0.5
		If Dist(player, SummitAnchor()) > 6000.0 && ezioUp && lauraUp
			wait = 3.0
		EndIf
	ElseIf !GetStageDone(60)
		BoardTick(player, t)
		KeepAway(player, t)
		wait = 0.5
	ElseIf !GetStageDone(70)
		LeapTick(player, t)   ; (11-23: first - the swan dive's mark is not to wait on the followers' pass)
		KeepAway(player, t)
		wait = 0.25
	Else
		If heldN > 0
			LetGo(player, "the leap taken")
		EndIf
		AppleTick(player, t)
		wait = 1.0
	EndIf
	RegisterForSingleUpdate(wait)
EndEvent

Function SendLetter()
	SetStage(5)
	letterAt = Days()
	LoadArrays()
	(V(0x039F82) as WICourierScript).AddItemToContainer(F(0x00084D), 1)
	Debug.Trace("HBQ4: the letter is with the courier")
EndFunction

; HBQ4_PlayerAlias: the letter came into the backpack
Function GotLetter()
	If !GetStageDone(5) || GetStageDone(10)
		Return
	EndIf
	SetStage(10)
	SetObjectiveDisplayed(10)
	TakeLaura()
	LauraPkg(AL_LAURA_CAMP)
	Debug.Trace("HBQ4: the letter read - to the camp")
	RegisterForSingleUpdate(1.0)
EndFunction

; ------------------------------------------------------------------ dialogue fragments (HBQ4_TIF)
Function Act(String name, ObjectReference speaker)
	Debug.Trace("HBQ4: act " + name)
	If name == "Heard"
		If !GetStageDone(12)
			SetStage(12)
		EndIf
	ElseIf name == "Back"
		If !GetStageDone(15)
			SetStage(15)
		EndIf
	ElseIf name == "Dragon"
		Interrupted()
	ElseIf name == "Asked"
		If !GetStageDone(35)
			SetStage(35)
		EndIf
	ElseIf name == "Join"
		Join()
	ElseIf name == "NoJoin"
		NoJoin()
	ElseIf name == "Ceremony"
		MusicStart()
		Ceremony()
	ElseIf name == "Music"   ; 11-23: "why me?" / "what after?" at the board
		MusicStart()
	ElseIf name == "Gift"
		Gift()
	ElseIf name == "Finish"
		Finish()
	ElseIf name == "FRecruit" || name == "FTrade" || name == "FFavor" || name == "FWait" || name == "FFollow" || name == "FDismiss"
		FollowerAct(name, speaker as Actor)   ; 11-21 Laura the follower
	EndIf
EndFunction

; ------------------------------------------------------------------ the camp
Function CampTick(Actor player, Float t)
	Actor ezio = A(AL_EZIO)
	If Lost(ezio, CampAnchor()) && !ezio.Is3DLoaded()
		Debug.Trace("HBQ4: Ezio was lost at the camp - put back")
		Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
	EndIf
	If !ezio.IsEnabled() && !ezio.Is3DLoaded()
		Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
	EndIf
	Actor l = A(AL_LAURA)
	If (!l.IsEnabled() || Lost(l, CampAnchor())) && !l.Is3DLoaded()
		l.Enable()
		l.MoveTo(CampAnchor(), 200.0, -150.0, 150.0)
	EndIf
	; 11-21 QA: the letter can come while the two still walk home from quest three's end (its aliases let go at our stage 10;
	; Lost() only knows another world / far below) - out of sight: put at the camp; in sight: Laura walks there
	TakeLaura()
	If ezio.IsEnabled() && Dist2D(ezio, CampAnchor()) > 2500.0 && Unseen(player, ezio)
		Debug.Trace("HBQ4: Ezio far from the camp - put back")
		Place(ezio, CampAnchor(), -235.0, -592.0, 99.0, 0.0)
	EndIf
	If l.IsEnabled() && !l.IsDead() && Dist2D(l, CampAnchor()) > 2500.0
		If Unseen(player, l)
			l.MoveTo(CampAnchor(), 200.0, -150.0, 150.0)
			LauraPkg(AL_LAURA_CAMP)
		ElseIf !RA(AL_LAURA_HOME).GetReference()
			LauraPkg(AL_LAURA_HOME)
		EndIf
	ElseIf RA(AL_LAURA_HOME).GetReference()
		LauraPkg(AL_LAURA_CAMP)
	EndIf
	If !greeted && ezio.Is3DLoaded() && player.GetDistance(ezio) < 450.0 && !Busy()
		greeted = True
		ezio.Say(F(0x000A12) as Topic)
	EndIf
EndFunction

; "How, exactly?" - "First, we must -": Laura's cry, Ezio's, then the dragon
Function Interrupted()
	If GetStageDone(20)
		Return
	EndIf
	SetStage(20)
	Objective(10, 0)
	soulsBefore = Game.GetPlayer().GetActorValue("DragonSouls")
	chain = 1
	chPos = 0
	chNext = Now() + 1.2
	dragonT = 0.0
	RegisterForSingleUpdate(0.5)
EndFunction

Function SpawnDragon(Actor player)
	ObjectReference camp = CampAnchor()
	Actor d = camp.PlaceAtMe(F(0x000859), 1, False, True) as Actor   ; 11-21: HBQ4_LvlDragonFire; disabled till moved
	If !d
		Debug.Trace("HBQ4: no dragon could be placed - on without it")
		dragonDead = True
		dragonT = Now() - 60.0
		Return
	EndIf
	d.MoveTo(camp, 2600.0, 3200.0, 2400.0)   ; north-east of the pool, high: it comes in over the falls' valley
	d.Enable()
	RA(AL_DRAGON).ForceRefTo(d)
	d.StartCombat(player)
	dragonPlaced = True
	dragonT = Now()
	SetObjectiveDisplayed(20)
	Debug.Trace("HBQ4: the dragon " + d + " (souls before " + soulsBefore + ")")
EndFunction

; HBQ4_DragonAlias.OnDeath
Function DragonDied()
	If dragonDead
		Return
	EndIf
	dragonDead = True
	dragonT = Now()
	Debug.Trace("HBQ4: the dragon is dead")
EndFunction

Function DragonTick(Actor player, Float t)
	If chain == 1
		If ChainTick(dcTop, dcSpk, dcDur, player, t)
			chain = 0
		EndIf
		If chPos >= 1 && !dragonPlaced
			SpawnDragon(player)   ; Laura has seen it
		EndIf
		Return
	EndIf
	If !dragonPlaced && !dragonDead
		SpawnDragon(player)
		Return
	EndIf
	Actor d = A(AL_DRAGON)
	If !dragonDead && d && d.IsDead()
		DragonDied()
	EndIf
	If !dragonDead
		; five minutes and the fight has gone off somewhere (the player far from both, the dragon out of sight): it flies off
		If t - dragonT > 300.0 && (!d || (Unseen(player, d) && Dist(player, CampAnchor()) > 6000.0))
			Debug.Trace("HBQ4: the dragon is gone (no fight) - on")
			If d
				d.Disable()
			EndIf
			AfterDragon()
		EndIf
		Return
	EndIf
	Float souls = player.GetActorValue("DragonSouls")
	; the soul taken (the vanilla death sequence, when the player comes near) or 25 s after its death with the player close
	If souls > soulsBefore || (t - dragonT > 25.0 && (!d || player.GetDistance(d) < 3000.0)) || t - dragonT > 120.0
		AfterDragon()
	EndIf
EndFunction

Function AfterDragon()
	If GetStageDone(30)
		Return
	EndIf
	SetStage(30)
	Objective(20, 30)
	RA(AL_DRAGON).Clear()   ; 11-21 QA: its bones are not ours to keep for good
	A(AL_EZIO).StopCombat()
	A(AL_LAURA).StopCombat()
	Debug.Trace("HBQ4: after the dragon")
EndFunction

; ------------------------------------------------------------------ the answer
Function Join()
	If GetStageDone(40)
		Return
	EndIf
	G(0x000845).SetValueInt(1)
	Quest mq104 = V(0x02610C) as Quest
	Quest mq105 = V(0x0242BA) as Quest
	Bool db = (mq104 && mq104.IsCompleted()) || (mq105 && (mq105.IsRunning() || mq105.IsCompleted()))
	If db
		G(0x000846).SetValueInt(1)
	EndIf
	SetStage(40)
	Objective(30, 40)
	upT = Now()
	Debug.Trace("HBQ4: joined (Dragonborn " + db + ") - to the board")
	RegisterForSingleUpdate(1.0)
EndFunction

Function NoJoin()
	If GetStageDone(190)
		Return
	EndIf
	G(0x000845).SetValueInt(2)
	Objective(30, 0)
	declineDay = Days()
	SetStage(190)
	after = True
	Debug.Trace("HBQ4: said no - done; they leave in a day")
	RegisterForSingleUpdate(2.0)
EndFunction

; ------------------------------------------------------------------ the board
; both put up there out of sight: Laura at the end of the board, Ezio beside it (neither pushed off: SetDontMove)
Function SummitTick(Actor player, Float t)
	Actor ezio = A(AL_EZIO)
	Actor l = A(AL_LAURA)
	ObjectReference top = SummitAnchor()
	Bool late = t - upT > 60.0 && Dist(player, top) > 1500.0
	If !ezioUp && (Unseen(player, ezio) || late)
		ezio.StopCombat()
		PlaceEzio(ezio, top)
		Pkg(AL_EZIO_STILL, ezio, AL_EZIO_STILL, AL_EZIO_STILL)
		ezio.SetDontMove(True)
		ezioUp = True
		Debug.Trace("HBQ4: Ezio at the board")
	EndIf
	EzioToSpot(player, ezio, top)
	If !lauraUp && (Unseen(player, l) || late) && !OnSpot(player, top, -9.0, 248.7, 51.7)
		l.StopCombat()
		Place(l, top, -9.0, 248.7, 51.7, 0.0)
		LauraPkg(AL_LAURA_STILL)
		l.SetDontMove(True)
		lauraUp = True
		Debug.Trace("HBQ4: Laura on the board")
	EndIf
	If !tipPlaced
		tipPlaced = True
		Place(Mk(0x000873), top, -9.0, 275.7, 29.7, 0.0)
		Place(Mk(0x000874), CampAnchor(), -2090.0, -789.0, -64.0, 0.0)
	EndIf
	If !ezioUp || !lauraUp
		Return
	EndIf
	; on the board and fallen off (pushed, a shout): put back while she has not leapt
	If leapState == 0 && l.Is3DLoaded() && l.GetPositionZ() < top.GetPositionZ() - 200.0
		Debug.Trace("HBQ4: Laura fell off the board early - her leap counts")
		leapState = 2
		LauraLanded()
		Return
	EndIf
	If leapState == 0
		If l.Is3DLoaded() && player.GetDistance(l) < 700.0 && !Busy()
			leapState = 1
			leapT = t
			l.Say(F(0x000A39) as Topic)
		EndIf
	ElseIf leapState == 1
		If t - leapT > 7.3 && !Busy()
			LauraLeap()
		EndIf
	EndIf
EndFunction

; put on the new one out of the player's sight (not once the ceremony has begun)
; (2nd try, 11-23: the first new spot left him standing in the air - a save with him there: put again, out of the player's view -
; not looked at is enough; not while the ceremony is being spoken)
Function EzioToSpot(Actor player, Actor ezio, ObjectReference top)
	If !ezioUp || GetStageDone(70) || (GetStageDone(55) && chain == 2)
		Return
	EndIf
	If ezioSpot >= 2 && OnSpot(ezio, top, 49.0, -29.3, 42.7)
		Return
	EndIf
	If ezio.Is3DLoaded() && player.HasLOS(ezio)
		Return
	EndIf
	ezio.SetDontMove(False)
	PlaceEzio(ezio, top)
	ezio.SetDontMove(True)
	Debug.Trace("HBQ4: Ezio onto his spot by the board (again)")
EndFunction

; on his spot, then onto the navmesh (its ground - the first try stood him on the pillar's collision; landscape mods)
Function PlaceEzio(Actor ezio, ObjectReference top)
	Place(ezio, top, 49.0, -29.3, 42.7, 193.8)
	PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
	ezio.SetAngle(0.0, 0.0, 193.8)
	ezioSpot = 2
EndFunction

; 11-21 QA: the player stands where she would be put (the board's end, by the objective's marker): not now
Bool Function OnSpot(Actor player, ObjectReference anchor, Float dx, Float dy, Float dz)
	Float x = anchor.GetPositionX() + dx - player.GetPositionX()
	Float y = anchor.GetPositionY() + dy - player.GetPositionY()
	Float z = anchor.GetPositionZ() + dz - player.GetPositionZ()
	Return x * x + y * y + z * z < 200.0 * 200.0
EndFunction

; her leap of faith: the mark on (OAR: the stagger clips become the swan dive), staggerStart, the eagle, then a scripted fall in
; four legs, faster and faster, into the pool below the falls
Function LauraLeap()
	Actor l = A(AL_LAURA)
	ObjectReference top = SummitAnchor()
	leapState = 2
	SetStage(45)
	LauraPkg(0)
	l.SetDontMove(False)
	l.AddSpell(F(0x000849) as Spell, False)
	Utility.Wait(0.1)
	Debug.SendAnimationEvent(l, "staggerStart")
	(F(0x000C58) as Sound).Play(l)   ; the eagle (quest three's)
	Float x0 = l.GetPositionX()
	Float y0 = l.GetPositionY()
	Float z0 = l.GetPositionZ()
	Leg(l, x0, y0, z0, 0.0, 160.0, 60.0, 450.0)
	Leg(l, x0, y0, z0, 8.3, 467.8, -637.0, 1100.0)
	Leg(l, x0, y0, z0, 18.2, 833.4, -2340.6, 1600.0)
	Leg(l, x0, y0, z0, 26.0, 1122.0, -3812.0, 2000.0)
	LauraLanded()
EndFunction

Function Leg(Actor l, Float x0, Float y0, Float z0, Float dx, Float dy, Float dz, Float speed)
	Float tx = x0 + dx
	Float ty = y0 + dy
	Float tz = z0 + dz
	Float ex = tx - l.GetPositionX()
	Float ey = ty - l.GetPositionY()
	Float ez = tz - l.GetPositionZ()
	Float d = Math.Sqrt(ex * ex + ey * ey + ez * ez)
	l.TranslateTo(tx, ty, tz, 0.0, 0.0, 0.0, speed, 0.0)
	Utility.Wait(d / speed)
EndFunction

Function LauraLanded()
	If leapState == 3
		Return   ; (11-21 QA: a load mid-fall lands her in OnLoaded, then the saved leap thread comes back here)
	EndIf
	Actor l = A(AL_LAURA)
	l.StopTranslation()
	l.SetDontMove(False)   ; (11-21 QA: the early fall never went through LauraLeap)
	LauraPkg(0)
	ObjectReference pool = Mk(0x000874)
	Place(pool, CampAnchor(), -2090.0, -789.0, -64.0, 0.0)
	(V(0x10D5D1) as Sound).Play(pool)
	ObjectReference fx = pool.PlaceAtMe(V(0x0FD0D1))
	l.RemoveSpell(F(0x000849) as Spell)
	l.Disable()
	l.MoveTo(pool)
	leapState = 3
	If !GetStageDone(45)
		SetStage(45)
	EndIf
	SetStage(50)
	Objective(40, 50)
	Debug.Trace("HBQ4: Laura took the leap")
	Utility.Wait(4.0)
	If fx
		fx.Disable()
		fx.Delete()
	EndIf
EndFunction

; Ezio by the board: "Are you ready?" once the player comes near
Function BoardTick(Actor player, Float t)
	Actor ezio = A(AL_EZIO)
	EzioToSpot(player, ezio, SummitAnchor())
	If GetStageDone(55)
		LeapTick(player, t)   ; 11-21 QA: the player who does not wait for the end of it - the mark on the board, the leap counted
		If GetStageDone(70)
			Return
		EndIf
	EndIf
	If !readySaid && ezio.Is3DLoaded() && player.GetDistance(ezio) < 600.0 && !Busy()
		readySaid = True
		ezio.Say(F(0x000A37) as Topic)
	EndIf
	If GetStageDone(55) && chain == 2
		If ChainTick(ccTop, ccSpk, ccDur, player, t)
			chain = 0
			Place(Mk(0x000873), SummitAnchor(), -9.0, 275.7, 29.7, 0.0)
			Place(Mk(0x000874), CampAnchor(), -2090.0, -789.0, -64.0, 0.0)
			SetStage(60)
			Objective(50, 60)
			Debug.Trace("HBQ4: the ceremony is over - the leap")
		EndIf
	EndIf
EndFunction

Function MusicStart()
	If musicOn
		Return
	EndIf
	musicOn = True
	musicT = Now()
	(F(0x00085B) as MusicType).Add()
	Debug.Trace("HBQ4: Ezio's Family")
EndFunction

Function MusicStop(String why)
	musicOff = True
	(F(0x00085B) as MusicType).Remove()
	Debug.Trace("HBQ4: the music off - " + why)
EndFunction

Function Ceremony()
	If GetStageDone(55)
		Return
	EndIf
	SetStage(55)
	chain = 2
	chPos = 0
	chNext = Now() + 1.5   ; (11-23: was 0.8 - the dialogue has just closed)
	RegisterForSingleUpdate(0.5)
EndFunction

; ------------------------------------------------------------------ the player's leap
Function LeapTick(Actor player, Float t)
	ObjectReference top = SummitAnchor()
	Float pz = player.GetPositionZ()
	If Math.Abs(pz - lastZ) < 5.0
		stillN += 1
	Else
		stillN = 0
	EndIf
	lastZ = pz
	ObjectReference tip = R(AL_TIP)
	Spell sp = F(0x000849) as Spell
	Bool inWater = PO3_SKSEFunctions.IsActorInWater(player)
	Bool up = Dist(player, tip) < 900.0 && player.GetPositionZ() > top.GetPositionZ() - 150.0
	If up
		highT = t
		If stillN >= 2
			eagleDone = False
		EndIf
		If !jumpReg
			jumpReg = True
			RegisterForAnimationEvent(player, "JumpUp")
		EndIf
		; the mark on the board itself (its tip within 350, up on it): the fall that follows is the swan dive (OAR). 11-21 QA:
		; not anywhere up there - any hop on the summit would have been a swan dive
		Bool board = Dist(player, tip) < 350.0 && player.GetPositionZ() > top.GetPositionZ() - 40.0
		If board && !player.HasSpell(sp)
			player.AddSpell(sp, False)
		ElseIf !board && player.HasSpell(sp) && stillN >= 2
			player.RemoveSpell(sp)   ; off the board and standing (no height change for two ticks: not a jump's apex)
		EndIf
	ElseIf t - highT < 8.0 && !inWater
		If !eagleDone && player.GetPositionZ() < top.GetPositionZ() - 250.0
			eagleDone = True
			(F(0x000C58) as Sound).Play(player)
		EndIf
	ElseIf player.HasSpell(sp)
		player.RemoveSpell(sp)
	EndIf
	ObjectReference pool = Mk(0x000874)
	If inWater && t - highT < 20.0 && Dist2D(player, pool) < 2500.0 && player.GetPositionZ() < top.GetPositionZ() - 2000.0
		LeapDone()
	EndIf
EndFunction

Event OnAnimationEvent(ObjectReference akSource, String asEventName)
	Actor player = Game.GetPlayer()
	If akSource != player || asEventName != "JumpUp" || eagleDone || !GetStageDone(55) || GetStageDone(70)
		Return
	EndIf
	If player.HasSpell(F(0x000849) as Spell)   ; on the board (its mark): this jump is the leap
		eagleDone = True
		(F(0x000C58) as Sound).Play(player)
		Debug.Trace("HBQ4: the leap - the eagle")
	EndIf
EndEvent

Function LeapDone()
	If GetStageDone(70)
		Return
	EndIf
	If musicOn && !musicOff
		MusicStop("the player has landed")
	EndIf
	Actor player = Game.GetPlayer()
	player.RemoveSpell(F(0x000849) as Spell)
	If !GetStageDone(60)   ; leapt before the ceremony's end: the rest of it dropped
		chain = 0
		SetStage(60)
		Objective(50, 0)
		Debug.Trace("HBQ4: the player leapt during the ceremony")
	EndIf
	SetStage(70)
	Objective(60, 70)
	G(0x000847).SetValueInt(1)   ; HiddenBlade.dll: the leap of faith from now on wherever there is deep water below
	Actor ezio = A(AL_EZIO)
	Pkg(0, ezio, AL_EZIO_STILL, AL_EZIO_STILL)
	ezio.SetDontMove(False)
	ezio.Disable()   ; home
	; the camp table: everything taken, but an apple
	Mk(0x000834).Disable()   ; the cube (quest one)
	Mk(0x000C9A).Disable()   ; the shackles (quest three)
	Mk(0x000C9C).Disable()   ; the necklace (quest three)
	ObjectReference apple = R(AL_APPLE)
	Place(apple, CampAnchor(), -334.0, -669.0, 63.0 + 6.0, 30.0)
	Debug.Trace("HBQ4: the leap taken - Ezio gone, the apple on the table")
	If heldN > 0
		LetGo(player, "the leap taken")   ; 11-22
	EndIf
EndFunction

; the player at the camp (4000) or by the board: they wait where they are, so a fast travel or a console move up leaves them at
; the camp; a horse brought along by a fast travel is put down at once (HBQ4_PlayerAlias.OnPlayerFastTravelEnd -> Travelled);
; let go once the player is 6000 from both (an unloaded one put behind the player then: it would not find the way)
; up there they crowd the player, and people get pushed off. From the answer (stage 40) to the leap (70), the player within 2500
; of the board's tip: every follower of the player's (vanilla, SFF's extra ones, most frameworks) waits where it stands -
; WaitingForPlayer 1, the follow packages' own condition (what SFF_WaitActor does, without its 72 h dismissal timer); and anyone
; of the player's (a follower, a teammate, the last ridden horse - not while ridden) within 1200 of the tip all the same: put down
; at the camp by the pool (the player lands there) - at once out of the player's view, after 3 s in it. Back to following once
; the leap is done (LeapDone: a far one, out of view, put at the camp), or once the player has gone off (6000 from the tip).
; Summons (commanded actors) and HiddenBlade.dll's recruits on a call are not ours to move. One pass a second.
Function KeepAway(Actor player, Float t)
	If t - keepT < 1.0 || Busy()
		Return
	EndIf
	keepT = t
	ObjectReference top = SummitAnchor()
	Float dp = TipDist(player, top)
	Float dc = Dist(player, CampAnchor())
	If dp > 6000.0 && dc > 6000.0
		If heldN > 0
			LetGo(player, "the player went off")
		EndIf
		innerT = 0.0
		Return
	EndIf
	If dp > 2500.0 && dc > 4000.0
		innerT = 0.0
		Return
	EndIf
	Faction cur = V(0x05C84E) as Faction
	Faction temp = HBF(0x000A57) as Faction
	Actor horse = Game.GetPlayersLastRiddenHorse()
	Bool riding = player.IsOnMount()
	Actor ezio = A(AL_EZIO)
	Actor l = A(AL_LAURA)
	Actor[] all = PO3_SKSEFunctions.GetActorsByProcessingLevel(0)
	Int newly = 0
	Bool near = False
	Int i = 0
	While i < all.Length
		Actor a = all[i]
		If a && a != player && a != ezio && a != l && !a.IsDead() && !a.IsDisabled()
			Bool isHorse = a == horse
			Bool fol = !isHorse && !a.IsCommandedActor() && (a.IsInFaction(cur) || a.IsPlayerTeammate())
			If fol && ((temp && a.GetFactionRank(temp) > 0) || HiddenBladeBH.IsSummoned(a))
				fol = False
			EndIf
			If fol && a.GetActorValue("WaitingForPlayer") == 0.0 && Hold(a)
				newly += 1
			EndIf
			If (fol || (isHorse && !riding)) && TipDist(a, top) < 1200.0
				near = True
				If innerT <= 0.0
					innerT = t
				EndIf
				If forceAway || !player.HasLOS(a) || t - innerT > 3.0
					Away(a, i)
				EndIf
			EndIf
		EndIf
		i += 1
	EndWhile
	If !near
		innerT = 0.0
	EndIf
	If newly > 0
		(F(0x000850) as Message).Show()
		Debug.Trace("HBQ4: " + newly + " follower(s) told to wait below (" + heldN + " held)")
	EndIf
EndFunction

; HBQ4_PlayerAlias.OnPlayerFastTravelEnd: the pass now, anyone of the player's by the board moved at once
Function Travelled()
	If !GetStageDone(40) || GetStageDone(70) || GetStageDone(190)
		Return
	EndIf
	keepT = -100.0
	forceAway = True
	KeepAway(Game.GetPlayer(), Now())
	forceAway = False
EndFunction

; the distance to the board's tip (its spot off the summit's marker: the tip marker is placed only once the player comes up)
Float Function TipDist(ObjectReference r, ObjectReference top)
	If !r || !top || r.IsInInterior() || r.GetWorldSpace() != top.GetWorldSpace()
		Return 999999.0
	EndIf
	Float dx = r.GetPositionX() - (top.GetPositionX() + (-9.0))
	Float dy = r.GetPositionY() - (top.GetPositionY() + (275.7))
	Float dz = r.GetPositionZ() - (top.GetPositionZ() + (29.7))
	Return Math.Sqrt(dx * dx + dy * dy + dz * dz)
EndFunction

; told to wait, remembered (to be let go). False: no room to remember it - not told (else it would wait there for good)
Bool Function Hold(Actor a)
	If !held
		held = new Actor[16]
	EndIf
	If held.Find(a) < 0
		If heldN >= held.Length
			Return False
		EndIf
		held[heldN] = a
		heldN += 1
	EndIf
	a.SetActorValue("WaitingForPlayer", 1.0)
	a.EvaluatePackage()
	Return True
EndFunction

; down at the camp, by the pool (spread a little; onto the navmesh: landscape mods)
Function Away(Actor a, Int k)
	a.MoveTo(CampAnchor(), 150.0 + 90.0 * (k % 5), -350.0 - 90.0 * ((k / 5) % 3), 150.0)
	PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
	a.EvaluatePackage()
	Debug.Trace("HBQ4: " + a + " too near the board - put down at the camp")
EndFunction

Function LetGo(Actor player, String why)
	Faction cur = V(0x05C84E) as Faction
	Bool leapDoneNow = GetStageDone(70)   ; (not 'leapt': Papyrus names ignore case - leapT)
	Int n = 0
	Int i = 0
	While i < heldN
		Actor a = held[i]
		held[i] = None
		If a && !a.IsDead()
			a.SetActorValue("WaitingForPlayer", 0.0)
			Bool still = a.IsInFaction(cur) || a.IsPlayerTeammate()
			; the leap taken: still up there, far and out of view - put at the camp (the walk down from the summit is long)
			If leapDoneNow && still && player.GetDistance(a) > 3000.0 && Unseen(player, a)
				Away(a, i)
			ElseIf !leapDoneNow && still && !a.Is3DLoaded()
				; (11-23) the player went off (a fast travel, say) and it waited at the camp: behind the player, as a follower
				; through a door
				Float ang = player.GetAngleZ()
				a.MoveTo(player, -150.0 * Math.Sin(ang), -150.0 * Math.Cos(ang), 0.0)
				PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
			EndIf
			a.EvaluatePackage()
			n += 1
		EndIf
		i += 1
	EndWhile
	heldN = 0
	Debug.Trace("HBQ4: " + n + " follower(s) back to following - " + why)
EndFunction

; ------------------------------------------------------------------ the apple: Laura stayed
; HBQ4_AppleAlias.OnContainerChanged (the player took it)
Function GotApple()
	If !GetStageDone(70) || GetStageDone(80)
		Return
	EndIf
	SetStage(80)
	Objective(70, 80)
	Actor player = Game.GetPlayer()
	Actor l = A(AL_LAURA)
	Float a = player.GetAngleZ()
	l.Enable()
	l.SetDontMove(False)   ; (11-21 QA: an older save of the early fall still had it on)
	l.MoveTo(player, -160.0 * Math.Sin(a), -160.0 * Math.Cos(a), 20.0)
	PO3_SKSEFunctions.MoveToNearestNavmeshLocation(l)
	l.SetAngle(0.0, 0.0, a)
	LauraPkg(AL_LAURA_STILL)
	heyDue = True
	heyT = Now()
	Debug.Trace("HBQ4: the apple taken - Laura behind the player")
	RegisterForSingleUpdate(0.5)
EndFunction

Function AppleTick(Actor player, Float t)
	Actor l = A(AL_LAURA)
	If heyDue && (l.Is3DLoaded() || t - heyT > 5.0)
		heyDue = False
		If l.Is3DLoaded()
			l.SetLookAt(player)
			l.Say(F(0x000A3B) as Topic)
		EndIf
	EndIf
	If GetStageDone(80) && !GetStageDone(85) && Unseen(player, l) && Dist(player, CampAnchor()) > 4000.0
		; wandered off before talking: she waits at the camp
		l.ClearLookAt()
		LauraPkg(AL_LAURA_CAMP)
	EndIf
EndFunction

; "Did they take everything?" - the necklace, the note, the Brotherhood open, Laura a member (level 3) who can follow
Function Gift()
	If GetStageDone(85)
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Actor l = A(AL_LAURA)
	SetStage(85)
	l.ClearLookAt()   ; (11-21 QA: set with her "Ciao!" - else she stares at the player for the rest of the session)
	player.AddItem(F(0x00084C), 1)
	player.AddItem(F(0x00084E), 1)
	GlobalVariable open = HBF(0x000A53) as GlobalVariable   ; HB_BhOpen: the DLL opens the Brotherhood (the roster power, members)
	If open
		open.SetValue(1.0)
	EndIf
	Faction member = HBF(0x000A04) as Faction                     ; the members' faction: rank = Brotherhood level
	HiddenBladeBH.AddMember(l, 3)                                 ; the roster takes her in on its next pass (Migrate)
	If member
		l.AddToFaction(member)
		l.SetFactionRank(member, 3)
	EndIf
	l.AddToFaction(V(0x05C84D) as Faction)
	Debug.Trace("HBQ4: the Brotherhood open (HB_BhOpen " + open + "), Laura a member")
EndFunction

Function Finish()
	If GetStageDone(200)
		Return
	EndIf
	Actor player = Game.GetPlayer()
	If !GetStageDone(85)
		Gift()
	EndIf
	player.AddItem(F(0x00084F), 1)
	Objective(80, 0)
	SetStage(200)
	LauraRank()
	If musicOn && !musicOff   ; 11-23: never left on the music stack past the quest
		MusicStop("the quest is done")
	EndIf
	LauraPkg(AL_LAURA_CAMP)
	after = True
	RegisterFollowUp()   ; 11-21 her follow-up kills
	Debug.Trace("HBQ4: done")
	RegisterForSingleUpdate(5.0)
EndFunction

; ------------------------------------------------------------------ 11-21 Laura the follower: her menu (HBQ4_L_f* topics, q4.follower)
; the vanilla DialogueFollower functions - Simple Follower Framework's script under the same names when it is installed
; (it finds the follower by the dialogue's target, so these run while the dialogue is still open: begin fragments)
Function FollowerAct(String name, Actor l)
	DialogueFollowerScript df = V(0x0750BA) as DialogueFollowerScript
	If !l || !df
		Debug.Trace("HBQ4: follower act " + name + " - no Laura / no DialogueFollower")
		Return
	EndIf
	If name == "FRecruit"
		RA(AL_LAURA_HOME).Clear()
		RA(AL_LAURA_CAMP).Clear()
		; vanilla: one follower (PlayerFollowerCount 1 = taken, SetFollower would push the other one out of the alias);
		; SFF: its own count and limit inside SetFollower
		GlobalVariable cnt = V(0x0BCC98) as GlobalVariable
		If SFF() || !cnt || cnt.GetValue() < 1.0
			df.SetFollower(l)
		EndIf
		Later("Joined")        ; not taken on (no room): "...wait - you have plenty of company already"
	ElseIf name == "FWait"
		If SFF()
			df.SFF_WaitActor(l)    ; SFF: her, by name - its FollowerWait() finds the follower by the dialogue's target, gone
		Else                       ; once the player skips the goodbye line (then: the primary follower - another one)
			df.FollowerWait()      ; vanilla: one follower, the alias - her
		EndIf
	ElseIf name == "FFollow"
		If SFF()
			df.SFF_FollowActor(l)
		Else
			df.FollowerFollow()
		EndIf
	ElseIf name == "FDismiss"
		If SFF()
			df.SFF_DismissActor(l, 0, 0)   ; (her own line said: no vanilla one)
		Else
			df.DismissFollower(0, 0)
		EndIf
	Else
		Later(name)            ; FTrade / FFavor: once the dialogue has closed (vanilla: the line ends the dialogue first)
	EndIf
	Debug.Trace("HBQ4: follower act " + name + " (SFF " + SFF() + ")")
EndFunction

Bool Function SFF()
	Return Game.GetModByName("Simple Follower Framework.esp") != 255
EndFunction

Function Later(String name)
	pendAct = name
	pendT = Now()
	RegisterForSingleUpdate(0.3)
EndFunction

Function DoPending()
	If Busy()
		If Now() - pendT > 30.0
			Debug.Trace("HBQ4: " + pendAct + " dropped - a menu open for 30 s")
			pendAct = ""
		EndIf
		Return
	EndIf
	Actor l = A(AL_LAURA)
	String what = pendAct
	pendAct = ""
	If !l || l.IsDead()
		Return
	EndIf
	If what == "FTrade"
		l.OpenInventory()
	ElseIf what == "FFavor"
		l.SetDoingFavor()
	ElseIf what == "Joined"
		If !l.IsPlayerTeammate() && !l.IsInFaction(V(0x05C84E) as Faction)
			Debug.Trace("HBQ4: Laura not taken on (no room for another follower)")
			SayOne(l, 0x000A87)
		Else                       ; (an AfterTick between the alias clear and SetFollower may have put the camp back)
			RA(AL_LAURA_HOME).Clear()
			RA(AL_LAURA_CAMP).Clear()
			l.EvaluatePackage()
		EndIf
	EndIf
EndFunction

; assassination (not a riposte, not the chained kill after one) - another enemy near the one killed: Laura, following, runs in
; and kills it (HiddenBlade.dll's quest call from where she stands: stuck or too slow, the DLL puts her behind it), then
; "Requiescat in pace". The DLL's HB_PlayerKill: strArg "assassinate" / "riposte" / "chain", sender = the one killed
Function RegisterFollowUp()
	RegisterForModEvent("HB_PlayerKill", "OnPlayerKill")
	RegisterForModEvent("HB_RecruitKill", "OnRecruitKill")
EndFunction

; the DLL's recruit (here: Laura on her quest call) stabs its victim
Event OnRecruitKill(String eventName, String strArg, Float numArg, Form sender)
	If assistOn && sender && sender == A(AL_LAURA)
		assistStabbed = True
	EndIf
EndEvent

Event OnPlayerKill(String eventName, String strArg, Float numArg, Form sender)
	If strArg != "assassinate" || !GetStageDone(200) || IsStopped()
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Actor l = A(AL_LAURA)
	String why = AssistWhyNot(l, player)
	If why != ""
		Debug.Trace("HBQ4: Laura does not follow up the kill - " + why)
		Return
	EndIf
	Actor victim = sender as Actor
	ObjectReference c = victim
	If !c
		c = player
	EndIf
	Actor t = AssistTarget(c, victim, l, player)
	If !t
		Debug.Trace("HBQ4: no other enemy within 1500.0 of the kill - Laura stays")
		Return
	EndIf
	Float d = l.GetDistance(t)
	Bool ok = HiddenBladeBH.QuestSummonEx(t, l, False, l, True)
	Debug.Trace("HBQ4: Laura follows up the kill on " + t + " (" + t.GetDistance(c) + " from it, " + d + " from her): DLL " + ok)
	If ok
		assistOn = True
		assistTgt = t
		assistT = Now()
		assistDeadT = 0.0
		assistStabbed = False
		RegisterForSingleUpdate(0.3)
	EndIf
EndEvent

String Function AssistWhyNot(Actor l, Actor player)
	If assistOn
		Return "already on one"
	EndIf
	If !l || !l.IsEnabled() || l.IsDead() || !l.Is3DLoaded()
		Return "not here"
	EndIf
	If !(l.IsInFaction(V(0x05C84E) as Faction) || l.IsPlayerTeammate())
		Return "not following"
	EndIf
	If l.GetActorValue("WaitingForPlayer") > 0.0
		Return "told to wait"
	EndIf
	Faction temp = HBF(0x000A57) as Faction
	If HiddenBladeBH.IsSummoned(l) || (temp && l.GetFactionRank(temp) > 0)
		Return "on the Brotherhood's business"
	EndIf
	If l.IsInKillMove() || l.IsBleedingOut() || l.IsOnMount() || l.GetSitState() != 0 || l.IsSwimming()
		Return "busy (a kill / down / mounted / sitting / swimming)"
	EndIf
	If l.GetCurrentScene()   ; (11-21 QA: HiddenBladeBH.InScene is "loaded, near the player" - always true for her)
		Return "in a scene"
	EndIf
	If player.GetDistance(l) > 3000.0
		Return "too far from the player"
	EndIf
	Return ""
EndFunction

; the nearest enemy of the player to the kill, within range: a person (11-21 QA: on a creature with no killmove the DLL
; teleports her beside it to fight), the same floor (300), and seen by the player or her - or close (600): not one upstairs
; or behind a wall, where the DLL would put her when her run gets stuck
Actor Function AssistTarget(ObjectReference c, Actor victim, Actor l, Actor player)
	Actor[] all = PO3_SKSEFunctions.GetActorsByProcessingLevel(0)
	Keyword npc = V(0x013794) as Keyword
	Actor best = None
	Float bestD = 999999.0
	Float cz = c.GetPositionZ()
	Int i = 0
	While i < all.Length
		Actor a = all[i]
		If a && a != victim && a != player && a != l
			Float d = a.GetDistance(c)
			If d < 1500.0 && d < bestD && Math.Abs(a.GetPositionZ() - cz) < 300.0 && npc && a.HasKeyword(npc)
				If !a.IsDead() && !a.IsDisabled() && a.Is3DLoaded() && !a.IsPlayerTeammate() && !a.IsCommandedActor() && a.IsHostileToActor(player) && !a.IsInKillMove() && !a.IsEssential() && !a.IsBleedingOut() && !HiddenBladeBH.IsSummoned(a)
					If d < 600.0 || player.HasLOS(a) || l.HasLOS(a)
						best = a
						bestD = d
					EndIf
				EndIf
			EndIf
		EndIf
		i += 1
	EndWhile
	Return best
EndFunction

Function AssistTick()
	Actor l = A(AL_LAURA)
	Actor t = assistTgt
	Float now = Now()
	If !l || l.IsDead()
		AssistEnd("Laura gone")
	ElseIf !t || t.IsDead()
		If assistDeadT <= 0.0
			assistDeadT = now
		EndIf
		If (l.IsInKillMove() && now - assistDeadT < 6.0) || now - assistDeadT < 0.8
			Return   ; the kill still playing
		EndIf
		If assistStabbed && t && l.Is3DLoaded() && l.GetDistance(t) < 600.0 && !Busy()
			SayOne(l, 0x000A89)
			AssistEnd("done - requiescat in pace")
		ElseIf assistStabbed
			AssistEnd("her kill - no line (away / a menu)")
		Else
			AssistEnd("the target died, not by her")
		EndIf
	ElseIf now - assistT > 25.0
		AssistEnd("gave up after 25 s")
	EndIf
EndFunction

; a save made during her run, loaded: the DLL drops its recruits on a load without handing them back - what it put on her that
Function AssistLoadCleanup()
	Actor l = A(AL_LAURA)
	If !l
		Return
	EndIf
	l.ClearKeepOffsetFromActor()
	l.SetAlpha(1.0)
	l.EvaluatePackage()
	Debug.Trace("HBQ4: loaded mid follow-up kill - Laura cleaned up")
EndFunction

Function AssistEnd(String why)
	assistOn = False
	assistTgt = None
	Debug.Trace("HBQ4: Laura's follow-up kill - " + why)
	Actor l = A(AL_LAURA)
	If l && !l.IsDead()
		l.EvaluatePackage()
	EndIf
EndFunction

; ------------------------------------------------------------------ after the end. True = keep polling
Bool Function AfterTick()
	Actor player = Game.GetPlayer()
	Actor ezio = A(AL_EZIO)
	Actor l = A(AL_LAURA)
	ObjectReference camp = CampAnchor()
	If GetStageDone(190)
		; a no: a day on, out of sight, both gone and the table cleared
		If Days() < declineDay + 1.0 || Dist(player, camp) < 3000.0
			Return True
		EndIf
		ezio.Disable()
		l.Disable()
		Mk(0x000834).Disable()
		Mk(0x000C9A).Disable()
		Mk(0x000C9C).Disable()
		Debug.Trace("HBQ4: they have left (the player said no)")
		Return False
	EndIf
	If ezio.IsEnabled()
		ezio.Disable()
	EndIf
	; Laura: following the player - hands off; called / on a contract (the Brotherhood's own business) - hands off; else she
	; goes back to the camp (out of sight) and stays there
	Bool following = l.IsInFaction(V(0x05C84E) as Faction) || l.IsPlayerTeammate()
	Faction temp = HBF(0x000A57) as Faction
	Bool busy = (temp && l.GetFactionRank(temp) > 0) || HiddenBladeBH.IsSummoned(l) || !l.IsEnabled() || l.IsDead()
	; her there; the roster's bits are 1-32, the DLL reads 1-16): hands off, and nothing of ours holds her
	Faction stf = HBF(0x000A55) as Faction
	Bool elsewhere = stf && l.IsInFaction(stf) && Math.LogicalAnd(l.GetFactionRank(stf), 64) != 0
	String why
	If following || elsewhere
		why = "following"
		If elsewhere
			why = "lives elsewhere"
		EndIf
		RA(AL_LAURA_HOME).Clear()
		RA(AL_LAURA_CAMP).Clear()
	ElseIf busy
		why = "the Brotherhood's business"
	ElseIf Dist2D(l, camp) < 1500.0 && l.GetWorldSpace() == camp.GetWorldSpace()
		why = "at the camp"
		If !RA(AL_LAURA_CAMP).GetReference()
			LauraPkg(AL_LAURA_CAMP)
		EndIf
	ElseIf Unseen(player, l) && Dist(player, camp) > 3000.0
		why = "put back at the camp"
		l.MoveTo(camp, 200.0, -150.0, 150.0)
		LauraPkg(AL_LAURA_CAMP)
	Else
		why = "walking back to the camp"
		If !RA(AL_LAURA_HOME).GetReference()
			LauraPkg(AL_LAURA_HOME)
		EndIf
	EndIf
	If why != lauraWhy
		lauraWhy = why
		Debug.Trace("HBQ4: Laura - " + why)
	EndIf
	Return True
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
	If !who || Busy() || player.GetDistance(who) > 2500.0 || !who.Is3DLoaded()
		chNext = t + 1.0
		Return False
	EndIf
	who.Say(F(tops[chPos]) as Topic)
	chNext = t + durs[chPos]
	chPos += 1
	Return False
EndFunction

; ------------------------------------------------------------------ generated tables
Function LoadArrays()
	dcTop = new Int[3]
	dcTop[0] = 0x000A3D
	dcTop[1] = 0x000A3F
	dcTop[2] = 0x000A41
	dcSpk = new Int[3]
	dcSpk[0] = 1
	dcSpk[1] = 0
	dcSpk[2] = 0
	dcDur = new Float[3]
	dcDur[0] = 3.9
	dcDur[1] = 3.8
	dcDur[2] = 4.6
	ccTop = new Int[7]
	ccTop[0] = 0x000A43
	ccTop[1] = 0x000A45
	ccTop[2] = 0x000A47
	ccTop[3] = 0x000A49
	ccTop[4] = 0x000A4B
	ccTop[5] = 0x000A4D
	ccTop[6] = 0x000A93
	ccSpk = new Int[7]
	ccSpk[0] = 0
	ccSpk[1] = 0
	ccSpk[2] = 0
	ccSpk[3] = 0
	ccSpk[4] = 0
	ccSpk[5] = 0
	ccSpk[6] = 0
	ccDur = new Float[7]
	ccDur[0] = 4.7
	ccDur[1] = 5.3
	ccDur[2] = 5.0
	ccDur[3] = 3.0
	ccDur[4] = 5.5
	ccDur[5] = 4.8
	ccDur[6] = 6.4
EndFunction
