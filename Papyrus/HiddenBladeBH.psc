Scriptname HiddenBladeBH Hidden
{HiddenBlade: the Brotherhood (LT + Y). The interface for other mods - make an NPC a Brotherhood member, and LT + Y calls it
before the plain recruits (MCM Brotherhood > Brotherhood members); afterwards it is sent back where it was, never deleted.
Implemented in HiddenBlade.dll. Mod events (RegisterForModEvent): HB_RecruitSpawned / HB_RecruitKill / HB_RecruitLeft
(sender = the recruit, strArg = a member's name or "", numArg: spawned 1 = from the air, left 1 = downed) and HB_ArrowStorm
(numArg = how many enemies)}

; 3.0.1 Ezio's first quest (HiddenBlade_Ezio.esp): when it begins, from the settings - 0 at once, after 1 Bleak Falls Barrow, 2 Dragon
; Rising, 3 The Way of the Voice
Int Function EzioStart() global native

; join / leave (the faction HB_BrotherhoodMemberFaction, rank 0-10 kept for later)
bool Function AddMember(Actor akActor, int aiRank = 0) global native
bool Function RemoveMember(Actor akActor) global native
bool Function IsMember(Actor akActor) global native
Actor[] Function GetMembers() global native

; out right now (a recruit or a member called by LT + Y)
bool Function IsSummoned(Actor akActor) global native

; the gauge: 0-3 slots
float Function GetCharge() global native
Function SetCharge(float afValue) global native

; one call on this enemy, as LT + Y would (it pays a slot; refused while the player is busy)
bool Function SummonOn(Actor akTarget) global native

; 11-17 Ezio's third quest (HiddenBlade_Ezio.esp): scripted use of the recruits' kills. Neither pays a slot, checks the bracer or
; the Brotherhood switch (the release has it off), nor counts against the three recruits.
; QuestSummon: a recruit (or akWho, kept afterwards - not sent home) kills akTarget unseen, fights on, then the plain ones leave.
; QuestKill: akKiller (an NPC of the quest) leaps off akLedge (a marker on the ledge above) onto akVictim - the recruits' air kill;
; it stays where it lands. Mod event HB_QuestKillDone: sender = the victim, numArg 1 = killed by the clip, 0 = failed.
bool Function QuestSummon(Actor akTarget, Actor akWho = None) global native
bool Function QuestKill(Actor akKiller, Actor akVictim, ObjectReference akLedge) global native
; 11-19 QuestSummonEx: as QuestSummon; abAir False = no ledge / air kill; akFrom set = the ground kill's run in starts at akFrom's
; spot (akWho already standing there), not at a hidden spot the DLL picks
; abKeep False: akWho is a stand-in recruit - after its kill it runs off and is deleted, as the DLL's own recruits
bool Function QuestSummonEx(Actor akTarget, Actor akWho, Bool abAir, ObjectReference akFrom, Bool abKeep = True) global native
; 11-20 QuestRunRoute (quest_run.inc): akWho put along the route every frame (afX/afY/afZ, world spots; aiFrom = the one he runs to
; first, his own spot the start), at the player's pace; waits when the player is 1500 off, on again at 900; leaves him alone held /
; in a kill move / down / dead. Mod events (sender = akWho): HB_RunPoint numArg = how many points from aiFrom passed (1 = aiFrom's),
; HB_RunDone at the last. Not in a save: call again after a load. QuestRunStop ends it.
bool Function QuestRunRoute(Actor akWho, Float[] afX, Float[] afY, Float[] afZ, Int aiFrom) global native
Function QuestRunStop(Actor akWho) global native
; 11-21 QuestRunCarrot: while the run is on, akMarker (the runner's travel package's spot) is moved 500 ahead of him along the route
; every 0.25 s - his own AI never arrives, keeps running, and his graph keeps its running Speed. Cleared by QuestRunStop / a load.
Function QuestRunCarrot(Actor akWho, ObjectReference akMarker) global native

; 11-19 the Brotherhood roster (HBBH_Roster). Words for the menus by key (Chinese / English);
; the brotherhood open (Ezio's 4th quest or the MCM's craft-without-the-quest switch, never in the release); a member's first level
; (the formula, persuaded -1) and role (1 assassin, 2 warrior, 3 mage, 4 no fighter); experience to the next level; the roster line /
; the details text; whether one is in this scene (not called); where a member goes home to (its marker); the roster ready after a load
string Function T(string asKey) global native
bool Function IsActive() global native
int Function InitialLevel(Actor akActor, bool abPersuaded) global native
int Function Role(Actor akActor) global native
float Function XpToNext(int aiLevel) global native
string Function RosterLine(Actor akActor, float afHoursLeft) global native
string Function Describe(Actor akActor, float afXp, float afDays, int aiDone) global native
bool Function InScene(Actor akActor) global native
Function SetHome(Actor akActor, ObjectReference akMarker) global native
Function RosterReady() global native
; 12-19 the camp (HiddenBlade_Recruit.esp): dressed in the Brotherhood's uniform (HB_BhUniform 0xA61) when one is set, else the
; robe if abRobe (False and no uniform: nothing, returns False). Never one called by LT + Y (the call dresses it). Undress: back
; in its own clothes. Dressed: marked so (temp faction rank 4) - a load keeps it on
bool Function CampDress(Actor akActor, bool abRobe) global native
Function CampUndress(Actor akActor) global native
bool Function CampDressed(Actor akActor) global native
; 11-19 the recruiting talk: the speaker's role written on HB_BhRoleFaction (9 = evil) and returned
int Function Assess(Actor akActor) global native

; 11-19 contracts (HBBH_Roster): the board's ids (up to aiCount, at most aiMaxStars, none of aExclude); a contract's list line /
; title / stars / hours (by its seed) / success chance with this party / the details text; its report line; the reward given to
; the player now (items, gold, the blade supplies), returned as text
int[] Function ContractBoard(int aiCount, int aiMaxStars, int[] aExclude, int aiSeed) global native
string Function ContractLine(int aiId) global native
string Function ContractTitle(int aiId) global native
int Function ContractStars(int aiId) global native
float Function ContractHours(int aiId, int aiSeed) global native
float Function ContractChance(int aiId, Actor[] akParty) global native
string Function ContractInfo(int aiId, Actor[] akParty, int aiSeed) global native
string Function ContractReport(int aiId, bool abOk) global native
string Function ContractReward(int aiId, int aiSeed, bool abOk, int aiBestLevel) global native
