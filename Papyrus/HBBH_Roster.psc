Scriptname HBBH_Roster extends Quest
{11-19 the Brotherhood roster (plan: the roster plan in the HiddenBlade project). The list lives here (arrays keep the members persistent);
what HiddenBlade.dll needs is mirrored on the NPCs: HB_BrotherhoodMemberFaction rank = level 1-10, HB_BhStateFaction rank =
bits (1 excluded, 2 away, 4 robe when called, 8 resting, 16 persuaded, 32 a extra member). Words come from HiddenBladeBH.T (no non-ASCII here).
Opened by the lesser power HB_BhPower (HBBH_PowerEffect).}

Int Property MAXN = 24 AutoReadOnly
Int Property SLOTS = 36 AutoReadOnly
Int Property ST_EXCLUDED = 1 AutoReadOnly
Int Property ST_AWAY = 2 AutoReadOnly
Int Property ST_ROBE = 4 AutoReadOnly
Int Property ST_RESTING = 8 AutoReadOnly
Int Property ST_PERSUADED = 16 AutoReadOnly
Int Property ST_EXTRA = 32 AutoReadOnly

Actor[] Property Members Auto Hidden
ObjectReference[] Property Homes Auto Hidden
Float[] Property Xp Auto Hidden
Float[] Property RestUntil Auto Hidden    ; GameDaysPassed
Float[] Property BackAt Auto Hidden       ; GameDaysPassed (contracts, P4)
Int[] Property ContractOf Auto Hidden     ; P4
Float[] Property JoinDay Auto Hidden
Int[] Property Done Auto Hidden           ; contracts done
Int[] Property KillXpN Auto Hidden        ; kills paid this call (at most 3)
; contracts (P4): the board, the jobs out (a member's ContractOf = job + 1), the rewards waiting to be collected
Int[] Property Board Auto Hidden
Float Property BoardDay Auto Hidden
Int[] Property JobId Auto Hidden
Float[] Property JobBack Auto Hidden
Int[] Property JobSeed Auto Hidden
Float[] Property JobChance Auto Hidden
Int[] Property ClaimId Auto Hidden
Int[] Property ClaimSeed Auto Hidden
Bool[] Property ClaimOk Auto Hidden
Int[] Property ClaimBest Auto Hidden

Faction memberF
Faction stateF
GlobalVariable robeDefault
GlobalVariable daysPassed
GlobalVariable fullG          ; HB_BhRosterFull 0xA60: the recruiting talk is not offered while it is 1
Static xmarker

; PickList (UIExtensions' list menu)
String[] pickEntries
Int pickCount
Int pickGen
Int pickResult
Bool pickWaiting
Bool menuOpen

Bool setupBusy   ; 11-21 QA: Setup is not re-entered (OnUpdate vs the load alias)

String Function T(String k)
	Return HiddenBladeBH.T(k)
EndFunction

; 11-21 QA: a start-game-enabled quest gets its script variables reset while its first OnInit is still running
; (Papyrus.0.log: None arrays in CheckTimers / FinishJob, "contract 0 back with nobody") - the setup runs a moment later
Event OnInit()
	RegisterForSingleUpdate(2.0)
EndEvent

; only the first setup uses a (real-time) single update on this quest
Event OnUpdate()
	Debug.Trace("HBBH: first setup (deferred from OnInit)")
	Setup()
EndEvent

; the first setup (OnUpdate) and every load (HBBH_PlayerAlias)
Function Setup()
	If setupBusy
		Debug.Trace("HBBH: setup already running - skipped")
		Return
	EndIf
	setupBusy = true
	SetupNow()
	setupBusy = false
EndFunction

Function SetupNow()
	If !Members
		Members = new Actor[36]
		Homes = new ObjectReference[36]
		Xp = new Float[36]
		RestUntil = new Float[36]
		BackAt = new Float[36]
		ContractOf = new Int[36]
		JoinDay = new Float[36]
		Done = new Int[36]
		KillXpN = new Int[36]
	EndIf
	EnsureSize()
	If !Board
		Board = new Int[4]
		JobId = new Int[8]
		JobBack = new Float[8]
		JobSeed = new Int[8]
		JobChance = new Float[8]
		ClaimId = new Int[8]
		ClaimSeed = new Int[8]
		ClaimOk = new Bool[8]
		ClaimBest = new Int[8]
	EndIf
	memberF = Game.GetFormFromFile(0xA04, "HiddenBlade.esp") as Faction
	stateF = Game.GetFormFromFile(0xA55, "HiddenBlade.esp") as Faction
	robeDefault = Game.GetFormFromFile(0xA58, "HiddenBlade.esp") as GlobalVariable
	daysPassed = Game.GetForm(0x39) as GlobalVariable
	fullG = Game.GetFormFromFile(0xA60, "HiddenBlade.esp") as GlobalVariable
	xmarker = Game.GetForm(0x3B) as Static
	menuOpen = false
	pickWaiting = false
	RegisterForModEvent("HB_RecruitSpawned", "OnBhSpawned")
	RegisterForModEvent("HB_RecruitKill", "OnBhKill")
	RegisterForModEvent("HB_RecruitLeft", "OnBhLeft")
	Migrate()
	SyncHomes()
	UpdateFull()
	FreeHeldJobs()
	HealAway()
	CheckTimers()
EndFunction

; 12-06: SLOTS long (12 or 24 before). SetupNow (the first setup and every load), CheckTimers, OpenMenu and JoinAt call it first
Function EnsureSize()
	If !Members || Members.Length >= SLOTS
		Return
	EndIf
	Int n = Members.Length
	Actor[] newM = new Actor[36]
	ObjectReference[] newH = new ObjectReference[36]
	Float[] newXp = new Float[36]
	Float[] newRest = new Float[36]
	Float[] newBack = new Float[36]
	Int[] newContract = new Int[36]
	Float[] newJoin = new Float[36]
	Int[] newDone = new Int[36]
	Int[] newKill = new Int[36]
	Int i = 0
	While i < n
		newM[i] = Members[i]
		If Homes && i < Homes.Length
			newH[i] = Homes[i]
		EndIf
		If Xp && i < Xp.Length
			newXp[i] = Xp[i]
		EndIf
		If RestUntil && i < RestUntil.Length
			newRest[i] = RestUntil[i]
		EndIf
		If BackAt && i < BackAt.Length
			newBack[i] = BackAt[i]
		EndIf
		If ContractOf && i < ContractOf.Length
			newContract[i] = ContractOf[i]
		EndIf
		If JoinDay && i < JoinDay.Length
			newJoin[i] = JoinDay[i]
		EndIf
		If Done && i < Done.Length
			newDone[i] = Done[i]
		EndIf
		If KillXpN && i < KillXpN.Length
			newKill[i] = KillXpN[i]
		EndIf
		i += 1
	EndWhile
	Members = newM
	Homes = newH
	Xp = newXp
	RestUntil = newRest
	BackAt = newBack
	ContractOf = newContract
	JoinDay = newJoin
	Done = newDone
	KillXpN = newKill
	Debug.Trace("HBBH: roster arrays grown " + n + " -> " + Members.Length + " (room for " + MAXN + " members + " + (SLOTS - MAXN) + " extra members)")
EndFunction

Function UpdateFull()
	If fullG
		If Count() >= MAXN
			fullG.SetValue(1.0)
		Else
			fullG.SetValue(0.0)
		EndIf
	EndIf
EndFunction

; 11-19 QA: a message box does not stop the script - wait until it is closed before the next list
Function ShowBox(String text)
	Debug.MessageBox(text)
	Utility.WaitMenuMode(0.3)
	Int k = 0
	While UI.IsMenuOpen("MessageBoxMenu") && k < 6000
		Utility.WaitMenuMode(0.1)
		k += 1
	EndWhile
EndFunction

Float Function Now()
	Return Utility.GetCurrentGameTime()
EndFunction

Int Function IndexOf(Actor a)
	If !a
		Return -1
	EndIf
	Return Members.Find(a)
EndFunction

Int Function Count()
	Int n = 0
	Int i = 0
	While i < Members.Length
		If Members[i] && !HasBit(Members[i], ST_EXTRA)
			n += 1
		EndIf
		i += 1
	EndWhile
	Return n
EndFunction

Int Function ExtraCount()
	Int n = 0
	Int i = 0
	While i < Members.Length
		If Members[i] && HasBit(Members[i], ST_EXTRA)
			n += 1
		EndIf
		i += 1
	EndWhile
	Return n
EndFunction

Int Function GetBits(Actor a)
	If !a || !a.IsInFaction(stateF)
		Return 0
	EndIf
	Int r = a.GetFactionRank(stateF)
	If r < 0
		Return 0
	EndIf
	Return r
EndFunction

Function SetBits(Actor a, Int bits)
	If !a.IsInFaction(stateF)
		a.AddToFaction(stateF)
	EndIf
	a.SetFactionRank(stateF, bits)
EndFunction

Bool Function HasBit(Actor a, Int bit)
	Return Math.LogicalAnd(GetBits(a), bit) != 0
EndFunction

Function SetBit(Actor a, Int bit, Bool on)
	Int b = GetBits(a)
	If on
		b = Math.LogicalOr(b, bit)
	ElseIf Math.LogicalAnd(b, bit) != 0
		b -= bit
	EndIf
	SetBits(a, b)
EndFunction

Int Function LevelOf(Actor a)
	If !a || !a.IsInFaction(memberF)
		Return 1
	EndIf
	Int r = a.GetFactionRank(memberF)
	If r < 1
		Return 1
	ElseIf r > 10
		Return 10
	EndIf
	Return r
EndFunction

; ---- join / leave
; level <= 0: by the formula (HiddenBladeBH.InitialLevel); a slot index (the one it has if already in), or -1 (full / none)
Int Function Join(Actor a, Int level = 0, Bool persuaded = false, Bool quiet = false)
	Return JoinAt(a, level, persuaded, quiet, false)
EndFunction

Int Function JoinExtra(Actor a, Int level = 0, Bool quiet = false)
	Return JoinAt(a, level, false, quiet, true)
EndFunction

Int Function JoinAt(Actor a, Int level, Bool persuaded, Bool quiet, Bool extra)
	If !a || a == Game.GetPlayer() || !Members
		Return -1
	EndIf
	EnsureSize()   ; 12-06: a join before this load's SetupNow
	Int i = IndexOf(a)
	If i >= 0
		If extra && !HasBit(a, ST_EXTRA)
			If ExtraCount() >= SLOTS - MAXN
				Debug.Trace("HBBH: " + a + " (slot " + i + ") stays a regular member - " + (SLOTS - MAXN) + " extra members already")
			Else
				SetBit(a, ST_EXTRA, true)
				UpdateFull()
				Debug.Trace("HBBH: " + a + " (slot " + i + ") is a extra member now - not counted against " + MAXN)
			EndIf
		EndIf
		Return i
	EndIf
	Bool full = false
	If extra
		full = ExtraCount() >= SLOTS - MAXN
	Else
		full = Count() >= MAXN
	EndIf
	If !full
		i = Members.Find(None)
	EndIf
	If full || i < 0
		If !quiet
			Debug.Notification(T("full"))
		EndIf
		Debug.Trace("HBBH: " + a + " not joined - full (" + Count() + " members, " + ExtraCount() + " extra members, extra member " + extra + ")")
		Return -1
	EndIf
	If level <= 0
		level = HiddenBladeBH.InitialLevel(a, persuaded)
	EndIf
	Members[i] = a
	Homes[i] = a.PlaceAtMe(xmarker, 1, true)
	Xp[i] = 0.0
	RestUntil[i] = 0.0
	BackAt[i] = 0.0
	ContractOf[i] = 0
	JoinDay[i] = Now()
	Done[i] = 0
	KillXpN[i] = 0
	HiddenBladeBH.AddMember(a, level)
	If !a.IsInFaction(memberF)        ; AddMember goes through the DLL's task queue: the rank right away for the menu too
		a.AddToFaction(memberF)
	EndIf
	a.SetFactionRank(memberF, level)
	Bool wasAway = HasBit(a, ST_AWAY) && a.IsDisabled()   ; 12-06: joined again while away - the bits below drop ST_AWAY
	Int bits = 0
	If robeDefault && robeDefault.GetValue() >= 1.0
		bits = Math.LogicalOr(bits, ST_ROBE)
	EndIf
	If persuaded
		bits = Math.LogicalOr(bits, ST_PERSUADED)
	EndIf
	If extra
		bits = Math.LogicalOr(bits, ST_EXTRA)
	EndIf
	SetBits(a, bits)
	If wasAway
		a.Enable()
	EndIf
	HiddenBladeBH.SetHome(a, Homes[i])
	UpdateFull()
	If !quiet
		Debug.Notification(a.GetDisplayName() + T("joined"))
	EndIf
	Debug.Trace("HBBH: " + a + " joined at slot " + i + ", level " + level + ", persuaded " + persuaded + ", extra member " + extra)
	Return i
EndFunction

Function LeaveAt(Int i)
	Actor a = Members[i]
	If a && HasBit(a, ST_AWAY) && a.IsDisabled()   ; 11-19 QA: never left disabled
		If Homes[i]
			a.MoveTo(Homes[i])
		EndIf
		a.Enable()
	EndIf
	If a
		HiddenBladeBH.RemoveMember(a)
		HiddenBladeBH.SetHome(a, None)
		a.RemoveFromFaction(stateF)   ; every bit, ST_EXTRA too
		Debug.Notification(a.GetDisplayName() + T("left"))
	EndIf
	If Homes[i]
		Homes[i].Delete()
	EndIf
	Members[i] = None
	Homes[i] = None
	Xp[i] = 0.0
	RestUntil[i] = 0.0
	BackAt[i] = 0.0
	ContractOf[i] = 0
	Done[i] = 0
	KillXpN[i] = 0
	UpdateFull()
EndFunction

; members the faction has but the list does not (an older save, a console addfac, another mod's AddMember)
Function Migrate()
	Actor[] fm = HiddenBladeBH.GetMembers()
	Int k = 0
	While k < fm.Length
		Actor a = fm[k]
		If a && IndexOf(a) < 0 && !a.IsDead()
			Int lv = a.GetFactionRank(memberF)
			JoinAt(a, lv, false, true, HasBit(a, ST_EXTRA))
		EndIf
		k += 1
	EndWhile
EndFunction

Function SyncHomes()
	Int i = 0
	While i < Members.Length
		If Members[i]
			If !Homes[i]
				Homes[i] = Members[i].PlaceAtMe(xmarker, 1, true)
			EndIf
			HiddenBladeBH.SetHome(Members[i], Homes[i])
		EndIf
		i += 1
	EndWhile
	HiddenBladeBH.RosterReady()
EndFunction

; ---- experience (plan section 6.2): next level at 50 + 50 x level, up to 10
Function AddXp(Int i, Float amount)
	Actor a = Members[i]
	If !a || amount <= 0.0
		Return
	EndIf
	Int lv = LevelOf(a)
	If lv >= 10
		Return
	EndIf
	Xp[i] = Xp[i] + amount
	While lv < 10 && Xp[i] >= HiddenBladeBH.XpToNext(lv)
		Xp[i] = Xp[i] - HiddenBladeBH.XpToNext(lv)
		lv += 1
		a.SetFactionRank(memberF, lv)
		Debug.Notification(a.GetDisplayName() + StringUtilFormat1(T("levelUp"), lv))
	EndWhile
	If lv >= 10
		Xp[i] = 0.0
	EndIf
EndFunction

; "{}" in a text replaced by a number (the texts carry fmt's braces)
String Function StringUtilFormat1(String s, Int v)
	Int p = StringUtil.Find(s, "{}")
	If p < 0
		Return s
	EndIf
	Return LeftOf(s, p) + v + StringUtil.Substring(s, p + 2)
EndFunction

; ---- the DLL's mod events (sender = the recruit)
Event OnBhSpawned(String eventName, String strArg, Float numArg, Form sender)
	Int i = IndexOf(sender as Actor)
	If i >= 0
		KillXpN[i] = 0
	EndIf
EndEvent

Event OnBhKill(String eventName, String strArg, Float numArg, Form sender)
	Int i = IndexOf(sender as Actor)
	If i >= 0 && KillXpN[i] < 3
		KillXpN[i] = KillXpN[i] + 1
		AddXp(i, 5.0)
	EndIf
EndEvent

; numArg 1 = downed: rests half a day (a quarter at level 10), not called meanwhile
Event OnBhLeft(String eventName, String strArg, Float numArg, Form sender)
	Actor a = sender as Actor
	Int i = IndexOf(a)
	If i < 0 || numArg < 1.0
		Return
	EndIf
	Float d = 0.5
	If LevelOf(a) >= 10
		d = 0.25
	EndIf
	RestUntil[i] = Now() + d
	SetBit(a, ST_RESTING, true)
	CheckTimers()
EndEvent

; resting over; the next check booked (game hours)
Function CheckTimers()
	If !JobId || !JobBack || !Members || !RestUntil   ; 11-21 QA: not set up yet
		Return
	EndIf
	EnsureSize()
	Float tNow = Now()
	Float soonest = 0.0
	Int j = 0   ; 11-19 QA: the jobs first: a failed one puts someone to rest, counted below
	While j < 8
		If JobId[j] > 0
			If tNow >= JobBack[j]
				FinishJob(j)
			ElseIf soonest == 0.0 || JobBack[j] < soonest
				soonest = JobBack[j]
			EndIf
		EndIf
		j += 1
	EndWhile
	Int i = 0
	While i < Members.Length
		Actor a = Members[i]
		If a && HasBit(a, ST_RESTING)
			If tNow >= RestUntil[i]
				SetBit(a, ST_RESTING, false)
				Debug.Notification(a.GetDisplayName() + T("rested"))
			ElseIf soonest == 0.0 || RestUntil[i] < soonest
				soonest = RestUntil[i]
			EndIf
		EndIf
		i += 1
	EndWhile
	If soonest > 0.0
		Float h = (soonest - tNow) * 24.0 + 0.05
		If h < 0.1
			h = 0.1
		EndIf
		RegisterForSingleUpdateGameTime(h)
	EndIf
EndFunction

Event OnUpdateGameTime()
	CheckTimers()
EndEvent

Float Function HoursLeft(Int i)
	Actor a = Members[i]
	Float until = 0.0
	If HasBit(a, ST_AWAY)
		until = BackAt[i]
	ElseIf HasBit(a, ST_RESTING)
		until = RestUntil[i]
	EndIf
	Float h = (until - Now()) * 24.0
	If h < 0.0
		Return 0.0
	EndIf
	Return h
EndFunction

; 12-06: a job slot still held (-id) after a load: the finish was cut off by the save - freed (its members, if any are left away, are
; brought home by HealAway)
Function FreeHeldJobs()
	If !JobId
		Return
	EndIf
	Int j = 0
	While j < JobId.Length
		If JobId[j] < 0
			Debug.Trace("HBBH: job " + j + " (contract " + (-JobId[j]) + ") was being finished when saved - freed")
			JobId[j] = 0
		EndIf
		j += 1
	EndWhile
EndFunction

; 12-06: an away member whose contract is gone (its return was lost) - home and enabled. A slot being finished (-id) is left alone
Function HealAway()
	If !Members || !ContractOf || !JobId
		Return
	EndIf
	Int i = 0
	While i < Members.Length
		Actor a = Members[i]
		If a && HasBit(a, ST_AWAY)
			Int c = ContractOf[i]
			If c <= 0 || c > JobId.Length || JobId[c - 1] == 0
				ContractOf[i] = 0
				BackAt[i] = 0.0
				SetBit(a, ST_AWAY, false)
				If a.IsDisabled()
					If Homes[i]
						a.MoveTo(Homes[i])
					EndIf
					a.Enable()
				EndIf
				Debug.Trace("HBBH: " + a + " (slot " + i + ") was away with no contract (" + c + ") - brought home")
			EndIf
		EndIf
		i += 1
	EndWhile
EndFunction

; 12-06: the details' last line - away on which contract and about how long, resting, called, following, not around, ready
String Function StatusLine(Int i)
	Actor a = Members[i]
	If !a
		Return ""
	EndIf
	Int h = Math.Ceiling(HoursLeft(i))
	If a.IsDead()
		Return T("stDeadLine")
	ElseIf HasBit(a, ST_AWAY)
		String title = T("stNoJob")
		Int c = ContractOf[i]
		If c > 0 && c <= JobId.Length && JobId[c - 1] != 0
			Int id = JobId[c - 1]
			If id < 0
				id = -id
			EndIf
			title = HiddenBladeBH.ContractTitle(id)
		EndIf
		If h < 1
			Return FormatS(T("stAwayDue"), title)
		EndIf
		Return StringUtilFormat1(FormatS(T("stAwayLine"), title), h)
	ElseIf HasBit(a, ST_RESTING)
		If h < 1
			h = 1
		EndIf
		Return StringUtilFormat1(T("stRestLine"), h)
	ElseIf HiddenBladeBH.IsSummoned(a)
		Return T("stCalledLine")
	ElseIf a.IsPlayerTeammate()
		Return T("stFollowLine")
	ElseIf a.IsDisabled()
		Return T("stGoneLine")
	EndIf
	Return T("stIdleLine")
EndFunction

; the first "{}" in a text replaced by a string
String Function FormatS(String s, String v)
	Int p = StringUtil.Find(s, "{}")
	If p < 0
		Return s
	EndIf
	Return LeftOf(s, p) + v + StringUtil.Substring(s, p + 2)
EndFunction

; SKSE Substring treats len 0 as "to the end of the string": the first n chars, "" when n <= 0
String Function LeftOf(String s, Int n)
	If n <= 0
		Return ""
	EndIf
	Return StringUtil.Substring(s, 0, n)
EndFunction

; ---- the menu (the power)
Function OpenMenu()
	If menuOpen
		Return
	EndIf
	If !HiddenBladeBH.IsActive()
		Debug.Notification(T("closed"))
		Return
	EndIf
	menuOpen = true
	EnsureSize()
	Migrate()
	CheckTimers()
	HealAway()   ; 12-06
	Bool going = true
	While going
		String[] items = new String[52]   ; 12-06: 8 rewards + 36 (SLOTS) + 2 (12-05: 40); 12-19 + 2 the uniform
		Int[] slotOf = new Int[52]
		Int n = 0
		Int c = 0
		While c < 8
			If ClaimId[c] > 0
				items[n] = T("claim") + HiddenBladeBH.ContractTitle(ClaimId[c])
				slotOf[n] = 100 + c
				n += 1
			EndIf
			c += 1
		EndWhile
		Int nClaims = n
		Int i = 0
		While i < Members.Length
			If Members[i]
				items[n] = HiddenBladeBH.RosterLine(Members[i], HoursLeft(i))
				slotOf[n] = i
				n += 1
			EndIf
			i += 1
		EndWhile
		Int nMembers = n
		items[n] = T("boardOpen")
		n += 1
		If nMembers == nClaims
			Debug.Notification(T("empty"))
		EndIf
		Bool allRobe = robeDefault && robeDefault.GetValue() >= 1.0
		If allRobe
			items[n] = T("allRobeOff")
		Else
			items[n] = T("allRobeOn")
		EndIf
		n += 1
		Int nRobe = n
		; Laura too); cleared: the robe / own clothes as each is set
		FormList uni = UniformList()
		Bool hasUni = uni && uni.GetSize() > 0
		If uni
			If hasUni
				items[n] = T("uniformAgain")
				n += 1
				items[n] = T("uniformClear")
			Else
				items[n] = T("uniformSet")
			EndIf
			n += 1
		EndIf
		Int r = PickList(items, n)
		If r < 0
			going = false
		ElseIf r < nClaims
			Collect(slotOf[r] - 100)
		ElseIf r < nMembers
			MemberMenu(slotOf[r])
		ElseIf r == nMembers
			BoardMenu()
		ElseIf r < nRobe
			SetAllRobe(!allRobe)
		ElseIf r == nRobe
			SetUniform()
		Else
			ClearUniform()
		EndIf
	EndWhile
	menuOpen = false
EndFunction

FormList Function UniformList()
	Return Game.GetFormFromFile(0xA61, "HiddenBlade.esp") as FormList
EndFunction

; every playable armour the player wears (slots 30-61), once each
Function SetUniform()
	FormList uni = UniformList()
	If !uni
		Return
	EndIf
	Actor pc = Game.GetPlayer()
	uni.Revert()
	Int got = 0
	Int b = 0
	While b < 32
		Armor p = pc.GetWornForm(Math.LeftShift(1, b)) as Armor
		If p && p.IsPlayable() && uni.Find(p) < 0
			uni.AddForm(p)
			got += 1
		EndIf
		b += 1
	EndWhile
	If got > 0
		Debug.Notification(T("uniformDone"))
	Else
		Debug.Notification(T("uniformNone"))
	EndIf
	Debug.Trace("HBBH: the Brotherhood's uniform set - " + got + " piece(s)")
EndFunction

Function ClearUniform()
	FormList uni = UniformList()
	If uni
		uni.Revert()
	EndIf
	Debug.Notification(T("uniformCleared"))
	Debug.Trace("HBBH: the Brotherhood's uniform cleared")
EndFunction

Function SetAllRobe(Bool on)
	If robeDefault
		If on
			robeDefault.SetValue(1.0)
		Else
			robeDefault.SetValue(0.0)
		EndIf
	EndIf
	Int i = 0
	While i < Members.Length
		If Members[i]
			SetBit(Members[i], ST_ROBE, on)
		EndIf
		i += 1
	EndWhile
	If on
		Debug.Notification(T("allRobeDoneOn"))
	Else
		Debug.Notification(T("allRobeDoneOff"))
	EndIf
EndFunction

Function MemberMenu(Int i)
	Bool going = true
	While going && Members[i]
		Actor a = Members[i]
		String[] items = new String[5]
		items[0] = T("detail")
		If HasBit(a, ST_EXCLUDED)
			items[1] = T("include")
		Else
			items[1] = T("exclude")
		EndIf
		If HasBit(a, ST_ROBE)
			items[2] = T("robeOff")
		Else
			items[2] = T("robeOn")
		EndIf
		items[3] = T("leave")
		Int r = PickList(items, 4)
		If r < 0
			going = false
		ElseIf r == 0
			ShowBox(HiddenBladeBH.Describe(a, Xp[i], Now() - JoinDay[i], Done[i]) + "\n" + StatusLine(i))   ; 12-06 + where they are
		ElseIf r == 1
			SetBit(a, ST_EXCLUDED, !HasBit(a, ST_EXCLUDED))
		ElseIf r == 2
			SetBit(a, ST_ROBE, !HasBit(a, ST_ROBE))
		ElseIf r == 3 && HasBit(a, ST_AWAY)
			Debug.Notification(T("awayNoLeave"))
		ElseIf r == 3
			String[] yes = new String[1]
			yes[0] = T("leaveYes")
			If PickList(yes, 1) == 0
				LeaveAt(i)
				going = false
			EndIf
		EndIf
	EndWhile
EndFunction

; ---- contracts (P4 / P5): the board, the party, the job, the reward
Int Function MaxLevel()
	Int best = 1
	Int i = 0
	While i < Members.Length
		If Members[i] && LevelOf(Members[i]) > best
			best = LevelOf(Members[i])
		EndIf
		i += 1
	EndWhile
	Return best
EndFunction

; ids not to offer again: on the board, out on a job
Int[] Function Taken()
	Int[] ex = new Int[12]
	Int k = 0
	While k < 4
		ex[k] = Board[k]
		k += 1
	EndWhile
	k = 0
	While k < 8
		ex[4 + k] = JobId[k]
		If ex[4 + k] < 0   ; 12-06: being finished
			ex[4 + k] = -ex[4 + k]
		EndIf
		k += 1
	EndWhile
	Return ex
EndFunction

; every two days a new board (four contracts; up to 1 + the best level / 2 stars)
Function RefreshBoard(Bool force = false)
	If !force && BoardDay > 0.0 && Now() - BoardDay < 2.0
		Return
	EndIf
	Int k = 0
	While k < 4
		Board[k] = 0
		k += 1
	EndWhile
	Int[] ids = HiddenBladeBH.ContractBoard(4, 1 + MaxLevel() / 2, Taken(), Utility.RandomInt(1, 2000000000))
	k = 0
	While k < ids.Length && k < 4
		Board[k] = ids[k]
		k += 1
	EndWhile
	BoardDay = Now()
EndFunction

Function BoardMenu()
	RefreshBoard()
	Bool going = true
	While going
		String[] items = new String[4]
		Int[] idOf = new Int[4]
		Int n = 0
		Int k = 0
		While k < 4
			If Board[k] > 0
				items[n] = HiddenBladeBH.ContractLine(Board[k])
				idOf[n] = k
				n += 1
			EndIf
			k += 1
		EndWhile
		If n == 0
			Debug.Notification(T("boardNone"))
			Return
		EndIf
		Int r = PickList(items, n)
		If r < 0
			going = false
		ElseIf PartyMenu(idOf[r])
			going = false
		EndIf
	EndWhile
EndFunction

Bool Function Ready(Int i)
	Actor a = Members[i]
	Return a && !a.IsDead() && !a.IsDisabled() && !a.IsPlayerTeammate() && !HasBit(a, ST_AWAY) && !HasBit(a, ST_RESTING) && !HiddenBladeBH.IsSummoned(a)
EndFunction

; pick 1-3 for the board's slot k; true once they are sent
Bool Function PartyMenu(Int k)
	Int id = Board[k]
	Bool[] picked = new Bool[36]   ; 12-06: SLOTS (Members.Length)
	Int nPicked = 0
	Bool any = false
	Int i = 0
	While i < Members.Length
		If Ready(i)
			any = true
		EndIf
		i += 1
	EndWhile
	If !any
		Debug.Notification(T("noReady"))
		Return false
	EndIf
	While true
		Actor[] party = PartyOf(picked)
		String[] items = new String[40]   ; 12-06: go + 36 (SLOTS) (12-05: 32)
		Int[] slotOf = new Int[40]
		items[0] = T("go") + " " + (HiddenBladeBH.ContractChance(id, party) as Int) + "%"
		Int n = 1
		i = 0
		While i < Members.Length
			If Ready(i)
				String mark = ""
				If picked[i]
					mark = T("picked")
				EndIf
				items[n] = mark + HiddenBladeBH.RosterLine(Members[i], 0.0)
				slotOf[n] = i
				n += 1
			EndIf
			i += 1
		EndWhile
		Int r = PickList(items, n)
		If r < 0
			Return false
		ElseIf r == 0
			If nPicked == 0
				Debug.Notification(T("pickHdr"))
			Else
				If JobId.Find(0) < 0   ; 9: eight jobs out already
					Debug.Notification(T("jobsFull"))
					Return false
				EndIf
				Int seed = Utility.RandomInt(1, 2000000000)
				ShowBox(HiddenBladeBH.ContractInfo(id, party, seed))
				String[] yes = new String[1]
				yes[0] = T("goConfirm")
				If PickList(yes, 1) == 0   ; 14: go only once confirmed
					Return Dispatch(k, party, seed)
				EndIf
			EndIf
		Else
			Int m = slotOf[r]
			If picked[m]
				picked[m] = false
				nPicked -= 1
			ElseIf nPicked >= 3
				Debug.Notification(T("maxThree"))
			Else
				picked[m] = true
				nPicked += 1
			EndIf
		EndIf
	EndWhile
	Return false
EndFunction

Actor[] Function PartyOf(Bool[] picked)
	Int n = 0
	Int i = 0
	While i < Members.Length
		If picked[i] && Members[i]
			n += 1
		EndIf
		i += 1
	EndWhile
	Actor[] out = PapyrusUtilActorArray(n)
	n = 0
	i = 0
	While i < Members.Length
		If picked[i] && Members[i]
			out[n] = Members[i]
			n += 1
		EndIf
		i += 1
	EndWhile
	Return out
EndFunction

; an Actor array of this size (Papyrus wants a literal size for new)
Actor[] Function PapyrusUtilActorArray(Int n)
	If n <= 1
		Return new Actor[1]
	ElseIf n == 2
		Return new Actor[2]
	EndIf
	Return new Actor[3]
EndFunction

Bool Function Dispatch(Int k, Actor[] party, Int seed)
	Int id = Board[k]
	Int j = JobId.Find(0)
	If j < 0 || id <= 0
		Return false
	EndIf
	JobId[j] = id
	JobSeed[j] = seed
	JobChance[j] = HiddenBladeBH.ContractChance(id, party)
	JobBack[j] = Now() + HiddenBladeBH.ContractHours(id, seed) / 24.0
	Int p = 0
	While p < party.Length
		Int i = IndexOf(party[p])
		If i >= 0
			ContractOf[i] = j + 1
			BackAt[i] = JobBack[j]
			SetBit(party[p], ST_AWAY, true)
			If Homes[i]   ; 11-19 QA: it comes back where it set out from
				Homes[i].MoveTo(party[p])
			EndIf
			party[p].Disable(true)
		EndIf
		p += 1
	EndWhile
	; the board: that one taken, another in its place
	Board[k] = 0
	Int[] more = HiddenBladeBH.ContractBoard(1, 1 + MaxLevel() / 2, Taken(), seed + 7)
	If more.Length > 0
		Board[k] = more[0]
	EndIf
	Debug.Notification(T("sent"))
	Debug.Trace("HBBH: contract " + id + " - job " + j + ", " + party.Length + " sent, chance " + JobChance[j] + ", back at " + JobBack[j])
	CheckTimers()
	Return true
EndFunction

; back: the roll, home, experience (one alone gets the most: 100 / 55 / 40 %), a failure hurts one of them, the reward to collect
Function FinishJob(Int j)
	If !JobId || !JobChance || !JobSeed || !Members || !ContractOf || !ClaimId   ; 11-21 QA: not set up yet
		Return
	EndIf
	Int id = JobId[j]
	If id <= 0   ; 11-21 QA: an empty job slot - nothing to bring back
		Return
	EndIf
	JobId[j] = -id   ; 12-06: held while this runs (CheckTimers skips it, a contract sent meanwhile takes another slot); 0 at every way out
	Bool ok = Utility.RandomFloat(0.0, 100.0) < JobChance[j]
	Int n = 0
	Int i = 0
	While i < Members.Length
		If Members[i] && ContractOf[i] == j + 1
			n += 1
		EndIf
		i += 1
	EndWhile
	If n == 0   ; 11-19 QA: everyone sent has left the roster - nothing comes back
		Debug.Trace("HBBH: contract " + id + " back with nobody (left the roster) - no reward")
		JobId[j] = 0
		Return
	EndIf
	Float share = 1.0
	If n == 2
		share = 0.55
	ElseIf n >= 3
		share = 0.4
	EndIf
	Float xpEach = 40.0 * HiddenBladeBH.ContractStars(id) * share
	If !ok
		xpEach = xpEach * 0.3
	EndIf
	String who = ""
	Int best = 1
	Int hurt = -1
	Int pick = Utility.RandomInt(0, n - 1)
	Int seen = 0
	i = 0
	While i < Members.Length
		Actor a = Members[i]
		If a && ContractOf[i] == j + 1
			ContractOf[i] = 0
			SetBit(a, ST_AWAY, false)
			If Homes[i]
				a.MoveTo(Homes[i])
			EndIf
			a.Enable()
			If ok
				Done[i] = Done[i] + 1
			ElseIf seen == pick
				hurt = i
			EndIf
			seen += 1
			AddXp(i, xpEach)
			If LevelOf(a) > best
				best = LevelOf(a)
			EndIf
			If who != ""
				who += ", "
			EndIf
			who += a.GetDisplayName()
		EndIf
		i += 1
	EndWhile
	If hurt >= 0
		RestUntil[hurt] = Now() + 1.0
		SetBit(Members[hurt], ST_RESTING, true)
		Debug.Notification(Members[hurt].GetDisplayName() + T("hurt"))
	EndIf
	Int c = ClaimId.Find(0)
	If c < 0   ; 11-19 QA: eight rewards waiting - this one now, not over the first
		If ok
			Debug.Notification(T("back1") + who + T("backOk"))
		Else
			Debug.Notification(T("back1") + who + T("backFail"))
		EndIf
		ShowBox(HiddenBladeBH.ContractReport(id, ok) + "\n\n" + T("rewardHdr") + "\n" + HiddenBladeBH.ContractReward(id, JobSeed[j], ok, best))
		JobId[j] = 0
		Return
	EndIf
	ClaimId[c] = id
	ClaimSeed[c] = JobSeed[j]
	ClaimOk[c] = ok
	ClaimBest[c] = best
	If ok
		Debug.Notification(T("back1") + who + T("backOk"))
	Else
		Debug.Notification(T("back1") + who + T("backFail"))
	EndIf
	JobId[j] = 0
	Debug.Trace("HBBH: contract " + id + " back - ok " + ok + ", " + n + " member(s), xp " + xpEach + " each")
EndFunction

Function Collect(Int c)
	Int id = ClaimId[c]
	If id <= 0
		Return
	EndIf
	ClaimId[c] = 0
	String got = HiddenBladeBH.ContractReward(id, ClaimSeed[c], ClaimOk[c], ClaimBest[c])
	ShowBox(HiddenBladeBH.ContractReport(id, ClaimOk[c]) + "\n\n" + T("rewardHdr") + "\n" + got)
EndFunction

; a list to pick from, with a last entry for backing out; the chosen index or -1 (FollowerErrands' PickList, personal build)
Int Function PickList(String[] items, Int n)
	If !UIExtensions.GetMenu("UIListMenu")
		Debug.Notification(T("noui"))
		Return -1
	EndIf
	Int k = 0
	While UI.IsMenuOpen("CustomMenu") && k < 50
		Utility.WaitMenuMode(0.1)
		k += 1
	EndWhile
	pickGen = pickGen % 1000 + 1
	pickEntries = new String[64]
	pickCount = n + 1
	k = 0
	While k < pickCount
		String name = T("back")
		If k < n
			name = items[k]
		EndIf
		pickEntries[k] = name + ";;-1;;" + (pickGen * 100 + k) + ";;-1;;0"
		k += 1
	EndWhile
	pickResult = -1
	pickWaiting = true
	RegisterForModEvent("UIListMenu_LoadMenu", "OnPickLoad")
	RegisterForModEvent("UIListMenu_SelectItem", "OnPickSelect")
	UI.OpenCustomMenu("listmenu")
	Int shut = 0
	k = 0
	While pickWaiting && shut < 50 && k < 6000
		Utility.WaitMenuMode(0.1)
		If UI.IsMenuOpen("CustomMenu")
			shut = 0
		Else
			shut += 1
		EndIf
		k += 1
	EndWhile
	pickWaiting = false
	UnregisterForModEvent("UIListMenu_LoadMenu")
	UnregisterForModEvent("UIListMenu_SelectItem")
	If pickResult < 0 || pickResult >= n
		Return -1
	EndIf
	Return pickResult
EndFunction

Event OnPickLoad(String eventName, String strArg, Float numArg, Form formArg)
	If pickWaiting
		UI.InvokeStringA("CustomMenu", "_root.listMenu.LM_AddTreeEntries", pickEntries)
		UI.InvokeBool("CustomMenu", "_root.listMenu.LM_SetSortingEnabled", false)
	EndIf
EndEvent

Event OnPickSelect(String eventName, String strArg, Float numArg, Form formArg)
	If !pickWaiting
		Return
	EndIf
	Int v = strArg as Int
	If v < 0
		pickResult = -1
		pickWaiting = false
	ElseIf v / 100 == pickGen
		pickResult = v % 100
		pickWaiting = false
	EndIf
EndEvent
