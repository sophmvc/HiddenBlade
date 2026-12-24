Scriptname HBRQ_ControlScript extends Quest
{HiddenBlade_Recruit.esp: Laura's twelve recruit quests. The one place that registers HiddenBlade.dll's events (once, and again after a
load) and hands them to the quest under way; Laura's "hand it to me" starts the next quest. Generated from src_tpl by build_recruit.py.}

String Property PLUGIN = "HiddenBlade_Recruit.esp" AutoReadOnly

GlobalVariable Function G(Int id)
	Return Game.GetFormFromFile(id, PLUGIN) as GlobalVariable
EndFunction

HBRQ_RecruitQuest Function QuestNo(Int n)
	If n < 1 || n > 12
		Return None
	EndIf
	Return Game.GetFormFromFile(0x840 + (n - 1) * 64, PLUGIN) as HBRQ_RecruitQuest
EndFunction

HBRQ_RecruitQuest Function Cur()
	Return QuestNo(G(0x000802).GetValueInt())
EndFunction

Event OnInit()
	payMig = True   ; 12-16 QA: a new game has nothing to migrate
	RegisterForSingleUpdateGameTime(1.0)
	Hook()
	Debug.Trace("HBRQ: control ready")
EndEvent

; 12-06 Laura kidnapped before R12 (HBRQ_Kidnap: 0 -, 1 she said "give me two days", 2 taken, 3 Solveig told, 4 R12 under way,
; 5 Laura back). Ezio's Laura is only disabled meanwhile (HBQ_EzioQuest4Script's AfterTick leaves a disabled Laura alone) - the
; Ezio plugin is not touched; R12 has a captive Laura of its own (template Ezio 0xC68).
Float soonDay = 0.0
Bool solMoved = False   ; Solveig was brought to the camp: back to her roster home once the player is away
Bool solRobe = False    ; 12-08 l: she wears the Brotherhood's lent robe / hood / bracer (HiddenBlade.esp 0xA5C-0xA5E) - off once home
Form[] solWorn          ; what they pushed off, put back then

Actor Function Laura()
	Return Game.GetFormFromFile(0xC98, "HiddenBlade_Ezio.esp") as Actor
EndFunction

Actor Function Solveig()
	Return Game.GetFormFromFile(0x0008D8, PLUGIN) as Actor
EndFunction

ReferenceAlias Function AlReporter()
	Return GetAlias(1) as ReferenceAlias
EndFunction

ReferenceAlias Function AlNote()
	Return GetAlias(2) as ReferenceAlias
EndFunction

Bool Function LauraFree(Actor l)
	; at the camp: not following, not called by the Brotherhood, not on a contract, alive and enabled
	If !l || l.IsDead() || !l.IsEnabled() || l.IsPlayerTeammate()
		Return False
	EndIf
	Faction fol = Game.GetFormFromFile(0x05C84E, "Skyrim.esm") as Faction   ; CurrentFollowerFaction
	If fol && l.IsInFaction(fol) && l.GetFactionRank(fol) >= 0
		Return False
	EndIf
	If LivesElsewhere(l)
		Return False   ; 12-19: she lives somewhere else now - the camp is not hers (no visitors either)
	EndIf
	Faction temp = Game.GetFormFromFile(0xA57, "HiddenBlade.esp") as Faction   ; HB_BhTempFaction (read only)
	If temp && l.GetFactionRank(temp) > 0
		Return False
	EndIf
	Return !HiddenBladeBH.IsSummoned(l)
EndFunction

; Solveig can tell the player: a member, here (not away on a contract, not following / called), alive
Bool Function SolveigHere(Actor s)
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	If !s || !ros || s.IsDead() || s.IsDisabled() || ros.IndexOf(s) < 0 || s.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(s)
		Return False
	EndIf
	Return !ros.HasBit(s, ros.ST_AWAY)
EndFunction

; until the twelfth is done"): the kidnapping needs her at the camp and the player far away - as a follower she was never taken
; and R12 never began. From her "give me two days" (act Soon) until she is taken: dismissed, and dismissed again (with a
; notice) whenever she is taken on. After R12 (she is disabled while taken, back at 5) nothing.
Bool Function LauraFollowing(Actor l)
	If !l
		Return False
	EndIf
	Faction fol = Game.GetFormFromFile(0x05C84E, "Skyrim.esm") as Faction   ; CurrentFollowerFaction
	Return l.IsPlayerTeammate() || (fol && l.IsInFaction(fol) && l.GetFactionRank(fol) >= 0)
EndFunction

Function LauraStay(Bool abNotice)
	Actor l = Laura()
	If !LauraFollowing(l) || l.IsDead()
		Return
	EndIf
	DialogueFollowerScript df = Game.GetFormFromFile(0x0750BA, "Skyrim.esm") as DialogueFollowerScript   ; DialogueFollower
	If df
		If Game.GetModByName("Simple Follower Framework.esp") != 255
			df.SFF_DismissActor(l, 0, 0)   ; as the Ezio plugin's "FDismiss" does
		ElseIf df.pFollowerAlias && df.pFollowerAlias.GetActorRef() == l
			df.DismissFollower(0, 0)
		EndIf
	EndIf
	If LauraFollowing(l)   ; another follower framework: by hand
		l.SetPlayerTeammate(False)
		Faction fol = Game.GetFormFromFile(0x05C84E, "Skyrim.esm") as Faction
		If fol
			l.SetFactionRank(fol, -1)
		EndIf
		l.EvaluatePackage()
	EndIf
	If abNotice
		Message m = Game.GetFormFromFile(0x00082C, PLUGIN) as Message
		If G(0x000801).GetValueInt() == 11
			m = Game.GetFormFromFile(0x00082D, PLUGIN) as Message   ; 12-08 j: R11 on - she went ahead to the house
		EndIf
		If m
			m.Show()
		EndIf
	EndIf
	Debug.Trace("HBRQ: Laura dismissed (R11 / R12 on, HBRQ_Next " + G(0x000801).GetValueInt() + ")")
EndFunction

; done; R11 needs her there, so after the tenth she is not sent on contracts until the twelfth is done"):
;   R10 done .. R12 done (HBRQ_Next 11 or 12): the Brotherhood roster holds her - its own "resting" bit (HBBH_Roster.ST_RESTING, its
;     RestUntil kept 3 game days ahead): no contracts (Ready), not whistled for (the DLL's MemberCallable). The roster is not
;     changed: its public arrays and SetBit only. Away on a contract when R10 is done: the contract ends now (its JobBack now,
;     CheckTimers - the roster's own FinishJob, the result rolled as usual) and she is home.
;   R11 taken .. R12 done: not a follower - dismissed, and again (with a notice) whenever she is taken on.
; One check every 5 s while either holds (Tick); started by Accept, Done, Soon and a load.
Bool heldRest = False

Bool Function HoldWindow()
	Int n = G(0x000801).GetValueInt()
	Return n == 11 || n == 12
EndFunction

Bool Function StayWindow()
	Int n = G(0x000801).GetValueInt()
	Return (n == 11 && G(0x000802).GetValueInt() == 11) || n == 12
EndFunction

HBBH_Roster Function Ros()
	Return Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
EndFunction

Function LauraHold()
	Actor l = Laura()
	HBBH_Roster ros = Ros()
	If !l || !ros || !ros.Members || !ros.RestUntil || !ros.JobId || !ros.JobBack || !ros.ContractOf
		Return
	EndIf
	Int i = ros.IndexOf(l)
	If i < 0 || i >= ros.RestUntil.Length || i >= ros.ContractOf.Length
		Return
	EndIf
	Float tNow = Utility.GetCurrentGameTime()
	If ros.HasBit(l, ros.ST_AWAY)
		Int c = ros.ContractOf[i]
		If c > 0 && c <= ros.JobId.Length && ros.JobId[c - 1] > 0 && ros.JobBack[c - 1] > tNow
			ros.JobBack[c - 1] = tNow
			Debug.Trace("HBRQ: Laura away on contract job " + (c - 1) + " - R11 needs her: the job ends now")
			ros.CheckTimers()
		EndIf
	EndIf
	If !ros.HasBit(l, ros.ST_RESTING) || ros.RestUntil[i] < tNow + 2.5
		ros.RestUntil[i] = tNow + 3.0
		ros.SetBit(l, ros.ST_RESTING, True)
		If !heldRest
			Debug.Trace("HBRQ: Laura held by the roster (resting) until R12 is done")
		EndIf
		heldRest = True
	EndIf
EndFunction

Function LauraRelease()
	heldRest = False
	Actor l = Laura()
	HBBH_Roster ros = Ros()
	If !l || !ros || !ros.Members || !ros.RestUntil
		Return
	EndIf
	Int i = ros.IndexOf(l)
	If i >= 0 && i < ros.RestUntil.Length && ros.HasBit(l, ros.ST_RESTING)
		ros.RestUntil[i] = 0.0
		ros.SetBit(l, ros.ST_RESTING, False)
	EndIf
	Debug.Trace("HBRQ: R12 done - the roster has Laura back")
EndFunction

Function Tick()
	Bool again = False
	If pendGold > 0   ; 12-16: the recruit's coin, not answered - taken after a while
		Float nowR = Utility.GetCurrentRealTime()
		If pendAt > nowR
			pendAt = nowR
		EndIf
		If nowR - pendAt >= 14.0 && !UI.IsMenuOpen("Dialogue Menu")
			PayTake()
		Else
			again = True
		EndIf
	EndIf
	If CampWatch()
		again = True
	EndIf
	If HoldWindow()
		LauraHold()
		again = True
	ElseIf heldRest
		LauraRelease()
	EndIf
	If StayWindow()
		LauraStay(True)
		again = True
	EndIf
	If again
		RegisterForSingleUpdate(5.0)
	EndIf
EndFunction

Event OnUpdate()
	Tick()
EndEvent

Event OnUpdateGameTime()
	CampTick()   ; 12-16
	RegisterForSingleUpdateGameTime(1.0)
	Int k = G(0x00081E).GetValueInt()
	If k == 1
		If LauraFollowing(Laura())   ; 12-08 i: a save from before - she asked for two days while following
			Tick()
		EndIf
		If !TryKidnap()
			RegisterForSingleUpdateGameTime(1.0)
		EndIf
	ElseIf k == 2 || k == 3
		; Solveig died (or was called away for good) before the player came: the note lies by the fire instead
		If solMoved && k == 2
			Actor s = Solveig()
			If !s || s.IsDead() || s.IsDisabled()
				AlReporter().Clear()
				solMoved = False
				solRobe = False
				DropNote()
			EndIf
		EndIf
		If solMoved
			RegisterForSingleUpdateGameTime(1.0)
		EndIf
		KidnapFallback(k)   ; 12-19 QA M2
	ElseIf solMoved || solRobe
		SolveigHome()
	EndIf
EndEvent

Function DropNote()
	Actor l = Laura()
	If !l || AlNote().GetReference()
		Return
	EndIf
	ObjectReference nt = l.PlaceAtMe(Game.GetFormFromFile(0x000819, PLUGIN), 1, True, False)
	ObjectReference nb = l.PlaceAtMe(Game.GetFormFromFile(0x000820, PLUGIN), 1, True, False)
	If nt
		nt.MoveTo(l, 0.0, 0.0, 30.0)   ; 12-19 QA M2: a little above the ground (not into it when the physics wakes)
		AlNote().ForceRefTo(nt)
	EndIf
	If nb
		nb.MoveTo(l, 25.0, 15.0, 30.0)
	EndIf
EndFunction

; 12-19 QA M2: R12 never hangs on the note alone (it rolls off, sinks into a landscape mod, is overlooked) or on a Solveig who died.
; Once a game hour while Laura is taken (HBRQ_Kidnap 2 / 3) and no quest is under way:
;   - Solveig waits at the camp, alive (the Reporter), to tell it (2), or she told it and is alive (3): hers, nothing here;
;   - 3 and Solveig dead (she told it, "I'll get ready first", and died since; P_go_top needs her): the player knows - R12 starts
;     now (retried every hour while the start fails);
;   - 2 otherwise (the note path): the player has stayed at the camp (1500 of where Laura stood) for two game hours (every hourly
;     check meanwhile; away once and the count starts again) - he finds the note himself (both papers into his pack), R12 starts;
;     the note already in his pack (taken, but that start failed): R12 starts now.
Float kidNearT = 0.0

Bool Function NearCamp(Actor pc, Actor l)
	If !pc || !l
		Return False
	EndIf
	Cell lc = l.GetParentCell()
	If lc && lc.IsInterior()
		Return pc.GetParentCell() == lc && pc.GetDistance(l) < 1500.0
	EndIf
	WorldSpace w = l.GetWorldSpace()
	Return w && pc.GetWorldSpace() == w && pc.GetDistance(l) < 1500.0
EndFunction

Function KidnapFallback(Int k)
	If (k != 2 && k != 3) || G(0x000802).GetValueInt() != 0 || G(0x000801).GetValueInt() != 12
		Return
	EndIf
	Actor s = Solveig()
	If s && !s.IsDead() && ((solMoved && AlReporter().GetReference() == s) || k == 3)
		Return   ; she is there to tell it, or told it and sets off with the player when asked (P_go_top: wherever she is)
	EndIf
	Actor pc = Game.GetPlayer()
	If k == 2 && pc.GetItemCount(Game.GetFormFromFile(0x000819, PLUGIN)) < 1   ; (in his pack: taken, its start failed - again now)
		If !NearCamp(pc, Laura())
			kidNearT = 0.0
			Return
		EndIf
		Float tNow = Utility.GetCurrentGameTime()
		If kidNearT <= 0.0 || kidNearT > tNow
			kidNearT = tNow
			Return
		EndIf
		If tNow - kidNearT < 2.0 / 24.0
			Return
		EndIf
		pc.AddItem(Game.GetFormFromFile(0x000819, PLUGIN), 1)
		pc.AddItem(Game.GetFormFromFile(0x000820, PLUGIN), 1)
	EndIf
	Debug.Trace("HBRQ: R12 started by the fallback (HBRQ_Kidnap " + k + ", Solveig at the camp " + solMoved + ")")
	If !Accept()
		Debug.Trace("HBRQ: R12 fallback - the start failed, again in an hour")
	EndIf
EndFunction

Bool Function TryKidnap()
	If G(0x00081E).GetValueInt() != 1 || G(0x000801).GetValueInt() != 12 || G(0x000802).GetValueInt() != 0
		Return G(0x00081E).GetValueInt() != 1
	EndIf
	If Utility.GetCurrentGameTime() - soonDay < 1.0
		Return False
	EndIf
	Actor l = Laura()
	Actor pc = Game.GetPlayer()
	If !LauraFree(l) || l.Is3DLoaded() || (pc.GetWorldSpace() == l.GetWorldSpace() && pc.GetDistance(l) < 8000.0)
		Return False
	EndIf
	Actor s = Solveig()
	If SolveigHere(s)
		s.MoveTo(l, 120.0, 80.0, 0.0, True)
		AlReporter().ForceRefTo(s)
		s.EvaluatePackage()
		solMoved = True
		RegisterForSingleUpdateGameTime(1.0)   ; she might die before the player comes (DropNote)
	Else
		DropNote()
	EndIf
	l.Disable()
	G(0x00081E).SetValue(2)
	Debug.Trace("HBRQ: Laura taken; Solveig at the camp " + solMoved)
	Return True
EndFunction

; the note on the ground (no Solveig): read / taken - R12 under way
Function NoteRead()
	If G(0x00081E).GetValueInt() == 2
		; 12-19 QA M2: was "3, then Accept()" - a failed start left 3 and the note dead. Accept sets 4 once R12 is under way; on a
		; failure it stays 2: the note on the ground, or KidnapFallback (the note in the player's pack: next game hour) tries again
		If !Accept()
			Debug.Trace("HBRQ: the note read - R12 did not start, the note still works")
		EndIf
	EndIf
EndFunction

; Laura back at the camp (freed and gone home, R12 over, or failed)
Function LauraBack()
	Int k = G(0x00081E).GetValueInt()
	If k < 2 || k >= 5
		Return
	EndIf
	G(0x00081E).SetValue(5)
	Actor l = Laura()
	If l && l.IsDisabled()
		l.Enable()
	EndIf
	AlNote().Clear()
	Debug.Trace("HBRQ: Laura back at the camp")
EndFunction

; bracer the Brotherhood lends when it calls a member (the same pieces; the DLL lends and takes back its own only while she is called,
; so never while she is: then nothing here). Off again (and her own pieces back on) when she goes home, out of the player's sight.
Armor Function LendPiece(Int i)
	Return Game.GetFormFromFile(0xA5C + i, "HiddenBlade.esp") as Armor   ; 0 robe, 1 hood, 2 bracer
EndFunction

Function SolveigDress(Actor s)
	If !s || s != Solveig() || !solMoved || s.IsDead() || !s.Is3DLoaded() || s.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(s)
		Return
	EndIf
	; 12-19: HiddenBlade.dll dresses her - the robe, or the Brotherhood's uniform when one is set (and takes it back: SolveigUndress)
	If HiddenBladeBH.CampDress(s, True)
		solRobe = True
	EndIf
EndFunction

Function SolveigUndress(Actor s)
	If !solRobe
		Return
	EndIf
	solRobe = False
	If !s
		Return
	EndIf
	HiddenBladeBH.CampUndress(s)   ; 12-19 (what follows: a save from before, dressed by this script)
	Int i = 0
	While i < 3
		Armor p = LendPiece(i)
		If p && s.GetItemCount(p) > 0
			s.UnequipItem(p, False, True)
			s.RemoveItem(p, 1, True)
		EndIf
		i += 1
	EndWhile
	i = 0
	While solWorn && i < solWorn.Length
		If solWorn[i] && s.GetItemCount(solWorn[i]) > 0
			s.EquipItem(solWorn[i], False, True)
		EndIf
		i += 1
	EndWhile
	Debug.Trace("HBRQ: Solveig out of the robe")
EndFunction

Function SolveigHome()
	Actor s = Solveig()
	AlReporter().Clear()
	If !s || s.IsDead()
		solMoved = False
		solRobe = False
		Return
	EndIf
	If s.Is3DLoaded() || s.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(s)
		RegisterForSingleUpdateGameTime(1.0)   ; not while the player can see her (or she follows: then the roster has her)
		If s.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(s)
			solMoved = False   ; (the robe: off once she is back and out of sight)
		EndIf
		Return
	EndIf
	SolveigUndress(s)
	If !solMoved
		Return
	EndIf
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	Int i = -1
	If ros
		i = ros.IndexOf(s)
	EndIf
	If i >= 0 && ros.Homes[i]
		s.MoveTo(ros.Homes[i])
	EndIf
	s.EvaluatePackage()
	solMoved = False
EndFunction

Function Hook()
	RegisterForModEvent("HB_PlayerKill", "OnHBKill")
	RegisterForModEvent("HB_PlayerKillTag", "OnHBKillTag")   ; request R-A (not in every DLL build: then never sent)
	RegisterForModEvent("HB_RunPoint", "OnHBRunPoint")
	RegisterForModEvent("HB_RunDone", "OnHBRunDone")
	RegisterForModEvent("HB_RangedKill", "OnHBRangedKill")   ; request R-F (12-06): not sent by older DLLs
EndFunction

; the player alias: every load
Function Loaded()
	Hook()
	If !payMig   ; 12-16: a save from before the coin could be refused - whoever joined was paid
		payMig = True
		If G(0x000801).GetValueInt() > 1
			SetStage(6)
		EndIf
	EndIf
	Tick()   ; 12-08 j
	RegisterForSingleUpdateGameTime(1.0)   ; 12-16: always (the camp's visitors)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.Loaded()
	EndIf
EndFunction

Event OnHBKill(String eventName, String strArg, Float numArg, Form sender)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.Killed(strArg, numArg as Int, sender as Actor)
	EndIf
EndEvent

Event OnHBKillTag(String eventName, String strArg, Float numArg, Form sender)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.KilledTag(strArg, numArg as Int, sender as Actor)
	EndIf
EndEvent

Event OnHBRangedKill(String eventName, String strArg, Float numArg, Form sender)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.RangedKill(strArg, sender as Actor)
	EndIf
EndEvent

Event OnHBRunPoint(String eventName, String strArg, Float numArg, Form sender)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.RunPoint(numArg as Int, sender as Actor)
	EndIf
EndEvent

Event OnHBRunDone(String eventName, String strArg, Float numArg, Form sender)
	HBRQ_RecruitQuest q = Cur()
	If q && q.IsRunning()
		q.RunDone(sender as Actor)
	EndIf
EndEvent

; dialogue fragments (HBRQ_TIF)
Function Act(String a, ObjectReference akSpeakerRef)
	If a == "Accept"
		Accept()
	ElseIf a == "After"
		G(0x00080C).SetValue(0)   ; Laura told the last recruit's "after"
		If G(0x000801).GetValueInt() == 9
			Game.GetPlayer().AddItem(Game.GetFormFromFile(0x064B3B, "Skyrim.esm"), 1)   ; FoodSalmonCooked
		EndIf
	ElseIf a == "PayTake"
		PayTake()
	ElseIf a == "PayRefuse" && pendGold > 0
		Debug.Trace("HBRQ: the coin refused (" + pendGold + ")")
		pendGold = 0
	ElseIf a == "NoPay"
		SetStage(8)   ; Laura knows no coin was taken (read by the marriage add-on, when there is one)
	ElseIf a == "Provoke"
		ProvokeIn(akSpeakerRef as Actor)   ; 12-09 round 9: the shared talk topics are this quest's
	ElseIf a == "AfterLast"
		G(0x00080C).SetValue(0)   ; after R12: and a sweet roll that is not burnt
		Game.GetPlayer().AddItem(Game.GetFormFromFile(0x064B3D, "Skyrim.esm"), 1)
	ElseIf a == "Soon"
		G(0x00080C).SetValue(0)
		If G(0x00081E).GetValueInt() == 0
			G(0x00081E).SetValue(1)
			soonDay = Utility.GetCurrentGameTime()
			RegisterForSingleUpdateGameTime(1.0)
		EndIf
		LauraStay(False)   ; 12-08 i: she said so (R12_L_stay) - off to the camp
		Tick()             ; 12-08 j
	ElseIf a == "Told"
		G(0x00081E).SetValue(3)
		Actor pc = Game.GetPlayer()
		pc.AddItem(Game.GetFormFromFile(0x000819, PLUGIN), 1)
		pc.AddItem(Game.GetFormFromFile(0x000820, PLUGIN), 1)
	ElseIf a == "Food"
		GiveFood()
	ElseIf a == "TitleKeep"
		G(0x00081F).SetValue(1)
	ElseIf a == "TitleMentor"
		G(0x00081F).SetValue(2)
	EndIf
EndFunction

; 12-08 "Anything to eat?": what Laura has grows with the camp (the dialogue picks the line by HBRQ_Next the same way); again
; once a game day has passed (the condition is GameDaysPassed >= HBRQ_FoodNext) or a recruit has joined (Done sets it to 0)
; 12-09 round 9: a fight picked on the shared talk topics - to the recruit quest the speaker belongs to
Function ProvokeIn(Actor s)
	Int n = 1
	While n <= 12 && s
		HBRQ_RecruitQuest q = Game.GetFormFromFile(0x840 + 0x40 * (n - 1), "HiddenBlade_Recruit.esp") as HBRQ_RecruitQuest
		If q && q.IsRunning() && q.IndexOf(s) > 0
			q.Act("Provoke", s)
			Return
		EndIf
		n += 1
	EndWhile
EndFunction

Function GiveFood()
	Actor pc = Game.GetPlayer()
	Int n = G(0x000801).GetValueInt()
	Form roll = Game.GetFormFromFile(0x064B3D, "Skyrim.esm")    ; FoodSweetroll
	Form mead = Game.GetFormFromFile(0x034C5D, "Skyrim.esm")    ; FoodMead
	Form wine = Game.GetFormFromFile(0x03133B, "Skyrim.esm")    ; FoodWineAlto
	If n >= 13 && GetStageDone(5)
		Int r = Utility.RandomInt(0, 6)
		If r == 0
			pc.AddItem(Game.GetFormFromFile(0x0F431D, "Skyrim.esm"), 1)   ; FoodVenisonStew
		ElseIf r == 1
			pc.AddItem(Game.GetFormFromFile(0x0F431E, "Skyrim.esm"), 1)   ; FoodVegetableSoup
		ElseIf r == 2
			pc.AddItem(Game.GetFormFromFile(0x0F4314, "Skyrim.esm"), 1)   ; FoodBeefStew
		ElseIf r == 3
			pc.AddItem(Game.GetFormFromFile(0x064B3B, "Skyrim.esm"), 1)   ; FoodSalmonCooked
		ElseIf r == 4
			pc.AddItem(Game.GetFormFromFile(0x0E8947, "Skyrim.esm"), 1)   ; FoodChickenCooked
		ElseIf r == 5
			pc.AddItem(Game.GetFormFromFile(0x065C97, "Skyrim.esm"), 2)   ; FoodBread
		Else
			pc.AddItem(roll, 1)
		EndIf
		If Utility.RandomInt(0, 1) == 0
			pc.AddItem(mead, 1)
		Else
			pc.AddItem(wine, 1)
		EndIf
	ElseIf n >= 13
		pc.AddItem(roll, 2)
		pc.AddItem(wine, 1)
		SetStage(5)
	ElseIf n >= 10
		pc.AddItem(Game.GetFormFromFile(0x0F431D, "Skyrim.esm"), 1)   ; FoodVenisonStew
		pc.AddItem(wine, 1)
	ElseIf n >= 6
		pc.AddItem(Game.GetFormFromFile(0x0F431E, "Skyrim.esm"), 1)   ; FoodVegetableSoup
		pc.AddItem(mead, 1)
	Else
		pc.AddItem(Game.GetFormFromFile(0x065C97, "Skyrim.esm"), 2)   ; 12-09 FoodBread: no roll before the end (L_food1)
		pc.AddItem(mead, 1)
	EndIf
	G(0x000827).SetValue(Utility.GetCurrentGameTime() + 1.0)
EndFunction

Bool Function Accept()   ; 12-19 QA M2: True once the quest is under way (NoteRead / KidnapFallback retry otherwise)
	If G(0x000802).GetValueInt() != 0
		Return False
	EndIf
	Int n = G(0x000801).GetValueInt()
	HBRQ_RecruitQuest q = QuestNo(n)
	If !q
		Return False
	EndIf
	If !q.IsRunning()
		If !q.Start()
			Debug.Trace("HBRQ: quest " + n + " did not start")
			Return False
		EndIf
	EndIf
	G(0x000802).SetValue(n)
	If n == 11
		LauraStay(False)   ; 12-08 j: she said so (R11_L_stay) - she goes ahead to the house
		Tick()
	EndIf
	If n == 12 && G(0x00081E).GetValueInt() >= 2 && G(0x00081E).GetValueInt() < 5
		G(0x00081E).SetValue(4)
		If solMoved
			RegisterForSingleUpdateGameTime(1.0)   ; Solveig home once the player has left the camp
		EndIf
	EndIf
	q.Begin()
	Debug.Trace("HBRQ: quest " + n + " under way")
	Return True
EndFunction

; a quest over: the recruit joined (stage 100) or died (190)
Function Done(Int n, Bool abJoined = True)
	If abJoined
		G(0x000827).SetValue(0.0)   ; 12-08: a new face at the camp - Laura has food again
		G(0x00080C).SetValue(1)
	Else
		G(0x00080C).SetValue(0)
	EndIf
	If G(0x000801).GetValueInt() == n
		G(0x000801).SetValue(n + 1)
	EndIf
	If G(0x000802).GetValueInt() == n
		G(0x000802).SetValue(0)
	EndIf
	If n == 12
		LauraBack()   ; joined or failed: the camp's Laura is back either way
		If abJoined && !GetStageDone(6) && !GetStageDone(7)
			SetStage(7)   ; 12-16: all twelve in and nobody's coin taken - Laura will say so
		EndIf
	EndIf
	Tick()   ; 12-08 j: R10 done - the roster holds her; R12 done - let go
EndFunction

Int pendGold = 0
Float pendAt = 0.0
Bool payMig = False

Int pendQ = 0   ; 12-19 QA M1: whose coin (0: a save from before - anybody's)

Function PayPending(Int aiGold, Int aiQ = 0)
	pendGold = aiGold
	pendQ = aiQ
	pendAt = Utility.GetCurrentRealTime()
	RegisterForSingleUpdate(5.0)
EndFunction

; 12-19 QA M1: recruit quest n still owes the player the choice about its coin (PayTake / PayRefuse are its own topics: it must not
; stop before). Over at the latest 14 s after the join (Tick takes it once no dialogue is open)
Bool Function PayWaiting(Int n)
	Return pendGold > 0 && (pendQ == n || pendQ == 0)
EndFunction

Function PayTake()
	If pendGold > 0
		Int g = pendGold
		pendGold = 0
		Game.GetPlayer().AddItem(Game.GetFormFromFile(0xF, "Skyrim.esm"), g)
		SetStage(6)
		Debug.Trace("HBRQ: the coin taken (" + g + ")")
	EndIf
EndFunction

; twelve turn up now and then; nobody while Laura is gone - from the night she is taken until R12 is over)
Actor[] vis
ObjectReference[] visHome   ; where each one's roster home marker stood (the roster moves the marker to him when he is sent out)
Bool[] visSnap
Bool visInit = False
Float visDay = -1.0

Actor Function Recruit(Int n)
	If n == 1
		Return Game.GetFormFromFile(0x000858, PLUGIN) as Actor
	ElseIf n == 2
		Return Game.GetFormFromFile(0x000898, PLUGIN) as Actor
	ElseIf n == 3
		Return Game.GetFormFromFile(0x0008D8, PLUGIN) as Actor
	ElseIf n == 4
		Return Game.GetFormFromFile(0x000918, PLUGIN) as Actor
	ElseIf n == 5
		Return Game.GetFormFromFile(0x000958, PLUGIN) as Actor
	ElseIf n == 6
		Return Game.GetFormFromFile(0x000998, PLUGIN) as Actor
	ElseIf n == 7
		Return Game.GetFormFromFile(0x0009D8, PLUGIN) as Actor
	ElseIf n == 8
		Return Game.GetFormFromFile(0x000A18, PLUGIN) as Actor
	ElseIf n == 9
		Return Game.GetFormFromFile(0x000A58, PLUGIN) as Actor
	ElseIf n == 10
		Return Game.GetFormFromFile(0x000A98, PLUGIN) as Actor
	ElseIf n == 11
		Return Game.GetFormFromFile(0x000AD8, PLUGIN) as Actor
	ElseIf n == 12
		Return Game.GetFormFromFile(0x000B18, PLUGIN) as Actor
	EndIf
	Return None
EndFunction

; 12-19 QA M4: PapyrusUtil SE (ActorUtil's package override holds a visitor at the fire) is not a requirement of the plugin.
; Its SKSE plugin by name (the SE 1.5.97 DLL's query name is "papyrusutil plugin"; "PapyrusUtil" in case another build names itself
; so; -1 when not loaded) - ActorUtil is never called without it, so no error. Without it the camp has no visitors (a safe miss)
Bool Function HasPapyrusUtil()
	Return SKSE.GetPluginVersion("papyrusutil plugin") != -1 || SKSE.GetPluginVersion("PapyrusUtil") != -1
EndFunction

Package Function CampPack()
	Return Game.GetFormFromFile(0x0956B8, "Skyrim.esm") as Package   ; DefaultSandboxCurrentLocation256
EndFunction

Bool Function CampFree(Actor a)
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	If !a || !ros || a.IsDead() || a.IsDisabled() || ros.IndexOf(a) < 0 || a.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(a)
		Return False
	EndIf
	If AlReporter().GetReference() == a
		Return False
	EndIf
	Return !ros.HasBit(a, ros.ST_AWAY) && !ros.HasBit(a, 64)   ; 12-19: 64 = lives elsewhere (see LivesElsewhere)
EndFunction

; moved them and keeps them there: no camp visits, Laura not kept at the camp. The roster's bits 1-32 are its own and the DLL reads
; bits 1-16 only; whoever sets 64 (HBBH_Roster.SetBit) clears it again. Anyone, a member or not (Laura)
Bool Function LivesElsewhere(Actor a)
	Faction st = Game.GetFormFromFile(0xA55, "HiddenBlade.esp") as Faction
	Return a && st && a.IsInFaction(st) && Math.LogicalAnd(a.GetFactionRank(st), 64) != 0
EndFunction

; every 5 s while somebody visits: one who was called (whistle, taken along) is the roster's again
Bool Function CampWatch()
	If !visInit
		Return False
	EndIf
	Bool any = False
	Int i = 0
	While i < 3
		Actor a = vis[i]
		If a
			If a.IsDead() || a.IsDisabled() || a.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(a) || CampAway(a) || AlReporter().GetReference() == a || LivesElsewhere(a)
				CampDrop(i, False)   ; called, sent out, taken along, the one who brings the news: the roster's (or the story's) again
			Else
				any = True
				HiddenBladeBH.CampDress(a, True)
				If !visSnap[i] && a.Is3DLoaded()
					visSnap[i] = True   ; the first time anybody sees him: onto the ground (he was put there in an unloaded cell)
					PO3_SKSEFunctions.MoveToNearestNavmeshLocation(a)
				EndIf
			EndIf
		EndIf
		i += 1
	EndWhile
	Return any
EndFunction

Function CampClear()
	If !visInit
		Return
	EndIf
	Int i = 0
	While i < 3
		Actor a = vis[i]
		If a
			If a.IsDead() || a.IsDisabled() || a.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(a) || CampAway(a) || AlReporter().GetReference() == a || LivesElsewhere(a)
				CampDrop(i, False)
			ElseIf !a.Is3DLoaded()
				CampDrop(i, True)
			EndIf   ; before the player's eyes: he stays, the next hour tries again
		EndIf
		i += 1
	EndWhile
EndFunction

Function CampLaura(Actor l)
	If LivesElsewhere(l) && HiddenBladeBH.CampDressed(l)
		HiddenBladeBH.CampUndress(l)   ; (QA: moved away in the camp's uniform)
	EndIf
	If !l || l.IsDead() || l.IsDisabled() || l.IsPlayerTeammate() || HiddenBladeBH.IsSummoned(l) || LivesElsewhere(l)
		Return
	EndIf
	FormList uni = Game.GetFormFromFile(0xA61, "HiddenBlade.esp") as FormList
	If uni && uni.GetSize() > 0
		HiddenBladeBH.CampDress(l, False)
	ElseIf HiddenBladeBH.CampDressed(l)
		HiddenBladeBH.CampUndress(l)
	EndIf
EndFunction

Bool Function CampAway(Actor a)
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	Return ros && ros.HasBit(a, ros.ST_AWAY)
EndFunction

; the visitor of slot i is no visitor any more; abHome: he goes home himself. His roster home marker goes back where it stood
Function CampDrop(Int i, Bool abHome)
	Actor a = vis[i]
	vis[i] = None
	If !a
		Return
	EndIf
	If HasPapyrusUtil()   ; 12-19 QA M4
		ActorUtil.RemovePackageOverride(a, CampPack())
	EndIf
	HiddenBladeBH.CampUndress(a)   ; 12-19: the camp's robe / uniform off (nothing of one called by LT + Y: the call has it)
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	ObjectReference h = visHome[i]
	visHome[i] = None
	If ros && !LivesElsewhere(a)   ; (QA: one who moved away: her home marker is the other plugin's now, and she stays where it put her)
		Int j = ros.IndexOf(a)
		If j >= 0 && ros.Homes[j]
			If h && ros.Homes[j].GetDistance(h) > 100.0
				ros.Homes[j].MoveTo(h)   ; sent out from the camp: the roster took the camp for his home
			EndIf
			If abHome && !a.IsDead()
				a.MoveTo(ros.Homes[j])
			EndIf
		EndIf
	EndIf
	If h
		h.Disable()
		h.Delete()
	EndIf
	a.EvaluatePackage()
EndFunction

; once a game hour: a new day and the player not at the camp - those of yesterday go home, 0-3 others come
Function CampTick()
	Actor l = Laura()
	If !l
		Return
	EndIf
	CampLaura(l)   ; 12-19
	If !visInit
		vis = new Actor[3]
		visHome = new ObjectReference[3]
		visSnap = new Bool[3]
		visInit = True
	EndIf
	Int k = G(0x00081E).GetValueInt()
	Bool ok = LauraFree(l) && !(k >= 2 && k < 5) && G(0x000801).GetValueInt() >= 2   ; QA: not where a following Laura stands
	If !ok
		CampClear()   ; (only those nobody is looking at)
		Return
	EndIf
	If l.Is3DLoaded()
		Return   ; nobody comes or goes before her eyes
	EndIf
	Float day = Math.Floor(Utility.GetCurrentGameTime() - 0.25)   ; the day turns at six in the morning
	If day == visDay
		Return
	EndIf
	visDay = day
	CampClear()
	If !HasPapyrusUtil()   ; 12-19 QA M4: nothing would hold them at the fire - no visitors (once a day, a line in the log)
		Debug.Trace("HBRQ: the camp - no PapyrusUtil SE, no visitors")
		Return
	EndIf
	HBBH_Roster ros = Game.GetFormFromFile(0xA59, "HiddenBlade.esp") as HBBH_Roster
	If !ros
		Return
	EndIf
	Int left = 0   ; those who could not leave (the player was looking)
	Int s = 0
	While s < 3
		If vis[s]
			left += 1
		EndIf
		s += 1
	EndWhile
	Int r = Utility.RandomInt(0, 99)
	Int want = 3
	If r < 20
		want = 0
	ElseIf r < 55
		want = 1
	ElseIf r < 85
		want = 2
	EndIf
	Actor[] cand = new Actor[12]
	Int cn = 0
	Int n = 1
	While n <= 12
		Actor a = Recruit(n)
		If CampFree(a) && !a.Is3DLoaded() && vis.Find(a) < 0
			cand[cn] = a
			cn += 1
		EndIf
		n += 1
	EndWhile
	Int got = left
	While got < want && cn > 0
		Int j = Utility.RandomInt(0, cn - 1)
		Actor a = cand[j]
		cand[j] = cand[cn - 1]
		cn -= 1
		s = 0
		While s < 3 && vis[s]
			s += 1
		EndWhile
		Int rj = ros.IndexOf(a)
		If s < 3 && rj >= 0 && ros.Homes[rj]
			Float ox = -150.0
			Float oy = 100.0
			If s == 1
				ox = 160.0
				oy = -110.0
			ElseIf s == 2
				ox = -70.0
				oy = -180.0
			EndIf
			visHome[s] = ros.Homes[rj].PlaceAtMe(Game.GetFormFromFile(0x3B, "Skyrim.esm"))   ; XMarker
			visSnap[s] = False
			a.MoveTo(l, ox, oy, 0.0, True)
			ActorUtil.AddPackageOverride(a, CampPack(), 100)
			HiddenBladeBH.CampDress(a, True)
			a.EvaluatePackage()
			vis[s] = a
			got += 1
		EndIf
	EndWhile
	If got > 0
		RegisterForSingleUpdate(5.0)
	EndIf
	Debug.Trace("HBRQ: the camp - " + got + " of " + (cn + got) + " free recruits visit today")
EndFunction
