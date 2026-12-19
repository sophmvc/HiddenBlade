Scriptname HBRB_ControlScript extends Quest
{HiddenBlade_RecruitBounty.esp: after R12 (HiddenBlade_Recruit.esp HBRQ_Next >= 13), per bounty hold a tax collector (killed by the
player with nobody seeing it: up to 1000 bounty off there) and a preacher (500 gold: up to 1000 off there, once a day; the purse he
gets can be pickpocketed back - seen doing it: what came off goes back on). A dead one is replaced by the next of the pool a day
later, while the player is away. Generated from src_tpl by build_bounty.py - edit the template.}

; slots 0-8 the tax collectors of the holds 0-8, 9-17 the preachers; aliases 0-17 the actors, 18-35 their spot markers, 36 Player
Int Property NSLOT = 18 AutoReadOnly
Int Property NHOLD = 9 AutoReadOnly
Float Property CUT = 1000.0 AutoReadOnly
Int Property PRICE = 500 AutoReadOnly
Float Property LIFT = 90.0 AutoReadOnly   ; an actor is put this far above his spot marker (the marker is 10 above the navmesh) and drops

Bool ready = False        ; the tables are built (OnUpdate, never OnInit)
Bool on = False           ; unlocked: the slots are filled
Int[] SlotBase            ; per slot: the NPC_ (local id) standing there, 0 none
Float[] DeadAt            ; per slot: GameDaysPassed of the death, -1.0 alive / never placed
Bool[] Snapped            ; per slot: moved onto the live navmesh since placed
Float[] G0                ; per hold: the bounty at the last three polls (the lowest is the "before" of a kill)
Float[] G1
Float[] G2
Int[] Pending             ; per preacher (0-8): bribes not stolen back yet and not voided
Int[] PendCut             ; per preacher: what the last of them took off
Float[] BribedDay         ; per preacher: the game day of the last bribe
Int nextOff = 0
Int nextPre = 0
Int menuSlot = -1         ; the preacher being pickpocketed (ContainerMenu open)
Float menuGold = 0.0
Int menuTaken = 0
Bool snappedAll = False   ; every standing one has been moved onto the live navmesh (Poll skips that loop; Spawn / Loaded clear it)
Int fallTick = 0          ; Poll: the fall check every 5th

Event OnInit()
	RegisterForSingleUpdate(5.0)   ; never build arrays in OnInit (it can run mid-load)
EndEvent

Function Loaded()
	If ready
		Data()   ; the tables of this build (spots may move between builds)
	EndIf
	snappedAll = False
	If !HasPO3()
		Debug.Trace("HBRB: powerofthree's Papyrus Extender is missing - the 18 are not moved onto the navmesh, only put back if they fall")
	EndIf
	RegisterForSingleUpdate(3.0)
	If on
		RegisterForMenu("ContainerMenu")
		RegisterForUpdateGameTime(1.0)
	EndIf
EndFunction

Event OnUpdate()
	If !ready
		Build()
	EndIf
	If !on
		GlobalVariable nx = Game.GetFormFromFile(0x000801, "HiddenBlade_Recruit.esp") as GlobalVariable   ; HBRQ_Next
		If nx && nx.GetValueInt() >= 13
			Unlock()
		Else
			RegisterForSingleUpdate(10.0)
			Return
		EndIf
	EndIf
	Poll()
	RegisterForSingleUpdate(2.0)
EndEvent

Function Build()
	Data()
	Int[] b = new Int[18]
	Float[] d = new Float[18]
	Bool[] s = new Bool[18]
	Int i = 0
	While i < 18
		d[i] = -1.0
		i += 1
	EndWhile
	Float[] a0 = new Float[9]
	Float[] a1 = new Float[9]
	Float[] a2 = new Float[9]
	Int[] p = new Int[9]
	Int[] pc_ = new Int[9]
	Float[] bd = new Float[9]
	i = 0
	While i < 9
		bd[i] = -10.0
		i += 1
	EndWhile
	SlotBase = b
	DeadAt = d
	Snapped = s
	G0 = a0
	G1 = a1
	G2 = a2
	Pending = p
	PendCut = pc_
	BribedDay = bd
	ready = True
	Debug.Trace("HBRB: tables built")
EndFunction

Function Unlock()
	on = True
	Actor pc = Game.GetPlayer()
	pc.AddItem(Game.GetFormFromFile(0x000802, PLUGIN()), 1, True)
	(Game.GetFormFromFile(0x000808, PLUGIN()) as Message).Show()
	If Game.GetFormFromFile(0x000800, "HiddenBlade_Eagle.esp")
		(Game.GetFormFromFile(0x000809, PLUGIN()) as Message).Show()
	EndIf
	Int i = 0
	While i < NSLOT
		Spawn(i)
		i += 1
	EndWhile
	i = 0
	While i < NHOLD
		Float g = Crime(i).GetCrimeGold() as Float
		G0[i] = g
		G1[i] = g
		G2[i] = g
		i += 1
	EndWhile
	RegisterForMenu("ContainerMenu")
	RegisterForUpdateGameTime(1.0)
	Debug.Trace("HBRB: unlocked - 18 placed")
EndFunction

String Function PLUGIN()
	Return "HiddenBlade_RecruitBounty.esp"
EndFunction

; powerofthree's Papyrus Extender (MoveToNearestNavmeshLocation) - its SKSE plugin's name; SKSE answers -1 when it is not loaded
Bool Function HasPO3()
	Return SKSE.GetPluginVersion("powerofthree's Papyrus Extender") > 0
EndFunction

Faction Function Crime(Int h)
	Return Game.GetFormFromFile(CrimeID[h], "Skyrim.esm") as Faction
EndFunction

ReferenceAlias Function Al(Int i)
	Return GetAlias(i) as ReferenceAlias
EndFunction

Int Function HoldOf(Int slot)
	If slot >= NHOLD
		Return slot - NHOLD
	EndIf
	Return slot
EndFunction

; the spot marker (an XMarkerHeading for a tax collector, a PrayerIdleMarker for a preacher: the preaching package uses it) and the
; actor: the next of the role's pool that is not standing anywhere now
Function Spawn(Int i)
	ObjectReference an = Game.GetFormFromFile(SpotAnc[i], "Skyrim.esm") as ObjectReference
	If !an
		Debug.Trace("HBRB: slot " + i + " no anchor")
		Return
	EndIf
	ObjectReference m = Al(NSLOT + i).GetReference()
	If !m
		Form mb = Game.GetFormFromFile(0x000034, "Skyrim.esm")   ; XMarkerHeading
		If i >= NHOLD
			mb = Game.GetFormFromFile(0x05EF7A, "Skyrim.esm")    ; PrayerIdleMarker (Heimskr's)
		EndIf
		m = an.PlaceAtMe(mb, 1, True, False)
		m.MoveTo(an, SpotX[i], SpotY[i], SpotZ[i], False)
		m.SetAngle(0.0, 0.0, SpotA[i])
		Al(NSLOT + i).ForceRefTo(m)
	EndIf
	Int lid = NextBase(i)
	ActorBase ab = Game.GetFormFromFile(lid, PLUGIN()) as ActorBase
	If !ab
		Return
	EndIf
	Actor a = m.PlaceActorAtMe(ab)
	a.MoveTo(m, 0.0, 0.0, LIFT, True)
	Faction cf = Crime(HoldOf(i))
	a.SetCrimeFaction(cf)
	a.AddToFaction(cf)
	Al(i).ForceRefTo(a)
	If i >= NHOLD
		Al(i).AddInventoryEventFilter(Game.GetFormFromFile(0x000801, PLUGIN()))
		Pending[i - NHOLD] = 0
		BribedDay[i - NHOLD] = -10.0
	EndIf
	a.EvaluatePackage()
	SlotBase[i] = lid
	DeadAt[i] = -1.0
	Snapped[i] = False
	snappedAll = False
	Debug.Trace("HBRB: slot " + i + " <- " + a + " (base 0x" + lid + ") at " + m)
EndFunction

Int Function NextBase(Int i)
	Int[] pool = PoolOff
	Int k = nextOff
	If i >= NHOLD
		pool = PoolPre
		k = nextPre
	EndIf
	Int tries = 0
	While tries < pool.Length
		Int lid = pool[k % pool.Length]
		k += 1
		If !InUse(lid)
			If i >= NHOLD
				nextPre = k
			Else
				nextOff = k
			EndIf
			Return lid
		EndIf
		tries += 1
	EndWhile
	Return pool[0]
EndFunction

Bool Function InUse(Int lid)
	Int j = 0
	While j < NSLOT
		If SlotBase[j] == lid
			Return True
		EndIf
		j += 1
	EndWhile
	Return False
EndFunction

; every 2 s: the bounty of each hold whose tax collector stands alive and untouched (not in a kill move, not bleeding out) - the
; lowest of the last three is what a kill is measured against (a bounty a witness put on in the last few seconds counts as seen).
; All nine, loaded or not (QA 12-19 M6): Died() reads them at once, and a collector killed in the first seconds after his cell
; loads must not be measured against samples taken before the player went elsewhere.
; Then the bribe topic's condition (HBRB_PreBounty: the bounty of the hold of the loaded preacher nearest the player - written here
; as well as on OnActivate, which comes after the topic list is built), the newly loaded ones onto the live navmesh (until all
; are), and every 5th time the fall check
Function Poll()
	Int h = 0
	While h < NHOLD
		Actor a = Al(h).GetActorRef()
		If a && !a.IsDead() && !a.IsInKillMove() && !a.IsBleedingOut()
			G2[h] = G1[h]
			G1[h] = G0[h]
			G0[h] = Crime(h).GetCrimeGold() as Float
		EndIf
		h += 1
	EndWhile
	Actor pc = Game.GetPlayer()
	Int nearK = -1
	Float nearD = 0.0
	Int k = 0
	While k < NHOLD
		Actor p = Al(NHOLD + k).GetActorRef()
		If p && p.Is3DLoaded() && !p.IsDead()
			Float d = pc.GetDistance(p)
			If nearK < 0 || d < nearD
				nearK = k
				nearD = d
			EndIf
		EndIf
		k += 1
	EndWhile
	If nearK >= 0
		(Game.GetFormFromFile(0x000806, PLUGIN()) as GlobalVariable).SetValue(Crime(nearK).GetCrimeGold() as Float)
	EndIf
	If !snappedAll
		If !HasPO3()
			snappedAll = True   ; nothing to do this session (Loaded() looks again; Snapped[] stays False)
		Else
			Bool all = True
			Int i = 0
			While i < NSLOT
				If !Snapped[i]
					Actor b = Al(i).GetActorRef()
					If b && b.Is3DLoaded() && !b.IsDead()
						PO3_SKSEFunctions.MoveToNearestNavmeshLocation(b)
						Snapped[i] = True
					ElseIf b && !b.IsDead()
						all = False
					EndIf
				EndIf
				i += 1
			EndWhile
			snappedAll = all
		EndIf
	EndIf
	fallTick += 1
	If fallTick >= 5
		fallTick = 0
		Fallen()
	EndIf
EndFunction

; one standing far below his spot marker fell through the ground (a mod raised it, or the navmesh did not catch him): back on the spot
Function Fallen()
	Int i = 0
	While i < NSLOT
		Actor a = Al(i).GetActorRef()
		If a && a.Is3DLoaded() && !a.IsDead()
			ObjectReference m = Al(NSLOT + i).GetReference()
			If m && a.GetPositionZ() < m.GetPositionZ() - 700.0 && a.GetWorldSpace() == m.GetWorldSpace()
				a.MoveTo(m, 0.0, 0.0, LIFT, True)
				Snapped[i] = False
				snappedAll = False
				Debug.Trace("HBRB: slot " + i + " fell through the ground - put back on his spot")
			EndIf
		EndIf
		i += 1
	EndWhile
EndFunction

Float Function Low3(Int h)
	Float v = G0[h]
	If G1[h] < v
		v = G1[h]
	EndIf
	If G2[h] < v
		v = G2[h]
	EndIf
	Return v
EndFunction

; the bounty off: the violent part first, then the rest
Function Reduce(Faction cf, Int amount)
	Int v = cf.GetCrimeGoldViolent()
	Int c = amount
	If c > v
		c = v
	EndIf
	If c > 0
		cf.ModCrimeGold(-c, True)
	EndIf
	If amount - c > 0
		cf.ModCrimeGold(-(amount - c), False)
	EndIf
EndFunction

Int Function CutOf(Faction cf)
	Int g = cf.GetCrimeGold()
	If g > CUT as Int
		Return CUT as Int
	EndIf
	Return g
EndFunction

; HBRB_SlotAlias.OnDeath
Function Died(Int i, Actor akKiller)
	If !ready || i < 0 || i >= NSLOT
		Return
	EndIf
	DeadAt[i] = Utility.GetCurrentGameTime()
	If i >= NHOLD
		Debug.Trace("HBRB: preacher " + i + " died")
		Return
	EndIf
	Actor pc = Game.GetPlayer()
	Actor a = Al(i).GetActorRef()
	If akKiller != pc && !(akKiller == None && a && pc.GetDistance(a) < 800.0)
		Debug.Trace("HBRB: tax collector " + i + " died, not by the player (" + akKiller + ")")
		Return
	EndIf
	Float before = Low3(i)
	Utility.Wait(4.5)   ; the witnesses' bounty, HiddenBlade's own (and its smoke refund, 2 s after) are all in by now
	Faction cf = Crime(i)
	Float now = cf.GetCrimeGold() as Float
	If now > before + 0.5
		(Game.GetFormFromFile(0x00080B, PLUGIN()) as Message).Show()
		Debug.Trace("HBRB: tax collector " + i + " killed - seen (bounty " + before + " -> " + now + ")")
	ElseIf now < 0.5
		(Game.GetFormFromFile(0x00080C, PLUGIN()) as Message).Show()
	Else
		Int c = CutOf(cf)
		Reduce(cf, c)
		(Game.GetFormFromFile(0x00080A, PLUGIN()) as Message).Show(c as Float)
		Debug.Trace("HBRB: tax collector " + i + " killed unseen - bounty -" + c)
	EndIf
	G0[i] = cf.GetCrimeGold() as Float
	G1[i] = G0[i]
	G2[i] = G0[i]
EndFunction

; HBRB_SlotAlias.OnActivate (a preacher talked to): the bribe topic reads the bounty of his hold from HBRB_PreBounty
Function Talk(Int i)
	If i >= NHOLD && i < NSLOT
		(Game.GetFormFromFile(0x000806, PLUGIN()) as GlobalVariable).SetValue(Crime(i - NHOLD).GetCrimeGold() as Float)
	EndIf
EndFunction

; the dialogue (HBRB_TIF)
Function Act(String asAct, ObjectReference akSpeaker)
	If asAct == "Bribe"
		Bribe(akSpeaker as Actor)
	EndIf
EndFunction

Function Bribe(Actor sp)
	Int i = NHOLD
	While i < NSLOT && Al(i).GetActorRef() != sp
		i += 1
	EndWhile
	If i >= NSLOT
		Return
	EndIf
	Actor pc = Game.GetPlayer()
	Form gold = Game.GetFormFromFile(0x00000F, "Skyrim.esm")
	If pc.GetItemCount(gold) < PRICE
		Return
	EndIf
	Faction cf = Crime(i - NHOLD)
	Int c = CutOf(cf)
	If c <= 0   ; no bounty in his hold (the topic's condition was stale): nothing taken, nothing done
		Debug.Trace("HBRB: preacher " + i + " - no bounty in his hold, no bribe")
		Return
	EndIf
	pc.RemoveItem(gold, PRICE)   ; the coins become his purse
	sp.AddItem(Game.GetFormFromFile(0x000801, PLUGIN()), 1, True)
	Reduce(cf, c)
	Pending[i - NHOLD] = Pending[i - NHOLD] + 1
	PendCut[i - NHOLD] = c
	BribedDay[i - NHOLD] = Math.Floor(Utility.GetCurrentGameTime()) as Float
	sp.AddToFaction(Game.GetFormFromFile(0x000805, PLUGIN()) as Faction)
	(Game.GetFormFromFile(0x00080D, PLUGIN()) as Message).Show(c as Float)
	Debug.Trace("HBRB: preacher " + i + " bribed - bounty -" + c)
EndFunction

; HBRB_SlotAlias.OnItemRemoved: the purse went to the player - pickpocketed (the menu decides at its close whether it was seen) or
; taken off his body (that is no theft: the bribe stands). The purse turns into its 500 gold.
Function PurseTaken(Int i, Int n)
	Actor pc = Game.GetPlayer()
	pc.RemoveItem(Game.GetFormFromFile(0x000801, PLUGIN()), n, True)
	pc.AddItem(Game.GetFormFromFile(0x00000F, "Skyrim.esm"), PRICE * n, False)
	Int k = i - NHOLD
	If k < 0 || k >= NHOLD
		Return
	EndIf
	Actor a = Al(i).GetActorRef()
	If i == menuSlot && a && !a.IsDead()
		menuTaken += n
	ElseIf Pending[k] > 0
		Pending[k] = Pending[k] - n
		If Pending[k] < 0
			Pending[k] = 0
		EndIf
	EndIf
EndFunction

Event OnMenuOpen(String menuName)
	If menuName != "ContainerMenu" || !on
		Return
	EndIf
	menuSlot = -1
	menuTaken = 0
	Actor pc = Game.GetPlayer()
	If !pc.IsSneaking()
		Return
	EndIf
	ObjectReference ch = Game.GetCurrentCrosshairRef()   ; the one being pickpocketed (not a chest next to him)
	Int i = NHOLD
	While i < NSLOT
		Actor a = Al(i).GetActorRef()
		If a && !a.IsDead() && a.Is3DLoaded() && pc.GetDistance(a) < 300.0 && (ch == a || ch == None)
			menuSlot = i
			menuGold = Crime(i - NHOLD).GetCrimeGold() as Float
			Return
		EndIf
		i += 1
	EndWhile
EndEvent

Event OnMenuClose(String menuName)
	If menuName != "ContainerMenu" || menuSlot < 0
		Return
	EndIf
	Int i = menuSlot
	Int k = i - NHOLD
	menuSlot = -1
	Utility.Wait(0.5)
	Faction cf = Crime(k)
	Float now = cf.GetCrimeGold() as Float
	If now > menuGold + 0.5
		If Pending[k] > 0   ; seen: the last bribe is void - what it took off goes back on
			cf.ModCrimeGold(PendCut[k], False)
			Pending[k] = Pending[k] - 1
			(Game.GetFormFromFile(0x00080E, PLUGIN()) as Message).Show(PendCut[k] as Float)
			Debug.Trace("HBRB: preacher " + i + " - seen pickpocketing, bounty +" + PendCut[k])
		EndIf
	ElseIf menuTaken > 0
		Pending[k] = Pending[k] - menuTaken
		If Pending[k] < 0
			Pending[k] = 0
		EndIf
		(Game.GetFormFromFile(0x00080F, PLUGIN()) as Message).Show()
		Debug.Trace("HBRB: preacher " + i + " - purse taken back unseen")
	EndIf
	menuTaken = 0
EndEvent

; every game hour: a preacher may be asked again on the next day; a slot dead for a day, with the player away, gets the next of the pool
Event OnUpdateGameTime()
	If !on || !ready
		Return
	EndIf
	Float now = Utility.GetCurrentGameTime()
	Float day = Math.Floor(now) as Float
	Faction fb = Game.GetFormFromFile(0x000805, PLUGIN()) as Faction
	Int k = 0
	While k < NHOLD
		If BribedDay[k] < day
			Actor p = Al(NHOLD + k).GetActorRef()
			If p && p.IsInFaction(fb)
				p.RemoveFromFaction(fb)
			EndIf
		EndIf
		k += 1
	EndWhile
	Actor pc = Game.GetPlayer()
	Int i = 0
	While i < NSLOT
		If DeadAt[i] >= 0.0 && now - DeadAt[i] >= 1.0 && Away(i, pc)
			Actor a = Al(i).GetActorRef()
			Al(i).Clear()
			If a
				a.Disable()
				a.Delete()
			EndIf
			SlotBase[i] = 0
			Spawn(i)
		EndIf
		i += 1
	EndWhile
EndEvent

; the player is not in that city: another worldspace (or inside), or far from the spot
Bool Function Away(Int i, Actor pc)
	ObjectReference m = Al(NSLOT + i).GetReference()
	If !m
		Return True
	EndIf
	If pc.GetWorldSpace() != m.GetWorldSpace() || pc.IsInInterior()
		Return True
	EndIf
	Return pc.GetDistance(m) > 6000.0
EndFunction

; ---- generated by build_bounty.py
Int[] CrimeID
Int[] SpotAnc
Float[] SpotX
Float[] SpotY
Float[] SpotZ
Float[] SpotA
Int[] PoolOff
Int[] PoolPre

Function Data()
	Int[] tCrimeID = new Int[9]
	tCrimeID[0] = 0x029DB0
	tCrimeID[1] = 0x0267EA
	tCrimeID[2] = 0x0267E3
	tCrimeID[3] = 0x02816B
	tCrimeID[4] = 0x02816C
	tCrimeID[5] = 0x02816D
	tCrimeID[6] = 0x02816E
	tCrimeID[7] = 0x02816F
	tCrimeID[8] = 0x028170
	CrimeID = tCrimeID
	Int[] tSpotAnc = new Int[18]
	tSpotAnc[0] = 0x037F60
	tSpotAnc[1] = 0x01A704
	tSpotAnc[2] = 0x0C0E2E
	tSpotAnc[3] = 0x042282
	tSpotAnc[4] = 0x016E47
	tSpotAnc[5] = 0x0177C0
	tSpotAnc[6] = 0x01774C
	tSpotAnc[7] = 0x0177FD
	tSpotAnc[8] = 0x017764
	tSpotAnc[9] = 0x037F3E
	tSpotAnc[10] = 0x01A6F4
	tSpotAnc[11] = 0x016965
	tSpotAnc[12] = 0x04227B
	tSpotAnc[13] = 0x016E3E
	tSpotAnc[14] = 0x0177AF
	tSpotAnc[15] = 0x017636
	tSpotAnc[16] = 0x0177FB
	tSpotAnc[17] = 0x017766
	SpotAnc = tSpotAnc
	Float[] tSpotX = new Float[18]
	tSpotX[0] = -516.5
	tSpotX[1] = -167.5
	tSpotX[2] = 246.1
	tSpotX[3] = 32.0
	tSpotX[4] = 318.5
	tSpotX[5] = 120.4
	tSpotX[6] = -400.1
	tSpotX[7] = 908.6
	tSpotX[8] = -372.5
	tSpotX[9] = -257.9
	tSpotX[10] = -614.1
	tSpotX[11] = -117.9
	tSpotX[12] = -128.0
	tSpotX[13] = 671.0
	tSpotX[14] = 262.4
	tSpotX[15] = -21.0
	tSpotX[16] = -207.1
	tSpotX[17] = 825.5
	SpotX = tSpotX
	Float[] tSpotY = new Float[18]
	tSpotY[0] = 32.5
	tSpotY[1] = -255.9
	tSpotY[2] = -151.3
	tSpotY[3] = 214.0
	tSpotY[4] = 12.7
	tSpotY[5] = -338.9
	tSpotY[6] = 146.8
	tSpotY[7] = -243.1
	tSpotY[8] = -594.9
	tSpotY[9] = -466.5
	tSpotY[10] = -381.8
	tSpotY[11] = -446.9
	tSpotY[12] = 335.0
	tSpotY[13] = 605.0
	tSpotY[14] = -39.9
	tSpotY[15] = 258.2
	tSpotY[16] = -115.3
	tSpotY[17] = -461.7
	SpotY = tSpotY
	Float[] tSpotZ = new Float[18]
	tSpotZ[0] = -118.0
	tSpotZ[1] = -182.6
	tSpotZ[2] = -149.1
	tSpotZ[3] = 6.9
	tSpotZ[4] = -0.2
	tSpotZ[5] = -98.3
	tSpotZ[6] = -74.8
	tSpotZ[7] = -65.1
	tSpotZ[8] = -68.8
	tSpotZ[9] = -182.0
	tSpotZ[10] = -192.5
	tSpotZ[11] = -143.5
	tSpotZ[12] = 3.7
	tSpotZ[13] = -294.0
	tSpotZ[14] = 14.0
	tSpotZ[15] = 8.8
	tSpotZ[16] = 3.7
	tSpotZ[17] = -13.7
	SpotZ = tSpotZ
	Float[] tSpotA = new Float[18]
	tSpotA[0] = 274.0
	tSpotA[1] = 213.0
	tSpotA[2] = 121.0
	tSpotA[3] = 9.0
	tSpotA[4] = 88.0
	tSpotA[5] = 160.0
	tSpotA[6] = 290.0
	tSpotA[7] = 105.0
	tSpotA[8] = 212.0
	tSpotA[9] = 209.0
	tSpotA[10] = 238.0
	tSpotA[11] = 195.0
	tSpotA[12] = 339.0
	tSpotA[13] = 48.0
	tSpotA[14] = 99.0
	tSpotA[15] = 355.0
	tSpotA[16] = 241.0
	tSpotA[17] = 119.0
	SpotA = tSpotA
	Int[] tPoolOff = new Int[10]
	tPoolOff[0] = 0x820
	tPoolOff[1] = 0x821
	tPoolOff[2] = 0x822
	tPoolOff[3] = 0x823
	tPoolOff[4] = 0x824
	tPoolOff[5] = 0x825
	tPoolOff[6] = 0x826
	tPoolOff[7] = 0x827
	tPoolOff[8] = 0x828
	tPoolOff[9] = 0x829
	PoolOff = tPoolOff
	Int[] tPoolPre = new Int[10]
	tPoolPre[0] = 0x830
	tPoolPre[1] = 0x831
	tPoolPre[2] = 0x832
	tPoolPre[3] = 0x833
	tPoolPre[4] = 0x834
	tPoolPre[5] = 0x835
	tPoolPre[6] = 0x836
	tPoolPre[7] = 0x837
	tPoolPre[8] = 0x838
	tPoolPre[9] = 0x839
	PoolPre = tPoolPre
EndFunction

