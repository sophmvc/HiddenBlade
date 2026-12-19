Scriptname HBRQI_Travel extends ObjectReference
{12-07 HiddenBlade_RecruitIsland.esp: the rowboats, the trapdoor under the Talos statue and the ladder / door out of the hall below.
Activated by the player: fade to black, the player (and the followers near) to Dest + offsets, back from black. Tells the recruit
quest R12 (ModEvent HBRQ_IslandTravel, numArg = Kind: 1 to the island, 2 to the shore, 3 down into the hall, 4 up to the island).
Works without the quest too, so nobody is ever stuck below.}

ObjectReference Property Dest Auto
Float Property DX Auto
Float Property DY Auto
Float Property DZ Auto
Float Property DA Auto
Int Property Kind Auto

Bool busy = False

Event OnLoad()
	BlockActivation(True)   ; the doors: no "open" of their own (they lead nowhere by themselves)
EndEvent

Event OnActivate(ObjectReference akActionRef)
	Actor pc = Game.GetPlayer()
	If akActionRef != pc || busy || !Dest
		Return
	EndIf
	busy = True
	ImageSpaceModifier fadeOut = Game.GetFormFromFile(0x0F756D, "Skyrim.esm") as ImageSpaceModifier    ; FadeToBlackImod
	ImageSpaceModifier fadeHold = Game.GetFormFromFile(0x0F756E, "Skyrim.esm") as ImageSpaceModifier   ; FadeToBlackHoldImod
	ImageSpaceModifier fadeBack = Game.GetFormFromFile(0x0F756F, "Skyrim.esm") as ImageSpaceModifier   ; FadeToBlackBackImod
	Game.DisablePlayerControls()
	fadeOut.Apply()
	Utility.Wait(1.8)
	fadeOut.PopTo(fadeHold)
	Actor[] fol = PO3_SKSEFunctions.GetPlayerFollowers()
	; 12-08 k: R12 of HiddenBlade_Recruit.esp running (HBRQ_R12Alone 1) - to the island and down into the hall nobody comes along
	; but the player's own summons / raised dead; the quest has the others wait on the shore
	GlobalVariable alone = Game.GetFormFromFile(0x00082F, "HiddenBlade_Recruit.esp") as GlobalVariable
	Bool onlyOwn = alone && alone.GetValue() > 0.0 && (Kind == 1 || Kind == 3)
	pc.MoveTo(Dest, DX, DY, DZ, False)
	pc.SetAngle(0.0, 0.0, DA)
	; 12-08 g (air audit): a 2 x 2 block behind the player and to the left, turned with DA - the old fixed world offsets put two of
	; them off the island's narrow landing (off the navmesh, dropping); this one is on the navmesh at all four places (checked offline)
	Float sn = Math.Sin(DA)
	Float cs = Math.Cos(DA)
	Int i = 0
	While i < fol.Length
		Actor f = fol[i]
		If f && !f.IsDead() && f.IsEnabled() && f != pc && (!onlyOwn || f.IsCommandedActor())
			Float fw = -60.0 - 40.0 * ((i % 4) / 2)
			Float sd = -20.0 - 35.0 * (i % 2)
			f.MoveTo(pc, sn * fw + cs * sd, cs * fw - sn * sd, 0.0, False)
		EndIf
		i += 1
	EndWhile
	SendModEvent("HBRQ_IslandTravel", "", Kind as Float)
	Utility.Wait(1.2)
	fadeHold.PopTo(fadeBack)
	Game.EnablePlayerControls()
	busy = False
EndEvent
