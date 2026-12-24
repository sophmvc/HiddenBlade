Scriptname HBQ_EzioQuestScript extends Quest
{HiddenBlade_Ezio.esp - Ezio's quest "Voices of the Future". The quest has no stage fragments: every stage is set here.
Template: build_esp.py fills the double-percent placeholders (FormIDs, offsets, the quarrel, the playback). Plan: _Ezio_HiddenBlade.md}

; aliases (QuestBuilder order in build_esp.py)
Int Property AL_PLAYER = 0 AutoReadOnly
Int Property AL_EZIO = 1 AutoReadOnly
Int Property AL_MERCHANT = 2 AutoReadOnly
Int Property AL_GUARD = 3 AutoReadOnly
Int Property AL_EZIOLEAVE = 4 AutoReadOnly
Int Property AL_MLEAVE = 5 AutoReadOnly
Int Property AL_GLEAVE = 6 AutoReadOnly
Int Property AL_CUBE = 7 AutoReadOnly
Int Property AL_SPEAKER = 8 AutoReadOnly
Int Property AL_NOTE = 9 AutoReadOnly
Int Property AL_EZIO_TOTABLE = 10 AutoReadOnly
Int Property AL_EZIO_ATTABLE = 11 AutoReadOnly
Int Property AL_EZIO_HOME = 12 AutoReadOnly

Bool setupDone = False
Float rumorAt = 0.0
Bool forswornDone = False
Bool greeted = False
Int bicker = 0
Float nextBicker = 0.0
Int play = 0
Float nextPlay = 0.0
Int humId = 0
Bool merchantLeaving = False
Bool guardLeaving = False
Float merchantLeaveT = 0.0
Float guardLeaveT = 0.0
Float ezioLeaveT = 0.0
Bool ezioSnapped = False
Bool roadSnapped = False
Bool cleanup = False
Bool ezioBack = False   ; release v1: Ezio back at the camp after walking off
Int placeState = 0     ; the cube: 0 given, 1 Ezio walks to the table, 2 sets it down, 3 on the table
Float placeT = 0.0
Float voiceOffAt = 0.0   ; the cube's voice actor is disabled again at this time
Int q2Ver = 0   ; 11-20: the Q2_VER quest two was last restarted for (Q2Check)
Int q3Ver = 0   ; 11-20: the same for quest three (Q3_VER)
Int q4Ver = 0   ; 11-21: the same for quest four (Q4_VER; the dev build only - Q4_QUEST_ID 0 in the release)

Int[] bkTopic
Int[] bkSpk
Float[] bkWait
Int[] plTopic
Int[] plSpk
Float[] plWait
Int[] plSnd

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

GlobalVariable Function G(Int id)
	Return F(id) as GlobalVariable
EndFunction

Float Function Now()
	Return Utility.GetCurrentRealTime()
EndFunction

Bool Function Busy()
	Return UI.IsMenuOpen("Dialogue Menu") || Utility.IsInMenuMode()
EndFunction

; not during the Helgen opening (MQ101 Unbound running) or while the game has taken the controls
Bool Function PlayerFree(Actor player)
	Quest mq101 = V(0x03372B) as Quest
	If mq101 && mq101.IsRunning() && !mq101.IsCompleted()
		Return False
	EndIf
	Return Game.IsMovementControlsEnabled() && Game.IsFightingControlsEnabled() && !player.IsInCombat() && !Busy()
EndFunction

; the camp: offsets from the persistent chair marker by the Forsworn campfire (Skyrim.esm 02027E)
ObjectReference Function CampAnchor()
	Return V(0x02027E) as ObjectReference
EndFunction

; the crossroads: offsets from the persistent Bard's Leap Summit map marker (Skyrim.esm 01620E)
ObjectReference Function RoadAnchor()
	Return V(0x01620E) as ObjectReference
EndFunction

; ------------------------------------------------------------------ start
Event OnInit()
	RegisterForSingleUpdate(3.0)
EndEvent

; 3.0.1 (players asked): not from the very start - HiddenBladeBH.EzioStart() (the settings menu, General): 0 at once, after
; 1 Bleak Falls Barrow, 2 Dragon Rising (the default), 3 The Way of the Voice. A later step of the main quest done counts as well
; (mods that start it further on). Asked only until the quest is set up: a save where Ezio waits already keeps him.
Bool Function MainQuestReached()
	Int want = HiddenBladeBH.EzioStart()
	Return want <= 0 || QuestDone(0x0242BA, 160) || QuestDone(0x032926, 200) || (want <= 2 && QuestDone(0x02610C, 160)) || (want <= 1 && QuestDone(0x0D0800, 190))
EndFunction

Bool Function QuestDone(Int id, Int doneStage)
	Quest q = V(id) as Quest
	Return q && (q.IsCompleted() || q.GetStageDone(doneStage))
EndFunction

Function Setup()
	setupDone = True
	LoadArrays()
	Actor ezio = A(AL_EZIO)
	ezio.Enable()
	ezio.MoveTo(CampAnchor(), -235.0, -592.0, 99.0)
	rumorAt = Now() + 30.0
EndFunction

; called by HBQ_PlayerAlias.OnPlayerLoadGame: real time starts again at 0 after a load
Function OnLoaded()
	LoadArrays()
	If rumorAt > 0.0
		rumorAt = Now() + 10.0
	EndIf
	nextBicker = 0.0
	nextPlay = Now() + 1.0
	merchantLeaveT = Now()
	guardLeaveT = Now()
	ezioLeaveT = Now()
	placeT = Now()
	(GetAlias(AL_SPEAKER) as ReferenceAlias).ForceRefTo(CubeVoice())   ; an older save: the alias held the activator
	If !IsStopped()
		RegisterForSingleUpdate(1.0)
	EndIf
	Q2Check()
EndFunction

; 11-20: a quest that an update adds to an old save can run without its dialogue (a player found Ezio waiting with
; nothing to say; restarting quest two fixed it). So after an update (Q2_VER / Q3_VER raised) the quest is restarted once -
; only while nothing has happened in it yet (quest two before stage 10, quest three before stage 20). Stage 5 (and quest
; three's 10, Ezio's news heard) and the objective are put back.
Function Q2Check()
	Quest q2 = F(0x000C00) as Quest
	If q2 && q2Ver < 1 && Restart(q2, 10, 0, "two")   ; 11-20 QA: noted only once it runs again - else the next load tries again
		q2Ver = 1
	EndIf
	Quest q3 = F(0x000C40) as Quest   ; 0 = not in this build (the release)
	If q3 && q3Ver < 1 && Restart(q3, 20, 10, "three")
		q3Ver = 1
	EndIf
	Quest q4 = F(0x000844) as Quest   ; 11-21 QA: quest four too - only before its stage 5 (the letter with the courier:
	If q4 && q4Ver < 1 && Restart(q4, 5, 0, "four")   ; a restart then would lose its days and send a second letter)
		q4Ver = 1
	EndIf
EndFunction

; restart q unless stage "begun" is done; stage 5 and "keep" (0 = none) are set again. False: it did not start again (the caller
; tries on the next load)
Bool Function Restart(Quest q, Int begun, Int keep, String name)
	If q.GetStageDone(begun) || q.IsCompleted()
		Return True
	EndIf
	Bool had5 = q.GetStageDone(5)
	Bool hadKeep = keep > 0 && q.GetStageDone(keep)
	Bool shown = had5 && q.IsObjectiveDisplayed(5)
	Debug.Trace("HBQ: update - restarting quest " + name + " (stage 5 " + had5 + ", objective " + shown + ")")
	If q.IsRunning() || q.IsStarting()
		q.Stop()
		Int n = 0
		While (q.IsStopping() || q.IsRunning()) && n < 50
			Utility.Wait(0.1)
			n += 1
		EndWhile
	EndIf
	Int tries = 0   ; 11-20 QA: a quest still stopping does not start - a few tries, a second apart (it was left stopped for good)
	While !q.Start() && tries < 5
		tries += 1
		Utility.Wait(1.0)
	EndWhile
	If !q.IsRunning() && !q.IsStarting()
		Debug.Trace("HBQ: update - quest " + name + " did not start again - tried again on the next load")
		Return False
	EndIf
	If shown
		q.SetObjectiveDisplayed(5)   ; first: with the objective up, the quest does not run its start again (no second message)
	EndIf
	If had5
		q.SetStage(5)   ; without the objective (set from the console): the quest places Ezio and shows it
	EndIf
	If hadKeep
		q.SetStage(keep)
	EndIf
	Return True
EndFunction

; ------------------------------------------------------------------ main loop
Event OnUpdate()
	If IsStopped()
		Return
	EndIf
	If GetStageDone(200) || GetStageDone(250)
		If cleanup && CleanupTick()
			RegisterForSingleUpdate(3.0)
		EndIf
		Return
	EndIf
	If !setupDone
		If !GetStageDone(5) && !GetStageDone(10) && !MainQuestReached()   ; (set further from the console: goes on)
			RegisterForSingleUpdate(15.0)
			Return
		EndIf
		Setup()
	EndIf
	Actor player = Game.GetPlayer()
	Float t = Now()
	Float wait = 2.0
	Actor ezio = A(AL_EZIO)

	If !GetStageDone(5) && !GetStageDone(10) && t >= rumorAt && PlayerFree(player)
		SetStage(5)
		SetObjectiveDisplayed(5)
		(F(0x000820) as Message).Show()
	EndIf

	Float campDist = player.GetDistance(CampAnchor())
	If !forswornDone && campDist < 6000.0
		KillForsworn(player)
	EndIf
	; 11-16: fallen through a landscape mod's raised ground, or reset to the holding cell -> back at the camp, out of sight
	If ezio.IsEnabled() && !ezio.IsInCombat() && Lost(ezio, CampAnchor()) && OutOfSight(player, ezio)
		ezio.MoveTo(CampAnchor(), -235.0, -592.0, 99.0)
		ezioSnapped = False
		Debug.Trace("HBQ: Ezio was lost (fallen / reset) - put back at the camp")
	EndIf
	If !ezioSnapped && ezio.Is3DLoaded() && (campDist > 1500.0 || !player.HasLOS(ezio))
		ezioSnapped = True
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(ezio)
	EndIf
	If !GetStageDone(10) && campDist > 8000.0
		wait = 5.0
	EndIf
	; Ezio talks about Solitude's execution only once the player has been there (its map marker discovered)
	If !GetStageDone(70) && campDist < 8000.0 && G(0x00080B).GetValueInt() == 0
		ObjectReference soli = V(0x04D0F4) as ObjectReference
		If soli && soli.CanFastTravelToMarker()
			G(0x00080B).SetValueInt(1)
		EndIf
	EndIf

	If !GetStageDone(10) && !greeted && ezio.Is3DLoaded() && player.GetDistance(ezio) < 450.0 && !Busy()
		greeted = True
		ezio.Say(F(0x000921) as Topic)
		Debug.Trace("HBQ: Ezio greets")
	EndIf

	If GetStageDone(10) && !GetStageDone(50)
		RoadTick(player, t)
		wait = 1.0
	EndIf
	If GetStageDone(10)
		LeaveTick(player, t)
	EndIf

	If GetStageDone(50) && !GetStageDone(60)
		If PlaceTick(player, ezio, t)
			PlayTick(player, ezio, t, 0, 8)
		EndIf
		wait = 0.5
	EndIf

	If GetStageDone(70) && !GetStageDone(80)
		Bool gone = player.GetDistance(ezio) > 2500.0 || t - ezioLeaveT > 45.0 || !ezio.Is3DLoaded()
		If True
			gone = ezio.GetDistance(CampAnchor()) < 300.0 || t - ezioLeaveT > 40.0 || !ezio.Is3DLoaded()
		EndIf
		If gone
			If !True
				ezio.Disable()
				(GetAlias(AL_EZIOLEAVE) as ReferenceAlias).Clear()
			EndIf   ; release v1: he only walks off - CleanupTick brings him back to the camp out of sight
			SetStage(80)
			play = 8
			nextPlay = t + 3.0
		EndIf
		wait = 1.0
	EndIf
	If GetStageDone(80)
		PlayTick(player, ezio, t, 8, 11)
		wait = 0.5
		If GetStageDone(200)
			RegisterForSingleUpdate(3.0)
			Return
		EndIf
	EndIf
	RegisterForSingleUpdate(wait)
EndEvent

Function KillForsworn(Actor player)
	Int[] ids = new Int[3]
	ids[0] = 0x033D19
	ids[1] = 0x0340D4
	ids[2] = 0x0B0F5A
	Bool near = player.GetDistance(CampAnchor()) < 3000.0
	Int left = 0
	Int i = 0
	While i < 3
		Actor a = V(ids[i]) as Actor
		If a && !a.IsDead() && !a.IsDisabled()
			If a.Is3DLoaded()
				a.Kill()
			Else
				left += 1
			EndIf
		EndIf
		i += 1
	EndWhile
	If left == 0 || near
		forswornDone = True
	EndIf
EndFunction

; ------------------------------------------------------------------ the crossroads
Function RoadTick(Actor player, Float t)
	Actor m = A(AL_MERCHANT)
	Actor g = A(AL_GUARD)
	; 11-16 bug report: the merchant (and the soldier) wandered off, the marker far away in the air -> back to the crossroads
	If !merchantLeaving && !m.IsDead() && m.IsEnabled() && !m.IsInCombat() && G(0x000805).GetValueInt() == 0
		If OffRoad(m, -3967.0, 16198.5, -7313.7) && OutOfSight(player, m)
			m.MoveTo(RoadAnchor(), -3967.0, 16198.5, -7313.7)
			m.SetAngle(0.0, 0.0, 53.1)
			roadSnapped = False
			Debug.Trace("HBQ: the merchant was off the road - put back at the crossroads")
		EndIf
	EndIf
	If !guardLeaving && !g.IsDead() && g.IsEnabled() && !g.IsInCombat() && G(0x000806).GetValueInt() == 0
		If OffRoad(g, -3887.0, 16258.5, -7313.7) && OutOfSight(player, g)
			g.MoveTo(RoadAnchor(), -3887.0, 16258.5, -7313.7)
			g.SetAngle(0.0, 0.0, 233.1)
			roadSnapped = False
			Debug.Trace("HBQ: the soldier was off the road - put back at the crossroads")
		EndIf
	EndIf
	; placed 150 above the vanilla ground (a road / landscape mod may have raised it): they drop onto it, then the navmesh snap
	If !roadSnapped && m.Is3DLoaded() && g.Is3DLoaded() && (player.GetDistance(m) > 1500.0 || !player.HasLOS(m))
		roadSnapped = True
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(m)
		PO3_SKSEFunctions.MoveToNearestNavmeshLocation(g)
		If g.GetDistance(m) > 160.0
			Float a = m.GetAngleZ() + m.GetHeadingAngle(g)
			g.MoveTo(m, 110.0 * Math.Sin(a), 110.0 * Math.Cos(a), 0.0)
			PO3_SKSEFunctions.MoveToNearestNavmeshLocation(g)
			Debug.Trace("HBQ: the soldier put back by the merchant (" + g.GetDistance(m) + " apart)")
		EndIf
		m.SetAngle(0.0, 0.0, m.GetAngleZ() + m.GetHeadingAngle(g))
		g.SetAngle(0.0, 0.0, g.GetAngleZ() + g.GetHeadingAngle(m))
	EndIf
	If !GetStageDone(20)
		If player.GetDistance(m) < 1100.0
			SetStage(20)
			bicker = 0
			nextBicker = t
		EndIf
		Return
	EndIf
	If G(0x000806).GetValueInt() != 0 || g.IsDead() || m.IsDead() || g.IsInCombat()
		Return
	EndIf
	If t < nextBicker || player.GetDistance(m) > 1200.0 || Busy() || m.IsInDialogueWithPlayer() || g.IsInDialogueWithPlayer()
		Return
	EndIf
	If bicker >= bkTopic.Length
		bicker = 0
		nextBicker = t + 15.0
		If G(0x000814).GetValueInt() == 0
			G(0x000814).SetValueInt(1)   ; heard once: now they can be talked to
			Debug.Trace("HBQ: the quarrel played through")
		EndIf
		Return
	EndIf
	Actor who = m
	If bkSpk[bicker] == 0
		who = g
	EndIf
	who.Say(F(bkTopic[bicker]) as Topic)
	Debug.Trace("HBQ: quarrel line " + bicker + " by " + who + " at " + player.GetDistance(who))
	nextBicker = t + bkWait[bicker]
	bicker += 1
EndFunction

; more than 1500 from his place at the crossroads (offsets from RoadAnchor, world axes), fallen through the ground, or
; reset to his editor location (the holding cell: no worldspace - 11-16 report: the marker floating near Whiterun)
Bool Function OffRoad(Actor a, Float dx, Float dy, Float dz)
	ObjectReference r = RoadAnchor()
	If a.GetWorldSpace() != r.GetWorldSpace()
		Return True
	EndIf
	Float x = a.GetPositionX() - (r.GetPositionX() + dx)
	Float y = a.GetPositionY() - (r.GetPositionY() + dy)
	Return x * x + y * y > 2250000.0 || a.GetPositionZ() < r.GetPositionZ() + dz - 700.0
EndFunction

; not in the anchor's worldspace (the engine put him back in the holding cell) or far below it (fell through the ground)
Bool Function Lost(Actor a, ObjectReference anchor)
	Return a.GetWorldSpace() != anchor.GetWorldSpace() || a.GetPositionZ() < anchor.GetPositionZ() - 1500.0
EndFunction

Bool Function OutOfSight(Actor player, Actor a)
	Return !a.Is3DLoaded() || (player.GetDistance(a) > 2500.0 && !player.HasLOS(a))
EndFunction

Function LeaveTick(Actor player, Float t)
	Actor m = A(AL_MERCHANT)
	Actor g = A(AL_GUARD)
	Bool gone = G(0x000806).GetValueInt() != 0
	If !merchantLeaving && gone && G(0x000805).GetValueInt() != 0 && !m.IsDead() && !m.IsInDialogueWithPlayer()
		merchantLeaving = True
		merchantLeaveT = t
		(GetAlias(AL_MLEAVE) as ReferenceAlias).ForceRefTo(m)
		m.EvaluatePackage()
	EndIf
	If merchantLeaving && m.IsEnabled() && !m.IsDead()
		If (player.GetDistance(m) > 2500.0 && !player.HasLOS(m)) || t - merchantLeaveT > 120.0 || !m.Is3DLoaded()
			m.Disable()
			(GetAlias(AL_MLEAVE) as ReferenceAlias).Clear()
		EndIf
	EndIf
	If guardLeaving && g.IsEnabled() && !g.IsDead()
		If (player.GetDistance(g) > 2500.0 && !player.HasLOS(g)) || t - guardLeaveT > 120.0 || !g.Is3DLoaded()
			g.Disable()
			(GetAlias(AL_GLEAVE) as ReferenceAlias).Clear()
		EndIf
	EndIf
EndFunction

; ------------------------------------------------------------------ playback (the cube, Ezio's remarks): steps [from, to)
Function PlayTick(Actor player, Actor ezio, Float t, Int first, Int last)
	If play < first
		play = first
	EndIf
	If t < nextPlay
		Return
	EndIf
	ObjectReference cube = R(AL_CUBE)
	If player.GetDistance(cube) > 2500.0 || Busy()
		StopHum()
		nextPlay = t + 1.0
		Return
	EndIf
	If play >= last
		StopHum()
		If last == 8
			SetStage(60)
			CubeVoice().Disable()
			(GetAlias(AL_EZIO_ATTABLE) as ReferenceAlias).Clear()   ; free to wander again
			ezio.EvaluatePackage()
			SetObjectiveDisplayed(30)
		Else
			Complete()
		EndIf
		Return
	EndIf
	Actor sp = CubeVoice()
	If plSpk[play] != 1 && !VoiceReady(sp)
		nextPlay = t + 0.5   ; 11-15 test 3: enabled just before Say() it often had no 3D yet - the line was lost
		Return               ; 11-16: checked before the step's sound (it played twice when the voice was not ready)
	EndIf
	If humId == 0
		StartHum(cube)
	EndIf
	If plSnd[play] > 0
		(V(plSnd[play]) as Sound).Play(cube)
	EndIf
	Debug.Trace("HBQ: cube step " + play + " (hum " + humId + ")")
	If plSpk[play] == 1
		If ezio.IsEnabled()
			ezio.Say(F(plTopic[play]) as Topic)
		EndIf
	Else
		sp.Say(F(plTopic[play]) as Topic)
	EndIf
	nextPlay = t + plWait[play]
	play += 1
EndFunction

; the cube's voice actor - by FormID: in a save where the quest had already started, the Speaker alias still holds the
; old talking activator (forced aliases are filled when the quest starts)
Actor Function CubeVoice()
	Return F(0x000837) as Actor
EndFunction

; 11-15 test 3: enabled for the whole playback (not per line), on the cube; True once its 3D is there
Bool Function VoiceReady(Actor sp)
	If !sp
		Return False
	EndIf
	If sp.IsDisabled()
		sp.Enable()
		sp.MoveTo(R(AL_CUBE))
		HideVoice(sp)
		Return False
	EndIf
	If !sp.Is3DLoaded()
		Return False
	EndIf
	HideVoice(sp)   ; alpha / scale do not always survive a reload
	If sp.GetDistance(R(AL_CUBE)) > 40.0
		sp.MoveTo(R(AL_CUBE))
	EndIf
	Return True
EndFunction

; the cube's voice: an actor (so the subtitle floats over the cube and fades), but never seen, hit, bumped into or talked to
Function HideVoice(Actor a)
	If !a
		Return
	EndIf
	a.SetAlpha(0.0)
	a.SetScale(0.1)
	a.SetGhost(True)
	a.SetDontMove(True)
	a.BlockActivation(True)   ; no talking to it
EndFunction

Function StartHum(ObjectReference cube)
	StopHum()
	humId = (V(0x0FDC04) as Sound).Play(cube)
	If humId > 0
		Sound.SetInstanceVolume(humId, 0.7)
	EndIf
EndFunction

Function StopHum()
	If humId > 0
		Sound.StopInstance(humId)
		humId = 0
	EndIf
EndFunction

; ------------------------------------------------------------------ dialogue fragments (HBQ_TIF)
Function Act(String name, ObjectReference speaker)
	Actor player = Game.GetPlayer()
	Debug.Trace("HBQ: act " + name + " (stage " + GetStage() + ")")
	If name == "AskedWho"
		G(0x000807).SetValueInt(1)
	ElseIf name == "Accept"
		Accept()
	ElseIf name == "GiveCube"
		GiveCube(player)
	ElseIf name == "Farewell"
		Farewell(player)
	ElseIf name == "MTruth"
		MerchantGive(player)
		If G(0x000806).GetValueInt() == 0
			SetStage(25)
			SetObjectiveDisplayed(15)
		EndIf
	ElseIf name == "MGive"
		MerchantGive(player)
	ElseIf name == "MPersuadeNo"
		G(0x000803).SetValueInt(1)
	ElseIf name == "MIntimidateNo"
		G(0x000804).SetValueInt(1)
	ElseIf name == "MPay"
		player.RemoveItem(V(0x00000F), 100)
		MerchantGive(player)
		Utility.Wait(1.0)
		Actor g = A(AL_GUARD)
		If !g.IsDead() && G(0x000806).GetValueInt() == 0
			g.Say(F(0x000948) as Topic)
			GuardDown()
			GuardLeave(g)
		EndIf
	ElseIf name == "GFight"
		Actor g2 = A(AL_GUARD)
		g2.SetActorValue("Aggression", 1.0)
		g2.StartCombat(player)
	EndIf
EndFunction

Function Accept()
	If GetStageDone(10)
		Return
	EndIf
	Quest cwObj = V(0x029940) as Quest
	Quest cw = V(0x019E53) as Quest
	Int st = 0
	If cwObj && cwObj.GetStageDone(255)
		st = 2
		If (V(0x023A43) as GlobalVariable).GetValueInt() == 1
			st = 1
		EndIf
	ElseIf cw && cw.GetStageDone(255) && !cw.GetStageDone(256)
		st = 3
	EndIf
	G(0x000802).SetValueInt(st)
	LoadArrays()
	Actor m = A(AL_MERCHANT)
	Actor g = A(AL_GUARD)
	m.Enable()
	g.Enable()
	m.MoveTo(RoadAnchor(), -3967.0, 16198.5, -7313.7)
	g.MoveTo(RoadAnchor(), -3887.0, 16258.5, -7313.7)
	m.SetAngle(0.0, 0.0, 53.1)
	g.SetAngle(0.0, 0.0, 233.1)
	If IsObjectiveDisplayed(5)
		SetObjectiveCompleted(5)
	EndIf
	SetStage(10)
	SetObjectiveDisplayed(10)
	RegisterForSingleUpdate(1.0)
EndFunction

Function MerchantGive(Actor player)
	G(0x000805).SetValueInt(1)
	Actor m = A(AL_MERCHANT)
	MiscObject cube = F(0x000818) as MiscObject
	If m.GetItemCount(cube) > 0
		m.RemoveItem(cube, 1, False, player)
	EndIf
EndFunction

; HBQ_PlayerAlias: the cube came into the backpack (given, bought, stolen or taken from a body)
Function GotCube()
	G(0x000805).SetValueInt(1)
	If GetStageDone(40) || GetStageDone(250)
		Return
	EndIf
	SetObjectiveCompleted(10)
	SetStage(40)
	SetObjectiveDisplayed(20)
EndFunction

; the soldier knocked down, dead or paid off
Function GuardDown()
	If G(0x000806).GetValueInt() != 0
		Return
	EndIf
	G(0x000806).SetValueInt(1)
	G(0x000814).SetValueInt(1)
	If GetStageDone(10) && !GetStageDone(30)
		SetStage(30)
	EndIf
	If IsObjectiveDisplayed(15)
		SetObjectiveCompleted(15)
	EndIf
EndFunction

Function GuardLeave(Actor g)
	If guardLeaving
		Return
	EndIf
	guardLeaving = True
	guardLeaveT = Now()
	(GetAlias(AL_GLEAVE) as ReferenceAlias).ForceRefTo(g)
	g.EvaluatePackage()
EndFunction

; HBQ_GuardAlias: health under 25%
Function GuardYield()
	Actor g = A(AL_GUARD)
	g.StopCombat()
	g.StopCombatAlarm()
	g.SetActorValue("Aggression", 0.0)
	g.Say(F(0x000946) as Topic)
	GuardDown()
	GuardLeave(g)
EndFunction

; HBQ_MerchantAlias: he is Protected, so only the player can kill him
Function MerchantDied(Actor killer)
	If killer == Game.GetPlayer() && !GetStageDone(50) && !GetStageDone(250)
		Fail()
	EndIf
EndFunction

Function GiveCube(Actor player)
	MiscObject cube = F(0x000818) as MiscObject
	player.RemoveItem(cube, 1, True)
	SetObjectiveCompleted(20)
	SetStage(50)
	play = 0
	placeState = 0
	placeT = Now()
	Debug.Trace("HBQ: cube given - Ezio takes it to the table")
	RegisterForSingleUpdate(0.5)
EndFunction

; 11-14: Ezio walks to the table with the cube, sets it down, says "Quiet. Listen." - True once the cube is there
Bool Function PlaceTick(Actor player, Actor ezio, Float t)
	If placeState >= 3
		Return True
	EndIf
	ObjectReference c = R(AL_CUBE)
	ObjectReference spot = F(0x000838) as ObjectReference
	If placeState == 0
		spot.Enable()
		spot.MoveTo(CampAnchor(), -307.6, -583.8, -1.0)
		c.MoveTo(CampAnchor(), -334.0, -669.0, 63.0)   ; still disabled: only where it will go
		(GetAlias(AL_EZIO_TOTABLE) as ReferenceAlias).ForceRefTo(ezio)
		ezio.EvaluatePackage()
		placeState = 1
		placeT = t
	ElseIf placeState == 1
		If Busy()
			placeT = t   ; still in the dialogue: the walk starts once it closes
			Return False
		EndIf
		If ezio.GetDistance(spot) < 170.0 || t - placeT > 20.0
			Debug.Trace("HBQ: Ezio at the table, " + ezio.GetDistance(spot) + " from the spot, " + ezio.GetDistance(c) + " from the cube")
			(GetAlias(AL_EZIO_TOTABLE) as ReferenceAlias).Clear()
			(GetAlias(AL_EZIO_ATTABLE) as ReferenceAlias).ForceRefTo(ezio)
			ezio.EvaluatePackage()
			ezio.SetAngle(0.0, 0.0, ezio.GetAngleZ() + ezio.GetHeadingAngle(c))
			ezio.PlayIdle(V(0x08B5D2) as Idle)   ; IdleActivatePickUp: the hand to the table top
			placeState = 2
			placeT = t
		EndIf
	ElseIf placeState == 2
		If t - placeT > 0.9
			ObjectReference barrel = V(0x020285) as ObjectReference   ; the mead barrel on the table (a loaded temporary ref here)
			If barrel && barrel.IsEnabled()
				barrel.Disable()
			EndIf
			c.Enable()
			VoiceReady(CubeVoice())
			ezio.Say(F(0x000992) as Topic)
			placeState = 3
			play = 0
			nextPlay = t + 3.1
			Debug.Trace("HBQ: cube on the table at " + c.GetPositionX() + "," + c.GetPositionY() + "," + c.GetPositionZ() + ", Ezio " + ezio.GetDistance(c) + " from it")
			Return True
		EndIf
	EndIf
	Return False
EndFunction

Function Farewell(Actor player)
	If GetStageDone(70)
		Return
	EndIf
	player.AddItem(F(0x00081C), 1)
	SetObjectiveCompleted(30)
	SetStage(70)
	ezioLeaveT = Now()
	Actor ezio = A(AL_EZIO)
	If True
		(GetAlias(AL_EZIO_HOME) as ReferenceAlias).ForceRefTo(ezio)   ; 11-15 test 3: he stays - back to the campfire
	Else
		(GetAlias(AL_EZIOLEAVE) as ReferenceAlias).ForceRefTo(ezio)
	EndIf
	ezio.EvaluatePackage()
	RegisterForSingleUpdate(1.0)
EndFunction

Function Complete()
	SetStage(200)
	cleanup = True
	CubeVoice().Disable()   ; the cube has said all it had to say
	Actor player = Game.GetPlayer()
	If player.GetItemCount(F(0x00081C)) == 0   ; the drawings, should the farewell have been cut short
		player.AddItem(F(0x00081C), 1)
	EndIf
	Debug.Trace("HBQ: quest done")
	(F(0x000822) as Message).Show()
EndFunction

; after the end: whoever is still at the crossroads walks off and is disabled out of sight. True = keep polling
Bool Function CleanupTick()
	Actor player = Game.GetPlayer()
	Bool more = False
	If True && !ezioBack && GetStageDone(200)
		Quest q2 = F(0x000C00) as Quest   ; 11-16 QA: an old save (no ezioBack yet) - quest two has him now (0 = not in this build)
		If q2 && q2.GetStageDone(5)
			ezioBack = True
		EndIf
	EndIf
	If True && !ezioBack && GetStageDone(200)
		Actor ez = A(AL_EZIO)
		If ez.GetDistance(CampAnchor()) < 1500.0
			(GetAlias(AL_EZIO_HOME) as ReferenceAlias).Clear()
			(GetAlias(AL_EZIOLEAVE) as ReferenceAlias).Clear()
			ez.EvaluatePackage()
			ezioBack = True
			Debug.Trace("HBQ: Ezio stays at the camp")
		ElseIf !ez.Is3DLoaded() || (player.GetDistance(ez) > 4000.0 && !player.HasLOS(ez))
			(GetAlias(AL_EZIO_HOME) as ReferenceAlias).Clear()
			(GetAlias(AL_EZIOLEAVE) as ReferenceAlias).Clear()
			ez.MoveTo(CampAnchor(), -235.0, -592.0, 99.0)
			ez.EvaluatePackage()
			ezioBack = True
			Debug.Trace("HBQ: Ezio back at the camp")
		Else
			more = True
		EndIf
	EndIf
	Actor m = A(AL_MERCHANT)
	If m.IsEnabled() && !m.IsDead()
		If !m.Is3DLoaded() || (player.GetDistance(m) > 2500.0 && !player.HasLOS(m))
			m.Disable()
		Else
			(GetAlias(AL_MLEAVE) as ReferenceAlias).ForceRefTo(m)
			m.EvaluatePackage()
			more = True
		EndIf
	EndIf
	Actor g = A(AL_GUARD)
	If g.IsEnabled() && !g.IsDead()
		If !g.Is3DLoaded() || (player.GetDistance(g) > 2500.0 && !player.HasLOS(g))
			g.Disable()
		Else
			g.StopCombat()
			GuardLeave(g)
			more = True
		EndIf
	EndIf
	Return more
EndFunction

Function Fail()
	FailAllObjectives()
	SetStage(250)
	A(AL_EZIO).Disable()
	(GetAlias(AL_EZIOLEAVE) as ReferenceAlias).Clear()
	(GetAlias(AL_EZIO_HOME) as ReferenceAlias).Clear()
	CubeVoice().Disable()
	ObjectReference note = R(AL_NOTE)
	note.MoveTo(CampAnchor(), -334.0, -669.0, 63.0)
	note.Enable()
	StopHum()
	cleanup = True
	(F(0x000821) as Message).Show()
	RegisterForSingleUpdate(3.0)
EndFunction

; ------------------------------------------------------------------ generated tables
Function LoadArrays()
	Int st = G(0x000802).GetValueInt()
	If st == 1
		bkTopic = new Int[6]
		bkTopic[0] = 0x000960
		bkTopic[1] = 0x000962
		bkTopic[2] = 0x000964
		bkTopic[3] = 0x000966
		bkTopic[4] = 0x000968
		bkTopic[5] = 0x00096A
		bkSpk = new Int[6]
		bkSpk[0] = 0
		bkSpk[1] = 1
		bkSpk[2] = 0
		bkSpk[3] = 1
		bkSpk[4] = 0
		bkSpk[5] = 0
		bkWait = new Float[6]
		bkWait[0] = 9.4
		bkWait[1] = 6.6
		bkWait[2] = 7.8
		bkWait[3] = 5.8
		bkWait[4] = 3.8
		bkWait[5] = 9.8
	ElseIf st == 2
		bkTopic = new Int[6]
		bkTopic[0] = 0x00096C
		bkTopic[1] = 0x00096E
		bkTopic[2] = 0x000970
		bkTopic[3] = 0x000972
		bkTopic[4] = 0x000974
		bkTopic[5] = 0x000976
		bkSpk = new Int[6]
		bkSpk[0] = 0
		bkSpk[1] = 1
		bkSpk[2] = 0
		bkSpk[3] = 1
		bkSpk[4] = 0
		bkSpk[5] = 0
		bkWait = new Float[6]
		bkWait[0] = 10.6
		bkWait[1] = 7.0
		bkWait[2] = 10.8
		bkWait[3] = 5.8
		bkWait[4] = 4.6
		bkWait[5] = 8.6
	ElseIf st == 3
		bkTopic = new Int[12]
		bkTopic[0] = 0x00094A
		bkTopic[1] = 0x00094C
		bkTopic[2] = 0x00094E
		bkTopic[3] = 0x000950
		bkTopic[4] = 0x000952
		bkTopic[5] = 0x000954
		bkTopic[6] = 0x000956
		bkTopic[7] = 0x000958
		bkTopic[8] = 0x00095A
		bkTopic[9] = 0x00095C
		bkTopic[10] = 0x00095E
		bkTopic[11] = 0x000978
		bkSpk = new Int[12]
		bkSpk[0] = 0
		bkSpk[1] = 1
		bkSpk[2] = 0
		bkSpk[3] = 1
		bkSpk[4] = 0
		bkSpk[5] = 1
		bkSpk[6] = 0
		bkSpk[7] = 1
		bkSpk[8] = 0
		bkSpk[9] = 1
		bkSpk[10] = 0
		bkSpk[11] = 0
		bkWait = new Float[12]
		bkWait[0] = 5.8
		bkWait[1] = 7.4
		bkWait[2] = 7.4
		bkWait[3] = 5.4
		bkWait[4] = 9.0
		bkWait[5] = 2.8
		bkWait[6] = 7.4
		bkWait[7] = 7.4
		bkWait[8] = 6.2
		bkWait[9] = 5.4
		bkWait[10] = 4.2
		bkWait[11] = 8.6
	Else
		bkTopic = new Int[11]
		bkTopic[0] = 0x00094A
		bkTopic[1] = 0x00094C
		bkTopic[2] = 0x00094E
		bkTopic[3] = 0x000950
		bkTopic[4] = 0x000952
		bkTopic[5] = 0x000954
		bkTopic[6] = 0x000956
		bkTopic[7] = 0x000958
		bkTopic[8] = 0x00095A
		bkTopic[9] = 0x00095C
		bkTopic[10] = 0x00095E
		bkSpk = new Int[11]
		bkSpk[0] = 0
		bkSpk[1] = 1
		bkSpk[2] = 0
		bkSpk[3] = 1
		bkSpk[4] = 0
		bkSpk[5] = 1
		bkSpk[6] = 0
		bkSpk[7] = 1
		bkSpk[8] = 0
		bkSpk[9] = 1
		bkSpk[10] = 0
		bkWait = new Float[11]
		bkWait[0] = 5.8
		bkWait[1] = 7.4
		bkWait[2] = 7.4
		bkWait[3] = 5.4
		bkWait[4] = 9.0
		bkWait[5] = 2.8
		bkWait[6] = 7.4
		bkWait[7] = 7.4
		bkWait[8] = 6.2
		bkWait[9] = 5.4
		bkWait[10] = 4.2
	EndIf
	plTopic = new Int[11]
	plTopic[0] = 0x00092C
	plTopic[1] = 0x000924
	plTopic[2] = 0x00092E
	plTopic[3] = 0x000926
	plTopic[4] = 0x000930
	plTopic[5] = 0x000928
	plTopic[6] = 0x000932
	plTopic[7] = 0x00092A
	plTopic[8] = 0x000934
	plTopic[9] = 0x000936
	plTopic[10] = 0x000938
	plSpk = new Int[11]
	plSpk[0] = 0
	plSpk[1] = 1
	plSpk[2] = 0
	plSpk[3] = 1
	plSpk[4] = 0
	plSpk[5] = 1
	plSpk[6] = 0
	plSpk[7] = 1
	plSpk[8] = 0
	plSpk[9] = 0
	plSpk[10] = 0
	plSnd = new Int[11]
	plSnd[0] = 0x10A95A
	plSnd[1] = 0x000000
	plSnd[2] = 0x10A95A
	plSnd[3] = 0x000000
	plSnd[4] = 0x10A95A
	plSnd[5] = 0x000000
	plSnd[6] = 0x10A95A
	plSnd[7] = 0x10A95B
	plSnd[8] = 0x10F735
	plSnd[9] = 0x000000
	plSnd[10] = 0x000000
	plWait = new Float[11]
	plWait[0] = 13.3
	plWait[1] = 4.3
	plWait[2] = 8.1
	plWait[3] = 3.5
	plWait[4] = 6.5
	plWait[5] = 3.3
	plWait[6] = 13.2
	plWait[7] = 16.5
	plWait[8] = 6.0
	plWait[9] = 5.2
	plWait[10] = 6.2
EndFunction
