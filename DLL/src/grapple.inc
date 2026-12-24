// Every 0.1 s: is the crosshair on an edge the player could be pulled up to (a roof's lip, a wall's top, a cliff's edge - SkyParkour's
// way of finding a ledge: up the wall until it stops, then down onto the top; the top flat, room over it, the drop real)? If so a mark
// on it, and LB + RB is a chord: whichever comes first is held back fChordWindow for the other (no edge: both go to the game at once,
// no delay to sprint / dodge / shouts). Stage 1 fires nothing: the chord logs the edge and says so on screen. Main thread
namespace Chute   // 12-05 the parachute's (chute.inc, after this file - agreed with the parachute session): a shot from under it, the left hand only
{
	bool Gliding();            // open and gliding (the updraft too)
	void OneHand(bool a_on);   // the left hand off its bar / back on it (main thread)
}
namespace Grapple
{
	struct Cfg
	{
		bool  on = true;             // [Grapple] bEnable
		bool  icon = true;           // bShowIcon
		float range = 5000.f;
		float reach = 3500.f;        // fMaxReach: the edge no farther than this (flat, from the feet) (11-24 night: 2000 -> 3500)
		float minRise = 200.f;       // fMinRise: the edge this far over the feet at least (lower: a jump, SkyParkour's) (11-24: 150 -> 200, "on flat ground some edges hook")
		float maxRise = 4000.f;      // fMaxRise (11-24 night: 2500 -> 4000)
		float search = 400.f;        // fLedgeSearch: up a wall this far for its top
		float cone = 24.f;           // fAimCone: degrees round the crosshair looked at when the crosshair itself has none (11-24: 6 -> 24, three rings)
		float window = 0.12f;        // fChordWindow: s RB is held back for LB (a shout's delay) - 11-23 unused: nothing is held back now
		float lbWindow = 0.3f;       // fChordWindowLB: s LB is held back for RB (over DodgeFramework's 0.25: a chord after it never reads as a dodge) - 11-23 unused
		float iconScale = 1.2f;      // fIconScale
		bool  hudMark = true;        // bHudMark (off: the 3D dot and the old prompt at the top)
		float markSize = 15.f;       // fMarkSize: half the diamond's width, px at 1440 high
		float markAlpha = 0.9f;      // fMarkAlpha
		bool  keys = true;           // bPromptKeys: LB / RB beside it
		float keysAfter = 0.15f;     // fKeysAfter: s the mark is up before them (no keys flashing with a flickering mark)
		int   markShow = 1;          // iMarkShow (12-07): 0 always / 1 dimmed till LB (keyboard: iMarkRevealKey) is held / 2 nothing till held
		float markDim = 0.4f;        // fMarkDimAlpha: iMarkShow 1 - the mark at this share of fMarkAlpha while not held
		float revealTime = 0.12f;    // fMarkRevealTime: s from dim to full and back
		int   padHold = 274, padFire = 275;     // 3.0.1 iPadHold / iPadFire: LB + RB
		int   padBridge = 278, padDrop = 279;   // iPadBridge X: onto / under a rope bridge; iPadDrop Y: lets go of the rope, jumps on a bridge
		int   revealKey = 0;         // iMarkRevealKey: the keyboard's (0 = the game's Sprint key, as LB is the gamepad's; a mouse button 256 + its number)
		float overhang = 150.f;      // fMaxOverhang: the lip may stick out over the wall below this far (11-23 QA: 150 = kProbeIn, i.e. off - it used to be read 30 deep only)
		float bigLedge = 150.f;      // fMaxLedgeOut: something on the wall below sticking out farther than this blocks the way
		// stage 2: the pull up
		float hookSpeed = 6000.f;    // fHookSpeed: the hook's flight, units / s
		float reelSpeed = 1200.f;
		float reelAccel = 5000.f;    // fReelAccel: units / s² from a stop (11-30 3000 -> 5000)
		float hangOut = 40.f;        // fHangOut: the body this far off the wall's face going up (more round what sticks out)
		float hangDrop = 100.f;      // fHangDrop: the feet this far under the lip at the top (SkyParkour's grab: 30-125, over 75 the high one)
		float topTime = 0.45f;       // fTopTime: s over the lip onto the top (until SkyParkour takes it, stage 3)
		float waitTime = 6.f;        // fWaitTime: s the hook stays in with nobody pulling (let go of before it bit)
		bool  overhead = true;       // 11-23 bOverhead: the crosshair has none - a top over the player's head (LB + RB shown at the top of the screen)
		float overReach = 2000.f;    // fOverheadReach: ... its wall no farther than this from the feet (flat) (11-24 night: 250 -> 1200, walked to beside it)
		float walkTime = 7.f;        // fWalkTime: s at most walking out to where the rope's line is open before the shot (11-24 night: 1.8 -> 4)
		// 11-23 b: on the rope
		float winchSpeed = 260.f;    // fWinchSpeed: the left stick up while hanging - the bracer's winch reels in this fast at full push
		float lowerSpeed = 350.f;    // fLowerSpeed: the left stick down - paid out this fast at full push
		bool  swing = false;         // bSwing: nothing under the hook within reach (no wall): a swing under it before the pull up (11-24 off: "tumbling in the air")
		float swingG = 2600.f;       // fSwingGravity: units / s² for the swing (the real 686 swings too slowly for a game)
		// 11-23 c: the rope bridge (grapple_bridge.inc)
		bool  bridge = true;         // bBridge: LB + RB on a far edge about level or lower, standing at an edge = a rope bridge over to it
		float bridgeMin = 300.f;
		float bridgeMax = 5000.f;    // fBridgeMax (11-24: 3000 -> 5000)
		float zipSpeed = 450.f;      // fZipSpeed: along the bridge, level or up
		float zipMax = 1100.f;       // fZipMax: ... downhill at most
		float bridgeKeep = 30.f;     // fBridgeKeep: s the rope stays up after
		bool  bridgeHang = false;
		bool  bridgeHop = true;
		float bridgeHopIn = 45.f;    // fBridgeHopIn: ... landed this far past the near lip along it
		float bridgeOffHold = 0.5f;  // 11-25 night fBridgeOffHold: standing on a bridge, Y held this long = off it (a tap: a jump on it)
		bool  ascentFurn = false;    // 11-25 night bAscentFurniture: the way up in a furniture state of ours (3P; 1P: the fall state as before)
		bool  noColAscent = true;    // bAscentNoCollision: the player's collision off on the way up / down the rope (the engine landed the player on the wall)
		bool  quiet = true;          // bQuiet: the player's movement noise 0 while a hook is out, sneaking given back after
		bool  rappel = true;         // bRappel: looking down from an edge, LB + RB = the rope pinned at the feet, down it to the ground
		float rappelSpeed = 380.f;   // fRappelSpeed: units / s down the rope at most
		float rapTailLen = 200.f;    // fRappelTailLen (12-07): the rope under the lower fist on the way down this long, its end free (0: to the ground)
		float vaultCrouch = 0.35f;   // fVaultCrouchHold (12-07): not sneaking - over the top crouched (sneaking) this long, then up (0: off)
		bool  topStaySneak = true;   // bTopStaySneak (12-09): over the top crouched (sneaking) and kept so - up with the sneak key (0: fVaultCrouchHold)
		bool  notify = false;        // bNotify (12-09): the grapple's messages on screen (0: the log only)
		float sndFire = 1.f;     // fSoundFire: the launch + the rope out
		float sndBite = 1.f;     // fSoundBite: the hook in / a rope pinned (the vanilla arrow into wood)
		float sndPull = 1.f;     // fSoundPull: pulled up the rope (a loop: the rattle out of take 11's background, -26 dBFS)
		float sndSlide = 1.f;    // fSoundSlide: down a rappel (a loop: the gears let go; quieter while slow)
		bool  headLook = true;   // bHeadLook (11-24): the head on the hook - the launch, the pull, hanging (and PC Head Tracking off meanwhile)
		float leanK = 0.6f;          // fRopeLean (11-25): pulled / hanging, the body turned toward the rope this share of its angle off upright
		float leanMax = 35.f;        // fRopeLeanMax: deg at most
		float markHold = 0.3f;       // fMarkHold (11-25): the mark kept this long after it was last found (moving a little does not take it away)
		float markSwitch = 3.f;      // fMarkSwitch: deg - another hook point takes the mark's place only this much nearer the crosshair
		float chordGrace = 0.5f;     // fChordGrace: s after the mark went that LB + RB keeps RB from the game (no power by mistake)
		bool  wallKick = true;       // bWallKick (11-24 night): the L-shaped way up (Lift, LPull, WallKick, KickToVault) once its clips are made; 0 = the old kicks
		bool  refall = true;         // bAscentRefall: the engine lands the player on the wall on the way up (3P out of the fall): JumpFall again
		float kick2At = 350.f;       // fKickTwoAt: the lip this far over the feet or more - kicked off the wall twice on the way up (under: once)
		float kick3At = 650.f;       // fKickThreeAt: ... three times
		float kickPush = 1.f;
		bool  ropePhys = true;       // bRopePhysics (12-06): the rope's free stretch and the rappel's tail simulated (sag, swing, slack after the throw); 0 = straight as before
		float ropeSag = 0.002f;      // fRopeSag: the rope out over its taut length (0.2 %: a slight sag on a long one; 12-06 b, was 0.4)
		float ropeSlack = 0.03f;     // fRopeThrowSlack: ... at the hook's bite (the throw's), taken up over ~0.25 s (12-06 b, was 7 %)
		bool  kickSpread = true;     // bKickSpread (12-06 v5): the L's kicks at 0.2 / 0.55 (0.38) of the height, an arc off the wall after each, no KickToVault, a low platform's edge kicked off on the way in (0 = as before)
		float reelLong = 2200.f;     // fReelSpeedLong: the pull's pace on a way 3000 long (fReelSpeed to 1000, eased in between; 11-30 1500 -> 2200)
		float reelYankAccel = 14000.f;   // fReelYankAccel: units / s² for the yank (the pull's first fReelYankTime; on the L's way: from the Lift's end)
		float reelYankTime = 0.15f;      // fReelYankTime: s
		float reelYankOver = 0.2f;       // fReelYankOver: the yank's peak this share over the pace, back to it over 0.3 s
		float reelBrake = 4500.f;        // fReelBrake: units / s² into the hang point under the lip (an even brake down to 350 there)
		int   fireKey = 45;          // iFireKey (12-06): the keyboard's LB + RB (45 = X - G / H are the knife / smoke keys in the release; a mouse button 256 + its number; 0 none)
		float searchFar = 0.25f;     // fLedgeSearchPerDist: the crosshair's wall climbed for its top fLedgeSearch + this x its distance (1500 at most)
	};
	Cfg g_gc;

	// [Grapple] bNotify 1; always in the log
	void GrappleNote(const char* a_text)
	{
		if (g_gc.notify)
			PlayerNote(a_text);
		else
			SKSE::log::info("note (not shown, [Grapple] bNotify 0): {}", a_text);
	}
	int g_furnTestIni = 0;   // 11-24 [GrappleTest] iFurnTest: the furniture experiment (grapple_test.inc), 0 off

	void LoadConfig(const char* p)
	{
		g_gc.on = ReadI("Grapple", "bEnable", 1, p) != 0;
		g_gc.icon = ReadI("Grapple", "bShowIcon", 1, p) != 0;
		g_gc.range = std::clamp(ReadF("Grapple", "fMaxRange", 5000.f, p), 300.f, 8000.f);
		g_gc.reach = std::clamp(ReadF("Grapple", "fMaxReach", 3500.f, p), 200.f, 6000.f);
		g_gc.minRise = std::clamp(ReadF("Grapple", "fMinRise", 200.f, p), 50.f, 1000.f);
		g_gc.maxRise = std::clamp(ReadF("Grapple", "fMaxRise", 4000.f, p), g_gc.minRise + 50.f, 6000.f);
		g_gc.search = std::clamp(ReadF("Grapple", "fLedgeSearch", 400.f, p), 60.f, 1500.f);
		g_gc.cone = std::clamp(ReadF("Grapple", "fAimCone", 24.f, p), 0.f, 40.f);
		g_gc.window = std::clamp(ReadF("Grapple", "fChordWindow", 0.12f, p), 0.03f, 0.4f);
		g_gc.lbWindow = std::clamp(ReadF("Grapple", "fChordWindowLB", 0.3f, p), 0.03f, 1.f);
		g_gc.iconScale = std::clamp(ReadF("Grapple", "fIconScale", 1.2f, p), 0.2f, 5.f);
		g_gc.overhang = std::clamp(ReadF("Grapple", "fMaxOverhang", 150.f, p), 0.f, 300.f);
		g_gc.bigLedge = std::clamp(ReadF("Grapple", "fMaxLedgeOut", 150.f, p), 25.f, 500.f);
		g_gc.hookSpeed = std::clamp(ReadF("Grapple", "fHookSpeed", 6000.f, p), 500.f, 30000.f);
		g_gc.reelSpeed = std::clamp(ReadF("Grapple", "fReelSpeed", 1200.f, p), 100.f, 3000.f);   // 11-30 750 -> 1200
		g_gc.reelAccel = std::clamp(ReadF("Grapple", "fReelAccel", 5000.f, p), 200.f, 20000.f);   // 11-30 3000 -> 5000
		g_gc.hangOut = std::clamp(ReadF("Grapple", "fHangOut", 40.f, p), 25.f, 70.f);
		g_gc.hangDrop = std::clamp(ReadF("Grapple", "fHangDrop", 100.f, p), 35.f, 125.f);
		g_gc.topTime = std::clamp(ReadF("Grapple", "fTopTime", 0.45f, p), 0.15f, 2.f);
		g_gc.waitTime = std::clamp(ReadF("Grapple", "fWaitTime", 6.f, p), 0.5f, 60.f);
		g_gc.overhead = ReadI("Grapple", "bOverhead", 1, p) != 0;
		g_gc.overReach = std::clamp(ReadF("Grapple", "fOverheadReach", 2000.f, p), 60.f, 2000.f);
		g_gc.walkTime = std::clamp(ReadF("Grapple", "fWalkTime", 7.f, p), 0.3f, 8.f);
		g_gc.winchSpeed = std::clamp(ReadF("Grapple", "fWinchSpeed", 260.f, p), 50.f, 2000.f);
		g_gc.lowerSpeed = std::clamp(ReadF("Grapple", "fLowerSpeed", 350.f, p), 50.f, 2000.f);
		g_gc.swing = ReadI("Grapple", "bSwing", 0, p) != 0;
		g_gc.swingG = std::clamp(ReadF("Grapple", "fSwingGravity", 2600.f, p), 300.f, 20000.f);
		g_gc.bridge = ReadI("Grapple", "bBridge", 1, p) != 0;   // 11-23 c
		g_gc.bridgeMin = std::clamp(ReadF("Grapple", "fBridgeMin", 300.f, p), 150.f, 3000.f);
		g_gc.bridgeMax = std::clamp(ReadF("Grapple", "fBridgeMax", 5000.f, p), g_gc.bridgeMin + 100.f, 8000.f);
		g_gc.zipSpeed = std::clamp(ReadF("Grapple", "fZipSpeed", 450.f, p), 100.f, 2000.f);
		g_gc.zipMax = std::clamp(ReadF("Grapple", "fZipMax", 1100.f, p), g_gc.zipSpeed, 4000.f);
		g_gc.bridgeKeep = std::clamp(ReadF("Grapple", "fBridgeKeep", 30.f, p), 0.f, 600.f);
		g_gc.bridgeHang = ReadI("Grapple", "bBridgeHang", 0, p) != 0;
		g_gc.bridgeHop = ReadI("Grapple", "bBridgeHop", 1, p) != 0;
		g_gc.bridgeHopIn = std::clamp(ReadF("Grapple", "fBridgeHopIn", 45.f, p), 20.f, 200.f);
		g_gc.bridgeOffHold = std::clamp(ReadF("Grapple", "fBridgeOffHold", 0.5f, p), 0.15f, 2.f);   // 11-25 night
		g_gc.ascentFurn = ReadI("Grapple", "bAscentFurniture", 0, p) != 0;
		SKSE::log::info("grapple: on a bridge Y held {:.2f} s = off it (a tap: a jump on it); the way up in a furniture state {}", g_gc.bridgeOffHold, g_gc.ascentFurn);
		g_gc.noColAscent = ReadI("Grapple", "bAscentNoCollision", 1, p) != 0;
		g_gc.quiet = ReadI("Grapple", "bQuiet", 1, p) != 0;
		g_gc.rappel = ReadI("Grapple", "bRappel", 1, p) != 0;
		g_gc.rappelSpeed = std::clamp(ReadF("Grapple", "fRappelSpeed", 380.f, p), 80.f, 2000.f);
		g_gc.rapTailLen = std::clamp(ReadF("Grapple", "fRappelTailLen", 200.f, p), 0.f, 4000.f);   // 12-07
		g_gc.vaultCrouch = std::clamp(ReadF("Grapple", "fVaultCrouchHold", 0.35f, p), 0.f, 2.f);
		g_gc.topStaySneak = ReadI("Grapple", "bTopStaySneak", 1, p) != 0;   // 12-09
		SKSE::log::info("grapple: over the top {}", g_gc.topStaySneak ? "crouched and kept so (up with the sneak key)" : "as fVaultCrouchHold says");
		g_gc.notify = ReadI("Grapple", "bNotify", 0, p) != 0;   // 12-09
		SKSE::log::info("grapple: messages {}", g_gc.notify ? "on screen and in the log" : "in the log only (bNotify 0)");
		SKSE::log::info("grapple: the rappel's tail {:.0f} (0: to the ground), over the top crouched {:.2f} s first (0: off)", g_gc.rapTailLen, g_gc.vaultCrouch);
		g_gc.sndFire = std::clamp(ReadF("Grapple", "fSoundFire", 1.f, p), 0.f, 1.f);   // 11-24
		g_gc.sndBite = std::clamp(ReadF("Grapple", "fSoundBite", 1.f, p), 0.f, 1.f);
		g_gc.sndPull = std::clamp(ReadF("Grapple", "fSoundPull", 1.f, p), 0.f, 1.f);
		g_gc.sndSlide = std::clamp(ReadF("Grapple", "fSoundSlide", 1.f, p), 0.f, 1.f);
		g_gc.headLook = ReadI("Grapple", "bHeadLook", 1, p) != 0;   // 11-24
		g_gc.leanK = std::clamp(ReadF("Grapple", "fRopeLean", 0.6f, p), 0.f, 1.f);   // 11-25
		g_gc.leanMax = std::clamp(ReadF("Grapple", "fRopeLeanMax", 35.f, p), 0.f, 80.f);
		g_gc.markHold = std::clamp(ReadF("Grapple", "fMarkHold", 0.3f, p), 0.f, 2.f);   // 11-25
		g_gc.markSwitch = std::clamp(ReadF("Grapple", "fMarkSwitch", 3.f, p), 0.f, 20.f);
		g_gc.chordGrace = std::clamp(ReadF("Grapple", "fChordGrace", 0.5f, p), 0.f, 2.f);
		g_gc.wallKick = ReadI("Grapple", "bWallKick", 1, p) != 0;
		g_gc.refall = ReadI("Grapple", "bAscentRefall", 1, p) != 0;
		g_gc.kick2At = std::clamp(ReadF("Grapple", "fKickTwoAt", 350.f, p), 100.f, 3000.f);
		g_gc.kick3At = std::clamp(ReadF("Grapple", "fKickThreeAt", 650.f, p), g_gc.kick2At, 6000.f);
		g_gc.kickPush = std::clamp(ReadF("Grapple", "fKickPushOut", 1.f, p), 0.5f, 3.f);   // 12-05 (12-06 the default off)
		g_gc.kickSpread = ReadI("Grapple", "bKickSpread", 1, p) != 0;                     // 12-05 (on by default)
		g_gc.ropePhys = ReadI("Grapple", "bRopePhysics", 1, p) != 0;
		g_gc.ropeSag = std::clamp(ReadF("Grapple", "fRopeSag", 0.002f, p), 0.f, 0.05f);
		g_gc.ropeSlack = std::clamp(ReadF("Grapple", "fRopeThrowSlack", 0.03f, p), 0.f, 0.3f);
		SKSE::log::info("grapple: the rope - physics {}, sag {:.3f}, the throw's slack {:.2f}", g_gc.ropePhys, g_gc.ropeSag, g_gc.ropeSlack);
		SKSE::log::info("grapple: the wall kicks - pushed off x {:.2f}, spread {}", g_gc.kickPush, g_gc.kickSpread);
		g_gc.reelLong = std::clamp(ReadF("Grapple", "fReelSpeedLong", 2200.f, p), 100.f, 5000.f);   // 11-30 1500 -> 2200
		g_gc.reelYankAccel = std::clamp(ReadF("Grapple", "fReelYankAccel", 14000.f, p), 1000.f, 60000.f);   // 11-30
		g_gc.reelYankTime = std::clamp(ReadF("Grapple", "fReelYankTime", 0.15f, p), 0.f, 1.f);
		g_gc.reelYankOver = std::clamp(ReadF("Grapple", "fReelYankOver", 0.2f, p), 0.f, 1.f);
		g_gc.reelBrake = std::clamp(ReadF("Grapple", "fReelBrake", 4500.f, p), 500.f, 30000.f);
		SKSE::log::info("grapple: the pull {:.0f} / s ({:.0f} on a long way), from a stop {:.0f} / s2, the yank {:.0f} / s2 for {:.2f} s up to {:.0f}% over, "
			"braked into the top at {:.0f} / s2", g_gc.reelSpeed, g_gc.reelLong, g_gc.reelAccel, g_gc.reelYankAccel, g_gc.reelYankTime, g_gc.reelYankOver * 100.f,
			g_gc.reelBrake);
		g_gc.searchFar = std::clamp(ReadF("Grapple", "fLedgeSearchPerDist", 0.25f, p), 0.f, 1.f);
		g_gc.fireKey = std::clamp(ReadI("Grapple", "iFireKey", 45, p), 0, 271);   // 12-06
		g_gc.padHold = PadOr(ReadI("Grapple", "iPadHold", 274, p), 274);   // 3.0.1
		g_gc.padFire = PadOr(ReadI("Grapple", "iPadFire", 275, p), 275);
		g_gc.padBridge = PadOr(ReadI("Grapple", "iPadBridge", 278, p), 278);
		g_gc.padDrop = PadOr(ReadI("Grapple", "iPadDrop", 279, p), 279);
		hbui::g_padRope[0] = g_gc.padHold;
		hbui::g_padRope[1] = g_gc.padFire;
		SKSE::log::info("grapple: the keyboard's fire key {}, the gamepad's {} + {}", g_gc.fireKey, PadShort(g_gc.padHold), PadShort(g_gc.padFire));
		g_furnTestIni = 0;   // 11-24 the furniture experiment (grapple_test.inc)
		g_gc.hudMark = ReadI("GrappleHud", "bHudMark", 1, p) != 0;
		g_gc.markSize = std::clamp(ReadF("GrappleHud", "fMarkSize", 15.f, p), 4.f, 60.f);
		g_gc.markAlpha = std::clamp(ReadF("GrappleHud", "fMarkAlpha", 0.9f, p), 0.1f, 1.f);
		g_gc.keys = ReadI("GrappleHud", "bPromptKeys", 1, p) != 0;
		g_gc.keysAfter = std::clamp(ReadF("GrappleHud", "fKeysAfter", 0.15f, p), 0.f, 3.f);
		g_gc.markShow = std::clamp(ReadI("GrappleHud", "iMarkShow", 1, p), 0, 2);   // 12-07
		g_gc.markDim = std::clamp(ReadF("GrappleHud", "fMarkDimAlpha", 0.4f, p), 0.f, 1.f);
		g_gc.revealTime = std::clamp(ReadF("GrappleHud", "fMarkRevealTime", 0.12f, p), 0.f, 1.f);
		g_gc.revealKey = std::clamp(ReadI("GrappleHud", "iMarkRevealKey", 0, p), 0, 271);
		SKSE::log::info("grapple: the mark {} (dimmed to {:.2f}, {:.2f} s), the keyboard's key to show it {}",
			g_gc.markShow == 0 ? "always shown" : g_gc.markShow == 1 ? "dimmed till LB is held" : "hidden till LB is held", g_gc.markDim, g_gc.revealTime,
			g_gc.revealKey > 0 ? std::to_string(g_gc.revealKey) : std::string("Sprint"));
		SKSE::log::info("grapple: the mark on the HUD {} (size {:.0f}, alpha {:.2f}, keys {} after {:.2f} s)", g_gc.hudMark, g_gc.markSize, g_gc.markAlpha, g_gc.keys,
			g_gc.keysAfter);
		SKSE::log::info("grapple: {} (range {:.0f}, reach {:.0f}, rise {:.0f}-{:.0f}, search {:.0f}, cone {:.1f}, chord {:.2f} s)", g_gc.on ? "on" : "OFF",
			g_gc.range, g_gc.reach, g_gc.minRise, g_gc.maxRise, g_gc.search, g_gc.cone, g_gc.window);
		SKSE::log::info("grapple: over the head to {:.0f} (a walk of {:.1f} s at most), kicked twice from {:.0f} up / three times from {:.0f}, the long pull {:.0f}, "
			"the fall re-entered {}", g_gc.overReach, g_gc.walkTime, g_gc.kick2At, g_gc.kick3At, g_gc.reelLong, g_gc.refall);
	}

	// ---- rays --------------------------------------------------------------------------------------------------------------
	struct Hit
	{
		RE::NiPoint3  p, n;   // where, and the surface's normal there
		RE::COL_LAYER layer = RE::COL_LAYER::kUnidentified;
		bool          actor = false;
	};

	// as RayHit (the line of sight's layer, the player left out), with the normal and what was hit
	bool Ray(RE::PlayerCharacter* pc, const RE::NiPoint3& a, const RE::NiPoint3& b, Hit& h)
	{
		auto* cell = pc->GetParentCell();
		auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world)
			return false;
		const float     sc = RE::bhkWorld::GetWorldScale();
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(a.x * sc, a.y * sc, a.z * sc, 0.f);
		pick.rayInput.to = RE::hkVector4(b.x * sc, b.y * sc, b.z * sc, 0.f);
		RE::CFilter own{};
		pc->GetCollisionFilterInfo(own);
		pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
		world->PickObject(pick);
		if (!pick.rayOutput.HasHit())
			return false;
		h.p = a + (b - a) * pick.rayOutput.hitFraction;
		float nv[4];
		_mm_storeu_ps(nv, pick.rayOutput.normal.quad);
		h.n = { nv[0], nv[1], nv[2] };
		const float len = h.n.Length();
		if (len > 1e-4f)
			h.n = h.n / len;
		h.layer = RE::COL_LAYER::kUnidentified;
		h.actor = false;
		if (auto* c = pick.rayOutput.rootCollidable) {
			h.layer = c->GetCollisionLayer();
			auto* ref = RE::TESHavokUtilities::FindCollidableRef(*c);
			h.actor = ref && ref->As<RE::Actor>();
		}
		return true;
	}

	// what a hook may bite: buildings, rock, the ground, a big tree, a gate / bridge (not people, clutter, glass, water, invisible walls)
	bool Biteable(RE::COL_LAYER l)
	{
		using L = RE::COL_LAYER;
		return l == L::kStatic || l == L::kAnimStatic || l == L::kTerrain || l == L::kGround || l == L::kTrees;
	}

	const char* LayerName(RE::COL_LAYER l)
	{
		using L = RE::COL_LAYER;
		switch (l) {
		case L::kStatic: return "static";
		case L::kAnimStatic: return "anim static";
		case L::kTerrain: return "terrain";
		case L::kGround: return "ground";
		case L::kTrees: return "tree";
		case L::kClutter: return "clutter";
		case L::kProps: return "props";
		case L::kTransparent: return "transparent";
		case L::kWater: return "water";
		case L::kInvisibleWall: return "invisible wall";
		case L::kBiped: return "biped";
		case L::kCharController: return "character";
		default: return "other";
		}
	}

	inline RE::NiPoint3 Flat(const RE::NiPoint3& v)
	{
		RE::NiPoint3 f{ v.x, v.y, 0.f };
		const float  l = f.Length();
		return l > 1e-4f ? f / l : RE::NiPoint3{};
	}

	inline float FlatDist(const RE::NiPoint3& a, const RE::NiPoint3& b) { return std::hypot(a.x - b.x, a.y - b.y); }

	// ---- the edge ---------------------------------------------------------------------------------------------------------
	struct Edge
	{
		bool          ok = false;
		RE::NiPoint3  lip;        // the top's edge, on the wall's face
		RE::NiPoint3  out;        // flat, out of the wall (the side the player is on)
		RE::NiPoint3  feet;       // where the player stood when the wall below was read
		float         rise = 0.f, flat = 0.f;
		float         overhang = 0.f;   // the lip over the wall below it (+ = sticks out)
		float         ledgeOut = 0.f;   // the farthest thing on the wall below sticking out past the lip
		int           kicks = 0;        // ledges on the way up to push off (stage 4)
		std::array<float, 128> prof{};  // the wall's face past the lip's plane (+ = out), every 20 down from 20 under the lip
		int           profN = 0;
		RE::COL_LAYER layer = RE::COL_LAYER::kUnidentified;
		const char*   why = "";
		double        at = -10.;
		bool          overhead = false;   // 11-23 found over the player's head, not under the crosshair (the prompt at the top of the screen; a walk out first)
		// 11-23 c
		RE::NiPoint3  from;               // where the shot goes from: the feet now, or a spot walked to first (the way up checked from there)
		bool          walk = false;       // ... walked to first
		int           tops = 0;           // the way up: lower tops on the way (the highest one taken - these pushed off)
		bool          bridge = false;     // a rope bridge's far end (lip, out: its own), not a way up
		RE::NiPoint3  nearLip, nearOut;   // ... the near edge (at its top's height) and flat out from it over the drop
		RE::NiPoint3  ra, rb;             // ... the rope's ends: pinned at the near lip, the bite at the far one
		bool          pinFeet = false;
		RE::NiPoint3  jumpAt;             // ... where the jump off the edge goes from (kBrStandBack behind the near lip)
		RE::NiPoint3  rbStake;           // 11-25 ... the far end's rope over its lip into the ground here (the hook flies to it)
		bool          rappel = false;     // 11-24 a rappel down from the edge here (lip, out: over the drop; grapple_rappel.inc)
		RE::NiPoint3  rapBottom;          // ... the ground under it
		float         shifted = 0.f;      // 11-24 QA: the hook point moved along the edge this far (StandSpot: the line blocked at the lip)
	};

	const RE::NiPoint3 kUp{ 0.f, 0.f, 1.f };
	constexpr float kTopN = 0.55f;
	constexpr float kProbeIn = 150.f;   // 11-23 QA: the wall under the lip looked for this far behind the lip's plane (was 30: an eave over a set-back wall read 30)

	// from a point the crosshair is on to the edge it belongs to. A wall: up it in steps until the ray into it finds nothing
	// (or finds it set back), then down onto its top. A top: back toward the player until it drops away
	bool FindLip(RE::PlayerCharacter* pc, const Hit& h, const RE::NiPoint3& feet, Edge& e, float a_search = -1.f)
	{
		Hit t;
		if (h.n.z >= kTopN) {   // a top: its edge on the player's side
			e.out = Flat(feet - h.p);
			if (e.out.SqrLength() < 0.5f) {
				e.why = "on top of it";
				return false;
			}
			float good = 0.f, bad = -1.f, topZ = h.p.z;
			for (float s = 12.f; s <= 360.f; s += 12.f) {
				const auto q = h.p + e.out * s;
				if (Ray(pc, q + kUp * 40.f, q - kUp * 60.f, t) && t.p.z > topZ - 35.f && t.n.z >= kTopN) {
					good = s;
					topZ = t.p.z;
				} else {
					bad = s;
					break;
				}
			}
			if (bad < 0.f) {
				e.why = "no edge on this top toward the player";
				return false;
			}
			for (int i = 0; i < 3; ++i) {   // the edge between good and bad
				const float s = 0.5f * (good + bad);
				const auto  q = h.p + e.out * s;
				if (Ray(pc, q + kUp * 40.f, q - kUp * 60.f, t) && t.p.z > topZ - 35.f && t.n.z >= kTopN)
					good = s;
				else
					bad = s;
			}
			e.lip = h.p + e.out * good;
			e.lip.z = topZ;
			// the wall under the lip: its own facing, when there is one close under it
			if (Ray(pc, e.lip + e.out * 50.f - kUp * 30.f, e.lip - e.out * 40.f - kUp * 30.f, t) && std::abs(t.n.z) < 0.5f) {
				const auto o = Flat(t.n);
				if (o.Dot(e.out) > 0.5f)
					e.out = o;
			}
			e.layer = h.layer;
			return true;
		}
		if (std::abs(h.n.z) < 0.5f) {   // a wall: up to its top
			e.out = Flat(h.n);
			if (e.out.Dot(feet - h.p) < 0.f) {
				e.why = "the wall's far side";
				return false;
			}
			float gapAt = -1.f;
			const float search = a_search > 0.f ? a_search : g_gc.search;   // 11-23 c: farther up for a top over a top (Chain)
			const float stepU = search > 400.f ? 40.f : 20.f;   // 11-24 night: a long climb (a far wall, a top over a top) in 40s - half the rays
			for (float u = 10.f; u <= search; u += stepU) {
				const auto c = h.p + kUp * u;
				if (!Ray(pc, c + e.out * 30.f, c - e.out * 30.f, t) || (t.p - c).Dot(e.out) < -25.f) {
					gapAt = u;
					break;
				}
			}
			if (gapAt < 0.f) {
				e.why = "no top within fLedgeSearch";
				return false;
			}
			const auto in = h.p - e.out * 25.f;
			if (!Ray(pc, in + kUp * (gapAt + 5.f), in + kUp * (gapAt - std::max(60.f, stepU + 25.f)), t) || t.n.z < kTopN) {
				e.why = "the top is not flat";
				return false;
			}
			e.lip = h.p;
			e.lip.z = t.p.z;
			e.layer = t.layer;
			return true;
		}
		e.why = h.n.z < 0.f ? "an underside" : "a slope";
		return false;
	}

	// first 5 readings (100 under it) at least. A hump of the ground, an eave whose wall stands far back, a tree's crown: not one
	bool WallUnder(const Edge& e)
	{
		int n = 0, found = 0;
		for (int i = 0; i < e.profN && i < 5; ++i, ++n)
			found += e.prof[i] > -kProbeIn + 1.f;
		return n == 0 || found >= 2;
	}

	// fine on a building (static) 300 up or more - PlanActs finds nothing in reach to kick, a straight pull. The ground's humps, trees, low ones
	// still not (the 11-24 false hooks on flat ground)
	bool WallOk(const Edge& e)
	{
		if (WallUnder(e))
			return true;
		return (e.layer == RE::COL_LAYER::kStatic || e.layer == RE::COL_LAYER::kAnimStatic) && e.rise >= 300.f;
	}

	// the rest: a place to stand on the top, room over it, the player under it and within reach, the rope's line open, the wall below passable
	bool CheckEdge(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, Edge& e, const Edge* a_prev, bool a_noRope = false)
	{
		Hit t;
		if (!Biteable(e.layer)) {
			e.why = "not something a hook bites";
			return false;
		}
		e.rise = e.lip.z - feet.z;
		e.flat = FlatDist(e.lip, feet);
		if (e.rise < g_gc.minRise) {
			e.why = "too low (a jump)";
			return false;
		}
		if (e.rise > g_gc.maxRise || e.flat > g_gc.reach) {
			e.why = "too far";
			return false;
		}
		if (e.flat > 600.f && e.rise < 0.364f * e.flat) {
			e.why = "too shallow for a way up (a bridge's, from an edge)";
			return false;
		}
		{
			// slope to 57 deg (was 45), 130 of room over it (crouched; was 170)
			bool stood = false, roomy = false;
			for (const float in : { 40.f, 25.f, 70.f, 100.f }) {
				const auto stand = e.lip - e.out * in;
				if (!Ray(pc, stand + kUp * 50.f, stand - kUp * 50.f, t) || std::abs(t.p.z - e.lip.z) > 40.f || t.n.z < kTopN)
					continue;
				stood = true;
				if (!Ray(pc, t.p + kUp * 10.f, t.p + kUp * 130.f, t)) {
					roomy = true;
					break;
				}
			}
			if (!stood || !roomy) {
				e.why = stood ? "no room over the top" : "nowhere to stand on top";
				return false;
			}
		}
		{   // a real drop past the lip (not the brow of a gentle slope)
			const auto o = e.lip + e.out * 25.f;
			if (Ray(pc, o + kUp * 5.f, o - kUp * 100.f, t)) {
				e.why = "no drop at the edge";
				return false;
			}
		}
		if (!a_noRope) {   // the rope's line, from the chest to just outside the lip (11-23 over the head: StandSpot finds where it is open)
			const auto chest = feet + kUp * 110.f;
			const auto bite = e.lip + e.out * 8.f + kUp * 4.f;
			if (Ray(pc, chest, bite, t) && t.p.GetDistance(bite) > 80.f) {   // 11-24 within 80: the lip itself (was 40)
				e.why = "the rope's line is blocked";
				return false;
			}
		}
		// the wall under the lip, down to the player's level: what sticks out (kicks / blocks), how far the lip hangs over. The same edge as
		// last time, from about the same spot: its reading kept (this is up to 125 rays)
		if (a_prev && a_prev->ok && a_prev->lip.GetDistance(e.lip) < 30.f && a_prev->feet.GetDistance(feet) < 30.f) {
			e.kicks = a_prev->kicks;
			e.overhang = a_prev->overhang;
			e.ledgeOut = a_prev->ledgeOut;
			e.prof = a_prev->prof;
			e.profN = a_prev->profN;
			e.feet = feet;
			if (!WallOk(e)) {
				e.why = "no wall under the lip";
				return false;
			}
			e.why = "";
			return true;
		}
		e.feet = feet;
		e.kicks = 0;
		e.overhang = 0.f;
		e.ledgeOut = 0.f;
		e.profN = 0;
		bool        inLedge = false;
		const float bottom = std::max(feet.z + 40.f, e.lip.z - g_gc.maxRise);
		int         n = 0;
		for (float z = e.lip.z - 20.f; z >= bottom && n < 125; z -= 20.f, ++n) {
			RE::NiPoint3 c = e.lip;
			c.z = z;
			const auto from = c + e.out * 90.f;
			float      off = -kProbeIn;   // the wall's face here past the lip's plane (+ = out); nothing found: set back kProbeIn or more
			if (Ray(pc, from, c - e.out * kProbeIn, t))
				off = (t.p - c).Dot(e.out);
			if (e.profN < static_cast<int>(e.prof.size()))
				e.prof[e.profN++] = off;
			if (e.lip.z - z <= 120.f)
				e.overhang = std::max(e.overhang, -off);
			e.ledgeOut = std::max(e.ledgeOut, off);
			const bool ledge = off > 25.f;
			if (ledge && !inLedge)
				++e.kicks;
			inLedge = ledge;
		}
		if (e.overhang > g_gc.overhang) {
			e.why = "the lip hangs out too far";
			return false;
		}
		if (e.ledgeOut > g_gc.bigLedge) {
			e.why = "something big sticks out on the way up";
			return false;
		}
		if (!WallOk(e)) {
			e.why = "no wall under the lip";
			return false;
		}
		e.why = "";
		return true;
	}

	// ---- the aim ------------------------------------------------------------------------------------------------------------
	struct Reject   // 11-24 the last look's turned-down candidates (the log when LB + RB finds nothing to hook)
	{
		RE::NiPoint3 p;
		std::string  why;
	};
	std::vector<Reject> g_rejects;
	std::atomic<bool>   g_whyReq{ false };   // the input: LB + RB with nothing to hook - say why (the main thread)
	Edge   g_edge;               // the edge the crosshair is on now (ok = there is one)
	Edge   g_lastBad;            // why the last look found none (the log)
	double g_lookAt = -10.;
	bool   g_logged = false;     // the current edge was written to the log
	double g_logAt = -10.;       // the last such line
	double g_flashUntil = -1.;   // the mark grown for a moment: the chord was taken

	bool CanAim(RE::PlayerCharacter* pc)
	{
		auto* cm = RE::ControlMap::GetSingleton();
		if (!g_gc.on || !pc || !pc->Get3D(false) || !cm || !ThrowInGame() || !cm->IsFightingControlsEnabled())
			return false;
		if (!GrappleEarned())
			return false;
		if (!WearsBracer(pc) || pc->IsOnMount() || pc->IsInKillMove() || g_killActive || g_airBusy || g_airRun.state != 0)
			return false;
		auto* st = pc->AsActorState();
		return st->GetSitSleepState() == RE::SIT_SLEEP_STATE::kNormal && !st->IsSwimming();
	}

	bool AscentPick(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, Edge& e);                    // 11-23 c (below BuildPath)
	bool StandSpotAt(RE::PlayerCharacter* pc, const Edge& e, const RE::NiPoint3& feet, RE::NiPoint3& a_out, bool& a_walk,
		const std::function<bool(const RE::NiPoint3&)>& a_ok);                                      // 11-24 (below StandSpot)
	bool FindBridgeAt(RE::PlayerCharacter* pc, const Edge& f, const RE::NiPoint3& feet, Edge& e);   // 11-23 c (grapple_bridge.inc); 11-24 from the lip found
	// the shot only from a point on its rope (StandSpotAt), no bridge, no rappel; the bridge kept under the feet until pulled off it (StartReel)
	bool g_bridgeLook = false;
	bool g_airLook = false;
	bool g_wbKeep = false;
	bool BridgeRopeAt(const RE::NiPoint3& a_feet, float a_off, RE::NiPoint3& a_out);   // grapple_bridge.inc
	void WorldDestroy();                                                                 // ...
	void BridgeLookStart(RE::PlayerCharacter* pc);                                                   // 11-23 c: the near edge, once a look

	bool LookFor(RE::PlayerCharacter* pc, Edge& a_out)
	{
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		if (!root)
			return false;
		const auto eye = root->world.translate;
		const auto fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
		const auto rgt = root->world.rotate * RE::NiPoint3{ 1.f, 0.f, 0.f };
		const auto upv = root->world.rotate * RE::NiPoint3{ 0.f, 0.f, 1.f };
		const auto feet = pc->GetPosition();
		const float len = std::max(g_gc.range, g_gc.bridge ? g_gc.bridgeMax + 500.f : 0.f) + eye.GetDistance(feet);   // 11-24 a bridge reaches farther
		// crosshair wider - now it has to be right on a spot". Three rings (1/8, 7/24, 1/2 of fAimCone, default 24 deg: 3, 7, 12 deg) of 6, 8, 10
		// rays; the crosshair and the first ring every look, the outer two by turns (the rays' cost); a ray landing where an earlier one of this
		// look did (40) is not looked at again
		static int  outer = 0;
		outer ^= 1;
		const float half = g_gc.cone * 0.5f * 3.14159265f / 180.f;
		std::vector<RE::NiPoint3> dirs{ fwd };
		const auto ring = [&](float a_frac, int a_n) {
			const float c = std::tan(half * a_frac);
			for (int k = 0; k < a_n; ++k) {
				const float a = static_cast<float>(k) * 6.2831853f / static_cast<float>(a_n) + a_frac;   // the rings turned against each other
				auto        d = fwd + rgt * (c * std::cos(a)) + upv * (c * std::sin(a));
				dirs.push_back(d / d.Length());
			}
		};
		if (g_gc.cone > 0.f) {
			ring(0.1f, 4);
			ring(0.25f, 6);
			if (outer)
				ring(0.58f, 8);
			else
				ring(1.f, 10);
		}
		Edge                      bad;
		std::vector<RE::NiPoint3> seen;
		g_rejects.clear();
		const auto reject = [&](const RE::NiPoint3& p, std::string w) {
			if (g_rejects.size() < 6)
				g_rejects.push_back({ p, std::move(w) });
		};
		if (!g_bridgeLook && !g_airLook)   // 11-25 night: on a bridge / in the air - no bridge / rappel from there
			BridgeLookStart(pc);
		for (std::size_t k = 0; k < dirs.size(); ++k) {
			Hit h;
			if (!Ray(pc, eye, eye + dirs[k] * len, h)) {
				if (k == 0)
					bad.why = "the crosshair is on the sky";
				continue;
			}
			if (h.actor) {
				if (k == 0)
					bad.why = "the crosshair is on someone";
				continue;
			}
			bool again = false;
			for (const auto& p : seen)
				again = again || p.GetDistance(h.p) < 40.f;
			if (again)
				continue;
			seen.push_back(h.p);
			Edge e;
			// and the inner ring's climbed farther up it (fLedgeSearch + fLedgeSearchPerDist x the distance, 1500 at most)
			const float sr = k < 5 ? std::min(1500.f, g_gc.search + g_gc.searchFar * eye.GetDistance(h.p)) : -1.f;
			if (!FindLip(pc, h, feet, e, sr)) {
				if (k == 0)
					bad = e;
				reject(h.p, fmt::format("{} ({})", e.why, LayerName(h.layer)));
				continue;
			}
			const Edge lip = e;   // as found (the pick below turns it into the top it settles on)
			if (AscentPick(pc, feet, e)) {   // 11-23 c: the highest top, the way checked (else no mark)
				e.ok = true;
				e.at = g_now;
				a_out = e;
				return true;
			}
			Edge b;
			if (g_gc.bridge && !g_bridgeLook && !g_airLook && FindBridgeAt(pc, lip, feet, b)) {   // 11-23 c: not a way up - a bridge over to it?
				b.ok = true;
				b.at = g_now;
				a_out = b;
				return true;
			}
			reject(lip.lip, fmt::format("{:.0f} up: {}; a bridge: {}", lip.lip.z - feet.z, e.why, g_gc.bridge ? b.why : "off"));
			if (k == 0)
				bad = e;
		}
		g_lastBad = bad;
		return false;
	}

	// pressed, the player first walks a few steps out from the edge to where the hook will not catch, then shoots - as in Assassin's Creed") ----
	// where the shot goes from: the feet as they are when the rope's line is open there and they are not under the lip; else a spot out from the
	// lip (0.35 x the height, 120 - 300 off its plane; straight out, else 45 deg either way) with ground under it, nothing in the way there and the
	// line open from it. false: none
	// 11-24 a lip moved along the edge (the bite beside it when the rope's line is blocked): still a lip there - a top behind it, a drop before it
	bool LipHere(RE::PlayerCharacter* pc, const Edge& e, const RE::NiPoint3& lip)
	{
		Hit        t;
		const auto in = lip - e.out * 40.f;
		if (!Ray(pc, in + kUp * 50.f, in - kUp * 50.f, t) || std::abs(t.p.z - lip.z) > 40.f || t.n.z < kTopN)
			return false;
		const auto o = lip + e.out * 25.f;
		return !Ray(pc, o + kUp * 5.f, o - kUp * 100.f, t);
	}

	// goes up"). g_lookOver: LookOverhead's pick - a wall farther than a shot's spot is walked / run to first. WalkWay: ground all the way there
	// (no drop, no water, no step over 70 in 100), nothing in the way at the knees or the chest; the spot's ground height into a_to
	bool g_lookOver = false;
	bool WalkWay(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, RE::NiPoint3& a_to)
	{
		Hit g;
		if (!Ray(pc, a_to + kUp * 150.f, a_to - kUp * 250.f, g) || g.actor || g.n.z < 0.7f || g.layer == RE::COL_LAYER::kWater)
			return false;
		a_to.z = g.p.z;
		const int    n = std::max(1, static_cast<int>(FlatDist(a_from, a_to) / 100.f));
		RE::NiPoint3 prev = a_from;
		for (int i = 1; i <= n; ++i) {
			RE::NiPoint3 q = a_from + (a_to - a_from) * (static_cast<float>(i) / static_cast<float>(n));
			if (i < n) {
				if (!Ray(pc, RE::NiPoint3{ q.x, q.y, prev.z + 100.f }, RE::NiPoint3{ q.x, q.y, prev.z - 150.f }, g) || g.actor || g.n.z < 0.6f ||
					g.layer == RE::COL_LAYER::kWater)
					return false;   // a drop, water, too steep
				q.z = g.p.z;
			} else
				q = a_to;
			if (std::abs(q.z - prev.z) > 70.f)
				return false;
			Hit t;
			if (Ray(pc, prev + kUp * 45.f, q + kUp * 45.f, t) || Ray(pc, prev + kUp * 110.f, q + kUp * 110.f, t))
				return false;   // something in the way
			prev = q;
		}
		return true;
	}

	bool StandSpot(RE::PlayerCharacter* pc, Edge& e, RE::NiPoint3& a_out, bool& a_walk, const std::function<bool(const RE::NiPoint3&)>& a_ok = {})
	{
		const auto         feet = pc->GetPosition();
		const auto         lip0 = e.lip;
		const RE::NiPoint3 along{ e.out.y, -e.out.x, 0.f };
		// bite: the lip itself (was 40); blocked farther: the bite 30 / 60 along the edge either way (still a lip there) before giving up
		for (const float o : { 0.f, 30.f, -30.f, 60.f, -60.f }) {
			if (o != 0.f && !LipHere(pc, e, lip0 + along * o))
				continue;
			e.lip = lip0 + along * o;
			if (StandSpotAt(pc, e, feet, a_out, a_walk, a_ok)) {
				e.shifted = o;
				return true;
			}
		}
		e.lip = lip0;
		e.shifted = 0.f;
		return false;
	}

	bool StandSpotAt(RE::PlayerCharacter* pc, const Edge& e, const RE::NiPoint3& feet, RE::NiPoint3& a_out, bool& a_walk, const std::function<bool(const RE::NiPoint3&)>& a_ok)
	{
		const auto bite = e.lip + e.out * 8.f + kUp * 4.f;
		const auto lineOpen = [&](const RE::NiPoint3& f) {
			Hit t;
			return !(Ray(pc, f + kUp * 110.f, bite, t) && t.p.GetDistance(bite) > 80.f);
		};
		if (g_bridgeLook) {
			for (const float o : { 0.f, 60.f, -60.f, 120.f, -120.f, 180.f, -180.f, 240.f, -240.f, 300.f, -300.f }) {
				RE::NiPoint3 P;
				if (!BridgeRopeAt(feet, o, P) || (P - e.lip).Dot(e.out) < 30.f || !lineOpen(P) || (a_ok && !a_ok(P)))
					continue;
				a_out = P;
				a_walk = o != 0.f;
				return true;
			}
			return false;
		}
		if (g_airLook) {   // 11-25 late night: in the air - from where the player is only
			if ((feet - e.lip).Dot(e.out) >= 30.f && lineOpen(feet) && (!a_ok || a_ok(feet))) {
				a_out = feet;
				a_walk = false;
				return true;
			}
			return false;
		}
		const float dw = (feet - e.lip).Dot(e.out);
		if (g_lookOver && dw > std::clamp(0.35f * e.rise, 120.f, 300.f) + 150.f) {   // 11-24 night: over the head, far off - to beside it first
			const float        want = std::clamp(0.35f * e.rise, 120.f, 300.f);
			const RE::NiPoint3 along{ e.out.y, -e.out.x, 0.f };
			const float        side = std::clamp((feet - e.lip).Dot(along), -150.f, 150.f);
			for (const float o : { side, 0.f }) {   // out from the lip, on the feet's side of it first
				RE::NiPoint3 P = e.lip + e.out * want + along * o;
				P.z = feet.z;
				if (!WalkWay(pc, feet, P) || !lineOpen(P) || (a_ok && !a_ok(P)))
					continue;
				a_out = P;
				a_walk = true;
				return true;
			}
			return false;
		}
		if (dw >= 30.f && lineOpen(feet) && (!a_ok || a_ok(feet))) {
			a_out = feet;
			a_walk = false;
			return true;
		}
		const float want = std::clamp(0.35f * e.rise, 120.f, 300.f);
		for (const float ang : { 0.f, 0.785f, -0.785f }) {
			const float  c = std::cos(ang), sn = std::sin(ang);
			const RE::NiPoint3 dir{ e.out.x * c - e.out.y * sn, e.out.x * sn + e.out.y * c, 0.f };
			const float  step = std::clamp((want - dw) / std::max(dir.Dot(e.out), 0.5f), 60.f, 350.f);
			auto         P = feet + dir * step;
			Hit          g, t;
			if (!Ray(pc, P + kUp * 80.f, P - kUp * 120.f, g) || g.actor || g.n.z < 0.7f || std::abs(g.p.z - feet.z) > 60.f)
				continue;   // no ground there (a drop, water, a wall)
			P.z = g.p.z;
			if (Ray(pc, feet + kUp * 40.f, P + kUp * 40.f, t) || Ray(pc, feet + kUp * 110.f, P + kUp * 110.f, t))
				continue;   // something in the way there
			const auto mid = (feet + P) * 0.5f;
			if (!Ray(pc, mid + kUp * 60.f, mid - kUp * 120.f, g) || std::abs(g.p.z - feet.z) > 80.f)
				continue;   // a drop on the way
			if (!lineOpen(P) || (a_ok && !a_ok(P)))
				continue;
			a_out = P;
			a_walk = true;
			return true;
		}
		return false;
	}

	// rays up from the head in 8 ways (not behind the camera's way) at 4 slopes: a wall one meets (within fOverheadReach of the feet) is climbed to
	// its top (FindLip) and checked as the crosshair's would be, but for the rope's line (StandSpot). The one nearest the camera's way, then the lowest
	Edge   g_over;            // the last over-the-head look's edge (its wall's reading reused)
	double g_overAt = -10.;
	bool LookOverhead(RE::PlayerCharacter* pc, Edge& a_out)
	{
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		if (!root || (pc->IsInMidair() && !g_airLook))   // (11-25 late night: in the air too - from where the player is)
			return false;
		const auto feet = pc->GetPosition();
		const auto head = feet + kUp * 150.f;
		auto       camFwd = Flat(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f });
		if (camFwd.SqrLength() < 0.5f)
			camFwd = { std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
		struct Cand
		{
			Edge  e;
			float score;
		};
		std::vector<Cand>      cands;
		struct Keep
		{
			Edge   e;
			float  score = 0.f;
			double at = -10.;
			int    half = -1;
		};
		static Keep keep;   // 11-24 night: the other half of the ways' find (looked 0.3 s ago)
		// ways (was 8), from 25 deg up (was 55: a far wall is met low), walls to fOverheadReach (1200, was 250); half the ways each look (the
		// rays), the other half's find kept a look
		static constexpr float kSlopes[7] = { 0.44f, 0.61f, 0.79f, 0.96f, 1.26f, 1.40f, 1.48f };   // ~25, 35, 45, 55, 72, 80, 85 deg up
		const float            base = std::atan2(camFwd.x, camFwd.y);
		const float            top = std::min(g_gc.maxRise, 2500.f);
		static int             half = 0;
		half ^= 1;
		const bool keepOk = keep.half != half && g_now - keep.at < 0.65;
		for (int a = half; a < 12; a += 2) {
			const float        az = base + static_cast<float>(a) * 0.523599f;
			const RE::NiPoint3 hz{ std::sin(az), std::cos(az), 0.f };
			// still the first choice (the score)
			for (const float el : kSlopes) {
				const auto d = hz * std::cos(el) + kUp * std::sin(el);
				Hit        h;
				if (!Ray(pc, head, head + d * (top / std::sin(el)), h))
					continue;
				if (h.actor || FlatDist(h.p, feet) > g_gc.overReach)
					break;   // someone, or the wall this way too far: a steeper ray meets nothing nearer
				if (std::abs(h.n.z) >= 0.5f)
					continue;   // an underside (an eave, a balcony): steeper
				Edge e;
				if (!FindLip(pc, h, feet, e, std::min(1500.f, g_gc.search + g_gc.searchFar * head.GetDistance(h.p))))
					continue;   // no top within fLedgeSearch over this point: steeper meets it higher
				if (e.lip.z - feet.z < g_gc.minRise)
					continue;   // 11-24 night: a low one (a fence, a crate: the shallow rays meet those first) - steeper
				bool dup = false;
				for (auto& c : cands)
					dup = dup || c.e.lip.GetDistance(e.lip) < 60.f;
				if (!dup) {
					const auto  to = Flat(e.lip - feet);
					const float off = to.SqrLength() > 0.5f ? std::acos(std::clamp(to.Dot(camFwd), -1.f, 1.f)) : 0.f;
					cands.push_back({ e, off * 400.f + (e.lip.z - feet.z) + 0.3f * FlatDist(e.lip, feet) });   // 11-24 night: the nearer first too
				}
				break;
			}
		}
		std::sort(cands.begin(), cands.end(), [](const Cand& x, const Cand& y) { return x.score < y.score; });
		const int n = std::min<int>(3, static_cast<int>(cands.size()));
		for (int i = 0; i < n; ++i) {
			auto&        e = cands[i].e;
			RE::NiPoint3 P;
			bool         walk = false;
			(void)P;
			(void)walk;
			// 11-24 night: far from its wall - the way up checked from a spot out from it (walked to first: StandSpotAt under g_lookOver)
			RE::NiPoint3 f = feet;
			const float  want = std::clamp(0.35f * (e.lip.z - feet.z), 120.f, 300.f);
			if (!g_bridgeLook && !g_airLook && (feet - e.lip).Dot(e.out) > want + 150.f) {   // (11-25 night on a bridge: StandSpotAt walks along its rope)
				f = e.lip + e.out * want;
				Hit g;
				if (!Ray(pc, RE::NiPoint3{ f.x, f.y, feet.z + 150.f }, RE::NiPoint3{ f.x, f.y, feet.z - 250.f }, g) || g.actor || g.n.z < 0.7f)
					continue;   // no ground out from it
				f.z = g.p.z;
			}
			g_lookOver = true;
			const bool ok = AscentPick(pc, f, e);   // 11-23 c
			g_lookOver = false;
			if (ok) {
				e.ok = true;
				e.overhead = true;
				e.at = g_now;
				if (keepOk && keep.score < cands[i].score) {   // the other half's is the better one
					keep.e.at = g_now;
					g_over = keep.e;
					a_out = keep.e;
					return true;
				}
				keep = { e, cands[i].score, g_now, half };
				g_over = e;
				a_out = e;
				return true;
			}
			if (i == 0)
				g_lastBad = e;
		}
		if (keepOk) {
			keep.e.at = g_now;
			g_over = keep.e;
			a_out = keep.e;
			return true;
		}
		return false;
	}

	// ---- the mark ---------------------------------------------------------------------------------------------------------------
	RE::NiPointer<RE::NiAVObject> g_icon, g_icon2;   // 11-23 c g_icon2: the bridge's near end

	void HideDot(RE::NiPointer<RE::NiAVObject>& a_dot)
	{
		if (a_dot && a_dot->parent)
			a_dot->parent->DetachChild(a_dot.get());
		a_dot.reset();
	}
	void HideIcon()
	{
		HideDot(g_icon);
		HideDot(g_icon2);
	}

	void ShowDot(RE::PlayerCharacter* pc, RE::NiPointer<RE::NiAVObject>& a_dot, const RE::NiPoint3& at)
	{
		auto* parent = WorldParent(pc);
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* croot = cam ? cam->cameraRoot.get() : nullptr;
		if (!parent || !croot) {
			HideDot(a_dot);
			return;
		}
		if (!a_dot || a_dot->parent != parent) {
			HideDot(a_dot);
			auto* d = LoadModel("HiddenBlade\\throw\\aim_dot.nif");
			if (!d) {
				static bool warned = false;
				if (!warned)
					SKSE::log::warn("grapple: aim_dot.nif not loaded, no mark");
				warned = true;
				return;
			}
			d->name = "HiddenBlade_GrappleMark";
			parent->AttachChild(d, true);
			a_dot.reset(d);
		}
		// facing the camera (the dot is flat, its normal +Z)
		auto       z = croot->world.translate - at;
		const float zl = z.Length();
		z = zl > 1e-3f ? z / zl : RE::NiPoint3{ 0.f, -1.f, 0.f };
		auto x = kUp.Cross(z);
		if (x.SqrLength() < 1e-6f)
			x = { 1.f, 0.f, 0.f };
		x.Unitize();
		const auto y = z.Cross(x);
		const float grow = g_now < g_flashUntil ? 1.6f : 1.f;
		// far off it would be a speck: kept about the same size on screen past 600
		const float away = std::max(1.f, zl / 600.f);   // (not "far": windows.h makes it a macro)
		PlaceWorld(a_dot.get(), at, Axes(x, y, z), g_gc.iconScale * grow * away);
		RE::NiUpdateData ud{};
		a_dot->Update(ud);
	}

	void ShowIcon(RE::PlayerCharacter* pc, const Edge& e)   // a little out from the lip so the edge does not cut it; a bridge: its near end too
	{
		ShowDot(pc, g_icon, e.lip + e.out * 10.f + kUp * 12.f);
		if (e.bridge)
			ShowDot(pc, g_icon2, e.ra + kUp * 10.f);
		else
			HideDot(g_icon2);
	}

	double       g_markSince = -10.;              // this edge's mark up since (the ticks, the keys after fKeysAfter)
	RE::NiPoint3 g_markWas{ 1e9f, 0.f, 0.f };     // ... its point (another one: from the start again)
	double       g_firedAt = -10.;                // the shot: the mark shrinks 0.25 s
	RE::NiPoint3 g_firedP;
	int          g_firedKind = 0;

	bool HudMarkOn() { return g_gc.hudMark && hbui::MarkReady(); }

	// (Filter, the input's thread): pressed, and the time of its last pressed event (held events come every poll; 0.5 s without one = up)
	std::atomic<bool>   g_revPad{ false }, g_revKb{ false };
	std::atomic<double> g_revPadAt{ -10. }, g_revKbAt{ -10. };
	float               g_revealA = 0.f;   // 0 dim / hidden .. 1 full (main thread)
	double              g_revealT = -1.;
	bool                g_revealWas = false;

	double RevealClock() { return static_cast<double>(GetTickCount64()) * 0.001; }

	bool RevealHeld()
	{
		const double t = RevealClock();
		return (g_revPad.load() && t - g_revPadAt.load() < 0.5) || (g_revKb.load() && t - g_revKbAt.load() < 0.5);
	}

	void RevealInput(RE::InputEvent* a_ev)   // every button event, before anything takes it
	{
		auto*      b = a_ev->AsButtonEvent();
		const auto dev = a_ev->GetDevice();
		if (!b)
			return;
		if (dev == RE::INPUT_DEVICE::kGamepad) {
			if (static_cast<int>(ThrowPadCode(b->GetIDCode())) == g_gc.padHold) {
				g_revPad = b->IsPressed();
				g_revPadAt = RevealClock();
			}
			return;
		}
		if (dev != RE::INPUT_DEVICE::kKeyboard && dev != RE::INPUT_DEVICE::kMouse)
			return;
		const auto id = b->GetIDCode();
		const int  kc = dev == RE::INPUT_DEVICE::kKeyboard ? static_cast<int>(id) : id < 16 ? static_cast<int>(id) + 256 : -1;
		bool       it = false;
		if (g_gc.revealKey > 0)
			it = kc == g_gc.revealKey;
		else if (dev == RE::INPUT_DEVICE::kKeyboard)
			if (const auto* ue = RE::UserEvents::GetSingleton())
				it = b->QUserEvent() == ue->sprint;
		if (it) {
			g_revKb = b->IsPressed();
			g_revKbAt = RevealClock();
		}
	}

	// 12-09 the sneak key (its user event, down) - the player's own crouch / stand after the top (SneakBack / SneakSettle give way to it)
	std::atomic<bool> g_sneakKeyHit{ false };   // set in Filter (the input's thread)
	double            g_sneakKeyAt = -10.;      // ... seen on the main thread (g_now)
	double            g_topCrouchAt = -10.;     // the top's crouch begun (TopCrouch)
	bool              g_topCrouchOurs = false;  // ... the flag put on by it (fired standing)

	void SneakKeyInput(RE::InputEvent* a_ev)
	{
		auto* b = a_ev->AsButtonEvent();
		if (!b || !b->IsDown())
			return;
		if (const auto* ue = RE::UserEvents::GetSingleton(); ue && b->QUserEvent() == ue->sneak)
			g_sneakKeyHit = true;
	}

	// the mark's share of fMarkAlpha now (eased over fMarkRevealTime); a_shot: the shot's shrink - always full
	float RevealShare(bool a_shot)
	{
		const bool  want = g_gc.markShow == 0 || a_shot || RevealHeld();
		const float dt = g_revealT < 0. ? 1.f : std::clamp(static_cast<float>(g_now - g_revealT), 0.f, 0.1f);
		g_revealT = g_now;
		const float step = g_gc.revealTime > 0.001f ? dt / g_gc.revealTime : 1.f;
		g_revealA = want ? std::min(1.f, g_revealA + step) : std::max(0.f, g_revealA - step);
		const float e = g_revealA * g_revealA * (3.f - 2.f * g_revealA);
		const float lo = g_gc.markShow == 1 ? g_gc.markDim : 0.f;
		return lo + (1.f - lo) * e;
	}

	bool GrToScreen(const RE::NiPoint3& p, float& x, float& y)
	{
		auto* c = RE::Main::WorldRootCamera();
		float z = 0.f;
		if (!c || !c->WorldPtToScreenPt3(p, x, y, z, 1e-5f) || z <= 0.f)
			return false;
		y = 1.f - y;
		return x >= 0.f && x <= 1.f && y >= 0.f && y <= 1.f;
	}

	int          MarkKind(const Edge& e) { return e.bridge ? 1 : e.rappel ? 2 : 0; }
	RE::NiPoint3 MarkPoint(const Edge& e) { return e.lip + e.out * 10.f + kUp * 12.f; }   // ShowIcon's

	void MarkHud(const Edge* e)   // nullptr: none (the shot's shrink still)
	{
		hbui::GrMark m;
		m.size = g_gc.markSize;
		const bool  shot = g_now - g_firedAt < 0.25;
		const float share = RevealShare(shot);   // 12-07 iMarkShow
		m.alpha = g_gc.markAlpha * share;
		// iMarkShow 2: shown from nothing - the corner ticks close in again (and the keys after fKeysAfter), as a new mark
		const bool revealed = g_revealA > 0.f;
		if (g_gc.markShow == 2 && revealed && !g_revealWas)
			g_markSince = g_now;
		g_revealWas = revealed;
		if (shot) {
			m.kind = g_firedKind;
			m.fired = static_cast<float>((g_now - g_firedAt) / 0.25);
			m.on = GrToScreen(g_firedP, m.x, m.y);
		} else if (e) {
			const auto p = MarkPoint(*e);
			if (p.GetDistance(g_markWas) > 30.f)
				g_markSince = g_now;
			g_markWas = p;
			const float since = static_cast<float>(g_now - g_markSince);
			m.kind = MarkKind(*e);
			m.appear = std::clamp(since / 0.5f, 0.f, 1.f);
			m.keys = g_gc.keys ? std::clamp((since - g_gc.keysAfter) / 0.15f, 0.f, 1.f) : 0.f;
			m.lost = g_now - e->at > (e->overhead ? 0.45 : 0.25);   // over the head: looked for every 0.3 s
			if (GrToScreen(p, m.x, m.y) && (!e->overhead || (m.x > 0.06f && m.x < 0.94f && m.y > 0.12f && m.y < 0.9f)))
				m.on = true;
			else if (e->overhead) {   // off the screen: under the compass, slid to its side
				m.on = m.pinned = true;
				auto* cam = RE::PlayerCamera::GetSingleton();
				if (auto* root = cam ? cam->cameraRoot.get() : nullptr) {
					const auto to = p - root->world.translate;
					const float fw = to.Dot(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }), rt = to.Dot(root->world.rotate * RE::NiPoint3{ 1.f, 0.f, 0.f });
					m.side = std::clamp(std::atan2(rt, fw) / 1.2f, -1.f, 1.f);
				}
			}
			if (e->bridge)
				m.nearOn = GrToScreen(e->ra + kUp * 10.f, m.nx, m.ny);
		} else
			g_markWas = { 1e9f, 0.f, 0.f };
		if (m.alpha < 0.01f)
			m.on = false;   // iMarkShow 2, nothing held: not drawn
		std::scoped_lock lk(hbui::g_grMx);
		hbui::g_gr = m;
	}

	// ---- LB + RB --------------------------------------------------------------------------------------------------------------
	// it was the game's (sprint) and a later RB was a plain RB. Now: LB held any length, then RB = the chord (an LB already the game's is let
	// go for it - its release sent with the real hold time). LB is held back fChordWindowLB (0.3 s) so that release is never short enough to be
	// DodgeFramework's dodge (a sprint tap under 0.25 s). RB first then LB: only inside fChordWindow - a shout already charging is not cut
	struct Key
	{
		bool   pend = false;      // held back, waiting for the other
		bool   taken = false;     // part of a chord: nobody's until it is up
		bool   held = false;      // down now, whoever has it
		bool   given = false;     // its press went to the game and its release has not yet
		bool   owedUp = false;    // taken from the game: the next event of it goes to the game as its release
		double since = 0.;        // LayerClock
	};
	Key      g_kLB, g_kRB;
	LayerTap g_tapLB, g_tapRB;   // a held-back tap given to the game (its release next poll)
	LayerTap g_tapY;             // 11-25 night a Y tap standing on a bridge: the game's jump (its release next poll: ThrowDispatch)
	bool     g_yOurs = false;    // ... that Y's press taken (its release decides: a tap = the jump, held fBridgeOffHold = off it)
	RE::INPUT_DEVICE g_yDev = RE::INPUT_DEVICE::kGamepad;   // ... its device (the keyboard's jump or the gamepad's Y): its later events routed back by it
	bool     g_yFired = false;
	bool     g_chord = false;
	bool     g_kbFireTaken = false;   // 12-06 iFireKey's press was ours: its held events and release too

	// 11-22 the log of the first test: the input's dispatch runs on another thread than OnFrame (the "grapple:" lines of the two carry
	// different thread ids). So the input side only reads this flag and asks; the edge, the mark, the note stay on the main thread
	std::atomic<bool> g_armed{ false };     // OnFrame: there is an edge under the crosshair now
	std::atomic<bool> g_fireReq{ false };   // the input: the chord came - OnFrame says so and logs the edge
	// LB + RB keeps RB from the game (main: g_graceRB every frame; the input: g_lostNoteReq - say so)
	std::atomic<bool> g_graceRB{ false };
	std::atomic<bool> g_lostNoteReq{ false };
	double            g_lostAt = -10.;   // main: the mark went

	constexpr float kNoDodgeHold = 0.4f;   // 11-23 s: LB's owed release says it was held this long at least (DodgeFramework: a tap under 0.25 = a dodge)

	bool Armed()
	{
		return g_armed.load() && ThrowInGame();
	}

	// the layers on LB / RB of an old ini would take the same buttons: no chord then
	bool ChordFree()
	{
		for (int c : { g_cfg.throwMod, g_cfg.wristMod })
			if (c == g_gc.padHold || c == g_gc.padFire)
				return false;
		return true;
	}

	// ---- stage 2 (11-23): the hook, the rope, the pull up -----------------------------------------------------------------------------
	// LB + RB on an edge: the hook flies from the left hand (the launcher is on the left wrist) and bites the lip; held, the player is pulled
	// up a way worked out from the wall under the lip (in to the wall first when it is off at an angle, round what sticks out on the way, the
	// feet fHangDrop under the lip at the top), let go = hangs where it is (the left hand on the rope), held again = on up; Y = lets go (the fall
	// counted from there). At the top for now a short arc over the lip onto the top (stage 3 hands it to SkyParkour's grab). The player is moved
	// as the air kill's leap is (UpdateAir): Actor::SetPosition every frame, the fall reset, in the jump state from JumpStandingStart.
	// The input's thread only reads g_active and tells g_reelHeld / g_dropReq; all of the rest runs on the main thread
	constexpr const char* kRopeNif = "HiddenBlade\\grapple\\rope_seg.nif";
	constexpr const char* kHookNif = "HiddenBlade\\grapple\\hook.nif";
	constexpr float       kRopeSeg = 40.f;   // rope_seg.nif's length (SEG)
	// Y column scaled; its uniform scale 1) - a short leg's piece was scaled down whole, thinner (the tube's normals have no Y: lit as before)
	inline RE::NiMatrix3 StretchY(RE::NiMatrix3 a_m, float a_s)
	{
		for (int i = 0; i < 3; ++i)
			a_m.entry[i][1] *= a_s;
		return a_m;
	}

	enum class St
	{
		kIdle,
		kWalk,    // 11-23 walking out to where the rope's line is open (an edge over the head)
		kTurn,    // ... there: turned to the edge
		kShoot,   // the hook in the air
		kWait,    // bitten, nobody pulling yet (let go before it bit); the player still on the ground
		kReel,    // pulled up
		kHang,    // hanging on it, not pulled
		kTop,     // over the lip
		kCatch,   // 11-23 b: fell back off the top - drawn back under the lip on the rope
		kCheck,   // 11-23 b: on the top, the player's own again - watched a moment (fell back = kCatch)
		// 11-23 c the rope bridge (grapple_bridge.inc)
		kEnter,     // off the near edge onto it (the Enter clip)
		kBRope,     // hanging under it: still / settling / sliding along (the stick)
		kFlipUp,    // X: up onto it from under
		kStand,     // on it (the treads), sneaking - the player's own feet
		kFlipDown,  // X: down under it from on it
		kJumpOff,   // 11-24: the step and the jump off the edge (JumpOff, the stagger slot), then kEnter
		kRappel,    // 11-24 the rappel: pinned, over the edge, down (grapple_rappel.inc)
		kHopOn
	};

	const char* StName(St s)
	{
		switch (s) {
		case St::kWalk: return "walking out";
		case St::kTurn: return "turning to it";
		case St::kShoot: return "flying";
		case St::kWait: return "in, not pulled";
		case St::kReel: return "pulling";
		case St::kHang: return "hanging";
		case St::kTop: return "over the lip";
		case St::kCatch: return "caught";
		case St::kCheck: return "on the top (watched)";
		case St::kEnter: return "onto the bridge";
		case St::kBRope: return "on the bridge";
		case St::kFlipUp: return "up onto the bridge";
		case St::kStand: return "standing on the bridge";
		case St::kFlipDown: return "down under the bridge";
		case St::kJumpOff: return "jumping off the edge";
		case St::kRappel: return "rappelling";
		case St::kHopOn: return "hopping onto the bridge";
		default: return "idle";
		}
	}

	struct Run
	{
		St                        st = St::kIdle;
		Edge                      e;
		RE::NiPoint3              bite, hookFrom, hookAt;
		double                    t0 = 0., started = 0., flight = 0.2;
		std::vector<RE::NiPoint3> path;   // the feet's way, from where they were to the hang point under the lip
		std::vector<float>        cum;
		float                     s = 0.f, speed = 0.f;
		RE::NiPoint3              lastSet;
		bool                      lifted = false;
		float                     heading = 0.f;
		RE::NiPoint3              topFrom, topMid, topTo;
		// 11-23 the clips
		bool                      out = false;      // kShoot: the hook has left the wrist (kGrLaunchFire into the press)
		bool                      angled = false;   // the way starts with the arc in to the wall
		float                     arcEnd = 0.f;     // ... the way's length at its end (the feet at the wall)
		int                       phase = 0;        // kReel: kPhPull / kPhSwing / kPhKick
		float                     phaseT = 0.f;     // the phase's clock (and kTop's): the frames' dt, clamped (a hitch does not jump the clip's way ahead)
		float                     phaseS0 = 0.f, swingD0 = 0.f, swingV0 = 0.f;
		int                       kicksLeft = 0, foot = 0;   // the wall kicks still to come after the swing; the next foot (0 left)
		float                     hangClear = 40.f;          // the hang point off the lip's plane (the vault's way in scales by it)
		float                     hangObst = 40.f;           // 12-06: ... what sticks out of the wall there (Clearance - not the L's), the vault's test
		bool                      vault = false, landed = false;
		RE::NiPoint3              walkTo;            // 11-23 kWalk: where to
		float                     walkBest = 1e9f;   // ... the nearest it came, at the last check
		double                    walkCheckAt = 0.;
		// 11-23 b: on the rope (OnRope)
		int                       mode = 0;          // kMPath / kMDrop / kMSwing
		RE::NiPoint3              dropPos;           // kMDrop: where it hangs (the feet)
		float                     ropeMax = 0.f;     // the bite to the feet at most (at the pull's start + 200): paid out no farther
		float                     stickV = 0.f;      // the winch's pace now (+ = up)
		float                     bob = 0.f, bobV = 0.f;   // the rope's give: the body off the way, up / down
		double                    pullT0 = 0.;       // the pull's start (its yank)
		bool                      wasPull = false;   // going up last frame (LB / RB, the stick)
		bool                      autoPull = false;  // going up with no key (a retry over the lip from beside)
		RE::NiPoint3              swU, swH;          // kMSwing: flat, from the bite out to the side it started on; the rope's end (the hand) last frame
		float                     swR = 0.f, swTh = 0.f, swW = 0.f;   // ... the bite to the hand, the rope's angle off straight down (+ = swU's side), its rate
		bool                      swFree = false;    // ... off the ground, swinging (before that: drawn in along the rope)
		float                     swLowZ = 0.f;      // ... the highest ground under it
		float                     hh = 165.f;        // the hand over the feet (eased to the clip's)
		double                    swT0 = 0., retryAt = 0., noteAt = -10.;
		int                       topTry = 0;        // the ways over the lip tried: 0 the vault / arc, 1 higher and deeper, 2 from beside, 3 none left
		RE::NiPoint3              topMid0, topTo0, catchTo;
		struct Act
		{
			float s;      // at this much of the way
			bool  step;   // a ledge's top stepped on (StepXRopeL), else a kick off the wall
		};
		std::vector<Act>          acts;              // planned (PlanActs), by s
		std::size_t               actI = 0;
		bool                      wallAtArc = false; // the swing onto the wall at the arc's end
		bool                      stepNow = false;   // kPhKick: this one a step
		int                       rehangs = 0;       // pushed off the way and hung: a few times, then it stays (the stick down)
		double                    shotAt = 0.;       // the launch's clip from here
		float                     fireAt = 0.f, gripAt = 0.f;   // ... the hook out, the fist on the rope (the pull may start)
		bool                      full = false;      // the full-body launch clip (the faction is there)
		RE::NiPoint3              launchFrom, launchAt;   // the feet held there while it plays (eased to launchAt: a bridge's exact spot)
		bool                      grounded = false;  // logged: the engine landed the player during the launch
		bool                      bridge = false;    // a rope bridge (g_br has the rest)
		bool                      afterJump = false; // 11-24 the walk / turn leads to the jump off the edge (the rope pinned already)
		bool                      hopOn = false;
		bool                      air = false;       // 11-25 late night a shot in the air (falling / off a rappel): held where it was fired till the hook bites
		bool                      airRefall = false; // 11-26 ... JumpFallDirectional sent: JumpFall owed next frame (the fall's node active anew: OAR picks our clip)
		bool                      chute = false;     // 12-05 fired from under the parachute: its bar in the right hand (Chute::OneHand), the glide on till the pull
		bool                      rappel = false;    // 11-24 a rappel (grapple_rappel.inc)
		bool                      sneakWas = false;  // 11-24 sneaking when it was fired: sneaking again after
		bool                      kickSnd = false;   // 11-24 kPhKick: the foot's sound played
		float                     reelV = 0.f;       // 11-24 night: the pull's pace for this way (a long one faster; 0: fReelSpeed)
		int                       kickWant = 0;      // 11-24 night: the kicks wanted for the rise (PlanActs)
		bool                      chain = false;     // 11-24 night: the L-shaped way up (its clips; LShape at the pull's start)
		double                    liftUntil = 0.;    // ... the Lift plays to here
		float                     kvS = -1.f;        // ... the KickToVault's plant on the way (-1: none - the old vault at the way's end)
		float                     kickK = 1.f;       // ... this WallKick's rise x (its spacing / kGrWallKickRise)
		bool                      wkB = false;       // ... the last WallKick's rank was 54 (the next 55: a one-shot chained to itself)
		bool                      kickVault = false; // ... kTop with the KickToVault (not the old vault)
		bool                      liftYank = false;  // 11-30 the yank's clock started again at the Lift's end
		bool                      topFix = false;    // 11-30 B1: the clip over the lip ended off the top - glided in onto it (topFixFrom -> topFixTo), then handed over
		float                     topFixT = 0.f;
		RE::NiPoint3              topFixFrom, topFixTo;
		// 12-06 v5 (bKickSpread)
		std::size_t               arcI = 14;         // the way's point where the arc in ends (the wall)
		float                     platS = -1.f;      // a low platform's edge kicked off on the way in: at this much of the way (-1: none)
		bool                      platDone = false;  // ... kicked off it
		bool                      platKick = false;  // kPhKick: this one off the platform
		bool                      arcOn = false;     // hauled on after a WallKick's apex, off the wall in its arc
		float                     arcS0 = 0.f, arcS1 = 0.f, arcD0 = 0.f, arcA = 0.f;   // ... over the way's arcS0 (the feet off) - arcS1 (the next plant / the hang point): out from arcD0, the farthest arcA
	};
	Run g_run;
	std::atomic<bool> g_active{ false };     // main: a hook is out (the input takes LB / RB / Y for it)
	std::atomic<bool> g_reelHeld{ false };   // the input: LB or RB down now
	std::atomic<bool> g_dropReq{ false };    // the input: Y while a hook is out

	// ---- 11-23 the walk out: the left stick is ours (a thumbstick event put in front of the game's each poll, ThrowDispatch), so the player walks
	// / runs there in the game's own clips and turns as the game (TDM) turns them. A push on the stick calls it off. Over: one (0, 0) owed (a still
	// stick sends nothing - the last vector would stay)
	std::atomic<bool>    g_walkOn{ false };     // main: the stick is ours
	std::atomic<float>   g_walkX{ 0.f }, g_walkY{ 0.f };
	std::atomic<bool>    g_walkZero{ false };   // main: the (0, 0) owed
	std::atomic<bool>    g_walkCancel{ false }; // the input: the player pushed the stick
	RE::ThumbstickEvent* g_walkEv = nullptr;    // the input's thread
	// 11-23 b: on the rope the left stick is the winch's (up / down); the game gets (0, 0) meanwhile and, once off the rope, the stick as held then
	std::atomic<bool>  g_stickOurs{ false };   // main: the left stick is the rope's
	std::atomic<float> g_stickY{ 0.f };        // the input: its up / down while ours
	std::atomic<bool>  g_kbFwd{ false }, g_kbBack{ false };   // 11-25 late night the keyboard's forward / back while the stick is ours (the rappel)
	std::atomic<float> g_stickRealX{ 0.f }, g_stickRealY{ 0.f };   // the input: its last real vector
	std::atomic<bool>  g_stickBack{ false };   // main: that vector owed to the game
	// 11-23 c the bridge: X is its (up onto it / down under it) while on it; standing on it the stick goes only along it (projected onto
	// g_projX / Y, the rope's way in the stick's terms, set every frame), LB / RB are the game's again
	std::atomic<bool>  g_xOurs{ false }, g_xReq{ false };
	std::atomic<bool>  g_standing{ false };
	std::atomic<bool>  g_stickProj{ false };
	std::atomic<bool>  g_bridgeAim{ false };   // 11-25 night standing on a bridge and aiming: turned to the camera's way (TDM held off: Busy)
	std::atomic<float> g_projX{ 0.f }, g_projY{ 1.f };

	void WalkSet(float x, float y)
	{
		g_walkX = x;
		g_walkY = y;
		g_walkOn = true;
	}
	void WalkStop()
	{
		if (g_walkOn.exchange(false))
			g_walkZero = true;
	}
	bool WalkWanted() { return g_walkOn.load() || g_walkZero.load() || g_stickBack.load(); }   // ThrowDispatch

	void StickOn()   // main: the left stick the rope's
	{
		g_stickY = 0.f;
		g_stickOurs = true;
	}
	void StickOff()   // main: the player's again
	{
		if (g_stickOurs.exchange(false))
			g_stickBack = true;
		g_kbFwd = g_kbBack = false;
	}

	RE::InputEvent* WalkInject(RE::InputEvent* a_head)   // the input's thread, after the filters
	{
		float x = 0.f, y = 0.f;
		if (g_walkOn.load()) {
			x = g_walkX.load();
			y = g_walkY.load();
		} else if (g_stickBack.exchange(false)) {   // 11-23 b: off the rope - the stick as the player holds it now
			g_walkZero = false;
			x = g_stickRealX.load();
			y = g_stickRealY.load();
		} else if (!g_walkZero.exchange(false))
			return a_head;
		if (!g_walkEv) {
			auto* e = RE::malloc<RE::ThumbstickEvent>(sizeof(RE::ThumbstickEvent));
			if (!e)
				return a_head;
			std::memset(static_cast<void*>(e), 0, sizeof(RE::ThumbstickEvent));
			SKSE::stl::emplace_vtable<RE::ThumbstickEvent>(e);
			e->device = RE::INPUT_DEVICE::kGamepad;
			e->eventType = RE::INPUT_EVENT_TYPE::kThumbstick;
			e->idCode = RE::ThumbstickEvent::InputType::kLeftThumbstick;
			auto* ue = RE::UserEvents::GetSingleton();
			e->userEvent = ue ? ue->move : RE::BSFixedString("Move");
			g_walkEv = e;
			SKSE::log::info("grapple: the walk's stick event made");
		}
		g_walkEv->xValue = x;
		g_walkEv->yValue = y;
		g_walkEv->next = a_head;
		return g_walkEv;
	}

	bool Busy() { return g_active.load() && !g_walkOn.load() && (!g_standing.load() || g_bridgeAim.load()); }   // 11-25 night: aiming on a bridge - ours   // 11-23 c standing on a bridge: TDM turns the walk   // HeadingGuard (TDM kept off the heading: not while walking out, TDM turns the walk)

	void Fire()   // the input's thread
	{
		g_chord = true;
		g_reelHeld = true;
		g_fireReq = true;
	}

	// The player's rank in HB_GrappleAnimFaction (HiddenBlade.esp 0xE00) picks the fall clip OAR plays (meshes\OpenAnimationReplacer\
	// HiddenBladeGrapple: FactionRank == rank, a 3rd- and a 1st-person submod each, interruptible); -1 (out of it) = none of ours. The whole way
	// up is the vanilla fall state (JumpStandingStart), so no behaviour node. One rank at a time; a loop (8.47 s, played once) goes over to its
	// twin (the same file under another rank) at 8.3 s, which starts it again. The launch is the left arm only, from a table (DLL pose, as the gun's)
#include "grapple_launch.inc"
#include "grapple_clips.inc"
	enum Clip : int
	{
		kCNone = -1,
		kCPullL = 1,
		kCHangL = 3,
		kCWallL = 5,
		kCSwingWallL = 7,
		kCKickL = 9,    // KickLRopeL: the left foot, the rope in the left hand
		kCKickR = 10,   // KickRRopeL
		kCStepL = 13,   // 11-23 c StepLRopeL: a ledge's top stepped on, the left foot
		kCStepR = 14,
		kCVault = 17,
		kCZip = 18,       // 11-23 c the bridge: slid along it, both hands
		kCEnter = 23,     // ... off the edge onto it
		kCFlipUp = 24,    // ... X: up onto it (FlipUpL)
		kCFlipDown = 26,  // ... X: down under it (FlipDownL)
		kCLaunchUp = 37,  // 11-23 c the launches, full-body: up
		kCLaunchFwd = 38, // ... ahead (a bridge)
		kCHang2 = 39,     // the bridge: still, both hands
		kCBSwing = 40,    // ... stopped: swinging out under it (one go), then kCHang2
		kCZipStart = 42,  // 11-23 e ... from still: the swing back, the right hand's yank, then off (its go)
		kCBTurn = 43,     // ... turned round under it (the heading turned at its end)
		kCEnterJump = 44, // ... off the edge with a jump, caught on it, sliding on
		kCJumpOff = 45,   // 11-24 ... the step and the jump off the edge (the stagger slot)
		kCRapPin = 46,    // 11-24 the rappel (grapple_rappel.inc): the rope pinned at the feet, the back to the drop (the stagger slot)
		kCRapSlide = 47,  // ... down the wall (a loop, twin 48)
		kCRapKick = 49,   // ... a push off the wall (not used yet)
		kCRapOver = 50,   // ... over the edge, onto the way down
		kCLift = 51,
		kCHaul = 52,      // ... reeled up / hanging on the way: the right arm up the rope, the legs trailing (a loop, twin 53; 11-25 was LPull)
		kCWallKick = 54,  // ... held on the wall 0.3 s, pushed off, swung in onto the next plant (chained: 54 / 55 by turns)
		kCWallKickB = 55,
		kCKickVault = 56, // ... the last kick: over the lip
		kCBridgeHop = 57,
		kCBridgeStand = 58, // 11-25 night standing on a bridge: OAR's idles for it (the rope's crouch, both feet on it; RaySense's edge idles kept off)
		kCRapHang = 59,     // 11-25 late night the rappel in the player's hands: hanging on it / going down it, the legs loose (the fall slot, a loop)
		kCRapClimb = 63
	};
	enum Phase : int
	{
		kPhPull,    // pulled at fReelSpeed
		kPhSwing,   // SwingWallL: the feet onto the wall at the arc's end (kSwingFeet in)
		kPhKick     // a wall kick: the feet go as its ref curve says (the foot pinned 0.18 - 0.48 s)
	};
	constexpr float kSwingFeet = 0.60f;    // swing_wall_L: the feet on the wall
	constexpr float kLoopTwinAt = 8.0f;    // a loop's 8.47 s nearly played out: over to its twin (11-26: was 8.3 - the fall slot's generators send JumpLand at the clip's end - 0.1 s, 8.37)
	constexpr float kKickRise = 62.f;      // kick_*_ropeL: the feet this much higher at its end
	constexpr float kVaultLanded = 1.15f;  // vault: on the top from here (no more SetPosition)
	constexpr float kVaultTop = 110.f;     // vault: made for the top this far over the feet at its start
	constexpr float kVaultIn = 72.f;       // ... and the feet this far in at its end (the wall at 40)

	inline int Twin(int a)   // the loop's twin rank, 0: not a loop
	{
		switch (a) {
		case 1: return 28;   // PullL
		case 2: return 29;
		case 3: return 30;   // HangL
		case 4: return 31;
		case 5: return 32;   // WallL
		case 6: return 33;
		case 18: return 34;  // Zip (the bridge)
		case 19: return 35;
		case 20: return 36;
		case 39: return 41;  // 11-23 c BHang2
		case 47: return 48;  // 11-24 RappelSlide
		case 52: return 53;  // 11-24 night LPull
		case 59: return 62;  // 11-25 late night RappelHang (its twin: the pack's RappelHangB)
		case 63: return 64;  // 11-26 night RappelClimb (RappelClimbB)
		default: return 0;
		}
	}

	inline const char* ClipName(int a)
	{
		switch (a) {
		case kCPullL: return "PullL";
		case kCHangL: return "HangL";
		case kCWallL: return "WallL";
		case kCSwingWallL: return "SwingWallL";
		case kCKickL: return "KickLRopeL";
		case kCKickR: return "KickRRopeL";
		case kCVault: return "Vault";
		case kCStepL: return "StepLRopeL";
		case kCStepR: return "StepRRopeL";
		case kCZip: return "Zip";
		case kCEnter: return "Enter";
		case kCFlipUp: return "FlipUpL";
		case kCFlipDown: return "FlipDownL";
		case kCLaunchUp: return "LaunchUp";
		case kCLaunchFwd: return "LaunchFwd";
		case kCHang2: return "BHang2";
		case kCBSwing: return "BSwing";
		case kCZipStart: return "ZipStart";
		case kCBTurn: return "BTurn";
		case kCEnterJump: return "EnterJump";
		case kCJumpOff: return "JumpOff";
		case kCRapPin: return "RappelPin";
		case kCRapSlide: return "RappelSlide";
		case kCRapKick: return "RappelKick";
		case kCRapOver: return "RappelOver";
		case kCLift: return "Lift";
		case kCHaul: return "Haul";
		case kCWallKick: return "WallKick";
		case kCWallKickB: return "WallKickB";
		case kCKickVault: return "KickToVault";
		case kCBridgeHop: return "BridgeHop";
		case kCBridgeStand: return "BridgeStand";
		case kCRapHang: return "RappelHang";
		case kCRapClimb: return "RappelClimb";
		case kCNone: return "none";
		default: return "?";
		}
	}

	struct Anim
	{
		RE::TESFaction* fac = nullptr;
		bool            looked = false;   // the faction looked up (once)
		bool            clean = false;    // since the game loaded: no rank of ours left on the player (a save made while hanging)
		int             clip = kCNone;    // asked for (the base rank)
		int             rank = kCNone;    // set (the base or its twin)
		double          since = 0.;       // this clip (or its twin) started
	};
	Anim g_anim;

	RE::TESFaction* AnimFaction()
	{
		if (!g_anim.looked) {
			g_anim.looked = true;
			auto* dh = RE::TESDataHandler::GetSingleton();
			g_anim.fac = dh ? dh->LookupForm<RE::TESFaction>(0xE00, "HiddenBlade.esp") : nullptr;
			SKSE::log::info("grapple: HB_GrappleAnimFaction {}", g_anim.fac ? "found - the clips on" : "NOT found (an older HiddenBlade.esp) - no clips, the plain way up");
		}
		return g_anim.fac;
	}

	// clip generator (MT_JumpFall, single play) runs on from when the fall began; if OAR's interrupting swap keeps its time, a one-shot of ours
	// shorter than that is over at once. So on every rank of the fall slot: the player's fall clip generators' time put back to 0 (the
	// generator's and its animation control's) - harmless if OAR restarts it anyway. And a probe (what plays: the node, its file, its time, OAR's
	// submod - OAR's Animations API, as Cover), logged at a one-shot's switch and a little after, until the game shows which it is
	namespace ClipFix
	{
		void* api = nullptr;
		bool  tried = false;
		struct Probe
		{
			double      at = -1.;
			const char* what = "";
			double      after = 0.;
		};
		Probe pending[2];

		template <class F>
		void ForClips(RE::PlayerCharacter* pc, F&& a_f)   // the player's active clip generators (3rd and 1st person graphs)
		{
			RE::BSAnimationGraphManagerPtr manager;
			if (!pc || !pc->GetAnimationGraphManager(manager) || !manager)
				return;
			static const std::uintptr_t vtClip = REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
			for (auto& graph : manager->graphs) {
				auto* behavior = graph ? graph->behaviorGraph : nullptr;
				if (!behavior || !behavior->activeNodes)
					continue;
				for (auto& node : *behavior->activeNodes) {
					auto* n = node.nodeClone ? node.nodeClone : node.nodeTemplate;
					if (n && *reinterpret_cast<const std::uintptr_t*>(n) == vtClip)
						a_f(static_cast<RE::hkbClipGenerator*>(static_cast<RE::hkbGenerator*>(n)));
				}
			}
		}

		bool IsFall(RE::hkbClipGenerator* c)
		{
			const char* a = c->animationName.c_str();
			if (!a)
				return false;
			std::string s(a);
			for (auto& ch : s)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			return s.find("jumpfall") != std::string::npos;
		}

		void Restart(RE::PlayerCharacter* pc)
		{
			ForClips(pc, [](RE::hkbClipGenerator* c) {
				if (!IsFall(c))
					return;
				c->localTime = 0.f;
				if (c->animationControl)
					c->animationControl->localTime = 0.f;
			});
		}

		void Log(RE::PlayerCharacter* pc, const char* a_what, double a_after)
		{
			if (!tried) {
				tried = true;
				auto* dll = GetModuleHandleA("OpenAnimationReplacer.dll");
				auto* req = dll ? reinterpret_cast<Cover::Request_t>(GetProcAddress(dll, "RequestPluginAPI_Animations")) : nullptr;
				if (req)
					api = req(0, "HiddenBlade", Cover::OARVersion{ { 1, 2, 0, 0 } });
			}
			std::string text;
			ForClips(pc, [&](RE::hkbClipGenerator* c) {
				std::string sub;
				if (api) {
					alignas(8) std::byte buf[sizeof(Cover::Info)]{};
					auto* info = reinterpret_cast<Cover::Info*>(buf);
					reinterpret_cast<Cover::GetInfo_t>((*reinterpret_cast<void***>(api))[0])(api, info, c);
					if (!info->subMod.empty())
						sub = info->subMod.c_str();
					std::destroy_at(info);
				}
				text += fmt::format(" [{} '{}' t {:.2f}{}{}]", c->name.c_str() ? c->name.c_str() : "?", c->animationName.c_str() ? c->animationName.c_str() : "?",
					c->localTime, sub.empty() ? "" : " OAR ", sub);
			});
			SKSE::log::info("grapple: clip probe {} +{:.2f} s:{}", a_what, a_after, text.empty() ? " (no clip active)" : text);
		}

		void Tick(RE::PlayerCharacter* pc)   // the probes due
		{
			for (auto& p : pending)
				if (p.at > 0. && g_now >= p.at) {
					Log(pc, p.what, p.after);
					p.at = -1.;
				}
		}
	}

	// 11-25 night the way up in a furniture state (AscentFurn*, before End): its state here (the refall and SetRank look at it)
	struct AscentFurn
	{
		int                 st = 0;   // 0 none, 1 placed (the launch), 2 going in (the pull waits), 3 in, 4 leaving
		RE::ObjectRefHandle ref;
		double              t = 0.;   // this state's start
		RE::NiPoint3        exitAt;   // the feet as the exit was sent
		bool                exit2 = false, exit3 = false;
		bool                retried = false;   // 11-25 late night: activated once more (not in by 0.2 s)
		bool                retried2 = false;  // 11-26 ... and once more at 0.4 s
		double              stagWait = 0.;     // 11-30 A1: placed, waiting for the launch's stagger to be over before it is used (the pull waits)
		double              useAt = 0.;        // 11-30 A2: activated here (the probe's clock)
	};
	AscentFurn  g_af;
	double      g_afDropAt = -10.;   // taken away while the player was in it / leaving it (Interrupted: not "furniture" a moment more)
	std::atomic<int> g_afSwallowed{ 0 };   // 11-26 the vanilla lever pull's own events kept from the engine this way up (FurnEventSwallow)
	inline bool AscentFurnIn() { return g_af.st == 2 || g_af.st == 3; }
	inline bool AscentFurnOurs() { return (g_af.st >= 2 && g_af.st <= 4) || g_now - g_afDropAt < 0.6; }   // 11-25 night review: not an interruption
	inline bool AscentFurnWaiting() { return g_af.st == 1 && g_af.stagWait > 0.; }   // 11-30 A1
	constexpr double kFurnStagWait = 0.12;   // 11-30 A1: the stagger over within this, else no furniture (the fall state)
	void        LeverRestart(RE::PlayerCharacter* pc)   // the furniture slot's clip (OAR's on mt_leverfloorpull) back to its start, as ClipFix::Restart the fall's
	{
		ClipFix::ForClips(pc, [](RE::hkbClipGenerator* c) {
			const char* a = c->animationName.c_str();
			if (!a)
				return;
			std::string n(a);
			for (auto& ch : n)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			if (n.find("leverfloorpull") == std::string::npos)
				return;
			c->localTime = 0.f;
			if (c->animationControl)
				c->animationControl->localTime = 0.f;
		});
	}

	void SetRank(RE::PlayerCharacter* pc, int a_rank)
	{
		auto* f = AnimFaction();
		if (!f || !pc || a_rank == g_anim.rank)
			return;
		pc->AddToFaction(f, static_cast<std::int8_t>(a_rank));   // -1: out (FactionRank -1 matches none of the submods)
		g_anim.rank = a_rank;
		// submod of ours is interruptible - OAR swaps it in its PreUpdate (before the game's update) as kRestart: the new clip from 0 by itself,
		// the old one handed to a blend-out that plays on from its time at the swap. Put back to 0 first, that blend-out played the old clip's
		// first frames (12:55:49 RappelOver -> RappelHang: the pin's stance in mid-air - head 46 deg, hands 57 / 85; Lift -> Haul hands 19)
	}

	// the ground with the graph still in the fall - its rank off there = the vanilla / the packs' fall clip till the engine landed (End even
	// entered the fall again: its refall). LandOutOfFall: JumpLand sent (0_Master's wildcard: out of the fall into the landing), our rank kept
	// kRankHoldTime (the clip's padded last frame under the transition's blend); none / BridgeStand set meanwhile: after it
	constexpr double kRankHoldTime = 0.3;
	struct RankHold
	{
		double at = -1.;
		int    held = 0, next = 0;
	};
	RankHold g_rankHold;
	bool LandOutOfFall(RE::PlayerCharacter* pc, const char* a_why)
	{
		if (!pc || g_anim.clip <= 0)
			return false;
		bool fall = false;
		ClipFix::ForClips(pc, [&](RE::hkbClipGenerator* c) {
			if (ClipFix::IsFall(c))
				fall = true;
		});
		if (!fall) {
			SKSE::log::info("grapple: {} - out of the fall already", a_why);
			return false;
		}
		pc->NotifyAnimationGraph("JumpLand");
		g_rankHold = { g_now + kRankHoldTime, g_anim.clip, kCNone };
		SKSE::log::info("grapple: {} - still in the fall: JumpLand sent, {} kept {:.2f} s", a_why, ClipName(g_anim.clip), kRankHoldTime);
		ClipFix::pending[0] = { g_now + 0.1, a_why, 0.1 };
		ClipFix::pending[1] = { g_now + 0.45, a_why, 0.45 };
		return true;
	}

	void SetClip(RE::PlayerCharacter* pc, int a_clip)   // main thread
	{
		if (a_clip == g_anim.clip)
			return;
		if (g_rankHold.at > 0. && g_anim.clip == g_rankHold.held) {   // 12-07 kept a moment (LandOutOfFall)
			if (g_now < g_rankHold.at && (a_clip == kCNone || a_clip == kCBridgeStand)) {
				g_rankHold.next = a_clip;
				return;
			}
			g_rankHold = {};   // a clip of the fall slot again (fell back onto the rope ...): now
		}
		// 11-26 (the animation session padded the one-shot clips 0.5 s - the stagger slot's ends staggerStop 0.5 s later now): off a stagger-slot
		// clip (the launches, the jump off, the rappel's pin) onto anything else - its stagger ended by us first, while its rank is still on (no
		// vanilla stagger shown; the flag off too: the furniture is not taken while it is on)
		const auto stagSlot = [](int a) { return a == 37 || a == 38 || a == 45 || a == 46; };
		if (pc && stagSlot(g_anim.rank) && !stagSlot(a_clip)) {
			bool       gs = false;
			const bool stag = pc->AsActorState()->IsStaggered() || (pc->GetGraphVariableBool("IsStaggering", gs) && gs);
			if (stag) {
				pc->NotifyAnimationGraph("staggerStop");
				pc->AsActorState()->actorState2.staggered = 0;
				SKSE::log::info("grapple: {} -> {}: its stagger ended (staggerStop)", ClipName(g_anim.clip), ClipName(a_clip));
			}
		}
		if (AnimFaction())
			SKSE::log::info("grapple: clip {} -> {} ({:.2f} s in)", ClipName(g_anim.clip), ClipName(a_clip), g_now - g_run.started);
		g_anim.clip = a_clip;
		g_anim.since = g_now;
		SetRank(pc, a_clip);
		if (a_clip > 0 && !Twin(a_clip) && AnimFaction()) {   // 11-24 a one-shot: what plays, now and a little after (the probe)
			const char* what = ClipName(a_clip);
			ClipFix::Log(pc, what, 0.);
			ClipFix::pending[0] = { g_now + 0.15, what, 0.15 };
			ClipFix::pending[1] = { g_now + 0.6, what, 0.6 };
		}
	}

	// 11-23 QA: kSaveGame (before the save is written) - no rank of ours in a save (a save loaded without this DLL would keep the clip on every
	// jump); AnimTick puts it back on the next frame
	void BridgePreSave();   // 11-24 grapple_bridge.inc
	void QuietColPreSave(RE::PlayerCharacter* pc);   // 11-24 (below, by End)
	void PreSave()
	{
		BridgePreSave();   // 11-24 the followers held for the bridge let go (not waiting for ever in a save)
		auto* pc = RE::PlayerCharacter::GetSingleton();
		QuietColPreSave(pc);   // 11-24 the collision on, the noise given back (taken again on the next frame)
		if (pc && g_anim.fac && g_anim.rank != kCNone) {
			pc->AddToFaction(g_anim.fac, -1);
			g_anim.rank = kCNone;
		}
	}

	void AnimTick(RE::PlayerCharacter* pc)   // a loop nearly played out: over to its twin and back (it starts again)
	{
		if (g_anim.clip <= 0)
			return;
		if (g_anim.rank == kCNone) {   // taken off for a save
			SetRank(pc, g_anim.clip);
			return;
		}
		if (const int tw = Twin(g_anim.clip); tw && g_now - g_anim.since >= kLoopTwinAt) {
			g_anim.since = g_now;
			SetRank(pc, g_anim.rank == g_anim.clip ? tw : g_anim.clip);
		}
	}

	// a clip's ref (x right, y ahead, z up from its start) at a time
	template <std::size_t N>
	RE::NiPoint3 RefAt(const float (&a_ref)[N][3], float a_t)
	{
		const float at = std::clamp(a_t * kGrRefFps, 0.f, static_cast<float>(N - 1));
		const auto  i = std::min(static_cast<std::size_t>(at), N - 2);
		const float u = at - static_cast<float>(i);
		return { a_ref[i][0] + (a_ref[i + 1][0] - a_ref[i][0]) * u, a_ref[i][1] + (a_ref[i + 1][1] - a_ref[i][1]) * u,
			a_ref[i][2] + (a_ref[i + 1][2] - a_ref[i][2]) * u };
	}

	// the launch's left arm: from the press (frame 0 = the aim, faded in 0.15 s), the hook out at kGrLaunchFire, the fist on the rope at
	// kGrLaunchGrip, held at kGrLaunchEnd while nobody pulls; faded out over 0.2 s from the pull (the fall clip's left arm takes over) or the end
	struct LaunchRun   // main thread
	{
		bool         active = false;
		double       start = 0., outAt = -1.;
		RE::NiPoint3 at;          // the bite (kept through the fade-out after the run is gone)
		float        w0 = 0.f;    // 11-23 QA: the weight it starts from (a re-fire in the last one's fade-out: no snap)
		float        lastW = 0.f;
		bool         full = false;   // 11-23 c: the full-body clip plays - the arm only turned onto the bite (no table)
		float        fire = 0.f;     // ... its hook out (the turn full by then)
		float        grip = 99.f;    // 11-25 ... the fist on the rope: the turn gone 0.15 s after (the right hand on the rope too - it pulled the fists apart)
	};
	LaunchRun g_lr;
	struct LaunchPose   // under g_mx: written by Tick, read by Pose (right after the animation)
	{
		bool         on = false;
		float        t = 0.f, w = 0.f;
		RE::NiPoint3 at;   // the aim's point (the bite)
		bool         full = false;   // 11-23 c
	};
	LaunchPose g_lp;
	struct TiltPose   // 11-23 b, under g_mx: the 3rd-person body turned about the left hand (the swing's lean along the rope)
	{
		bool         on = false;
		RE::NiPoint3 axis{ 1.f, 0.f, 0.f };
		float        ang = 0.f;
	};
	TiltPose     g_tp;
	RE::NiPoint3 g_handOff{ 0.f, 0.f, 165.f };   // under g_mx: the left hand off the root in this frame's clip (before the lean)
	float        g_tiltAng = 0.f;                // main: the lean now (eased)

	void LeanTo(float a_ang, RE::NiPoint3 a_axis, float dt)   // main: the lean eased toward a_ang
	{
		g_tiltAng += (a_ang - g_tiltAng) * std::min(1.f, dt * 8.f);
		if (std::abs(g_tiltAng) < 0.002f && std::abs(a_ang) < 0.002f)
			g_tiltAng = 0.f;
		const bool axisOK = a_axis.Unitize() > 0.5f;
		std::scoped_lock lk(g_mx);
		g_tp.on = g_tiltAng != 0.f;
		g_tp.ang = g_tiltAng;
		if (axisOK)
			g_tp.axis = a_axis;
	}
	void LeanOff()
	{
		g_tiltAng = 0.f;
		std::scoped_lock lk(g_mx);
		g_tp = {};
	}

	inline bool LaunchPulled() { return !g_lr.active || g_now - g_lr.start >= (g_lr.full ? g_run.gripAt : kGrLaunchPulled); }   // the rope pulled tight in the arm's clip
	inline void LaunchOut()
	{
		if (g_lr.active && g_lr.outAt < 0.)
			g_lr.outAt = g_now;
	}

	void LaunchTick()
	{
		const auto sm = [](float x) {
			x = std::clamp(x, 0.f, 1.f);
			return x * x * (3.f - 2.f * x);
		};
		LaunchPose p;
		if (g_lr.active) {
			const float lt = static_cast<float>(g_now - g_lr.start);
			float       w = g_lr.full ? g_lr.w0 + (1.f - g_lr.w0) * sm((lt - (g_lr.fire - 0.25f)) / 0.25f) :   // 11-23 c: the turn grows into the throw
			                            g_lr.w0 + (1.f - g_lr.w0) * sm(lt / 0.15f);
			if (g_lr.full)
				w *= 1.f - sm((lt - g_lr.grip) / 0.15f);
			if (g_lr.outAt >= 0.) {
				const float o = static_cast<float>(g_now - g_lr.outAt) / 0.2f;
				w *= 1.f - sm(o);
				if (o >= 1.f)
					g_lr = {};
			}
			g_lr.lastW = g_lr.active ? w : 0.f;
			p.on = g_lr.active && w > 0.001f;
			p.t = std::min(lt, kGrLaunchEnd);
			p.w = w;
			p.at = g_lr.at;
			p.full = g_lr.full;
		}
		std::scoped_lock lk(g_mx);
		g_lp = p;
	}

	// (the camera update) - told by four sentinel bones (the clavicles, the spine, COM). The head look's neck / head and the launch's upper arm
	// are not among them: on such a frame their turn was gone (the head / the arm snapped back to the clip a frame). Noted here as the graph
	// left them (pre) and as we left them (post); PoseLate turns them again when they are found back at pre
	struct LateFix   // under g_mx
	{
		RE::NiAVObject* node[4] = {};   // the neck, the head, the upper arm 3P / 1P
		RE::NiMatrix3   pre[4], post[4];
		bool            on[4] = {};
	};
	LateFix g_late;
	void LateNote(int a_i, RE::NiAVObject* a_n, const RE::NiMatrix3& a_pre)
	{
		g_late.node[a_i] = a_n;
		g_late.pre[a_i] = a_pre;
		g_late.post[a_i] = a_n->local.rotate;
		g_late.on[a_i] = true;
	}

	// under g_mx, right after the animation (PoseFingersPass, after GunPose): the table over the left arm, the arm turned at the shoulder from the
	// table's aim onto the bite (the turn measured on the table's frame 0, so the recoil and the grip move on from the aim as made)
	void LaunchArm(RE::PlayerCharacter* pc)
	{
		const auto mat = [](const float* m) {
			RE::NiMatrix3 r;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					r.entry[i][j] = m[i * 3 + j];
			return r;
		};
		const float w = g_lp.w;
		if (g_lp.full) {   // 11-23 c the full-body clip's arm as it is, only turned at the shoulder from where it points onto the bite
			for (int r = 0; r < 2; ++r) {
				auto* upper = r == 0 ? g_nodes.block3P[1].get() : g_nodes.guard[1].get();
				auto* hand = r == 0 ? g_nodes.block3P[7].get() : g_nodes.guard[7].get();
				if (!upper || !hand || !pc->Get3D(r == 1))
					continue;
				smpg::PoseUpdate(upper);   // 11-25 the world brought up to this frame's locals first (the last frame's has the turn in it)
				auto from = hand->world.translate - upper->world.translate;
				auto to = g_lp.at - upper->world.translate;
				if (from.Unitize() < 1.f || to.Unitize() < 1.f)
					continue;
				auto        axis = from.Cross(to);
				const float sn = axis.Unitize();
				if (sn < 1e-5f)
					continue;
				const float ang = std::min(std::atan2(sn, from.Dot(to)), r == 0 ? 1.2f : 0.5f);
				const auto  pre = upper->local.rotate;
				GunTurnBone(upper, GunAxisAngle(axis, ang * w));
				smpg::PoseUpdate(upper);
				LateNote(2 + r, upper, pre);   // 11-25
			}
			return;
		}
		for (int r = 0; r < 2; ++r) {
			const auto* arm = r == 0 ? kGrLaunchArm3P : kGrLaunchArm1P;
			const auto* fing = r == 0 ? kGrLaunchFingers3P : kGrLaunchFingers1P;
			const int   frames = r == 0 ? kGrLaunchFrames3P : kGrLaunchFrames1P;
			const float at = std::clamp(g_lp.t * static_cast<float>(kGrLaunchFps), 0.f, static_cast<float>(frames - 1));
			const int   i = std::min(static_cast<int>(at), frames - 2);
			const float u = at - static_cast<float>(i);
			const auto  bone = [&](int k) { return r == 0 ? g_nodes.block3P[k].get() : g_nodes.guard[k].get(); };
			auto*       top = bone(0);
			auto*       upper = bone(1);
			auto*       hand = bone(7);
			auto*       root = pc->Get3D(r == 1);
			if (!top || !top->parent || !upper || !hand || !root)
				continue;
			RE::NiMatrix3 anim[8];
			for (int k = 0; k < 8; ++k)
				if (auto* o = bone(k))
					anim[k] = o->local.rotate;
			// the turn: the table's aim (frame 0) as the arm hangs on this body now -> the bite
			for (int k = 0; k < 8; ++k)
				if (auto* o = bone(k))
					o->local.rotate = mat(arm[0][k]);
			smpg::PoseUpdate(top);
			auto       from = hand->world.translate - upper->world.translate;
			auto       to = g_lp.at - upper->world.translate;
			RE::NiPoint3 axis{};
			float      ang = 0.f;
			if (from.Unitize() > 1.f && to.Unitize() > 1.f) {
				axis = from.Cross(to);
				const float s = axis.Unitize();
				if (s > 1e-5f)
					ang = std::min(std::atan2(s, from.Dot(to)), r == 0 ? 1.2f : 0.5f);   // 1st person: kept on the screen
			}
			for (int k = 0; k < 8; ++k)
				if (auto* o = bone(k))
					o->local.rotate = Slerp(anim[k], Slerp(mat(arm[i][k]), mat(arm[i + 1][k]), u), w);
			for (int k = 0; k < 15; ++k)
				if (auto* n = g_nodes.finger[r][kL][k].get())
					n->local.rotate = Slerp(n->local.rotate, Slerp(mat(fing[i][k]), mat(fing[i + 1][k]), u), w);
			smpg::PoseUpdate(top);
			if (ang > 0.f) {
				GunTurnBone(upper, GunAxisAngle(axis, ang * w));
				smpg::PoseUpdate(upper);
			}
		}
		g_snap1P[kL].valid = false;   // ReassertFirstPersonHand must not put the open hand back over it
	}

	// 11-23 b: the swing's lean - the 3rd-person body (COM down) turned about the left hand (the rope's end) so it hangs along the rope. The hand's
	// offset from the root measured first (the clip's own). Called twice in a frame at times: once per graph write (COM's local as we left it = done)
	void Lean(RE::PlayerCharacter* pc)
	{
		static RE::NiPoint3 lastT{ 1e9f, 0.f, 0.f };
		auto* r3 = pc->Get3D(false);
		auto* hand = g_nodes.block3P[7].get();
		auto* com = g_nodes.bodyCom.get();
		if (!r3 || !hand || !com || !com->parent)
			return;
		if (std::memcmp(&com->local.translate, &lastT, sizeof(lastT)) == 0)
			return;
		// every frame. COM's world (and the hand under it) brought up to this frame's locals (the graph's) first
		smpg::PoseUpdate(com);
		g_handOff = hand->world.translate - r3->world.translate;
		if (!g_tp.on || std::abs(g_tp.ang) < 0.002f)
			return;
		const auto  R = GunAxisAngle(g_tp.axis, g_tp.ang);
		const auto  P = hand->world.translate;
		const auto& par = com->parent->world;
		const float ps = par.scale > 0.01f ? par.scale : 1.f;
		const auto  tw = P + R * (com->world.translate - P);
		com->local.rotate = par.rotate.Transpose() * (R * com->world.rotate);
		com->local.translate = (par.rotate.Transpose() * (tw - par.translate)) / ps;
		smpg::PoseUpdate(com);
		lastT = com->local.translate;
	}

	// along its aim (+40 up) and drops to -10 at its end; every pull / hang / wall / kick clip looks level at the wall, never up at the hook. So right
	// after the animation (after the arm and the lean) the neck and the head turn onto the hook, half each (the crossbow's look, gun.inc), 50 deg at
	// most, eased in and out: the launch (the bite), the pull / hanging / caught (the hook). Not over the lip (the vault's own look), not after a
	// bridge's shot (the clip looks down at the pin), not on a rappel (its clips look down). 3rd person only
	constexpr float kHeadLookMax = 0.87f;   // 50 deg
	struct HeadLook   // under g_mx
	{
		bool         on = false;
		float        w = 0.f;
		RE::NiPoint3 at;
	};
	HeadLook     g_hl;
	float        g_headW = 0.f;   // main: eased
	RE::NiPoint3 g_headAt;        // main: the last point looked at (kept through the fade-out)

	void HeadLookTick(float dt)   // main, every frame
	{
		const auto& r = g_run;
		float       want = 0.f;
		switch (r.st) {
		case St::kShoot:
		case St::kReel:
		case St::kHang:
		case St::kCatch:
			want = 1.f;
			break;
		case St::kWait:
			want = r.bridge ? 0.f : 1.f;   // a bridge: the pin's look down is the clip's
			break;
		default:
			break;
		}
		if (!g_gc.headLook)
			want = 0.f;
		if (want > 0.f)
			g_headAt = r.bite;
		g_headW += (want - g_headW) * std::min(1.f, dt * 3.f);   // 11-25 slower (was 6 / s: "the head twitches")
		if (want == 0.f && g_headW < 0.002f)
			g_headW = 0.f;
		std::scoped_lock lk(g_mx);
		g_hl.on = g_headW > 0.f;
		g_hl.w = g_headW;
		g_hl.at = g_headAt;
	}

	void HeadLook3P(RE::PlayerCharacter* pc)   // under g_mx, right after the animation
	{
		if (!g_hl.on || g_hl.w < 0.002f || !pc->Get3D(false))
			return;
		auto* head = g_nodes.gunHead.get();
		auto* neck = g_nodes.gunNeck.get();
		if (!head || !neck || !head->parent || !neck->parent)
			return;
		smpg::PoseUpdate(neck);   // 11-25 the world brought up to this frame's locals first (the last frame's has the turn in it: turned every other frame)
		auto fwd = head->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };   // the head's local +Y is its face (skeleton_female; head_check.py: the bind pose's +Y)
		auto        want = g_hl.at - head->world.translate;
		const float dist = want.Unitize();
		if (fwd.Unitize() <= 0.f || dist <= 0.f)
			return;
		// (220 -> 60) - was off at once under 40, the head sprang back from its look up to the clip's own
		float fadeW = std::clamp((dist - 60.f) / 160.f, 0.f, 1.f);
		fadeW = fadeW * fadeW * (3.f - 2.f * fadeW);
		if (fadeW < 0.002f)
			return;
		auto        axis = fwd.Cross(want);
		const float len = axis.Unitize();
		if (len < 1e-5f)
			return;
		const auto half = GunAxisAngle(axis, std::min(std::atan2(len, fwd.Dot(want)), kHeadLookMax) * g_hl.w * fadeW * 0.5f);
		const auto preN = neck->local.rotate, preH = head->local.rotate;
		GunTurnBone(neck, half);
		smpg::PoseUpdate(neck);
		GunTurnBone(head, half);
		smpg::PoseUpdate(head);
		LateNote(0, neck, preN);   // 11-25
		LateNote(1, head, preH);
	}

	void RopesRepin(RE::PlayerCharacter* pc);   // 11-24 grapple_bridge.inc
	void FeetOnRope(RE::PlayerCharacter* pc);

	void TwitchWatchPass(RE::PlayerCharacter* pc, bool a_late);   // 11-25 (below, by the refall)
	void Pose()   // under g_mx, right after the animation (PoseFingersPass, after GunPose)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc)
			return;
		for (bool& o : g_late.on)   // 11-25 a new pass: noted afresh
			o = false;
		if (g_lp.on)
			LaunchArm(pc);
		if (g_active.load())
			Lean(pc);
		HeadLook3P(pc);   // 11-24 the head onto the hook (after the arm and the lean)
		RopesRepin(pc);
		if (g_standing.load())
			FeetOnRope(pc);
		TwitchWatchPass(pc, false);   // 11-25
	}

	// 11-25 PoseFingersLate found the sentinels as our pass left them: the graph may still have written the head / the arm again - those found
	// back at the graph's value (pre) turned again (their world brought up to the new locals first)
	void PoseLate()   // under g_mx
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc)
			return;
		bool redo = false;
		for (int i = 0; i < 4; ++i)
			if (g_late.on[i] && g_late.node[i] && std::memcmp(&g_late.node[i]->local.rotate, &g_late.post[i], sizeof(RE::NiMatrix3)) != 0 &&
				std::memcmp(&g_late.node[i]->local.rotate, &g_late.pre[i], sizeof(RE::NiMatrix3)) == 0) {
				redo = true;
				smpg::PoseUpdate(g_late.node[i]);
			}
		if (!redo)
			return;
		for (bool& o : g_late.on)
			o = false;
		if (g_lp.on && g_lp.full)
			LaunchArm(pc);
		HeadLook3P(pc);
		TwitchWatchPass(pc, true);
	}

	// ---- the rope's look ----------------------------------------------------------------------------------------------------------------
	struct RopeGfx
	{
		RE::NiPointer<RE::NiNode>                  root;
		std::vector<RE::NiPointer<RE::NiAVObject>> segs;
		RE::NiPointer<RE::NiAVObject>              hook;
		RE::NiPointer<RE::NiAVObject>              hook2;   // 11-23 c a bridge's tail, pinned at the near lip
		bool                                       warned = false;
	};
	RopeGfx g_gfx;
	RopeGfx g_rapGfx;   // 11-24 the rappel's rope (grapple_rappel.inc; held still in the world by RopesRepin)
	struct RopeLast
	{
		double       at = -1.;   // 11-30 DrawRope's this frame (g_now): RopeLate draws it again after the camera
		RE::NiPoint3 from, to;
		float        wave = 0.f;
	};
	RopeLast g_ropeLast;
	bool     g_ropeLateNow = false;   // 11-30 RopeLate drawing (not noted as the frame's draw)

	// (the last fist holding it / the launcher -> the hook) and the rappel's tail (the lower fist -> the ground) as Verlet ropes - points every
	// 100 (the tail 80; 20 / 24 at most: 40 every 40 stretched 98 % in the preview's reel - too few passes for so many), the ends pinned (the
	// tail's lower one free), gravity 700, damping 0.996 a step, steps of 1/120 s (4 a frame at most), 40 passes of a one-way length (pulled
	// taut: not stretched; slack: sags), the wall's face (the edge's reading), the top behind the lip and the ground under the tail kept off;
	// drawn along a Catmull-Rom curve through the points, pieces of about 40. RopeLate: the ends pinned again on this frame's hands and settled
	// (no step). Looks only: nothing moves the player.
	// step), stiff (each step each point eased 0.3 toward its neighbours' middle), still after a resample; the preview's jitter 12.8 -> 1.4
	constexpr float kRopeGrav = 1400.f, kRopeDamp = 0.95f, kRopeStiff = 0.3f;
	struct VRope
	{
		std::vector<RE::NiPoint3> p, q;   // the points now, a step ago
		float                     extra = 0.f;   // the main rope: the throw's slack still out
		double                    at = -1.;      // the last step's g_now
		RE::NiPoint3              a0, b0;        // the ends then
		bool                      on = false;
	};
	VRope g_vr, g_vrTail;
	bool  g_vrThrown = false;   // the hook thrown (the whip) since the last simulated frame: the throw's slack at the bite
	float WallOffAt(const Edge& e, float z);

	void VRopeKeepOff(RE::NiPoint3& p, const Edge* e, float a_floor)
	{
		if (p.z < a_floor)
			p.z = a_floor;
		if (!e || e->profN <= 0)
			return;
		const float o = (p - e->lip).Dot(e->out);
		if (p.z <= e->lip.z - 2.f) {   // the wall's face (in front of it only: not one far behind)
			const float face = WallOffAt(*e, p.z);
			if (face > -kProbeIn + 1.f && o < face + 3.f && o > face - 60.f)
				p += e->out * (face + 3.f - o);
		} else if (o < 3.f && o > -400.f && p.z < e->lip.z + 3.f)
			p.z = e->lip.z + 3.f;   // over the top: on it
	}

	std::vector<RE::NiPoint3> VRopeResample(const std::vector<RE::NiPoint3>& a, int n)
	{
		std::vector<float> cum(a.size(), 0.f);
		for (std::size_t i = 1; i < a.size(); ++i)
			cum[i] = cum[i - 1] + a[i].GetDistance(a[i - 1]);
		std::vector<RE::NiPoint3> out;
		out.reserve(n);
		std::size_t j = 1;
		for (int k = 0; k < n; ++k) {
			const float s = cum.back() * static_cast<float>(k) / static_cast<float>(n - 1);
			while (j + 1 < a.size() && cum[j] < s)
				++j;
			const float seg = cum[j] - cum[j - 1];
			const float f = seg > 1e-4f ? (s - cum[j - 1]) / seg : 0.f;
			out.push_back(a[j - 1] + (a[j] - a[j - 1]) * f);
		}
		return out;
	}

	// a_b: the far end pinned there (nullptr: free - the tail); a_dt 0: settled on the ends only (RopeLate)
	void VRopeStep(VRope& v, const RE::NiPoint3& a_a, const RE::NiPoint3* a_b, float a_len, float a_seg, int a_max, const Edge* e, float a_floor, float a_dt)
	{
		const int  N = std::clamp(static_cast<int>(std::round(a_len / a_seg)), 3, a_max);
		const auto end = a_b ? *a_b : a_a - kUp * a_len;
		if (!v.on || v.p.size() < 2 || v.a0.GetDistance(a_a) > 300.f || (a_b && v.b0.GetDistance(*a_b) > 300.f)) {   // new / jumped: straight
			v.p.resize(N + 1);
			for (int i = 0; i <= N; ++i)
				v.p[i] = a_a + (end - a_a) * (static_cast<float>(i) / static_cast<float>(N));
			v.q = v.p;
			v.on = true;
			v.a0 = a_a;
			v.b0 = end;
		} else if (static_cast<int>(v.p.size()) != N + 1) {   // reeled in / paid out: the points spread along it again
			v.p = VRopeResample(v.p, N + 1);
			v.q = v.p;   // 12-06 b: still - q resampled apart from p kicked the points (the preview's worst jitter)
		}
		auto&       p = v.p;
		auto&       q = v.q;
		const float r = a_len / static_cast<float>(N);
		const int   ns = a_dt > 0.f ? std::clamp(static_cast<int>(std::ceil(a_dt * 120.f - 1e-4f)), 1, 4) : 0;
		const float h = ns ? a_dt / static_cast<float>(ns) : 0.f;
		const int   last = a_b ? N - 1 : N;   // the last point free to move
		for (int k = 1; k <= std::max(ns, 1); ++k) {
			const float f = ns ? static_cast<float>(k) / static_cast<float>(ns) : 1.f;
			if (ns)
				for (int i = 1; i <= last; ++i) {
					const auto vel = (p[i] - q[i]) * kRopeDamp;
					q[i] = p[i];
					p[i] += vel;
					p[i].z -= kRopeGrav * h * h;
				}
			p[0] = v.a0 + (a_a - v.a0) * f;
			if (a_b)
				p[N] = v.b0 + (*a_b - v.b0) * f;
			if (ns) {   // 12-06 b: stiff - the kinks eased (from the step's points), the sag kept
				auto prev = p[0];
				for (int i = 1; i < N; ++i) {
					const auto cur = p[i];
					p[i] += ((prev + p[i + 1]) * 0.5f - cur) * kRopeStiff;
					prev = cur;
				}
			}
			for (int it = 0; it < 40; ++it) {
				const bool back = (it & 1) != 0;
				for (int jj = 0; jj < N; ++jj) {
					const int   j = back ? N - 1 - jj : jj;
					const auto  d = p[j + 1] - p[j];
					const float l = d.Length();
					if (l <= r || l < 1e-4f)
						continue;
					const float w0 = j == 0 ? 0.f : 1.f, w1 = j + 1 > last ? 0.f : 1.f;
					if (w0 + w1 <= 0.f)
						continue;
					const auto c = d * ((l - r) / l / (w0 + w1));
					p[j] += c * w0;
					p[j + 1] -= c * w1;
				}
				for (int i = 1; i <= last; ++i)
					VRopeKeepOff(p[i], e, a_floor);
			}
		}
		v.a0 = a_a;
		if (a_b)
			v.b0 = *a_b;
	}

	void VRopeSmooth(const std::vector<RE::NiPoint3>& a, std::vector<RE::NiPoint3>& a_out)   // appended from a[1] on: pieces of about 40 along the curve
	{
		const int n = static_cast<int>(a.size());
		for (int i = 0; i + 1 < n; ++i) {
			const auto& p0 = a[std::max(i - 1, 0)];
			const auto& p1 = a[i];
			const auto& p2 = a[i + 1];
			const auto& p3 = a[std::min(i + 2, n - 1)];
			const int   m = std::max(1, static_cast<int>(std::round(p1.GetDistance(p2) / kRopeSeg)));
			for (int k = 1; k <= m; ++k) {
				const float t = static_cast<float>(k) / static_cast<float>(m), t2 = t * t, t3 = t2 * t;
				a_out.push_back((p1 * 2.f + (p2 - p0) * t + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * t2 + (p3 - p0 + (p1 - p2) * 3.f) * t3) * 0.5f);
			}
		}
	}

	void DropRope()
	{
		g_ropeLast.at = -1.;   // 11-30
		g_vr = {};
		if (g_gfx.root && g_gfx.root->parent)
			g_gfx.root->parent->DetachChild(g_gfx.root.get());
		const bool w = g_gfx.warned;
		g_gfx = {};
		g_gfx.warned = w;
	}

	RE::NiMatrix3 AlongY(const RE::NiPoint3& a_dir)   // local +Y onto a_dir, local +Z as near up as it goes
	{
		auto y = a_dir;
		const float l = y.Length();
		y = l > 1e-4f ? y / l : RE::NiPoint3{ 0.f, 1.f, 0.f };
		auto z = kUp - y * y.Dot(kUp);
		if (z.SqrLength() < 1e-6f)
			z = { 1.f, 0.f, 0.f };
		z.Unitize();
		return Axes(y.Cross(z), y, z);
	}

	// rope through where they hold it, not through the palm"): a fist's middle from its bones only. H the hand, f along it (to Finger20), t
	// to the thumb (Finger00); n = t x f (the left hand's negated), off f; l = f x n. 3P: H + 8.08 f + 3.04 n -+ 0.68 l (left -, right +);
	// 1P: 8.60 / 3.29 / 0.89. No fingers found: the hand
	// hilt fist (2hm_idle's, tightened). Its middle and the rope's way through it (a, from the little finger's side out at the web), 3P / 1P
	// apart: L 6.83 f + 2.67 n - 0.56 l (1P 7.67 / 3.18 / -0.75), R 7.64 / 2.56 / +0.33 (1P 6.69 / 2.44 / +0.75); a = 0.766 f -+ 0.643 l
	bool Fist(RE::NiAVObject* a_root, bool a_left, bool a_fp, RE::NiPoint3& a_out, RE::NiPoint3* a_axis = nullptr)
	{
		auto* h = a_root ? a_root->GetObjectByName(a_left ? "NPC L Hand [LHnd]" : "NPC R Hand [RHnd]") : nullptr;
		if (!h)
			return false;
		const auto H = h->world.translate;
		a_out = H;
		if (a_axis)
			*a_axis = {};
		auto* f20 = a_root->GetObjectByName(a_left ? "NPC L Finger20 [LF20]" : "NPC R Finger20 [RF20]");
		auto* f00 = a_root->GetObjectByName(a_left ? "NPC L Finger00 [LF00]" : "NPC R Finger00 [RF00]");
		if (!f20 || !f00)
			return true;
		auto f = f20->world.translate - H;
		auto t = f00->world.translate - H;
		if (f.Length() < 1e-3f || t.Length() < 1e-3f)
			return true;
		f.Unitize();
		t.Unitize();
		auto n = t.Cross(f);
		if (a_left)
			n = n * -1.f;
		n = n - f * n.Dot(f);
		if (n.Length() < 1e-3f)
			return true;
		n.Unitize();
		const auto l = f.Cross(n);
		float      ka, kb, kc;
		if (a_left) {
			ka = a_fp ? 7.67f : 6.83f;
			kb = a_fp ? 3.18f : 2.67f;
			kc = a_fp ? -0.75f : -0.56f;
		} else {
			ka = a_fp ? 6.69f : 7.64f;
			kb = a_fp ? 2.44f : 2.56f;
			kc = a_fp ? 0.75f : 0.33f;
		}
		a_out = H + f * ka + n * kb + l * kc;
		if (a_axis) {
			*a_axis = f * 0.766f + l * (a_left ? -0.643f : 0.643f);
			a_axis->Unitize();
		}
		return true;
	}

	bool FistOf(RE::PlayerCharacter* pc, bool a_left, RE::NiPoint3& a_out, RE::NiPoint3* a_axis = nullptr)   // the fist the player sees (1st person: the arms' skeleton)
	{
		auto*      cam = RE::PlayerCamera::GetSingleton();
		const bool fp = cam && cam->IsInFirstPerson();
		for (bool first : { fp, false })
			if (Fist(pc->Get3D(first), a_left, first, a_out, a_axis))
				return true;
		return false;
	}

	// HiddenBlade_Mech_L), from the bones: fa along the forearm (forearm -> hand), nf the palm's way off it, th = nf x fa;
	// 3P H - 1.29 fa + 2.03 nf + 2.74 th, 1P H - 1.29 fa + 2.10 nf + 2.69 th. No forearm / fingers: the hand
	bool Launcher(RE::NiAVObject* a_root, bool a_fp, RE::NiPoint3& a_out)
	{
		auto* h = a_root ? a_root->GetObjectByName("NPC L Hand [LHnd]") : nullptr;
		if (!h)
			return false;
		const auto H = h->world.translate;
		a_out = H;
		auto* e = a_root->GetObjectByName("NPC L Forearm [LLar]");
		auto* f20 = a_root->GetObjectByName("NPC L Finger20 [LF20]");
		auto* f00 = a_root->GetObjectByName("NPC L Finger00 [LF00]");
		if (!e || !f20 || !f00)
			return true;
		auto fa = H - e->world.translate;
		auto f = f20->world.translate - H;
		auto t = f00->world.translate - H;
		if (fa.Length() < 1e-3f || f.Length() < 1e-3f || t.Length() < 1e-3f)
			return true;
		fa.Unitize();
		f.Unitize();
		t.Unitize();
		auto n = t.Cross(f) * -1.f;
		if (n.Length() < 1e-3f)
			return true;
		n.Unitize();
		auto nf = n - fa * n.Dot(fa);
		if (nf.Length() < 1e-3f)
			return true;
		nf.Unitize();
		auto th = nf.Cross(fa);
		th.Unitize();
		a_out = H - fa * 1.29f + nf * (a_fp ? 2.10f : 2.03f) + th * (a_fp ? 2.69f : 2.74f);
		return true;
	}

	// the rope from the hand to the hook; a_wave 0..1: the whip of the throw, dying away along it
	// 11-25 late night: a rope's piece onto its leg - shorter than its 40: stretched along its +Y only (its thickness kept); longer: the
	// uniform scale (its bound grows with it - a stretched one could be culled at the screen's edge: the review)
	inline void PlaceSeg(RE::NiAVObject* a_seg, const RE::NiPoint3& a_at, const RE::NiPoint3& a_d, float a_s)
	{
		if (a_s <= 1.f)
			PlaceWorld(a_seg, a_at, StretchY(AlongY(a_d), a_s), 1.f);
		else
			PlaceWorld(a_seg, a_at, AlongY(a_d), a_s);
	}

	// no stake.nif: the hook
	constexpr const char* kStakeNif = "HiddenBlade\\grapple\\stake.nif";
	RE::NiNode*           StakeShot()
	{
		auto* m = LoadModel(kStakeNif);
		if (!m)
			return LoadModel(kHookNif);
		auto* n = RE::NiNode::Create(1);
		if (!n)
			return m;
		n->name = "HiddenBlade_StakeShot";
		RE::NiMatrix3 rx;
		rx.entry[0][0] = 1.f;
		rx.entry[0][1] = 0.f;
		rx.entry[0][2] = 0.f;
		rx.entry[1][0] = 0.f;
		rx.entry[1][1] = 0.f;
		rx.entry[1][2] = -1.f;
		rx.entry[2][0] = 0.f;
		rx.entry[2][1] = 1.f;
		rx.entry[2][2] = 0.f;
		m->local.rotate = rx;
		n->AttachChild(m, true);
		return n;
	}

	// as the 3rd person's clip: clips_1p.json has the grips of a few only, the same where it has them). 1 held, 0 not, -1 not known (the old test:
	// within 18 of the line)
	int RopeHeldBy(bool a_left)
	{
		const float t = static_cast<float>(g_now - g_anim.since);
		switch (g_anim.clip) {
		case kCPullL:
		case kCHangL:
		case kCWallL:
		case kCSwingWallL:
		case kCKickL:
		case kCKickR:
		case kCStepL:
		case kCStepR:
			return a_left ? 1 : 0;   // *_L / *_ropeL: the left fist only
		case kCVault:
			return a_left && t < 0.1f ? 1 : 0;   // vault: the left fist frames 0 - 2 (TopRope lets the rope go at 0.25 s)
		case kCLaunchUp:
			return t >= (a_left ? 0.733f : 0.9f) ? 1 : 0;   // launch_up: the left fist from frame 22, the right from 27
		case kCLift:
		case kCHaul:
		case kCWallKick:
		case kCWallKickB:
			return 1;   // both fists all along
		case kCKickVault:
			return t < (a_left ? 0.633f : 0.667f) ? 1 : 0;   // kick_to_vault: the left fist to frame 18, the right to 19
		default:
			return -1;
		}
	}

	void DrawRope(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, float a_wave)
	{
		if (!g_ropeLateNow)
			g_ropeLast = { g_now, a_from, a_to, a_wave };   // 11-30 RopeLate
		auto* parent = WorldParent(pc);
		if (!parent) {
			DropRope();
			return;
		}
		if (!g_gfx.root || g_gfx.root->parent != parent) {
			DropRope();
			auto* root = RE::NiNode::Create(0);
			if (!root)
				return;
			root->name = "HiddenBlade_Grapple";
			parent->AttachChild(root, true);
			g_gfx.root.reset(root);
			if (auto* h = g_run.bridge ? StakeShot() : LoadModel(kHookNif)) {   // 11-25 night a bridge's: the stake
				root->AttachChild(h, true);
				g_gfx.hook.reset(h);
			} else if (!g_gfx.warned) {
				g_gfx.warned = true;
				SKSE::log::warn("grapple: {} not loaded", kHookNif);
			}
		}
		// launcher (HandPos: the left wrist's bracer) through the fists holding it - the left one, then the right one - to the hook. A fist holds
		// it when it is within 18 of the line on to the hook, 1 - 70 on from the last point (no per-clip table: let go = off the line). Not while
		// it is thrown (the whip)
		RE::NiPoint3 key[6];
		int          nk = 0;
		key[nk++] = a_from;
		if (a_wave < 0.05f) {
			// 11-25 b (6.9): into each holding fist at its little finger's side, out at the web (3.6 either side of its middle). 11-30: a fist the
			// clip has on the rope (RopeHeldBy) always - however far off the straight line it is; the fists in their order along the way to the
			// hook. A clip not in the table: the old test (within 18 of the line, 1 - 70 on)
			struct HeldFist
			{
				RE::NiPoint3 p, ax;
				float        along;
			};
			HeldFist   fs[2];
			int        nf = 0;
			const auto d0 = a_to - a_from;
			const float l0 = d0.Length();
			if (l0 >= 30.f) {
				const auto u0 = d0 / l0;
				for (const bool left : { true, false }) {
					RE::NiPoint3 fist, ax;
					const int    held = RopeHeldBy(left);
					if (held == 0 || !FistOf(pc, left, fist, &ax))
						continue;
					const float along = (fist - a_from).Dot(u0);
					if (held < 0 && !(along > 1.f && along < 70.f && (fist - (a_from + u0 * along)).Length() < 18.f))
						continue;
					fs[nf++] = { fist, ax, along };
				}
			}
			if (nf == 2 && fs[1].along < fs[0].along)
				std::swap(fs[0], fs[1]);
			for (int i = 0; i < nf; ++i) {
				const auto next = i + 1 < nf ? fs[i + 1].p : a_to;
				auto       ax = fs[i].ax;
				if (ax.Dot(next - key[nk - 1]) < 0.f)
					ax = ax * -1.f;   // out toward the next one / the hook
				key[nk++] = fs[i].p - ax * 3.6f;
				key[nk++] = fs[i].p + ax * 3.6f;
			}
		}
		key[nk++] = a_to;
		const bool  bent = nk > 2;   // through a fist (no whip then)
		const bool                phys = g_gc.ropePhys && a_wave < 0.05f && !g_run.bridge;
		std::vector<RE::NiPoint3> pts;
		if (!phys) {
			if (!g_ropeLateNow) {
				g_vr.on = false;
				g_vr.at = -1.;
				if (a_wave >= 0.05f)
					g_vrThrown = true;
			}
		} else {
			const auto  A = key[nk - 2];
			const float dist = A.GetDistance(a_to);
			const Edge* edge = g_run.e.profN > 0 && g_run.e.lip.GetDistance(a_to) < 250.f ? &g_run.e : nullptr;
			float       dt = 0.f;
			if (!g_ropeLateNow) {
				dt = g_vr.at < 0. ? 0.f : std::clamp(static_cast<float>(g_now - g_vr.at), 0.f, 1.f / 30.f);
				if (!g_vr.on)
					g_vr.extra = g_vrThrown ? g_gc.ropeSlack * dist : 0.f;
				else
					g_vr.extra *= std::exp(-dt / 0.25f);   // 12-06 b: was 0.35
				g_vrThrown = false;
				g_vr.at = g_now;
			}
			VRopeStep(g_vr, A, &a_to, std::max(dist * (1.f + g_gc.ropeSag) + g_vr.extra, 1.f), 100.f, 20, edge, -1e9f, dt);
			for (int i = 1; i < nk - 1; ++i) {   // the short stretches through the fists: straight, as before
				const int m = std::max(1, static_cast<int>(std::round(key[i].GetDistance(key[i - 1]) / kRopeSeg)));
				for (int j = 0; j < m; ++j)
					pts.push_back(key[i - 1] + (key[i] - key[i - 1]) * (static_cast<float>(j) / static_cast<float>(m)));
			}
			pts.push_back(g_vr.p.front());
			VRopeSmooth(g_vr.p, pts);
		}
		const auto  from = a_from;
		const auto  d = a_to - from;
		const float len = d.Length();
		int         legSeg[5] = { 0, 0, 0, 0, 0 };
		int         n = 0;
		if (bent) {
			for (int i = 1; i < nk; ++i) {
				legSeg[i - 1] = std::max(1, static_cast<int>(std::round(key[i].GetDistance(key[i - 1]) / kRopeSeg)));
				n += legSeg[i - 1];
			}
			n = std::min(n, 120);
		} else
			n = std::clamp(static_cast<int>(std::round(len / kRopeSeg)), 1, 120);
		if (phys)
			n = std::clamp(static_cast<int>(pts.size()) - 1, 1, 120);
		while (static_cast<int>(g_gfx.segs.size()) < n) {
			auto* s = LoadModel(kRopeNif);
			if (!s) {
				if (!g_gfx.warned) {
					g_gfx.warned = true;
					SKSE::log::warn("grapple: {} not loaded, no rope", kRopeNif);
				}
				break;
			}
			g_gfx.root->AttachChild(s, true);
			g_gfx.segs.emplace_back(s);
		}
		PlaceWorld(g_gfx.root.get(), { 0.f, 0.f, 0.f }, RE::NiMatrix3{}, 1.f);
		// the whip: sideways and up off the straight line, most near the hand, gone at the hook
		auto side = d.Cross(kUp);
		if (side.SqrLength() < 1e-6f)
			side = { 1.f, 0.f, 0.f };
		side.Unitize();
		const auto lift = side.Cross(d / std::max(len, 1e-3f));
		const float amp = a_wave * std::min(30.f, 0.06f * len);
		const auto point = [&](int k) {
			if (phys)
				return pts[std::min(static_cast<std::size_t>(k), pts.size() - 1)];
			if (bent) {   // 11-25: leg by leg (each its share of the segments: the bends right at the fists)
				int kk = k;
				for (int i = 1; i < nk; ++i) {
					if (kk <= legSeg[i - 1] || i == nk - 1)
						return key[i - 1] + (key[i] - key[i - 1]) * (static_cast<float>(std::min(kk, legSeg[i - 1])) / static_cast<float>(legSeg[i - 1]));
					kk -= legSeg[i - 1];
				}
				return key[nk - 1];
			}
			const float t = static_cast<float>(k) / static_cast<float>(n);
			const float w = amp * std::sin(3.14159265f * t) * (1.f - t);
			return from + d * t + side * (w * std::sin(9.f * t + static_cast<float>(g_now) * 25.f)) + lift * (w * 0.6f);
		};
		const int have = std::min(n, static_cast<int>(g_gfx.segs.size()));
		auto      a = point(0);
		for (int k = 0; k < static_cast<int>(g_gfx.segs.size()); ++k) {
			auto* seg = g_gfx.segs[k].get();
			if (k >= have) {
				seg->SetAppCulled(true);
				continue;
			}
			const auto  b = point(k + 1);
			const auto  ab = b - a;
			const float l = ab.Length();
			seg->SetAppCulled(false);
			PlaceSeg(seg, a, ab, std::max(l, 0.5f) / kRopeSeg);   // 11-25 late night (its thickness kept)
			a = b;
		}
		if (g_gfx.hook)
			PlaceWorld(g_gfx.hook.get(), a_to, AlongY(phys && pts.size() >= 2 ? a_to - pts[pts.size() - 2] : a_to - key[nk - 2]), 1.f);
		RE::NiUpdateData ud{};
		g_gfx.root->Update(ud);
	}

	// where the rope leaves the player: the left wrist's bracer, the blade's mechanism, as the player sees it (1st person: the arms' skeleton).
	// bracer point; DrawRope takes the rope on through the fists holding it
	RE::NiPoint3 HandPos(RE::PlayerCharacter* pc)
	{
		auto*      cam = RE::PlayerCamera::GetSingleton();
		const bool fp = cam && cam->IsInFirstPerson();
		RE::NiPoint3 p;
		for (bool first : { fp, false })
			if (Launcher(pc->Get3D(first), first, p))   // 11-25 the blade's mechanism (6.9)
				return p;
		p = pc->GetPosition();
		p.z += 110.f;
		return p;
	}

	// ---- the way up -----------------------------------------------------------------------------------------------------------------------
	// the wall's face past the lip's plane at a height (from the reading under the lip; above the lip: none)
	float WallOffAt(const Edge& e, float z)
	{
		if (e.profN <= 0 || z > e.lip.z)
			return -kProbeIn;
		const float i = (e.lip.z - 20.f - z) / 20.f;
		if (i <= 0.f)
			return e.prof[0];
		if (i >= static_cast<float>(e.profN - 1))
			return e.prof[e.profN - 1];
		const int   a = static_cast<int>(i);
		const float f = i - static_cast<float>(a);
		return e.prof[a] * (1.f - f) + e.prof[a + 1] * f;
	}

	// how far off the lip's plane the feet have to be at a height for the body (feet .. head) to keep off what sticks out
	float Clearance(const Edge& e, float zFeet)
	{
		float m = -kProbeIn;
		for (float z = zFeet - 10.f; z <= zFeet + 140.f; z += 10.f)
			m = std::max(m, WallOffAt(e, z));
		return std::max(g_gc.hangOut, 32.f + std::max(0.f, m));
	}

	// 11-23 QA: the wall's face ahead of the feet at a spot of the way (at the kick's contact height, kept under the lip): the wall clips
	// (SwingWallL / the kicks / WallL) are made for it 40 ahead, so they play only when it is within kWallReach
	constexpr float kWallReach = 60.f;
	float FaceAt(const Edge& e, const RE::NiPoint3& p)
	{
		return (p - e.lip).Dot(e.out) - WallOffAt(e, std::min(p.z + 46.f, e.lip.z - 20.f));
	}

	// soles kGrWallKickFeetZ (62) over it - the feet on the wall. LShape: on (the clips made, bWallKick, the faction there). LClear: the ref off
	// the lip's plane on the way up (the soles on the wall where there is one; else as Clearance). LReach: from here the feet reach a wall
#ifdef HB_GR_WALLKICK_CLIPS
	bool LShape() { return g_gc.wallKick && AnimFaction() != nullptr; }
	float LClear(const Edge& e, float z)
	{
		const float c = Clearance(e, z);
		const float face = WallOffAt(e, std::min(z + kGrWallKickFeetZ, e.lip.z - 20.f));
		return face > -kProbeIn + 1.f ? std::max(c, face + kGrWallKickWall) : c;
	}
	bool LReach(const Edge& e, const RE::NiPoint3& p)
	{
		const float face = WallOffAt(e, std::min(p.z + kGrWallKickFeetZ, e.lip.z - 20.f));
		return face > -kProbeIn + 1.f && (p - e.lip).Dot(e.out) - face <= kGrWallKickWall + 25.f;
	}
#else
	constexpr float kGrLiftLen = 0.f;
	bool LShape() { return false; }
	float LClear(const Edge& e, float z) { return Clearance(e, z); }
	bool LReach(const Edge&, const RE::NiPoint3&) { return false; }
#endif
	float Clr(const Edge& e, float z) { return LShape() ? LClear(e, z) : Clearance(e, z); }

	inline float Smooth(float t)
	{
		t = std::clamp(t, 0.f, 1.f);
		return t * t * (3.f - 2.f * t);
	}

#ifdef HB_GR_WALLKICK_CLIPS
	// the WallKicks at these parts of the lip's height over the feet - 2 from 1125 up (0.2, 0.55: hauled 0.2, 0.35, 0.45 - 100 between), 1 from
	// 0.364 of the height) - none
	constexpr float kV5FeetOff = 0.56f;   // WallKick: the feet off the wall
	constexpr float kV5Apex = 0.74f;      // ... its apex: hauled on from here
	bool KickV5() { return LShape() && g_gc.kickSpread; }
	bool KickOverhead(float a_rise, float a_level) { return a_level <= 150.f || a_level < 0.364f * a_rise; }
	int  KickPlanV5(float a_rise, float a_level, float (&a_f)[2])
	{
		if (KickOverhead(a_rise, a_level))
			return 0;
		if (a_rise >= 1125.f) {
			a_f[0] = 0.2f;
			a_f[1] = 0.55f;
			return 2;
		}
		if (a_rise >= 800.f) {
			a_f[0] = 0.38f;
			return 1;
		}
		return 0;
	}
	float KickApexRise() { return RefAt(kGrRefWallKick, kV5Apex).z; }

	// 300 short of the wall), a step up of 100+ in 30 to 150+ over the feet (its top level, under the hang point - 300 and 0.6 of the height);
	// its face found level at its top - 25 (toward the feet), room over its top (200). The WallKick's start: kGrWallKickWall off the face, the
	// soles 15 under its top at the plant
	struct Plat
	{
		RE::NiPoint3 from;   // the WallKick's start (its ref)
		RE::NiPoint3 face;   // the face's spot hit
		float        top = 0.f;
		float        out = 0.f;   // the edge this far along the way in
	};
	bool FindPlatform(RE::PlayerCharacter* pc, const Edge& e, const RE::NiPoint3& feet, const RE::NiPoint3& C, float hangZ, Plat& a_out)
	{
		auto fl = C - feet;
		fl.z = 0.f;
		const float D = fl.Unitize();
		if (D < 650.f)
			return false;
		const float hiZ = std::min(hangZ - 300.f, feet.z + 0.6f * (e.lip.z - feet.z));
		if (hiZ < feet.z + 150.f)
			return false;
		Hit         t;
		const auto  groundAt = [&](float d, float& g) {
			const auto p = feet + fl * d;
			if (Ray(pc, RE::NiPoint3{ p.x, p.y, hiZ + 60.f }, RE::NiPoint3{ p.x, p.y, feet.z - 80.f }, t) && t.n.z > 0.7f) {
				g = t.p.z;
				return true;
			}
			return false;
		};
		float prevG = feet.z, prevD = 0.f;
		for (float d = 200.f; d <= D - 300.f; d += 30.f) {
			float g = 0.f;
			if (!groundAt(d, g))
				continue;   // a hole / nothing level: the last ground kept
			if (g - feet.z >= 150.f && g - prevG >= 100.f && g <= hiZ) {
				float a = prevD, b = d;   // the edge between: halved 4 times
				for (int k = 0; k < 4; ++k) {
					const float m = (a + b) * 0.5f;
					float       gm = 0.f;
					if (groundAt(m, gm) && gm > g - 30.f)
						b = m;
					else
						a = m;
				}
				auto p0 = feet + fl * std::max(0.f, a - 80.f);
				auto p1 = feet + fl * (b + 20.f);
				p0.z = p1.z = g - 25.f;
				if (!Ray(pc, p0, p1, t) || std::abs(t.n.z) > 0.4f || -t.n.Dot(fl) < 0.6f)
					return false;   // no face toward the feet
				const auto face = t.p;
				auto       q = face + fl * 40.f;
				q.z = g + 5.f;
				if (Ray(pc, q, q + kUp * 200.f, t))
					return false;   // no room over its top
				a_out.top = g;
				a_out.face = face;
				a_out.out = b;
				a_out.from = face - fl * kGrWallKickWall;
				a_out.from.z = g - 15.f - kGrWallKickFeetZ - kGrWallKickPlantZ;
				return true;
			}
			prevG = g;
			prevD = d;
		}
		return false;
	}
#else
	bool KickV5() { return false; }
	bool KickOverhead(float, float) { return true; }
	int  KickPlanV5(float, float, float (&)[2]) { return 0; }
	float KickApexRise() { return 0.f; }
	struct Plat
	{
		RE::NiPoint3 from, face;
		float        top = 0.f, out = 0.f;
	};
	bool FindPlatform(RE::PlayerCharacter*, const Edge&, const RE::NiPoint3&, const RE::NiPoint3&, float, Plat&) { return false; }
#endif

	bool BuildPath(RE::PlayerCharacter* pc, Run& r, const char*& a_why, const RE::NiPoint3* a_feet = nullptr)   // a_feet: a dry run from there (no log)
	{
		const auto& e = r.e;
		const auto  feet = a_feet ? *a_feet : pc->GetPosition();
		const float hangZ = e.lip.z - g_gc.hangDrop;
		const auto  col = [&](float z, float d) {
            RE::NiPoint3 p = e.lip + e.out * d;
            p.z = z;
            return p;
		};
		r.path.clear();
		r.path.push_back(feet);
		const float dw = (feet - e.lip).Dot(e.out);   // the feet off the lip's plane
		const auto  along = RE::NiPoint3{ -e.out.y, e.out.x, 0.f };
		const float side = (feet - e.lip).Dot(along);   // and along the wall
		if (feet.z >= hangZ - 5.f) {
			a_why = "already up there";
			return false;
		}
		// 12-06 v5 (bKickSpread): the arc in onto the wall 100 under the first WallKick's plant at most, a low platform's edge on the way in kicked
		// off (WallKick to its apex, then a higher arc on in); the way so blocked: the old arc (pass 1)
		float       fr[2] = {};
		const int   nk = KickV5() ? KickPlanV5(e.lip.z - feet.z, std::sqrt(dw * dw + side * side), fr) : 0;
		float       z0 = feet.z;
		std::size_t platI = 0;
		Plat        pl{};
		Hit         t;
		for (int pass = KickV5() ? 0 : 1; pass < 2; ++pass) {
			r.path.resize(1);
			r.arcI = 14;
			r.platS = -1.f;
			platI = 0;
			z0 = feet.z;
			bool changed = false;
			if (dw > 90.f || std::abs(side) > 60.f) {   // off at an angle: in to the wall first, the feet off the ground in an arc
				float zc = std::min(hangZ, feet.z + std::max(60.f, std::clamp(0.25f + dw / 3000.f, 0.25f, 0.75f) * (hangZ - feet.z)));   // 11-24 night: from afar onto the wall higher up (a long pull straighter; was 0.25)
				if (pass == 0 && nk > 0) {
					const float low = std::max(feet.z + 60.f, feet.z + fr[0] * (e.lip.z - feet.z) - 100.f);
					changed = changed || low < zc - 1.f;
					zc = std::min(zc, low);
				}
				const bool plat = pass == 0 && !a_feet && FindPlatform(pc, e, feet, col(zc, Clr(e, zc)), hangZ, pl);   // not in the dry runs (their rays)
				if (plat) {
					changed = true;
					zc = std::min(hangZ, std::max(zc, pl.top + 150.f));
				}
				const auto C = col(zc, Clr(e, zc));   // 11-24 night: the L's (the soles on the wall)
				const auto arcTo = [&](const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, int a_n, float a_lift) {
					for (int i = 1; i <= a_n; ++i) {
						const float u = static_cast<float>(i) / static_cast<float>(a_n);
						auto        p = a_from + (a_to - a_from) * Smooth(u);
						p.z += a_lift * std::sin(3.14159265f * u);
						r.path.push_back(p);
					}
				};
				if (plat) {
					arcTo(feet, pl.from, 12, 50.f);
					platI = r.path.size() - 1;
					const auto up = pl.from + kUp * KickApexRise();   // the WallKick's rise to its apex
					arcTo(pl.from, up, 4, 0.f);
					arcTo(up, C, 14, 120.f);
					if (!a_feet)
						SKSE::log::info("grapple: a low platform on the way in - its top {:.0f} over the feet, its edge {:.0f} out of {:.0f}: kicked off it, "
										"onto the wall {:.0f} up", pl.top - feet.z, pl.out, dw, zc - feet.z);
				} else
					arcTo(feet, C, 14, 40.f);
				r.arcI = r.path.size() - 1;
				z0 = zc;
			}
			// up the wall; straight under it already: the start blended in over the first 80
			const auto start = r.path.back();
			for (float z = z0 + 15.f; z < hangZ; z += 15.f) {
				auto        p = col(z, Clr(e, z));
				const float bl = Smooth((z - z0) / 80.f);
				p = start + (p - start) * bl;
				p.z = z;
				r.path.push_back(p);
			}
			r.hangClear = Clr(e, hangZ);
			r.hangObst = Clearance(e, hangZ);   // 12-06
			r.path.push_back(col(hangZ, r.hangClear));
			r.cum.assign(r.path.size(), 0.f);
			for (std::size_t i = 1; i < r.path.size(); ++i)
				r.cum[i] = r.cum[i - 1] + r.path[i].GetDistance(r.path[i - 1]);
			r.angled = z0 > feet.z;   // 11-23 the arc first (14 points after the feet; 12-06 v5: to arcI)
			r.arcEnd = r.angled && r.cum.size() > r.arcI ? r.cum[r.arcI] : 0.f;
			if (platI)
				r.platS = r.cum[platI];
			// clear all the way: chest and head height, every few points (12-06 v5: the arc on from a platform also at the feet's)
			bool blocked = false;
			for (std::size_t i = 0; i + 1 < r.path.size() && !blocked; i += 3) {
				const std::size_t j = std::min(i + 3, r.path.size() - 1);
				for (float up : { 25.f, 70.f, 130.f }) {
					if (up < 50.f && !(platI && i >= platI + 4 && i < r.arcI))
						continue;
					if (Ray(pc, r.path[i] + kUp * up, r.path[j] + kUp * up, t)) {
						if (pass == 0 && changed) {   // 12-06 v5: the old arc instead
							blocked = true;
							if (!a_feet)
								SKSE::log::info("grapple: the way in low{} blocked at ({:.0f} {:.0f} {:.0f}), {} - the old arc", platI ? " (over the platform)" : "",
									t.p.x, t.p.y, t.p.z, LayerName(t.layer));
							break;
						}
						a_why = "something in the way up";
						if (!a_feet)
							SKSE::log::info("grapple: the way up is blocked at ({:.0f} {:.0f} {:.0f}), {} ({:.0f} up from the feet)", t.p.x, t.p.y, t.p.z,
								LayerName(t.layer), up);
						return false;
					}
				}
			}
			if (!blocked)
				break;
		}
		// over the lip: up past it, then in onto the top
		const auto H = r.path.back();
		r.topFrom = H;
		r.topMid = col(e.lip.z + 35.f, std::min(Clearance(e, hangZ), 45.f));
		r.topTo = e.lip - e.out * 45.f + kUp * 3.f;
		if (Ray(pc, r.topMid + kUp * 60.f, r.topTo + kUp * 60.f, t) || Ray(pc, H + kUp * 130.f, r.topMid + kUp * 130.f, t)) {
			a_why = "no way over the lip";
			return false;
		}
		r.heading = std::atan2(-e.out.x, -e.out.y);
		r.topMid0 = r.topMid;   // 11-23 b: as worked out (a retry over the lip goes from these)
		r.topTo0 = r.topTo;
		return true;
	}

	RE::NiPoint3 PathAt(const Run& r, float s)
	{
		if (r.path.empty())
			return {};
		if (s <= 0.f)
			return r.path.front();
		for (std::size_t i = 1; i < r.path.size(); ++i)
			if (r.cum[i] >= s) {
				const float seg = r.cum[i] - r.cum[i - 1];
				const float f = seg > 1e-3f ? (s - r.cum[i - 1]) / seg : 1.f;
				return r.path[i - 1] + (r.path[i] - r.path[i - 1]) * f;
			}
		return r.path.back();
	}

	// the ones between pushed off". The kicks and steps planned along the way once it is known: a ledge's top (where a run of the wall's reading
	// sticking out over 25 ends going up) stepped on (StepXRopeL, its foot down on the top), the wall kicked off every kKickGap where it is in reach
	// (the first right after the swing onto it: SwingWallL ends in KickLRopeL's start), none of them nearer than one's rise apart
	constexpr float kKickGap = 230.f;
	constexpr float kKickZone = 260.f;   // 11-24 night: a kick's share of the way at most (a taller way: pulled straight up first)
	constexpr float kStepIn = 14.f;   // a step: the feet this much in toward the wall (the foot onto the ledge, not in front of it)
#ifdef HB_GR_WALLKICK_CLIPS
	// N by the lip's height (fKickTwoAt / fKickThreeAt), fewer when they would be squeezed under 0.6 of their make. The last plant kGrKickVaultTop
	// x k under the lip, the WallKicks under it every kGrWallKickRise x k (k = 1 or less: the height from the first plant over the whole chain);
	// the way open: a spot that can be kicked" - a plant with no wall in reach moved to the nearest one within half a spacing, else left out;
	// the KickToVault's plant with no wall: the old vault at the way's end
	// 12-06 v5 (bKickSpread): the WallKicks at KickPlanV5's parts of the height (after the arc in); a target with no wall in reach: the lowest spot
	// with wall over it (250 over the last kick at least, 250 under the way's end at most), else within 60 under it; no KickToVault
	void PlanChainV5(Run& r)
	{
		const auto& e = r.e;
		const float total = r.cum.back();
		const auto  sAtZ = [&](float z) {
			for (std::size_t i = 1; i < r.path.size(); ++i)
				if (r.path[i].z >= z)
					return r.cum[i];
			return total;
		};
		const float feetZ = r.path.front().z;
		const float rise = e.lip.z - feetZ;
		r.kickWant = rise < g_gc.kick2At ? 1 : rise < g_gc.kick3At ? 2 : 3;
		auto        lv = r.path.front() - e.lip;
		lv.z = 0.f;
		const float level = lv.Length();
		float       fr[2] = {};
		const int   nk = KickPlanV5(rise, level, fr);
		const float s0 = r.angled ? r.arcEnd + 20.f : 30.f;
		const float sMax = total - 250.f;   // a kick's rise and a stretch hauled before the hang point
		std::string where;
		for (int i = 0; i < nk; ++i) {
			const float tz = feetZ + fr[i] * rise;
			const float t = std::max(s0, sAtZ(tz));
			const float lo = r.acts.empty() ? s0 : r.acts.back().s + 250.f;
			float       got = -1.f;
			for (float sv = std::max(t, lo); sv <= sMax && got < 0.f; sv += 15.f)
				if (LReach(e, PathAt(r, sv + kGrWallKickPlantZ)))
					got = sv;
			for (float sv = t - 15.f; got < 0.f && sv >= std::max(lo, t - 60.f); sv -= 15.f)
				if (LReach(e, PathAt(r, sv + kGrWallKickPlantZ)))
					got = sv;
			if (got >= 0.f) {
				r.acts.push_back({ got, false });
				where += fmt::format(" kick@{:.0f} ({:.0f} up, wanted {:.0f})", got, PathAt(r, got).z - feetZ, tz - feetZ);
			} else
				where += fmt::format(" (no wall from {:.0f} up)", tz - feetZ);
		}
		r.kvS = -1.f;
		SKSE::log::info("grapple: the kicks (v5) - the lip {:.0f} up, {:.0f} off level ({:.0f} deg: {}): {} planned, {} found, then hauled to the hang point and over{} "
						"(the way {:.0f} long, on the wall from {:.0f}):{}",
			rise, level, std::atan2(rise, level) * 57.29578f, KickOverhead(rise, level) ? "overhead - pulled straight up" : "at an angle", nk, r.acts.size(),
			r.platS >= 0.f ? fmt::format(", a platform's edge kicked off at {:.0f}", r.platS) : std::string{}, total, s0, where);
	}

	void PlanChain(Run& r)
	{
		if (KickV5()) {   // 12-06 v5 (the kickSpread branch below not reached any more)
			PlanChainV5(r);
			return;
		}
		const auto& e = r.e;
		const float total = r.cum.back();
		const auto  sAtZ = [&](float z) {
			for (std::size_t i = 1; i < r.path.size(); ++i)
				if (r.path[i].z >= z)
					return r.cum[i];
			return total;
		};
		const float s0 = r.angled ? r.arcEnd + 20.f : 30.f;   // after the arc (on the wall) / the Lift
		const float z0 = std::max(r.path.front().z + kGrRefLift[std::size(kGrRefLift) - 1][2], PathAt(r, s0).z);   // the first kick's start at the lowest (the Lift's rise)
		const float rise = e.lip.z - r.path.front().z;
		int         n = rise < g_gc.kick2At ? 1 : rise < g_gc.kick3At ? 2 : 3;
		r.kickWant = n;
		float k = 1.f;
		for (;; --n) {
			k = std::min(1.f, (e.lip.z - z0) / (kGrWallKickRise * static_cast<float>(n - 1) + kGrKickVaultTop));
			if (k >= 0.6f || n == 1)
				break;
		}
		k = std::max(k, 0.6f);
		const float sKV = sAtZ(e.lip.z - kGrKickVaultTop * k);
		std::string where;
		// bKickSpread - the plants from the lowest spot the feet reach (on from the Lift's rise) up to the KickToVault's, kKickSpMin - kKickSpMax
		// apart (a tall wall: pulled straight up under the first); squeezed under kKickSpMin: one fewer. Each moved a quarter spacing at most to
		// find the wall, kept 0.8 of a spacing off the last and the KickToVault's. Was: stacked down from under the lip 200 x k apart (k down to
		// 0.6), moved up to half a spacing, kept only 60 off the last (a kick 60 - 120 over the one before)
		constexpr float kKickSpMin = 180.f, kKickSpMax = 300.f;
		float sp = kGrWallKickRise * k, zFirst = e.lip.z - kGrKickVaultTop * k - sp * static_cast<float>(n - 1), win = sp * 0.5f, gap = 60.f;
		if (g_gc.kickSpread) {
			const float zKV = e.lip.z - kGrKickVaultTop * k;
			float       zLow = z0;
			for (float sv = s0; sv < sKV; sv += 15.f)   // the lowest plant the feet reach
				if (LReach(e, PathAt(r, sv + kGrWallKickPlantZ))) {
					zLow = std::max(z0, PathAt(r, sv).z);
					break;
				}
			while (n > 1 && (zKV - zLow) / static_cast<float>(n - 1) < kKickSpMin)
				--n;
			sp = n > 1 ? std::min(kKickSpMax, (zKV - zLow) / static_cast<float>(n - 1)) : 0.f;
			zFirst = zKV - sp * static_cast<float>(n - 1);
			win = sp * 0.25f;
			gap = sp * 0.8f;
			where += fmt::format(" (spread: {} kick(s) {:.0f} apart from {:.0f} over the feet)", n - 1, sp, zFirst - r.path.front().z);
		}
		for (int i = 0; i < n - 1; ++i) {
			const float t = sAtZ(zFirst + sp * static_cast<float>(i));
			bool        ok = false;
			for (float d = 0.f; d <= win && !ok; d += 15.f)
				for (const float sv : { t - d, t + d })
					if (!ok && sv >= s0 && sv < sKV - gap && (r.acts.empty() || sv > r.acts.back().s + gap) && LReach(e, PathAt(r, sv + kGrWallKickPlantZ * k))) {
						r.acts.push_back({ sv, false });
						where += fmt::format(" kick@{:.0f}", sv);
						ok = true;
					}
			if (!ok)
				where += fmt::format(" (nothing to kick at {:.0f})", t);
		}
		if (sKV >= s0 && sKV < total && LReach(e, PathAt(r, sKV + kGrWallKickPlantZ * k))) {
			r.kvS = sKV;
			where += fmt::format(" over@{:.0f}", sKV);
		} else
			where += " (no wall to kick over the lip from: the old vault at the way's end)";
		SKSE::log::info("grapple: the kicks (the L) - the lip {:.0f} up: {} wanted, {} kick(s) + {} (x {:.2f}, the way {:.0f} long):{}", rise, r.kickWant, r.acts.size(),
			r.kvS >= 0.f ? "the one over the lip" : "none over it", k, total, where);
	}
#endif

	void PlanActs(RE::PlayerCharacter* pc, Run& r)
	{
		r.acts.clear();
		r.actI = 0;
		r.wallAtArc = false;
		r.kvS = -1.f;   // 11-24 night
		r.platDone = r.platKick = r.arcOn = false;   // 12-06 v5
		if (!AnimFaction() || r.cum.size() < 2)
			return;
#ifdef HB_GR_WALLKICK_CLIPS
		if (r.chain) {   // 11-24 night the L-shaped way up (no swing onto the wall: the L reaches for it)
			PlanChain(r);
			return;
		}
#endif
		const auto& e = r.e;
		const float total = r.cum.back();
		r.wallAtArc = r.angled && r.path.size() > r.arcI && FaceAt(e, r.path[r.arcI]) <= kWallReach;
		const float s0 = r.angled ? r.arcEnd + 20.f : 60.f;   // after the swing's rise (20) / a little pull first
		const float sEnd = total - (kKickRise + 40.f);
		const auto  sAtZ = [&](float z) {
			for (std::size_t i = 1; i < r.path.size(); ++i)
				if (r.path[i].z >= z)
					return r.cum[i];
			return total;
		};
		std::vector<float> steps;
		for (int i = e.profN - 2; i >= 0; --i) {   // bottom up: prof[i] is 20 higher than prof[i + 1]
			if (!(e.prof[i + 1] > 25.f) || e.prof[i] > 25.f)
				continue;
			const float zl = e.lip.z - 20.f - 20.f * static_cast<float>(i + 1);   // the ledge's highest reading
			RE::NiPoint3 c = e.lip + e.out * std::clamp(e.prof[i + 1] * 0.5f, 10.f, 60.f);
			c.z = zl + 22.f;
			Hit   t;
			float top = zl + 10.f;
			if (Ray(pc, c, c - kUp * 40.f, t) && t.n.z > 0.6f)
				top = t.p.z;
			if (top > e.lip.z - g_gc.hangDrop - 40.f)
				continue;   // up where it hangs: not on the way
			const float s = sAtZ(top - 42.f);   // the foot down on it 0.18 s in (the feet 9 up by then, the ankle 41 over them)
			if (s < s0 || s > sEnd)
				continue;
			steps.push_back(s);
		}
		// of about 0.3 s each"; "nothing under the hook to put the feet on: pulled straight to it, no kicks; part of the way open: a spot that can
		// be kicked found"). How many by the lip's height over the feet (fKickTwoAt / fKickThreeAt), spread over the top end of the way (kKickZone
		// each at most: a tall wall pulled straight up first); each moved to the nearest spot within half a spacing that can be kicked (a ledge's
		// top: stepped on; else the wall in reach), else the nearest such spot anywhere on the way; none: left out (pulled past)
		const float rise = e.lip.z - r.path.front().z;
		const int   want = rise < g_gc.kick2At ? 1 : rise < g_gc.kick3At ? 2 : 3;
		r.kickWant = want;
		if (sEnd <= s0)
			return;
		const float zone = std::min(sEnd - s0, kKickZone * static_cast<float>(want));
		const float sp = zone / static_cast<float>(want);
		const auto  taken = [&](float s) {
			for (const auto& a : r.acts)
				if (std::abs(a.s - s) < kKickRise + 20.f)
					return true;
			return false;
		};
		const auto nearStep = [&](float s) {
			for (const float st : steps)
				if (s > st - 100.f && s < st + kKickRise + 40.f)
					return true;
			return false;
		};
		const auto pick = [&](float a_t, float a_r, Run::Act& a_out) {   // the nearest spot to a_t within a_r: a ledge's top first, then the wall
			float best = 1e9f;
			for (const float st : steps)
				if (std::abs(st - a_t) <= a_r && std::abs(st - a_t) < best && !taken(st)) {
					best = std::abs(st - a_t);
					a_out = { st, true };
				}
			if (best < 1e9f)
				return true;
			for (float d = 0.f; d <= a_r; d += 15.f)
				for (const float s : { a_t - d, a_t + d })
					if (s >= s0 && s <= sEnd && !taken(s) && !nearStep(s) && FaceAt(e, PathAt(r, s)) <= kWallReach) {
						a_out = { s, false };
						return true;
					}
			return false;
		};
		for (int i = 0; i < want; ++i) {
			const float t = sEnd - zone + sp * (static_cast<float>(i) + 0.5f);
			Run::Act    a{};
			if (pick(t, sp * 0.5f, a) || pick(t, sEnd - s0, a))
				r.acts.push_back(a);
		}
		std::sort(r.acts.begin(), r.acts.end(), [](const Run::Act& x, const Run::Act& y) { return x.s < y.s; });
		std::string where;
		for (const auto& a : r.acts)
			where += fmt::format(" {}@{:.0f}", a.step ? "step" : "kick", a.s);
		SKSE::log::info("grapple: the kicks - the lip {:.0f} up: {} wanted, {} placed (the way {:.0f} long, the zone {:.0f}-{:.0f}){}", rise, want, r.acts.size(), total,
			sEnd - zone, sEnd, where.empty() ? " - nothing in reach to kick: pulled straight up" : where);
	}

	// the tops over a top (a balcony, then the roof over it ...): a wall rising again behind it within 150 - up that one to its top (4 more at
	// most). The chain, lowest (the one aimed at) first
	int Chain(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, const Edge& e0, std::array<Edge, 5>& a_out)
	{
		a_out[0] = e0;
		int n = 1;
		while (n < 5) {
			const auto& e = a_out[n - 1];
			Hit         t;
			bool        wall = false;
			for (const float h : { 40.f, 110.f, 180.f }) {
				const auto a = e.lip + e.out * 10.f + kUp * h;
				if (Ray(pc, a, a - e.out * 170.f, t) && !t.actor && std::abs(t.n.z) < 0.5f && Flat(t.n).Dot(e.out) > 0.7f) {
					wall = true;
					break;
				}
			}
			if (!wall)
				break;
			Edge up;
			if (!FindLip(pc, t, feet, up, 1200.f) || up.lip.z - e.lip.z < 60.f || up.lip.z - feet.z > g_gc.maxRise)
				break;
			a_out[n++] = up;
		}
		return n;
	}

	// the edge aimed at -> the highest top over it a way goes up to, from the feet or from a spot a few steps out (the way checked dry from
	// same edge and feet (rays)
	bool AscentPick(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, Edge& e)
	{
		struct Cached
		{
			RE::NiPoint3 lip{ 1e9f, 0.f, 0.f }, feet;
			Edge         out;
			bool         ok = false;
			double       at = -10.;
		};
		static std::array<Cached, 8> cache;   // 11-24: 8 deep (the rings round the crosshair find several lips a look)
		for (auto& c : cache)
			if (c.lip.GetDistance(e.lip) < 20.f && c.feet.GetDistance(feet) < 20.f && g_now - c.at < 1.) {
				if (c.ok)
					e = c.out;
				else
					e.why = c.out.why;
				return c.ok;
			}
		auto* slot = &cache[0];
		for (auto& c : cache)
			if (c.at < slot->at)
				slot = &c;   // the oldest
		auto&        cLip = slot->lip;
		auto&        cFeet = slot->feet;
		auto&        cOut = slot->out;
		bool&        cOk = slot->ok;
		cLip = e.lip;
		cFeet = feet;
		slot->at = g_now;
		std::array<Edge, 5> ch;
		const int           n = Chain(pc, feet, e, ch);
		const char*         why = "";
		for (int i = n - 1; i >= 0; --i) {
			Edge c = ch[i];
			if (!CheckEdge(pc, feet, c, &g_edge, true)) {
				if (i == 0)
					why = c.why;
				continue;
			}
			Run        dry;
			const auto pathOk = [&](const RE::NiPoint3& f) {
				dry.e = c;
				const char* w = "";
				return BuildPath(pc, dry, w, &f);
			};
			RE::NiPoint3 P;
			bool         walk = false;
			if (!StandSpot(pc, c, P, walk, pathOk)) {
				if (i == 0)
					why = "no way up from here or a few steps out";
				continue;
			}
			c.from = P;
			c.walk = walk;
			c.tops = i;
			e = c;
			cOut = c;
			cOk = true;
			return true;
		}
		e.why = why;
		cOut = e;
		cOk = false;
		return false;
	}

	// placed every frame (the rappel's climb - 3rd person too -, the 1st-person pull). At each Place: how far the player was moved since our
	// last one (the engine: its gravity / velocity), where the drawn root stood against that target (its world as last drawn), the char
	// controller's velocity. Not in the way up's furniture (its own, no physics). A line when off by more than 3 (100 a stretch at most), a
	// summary each second
	struct PlaceProbe
	{
		double       lastAt = -1., sumAt = -1.;
		RE::NiPoint3 lastSet;
		int          frames = 0, off = 0, logged = 0;
		float        maxGap = 0.f, maxRoot = 0.f, minVz = 0.f;
	};
	PlaceProbe g_pp;
	void PlaceProbeStep(RE::PlayerCharacter* pc, Run& r, const RE::NiPoint3& a_next)
	{
		auto& p = g_pp;
		if (g_now - p.lastAt > 0.5) {   // a new stretch of placing
			p = {};
			p.sumAt = g_now;
		}
		if (p.lastAt > 0. && g_now != p.lastAt && g_af.st != 3) {
			const auto gap = pc->GetPosition() - p.lastSet;
			auto*      r3 = pc->Get3D(false);
			const auto rg = r3 ? r3->world.translate - p.lastSet : RE::NiPoint3{};
			float      v[4]{};
			if (auto* cc = pc->GetCharController()) {
				RE::hkVector4 hv;
				cc->GetLinearVelocityImpl(hv);
				_mm_storeu_ps(v, hv.quad);
				const float s = RE::bhkWorld::GetWorldScale();
				for (auto& x : v)
					x /= s;
			}
			const float gl = gap.Length(), rl = rg.Length();
			++p.frames;
			p.maxGap = std::max(p.maxGap, gl);
			p.maxRoot = std::max(p.maxRoot, rl);
			p.minVz = std::min(p.minVz, v[2]);
			if (gl > 3.f || rl > 3.f) {
				++p.off;
				if (p.logged < 100) {
					++p.logged;
					auto* cam = RE::PlayerCamera::GetSingleton();
					SKSE::log::info("grapple: place probe - moved since our last place ({:.0f} {:.0f} {:.0f}) = {:.1f}, the drawn root off it ({:.0f} {:.0f} {:.0f}) = {:.1f}; "
									"velocity ({:.0f} {:.0f} {:.0f}); dt {:.4f}; {} {:.2f} s in, {}, {}",
						gap.x, gap.y, gap.z, gl, rg.x, rg.y, rg.z, rl, v[0], v[1], v[2], g_now - p.lastAt, ClipName(g_anim.clip), g_now - g_anim.since, StName(r.st),
						cam && cam->IsInFirstPerson() ? "1st person" : "3rd person");
				}
			}
			if (g_now - p.sumAt >= 1.0) {
				SKSE::log::info("grapple: place probe - the last {:.1f} s: {} frame(s), {} off by more than 3; most moved {:.1f}, the drawn root most off {:.1f}; velocity z down to {:.0f}",
					g_now - p.sumAt, p.frames, p.off, p.maxGap, p.maxRoot, p.minVz);
				p.sumAt = g_now;
				p.frames = p.off = 0;
				p.maxGap = p.maxRoot = p.minVz = 0.f;
			}
		}
		p.lastAt = g_now;
		p.lastSet = a_next;
	}

	void Place(RE::PlayerCharacter* pc, Run& r, const RE::NiPoint3& a_pos, float dt)
	{
		PlaceProbeStep(pc, r, a_pos);   // 11-27 the probe (logging only)
		pc->SetPosition(a_pos, true);
		if (g_af.st == 3)
			if (auto ref = g_af.ref.get()) {
				ref->SetPosition(a_pos);
				ref->SetAngle(RE::NiPoint3{ 0.f, 0.f, pc->GetAngleZ() });
			}
		float       h = pc->GetAngleZ();
		float       dh = r.heading - h;
		while (dh > 3.14159265f) dh -= 6.2831853f;
		while (dh < -3.14159265f) dh += 6.2831853f;
		const float step = std::min(1.f, dt * 8.f);   // onto the wall in about a quarter second
		pc->SetHeading(h + dh * step);
		ResetFall(pc, a_pos.z);
		r.lastSet = a_pos;
	}

	// (MovementNoiseMult, what Muffle lowers) at 0 while a hook is out - a temporary modifier, given back at the end and for a save; the hook's
	// own sounds are the DLL's (no AI noise). Sneaking when it was fired: sneaking again once it is over and on the ground
	float g_quietMod = 0.f;     // taken off MovementNoiseMult now
	bool  g_quietRe = false;    // ... given back for a save: taken again on the next frame
	bool  g_sneakOwed = false;  // ... the sneak to give back once on the ground
	double g_sneakOwedAt = 0.;
	double g_sneakSentAt = -10.;   // 11-25 SneakStart sent last (resent after a landing until the graph has it)
	void QuietOn(RE::PlayerCharacter* pc)
	{
		if (!g_gc.quiet || !pc || g_quietMod != 0.f)
			return;
		auto*       av = pc->AsActorValueOwner();
		const float v = av->GetActorValue(RE::ActorValue::kMovementNoiseMult);
		if (v <= 0.f)
			return;
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -v);
		g_quietMod = v;
	}
	void QuietOff(RE::PlayerCharacter* pc)
	{
		if (!pc || g_quietMod == 0.f)
			return;
		pc->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, g_quietMod);
		g_quietMod = 0.f;
	}
	const char* Interrupted(RE::PlayerCharacter* pc);
	void SneakBack(RE::PlayerCharacter* pc)   // the sneak given back (once the player is on the ground, within 3 s)
	{
		if (!g_sneakOwed || !pc)
			return;
		if (Interrupted(pc)) {   // 11-24 QA: a kill / a scene / the water / a horse / furniture / a talk / knocked down - not sneaking into that
			g_sneakOwed = false;
			return;
		}
		if (pc->IsInMidair() && !pc->IsDead()) {   // 11-25 night falling (off a bridge, Y held): its 3 s from the landing
			g_sneakOwedAt = g_now;
			return;
		}
		if (g_now - g_sneakOwedAt > 3. || pc->IsDead()) {
			g_sneakOwed = false;
			return;
		}
		// landing puts the body up with the flag left on; SneakStart sent again (each 0.3 s) until the graph sneaks too
		auto*      as = pc->AsActorState();
		bool       gs = false;
		const bool graphSneak = pc->GetGraphVariableBool("IsSneaking", gs) && gs;
		if (as->actorState1.sneaking && graphSneak) {
			g_sneakOwed = false;
			return;
		}
		if (g_now - g_sneakSentAt < 0.3)
			return;
		g_sneakSentAt = g_now;
		const bool flagWas = as->actorState1.sneaking;
		as->actorState1.sneaking = 1;
		pc->NotifyAnimationGraph("SneakStart");
		SKSE::log::info("grapple: sneaking again ({})", flagWas ? "the flag was on, the body stood up" : "as before the rope");
	}

	// sneaking: handed over sneaking all the same (the landing a sneaking one - as when the hook was fired sneaking), up fVaultCrouchHold after
	// the clip's end with the game's own SneakStop (its blend from the crouch to the stand)
	// attacks) and the body made to agree after a rope. VaultCrouch / SneakBack / VaultRiseTick set the flag and send SneakStart / SneakStop; a
	// landing (JumpLand) stands the body up with the flag as it is, an interruption drops the crouch. For a while after the end (and after the
	// vault's crouch): apart 3 checks running (0.25 s each) - put right the rope's way (sneaking when it was fired: crouched, else standing);
	// flag and body agreeing (the player's own sneak key too) is left as it is
	struct SneakSettle
	{
		double until = -1., next = 0., since = 0.;
		bool   want = false;   // the rope's start: sneaking (12-09 bTopStaySneak: over the top too)
		int    off = 0, fixes = 0;
		double keySeen = -10.;   // 12-09 the sneak key's last press taken in
		bool   adopt = false;    // ... the flag after it to be taken as wanted
	};
	SneakSettle g_settle;

	void SettleArm(bool a_want, double a_for)
	{
		g_settle = {};
		g_settle.until = g_now + a_for;
		g_settle.next = g_now + 0.25;
		g_settle.since = g_now;
		g_settle.want = a_want;
		g_settle.keySeen = g_sneakKeyAt;
	}

	// 3P's body: 1 a sneak clip among its active clip generators, 0 none, 2 a jump / landing clip (no telling), -1 no 3P graph
	int Body3PSneak(RE::PlayerCharacter* pc, std::string* a_names)
	{
		RE::BSAnimationGraphManagerPtr manager;
		if (!pc || !pc->GetAnimationGraphManager(manager) || !manager)
			return -1;
		static const std::uintptr_t vtClip = REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
		int  res = -1, n = 0;
		bool sneak = false, jump = false;
		for (auto& graph : manager->graphs) {
			auto* behavior = graph ? graph->behaviorGraph : nullptr;
			if (!behavior || !behavior->activeNodes)
				continue;
			std::string pn = graph->projectName.c_str() ? graph->projectName.c_str() : "";
			for (auto& ch : pn)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			if (pn.find("first") != std::string::npos)
				continue;   // 1P's
			res = 0;
			for (auto& node : *behavior->activeNodes) {
				auto* nd = node.nodeClone ? node.nodeClone : node.nodeTemplate;
				if (!nd || *reinterpret_cast<const std::uintptr_t*>(nd) != vtClip)
					continue;
				auto*       c = static_cast<RE::hkbClipGenerator*>(static_cast<RE::hkbGenerator*>(nd));
				const char* nm = c->name.c_str() ? c->name.c_str() : c->animationName.c_str();
				if (!nm)
					continue;
				std::string l(nm);
				for (auto& ch : l)
					ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				sneak = sneak || l.find("sneak") != std::string::npos;
				jump = jump || l.find("jump") != std::string::npos;
				if (a_names && n++ < 4)
					*a_names += (a_names->empty() ? "" : " ") + std::string(nm);
			}
		}
		return res < 0 ? -1 : jump ? 2 : sneak ? 1 : 0;
	}

	struct VaultRise
	{
		double since = -1., at = -1.;
	};
	VaultRise g_vaultRise;
	// and kept so, fired standing or sneaking - the flag on + SneakStart (in the air: owed only, SneakBack crouches on the landing), SneakBack
	// again till the graph sneaks; no VaultRise. Up with the player's own sneak key
	void TopCrouch(RE::PlayerCharacter* pc, const char* a_when)
	{
		if (!pc || !g_gc.topStaySneak || g_run.bridge)
			return;
		auto*      as = pc->AsActorState();
		const bool was = as->actorState1.sneaking;
		if (g_topCrouchAt < g_run.started)
			g_topCrouchAt = g_now;   // (the vault's hand-over, then over the top: the first)
		if (!was && !pc->IsInMidair()) {
			as->actorState1.sneaking = 1;
			pc->NotifyAnimationGraph("SneakStart");
			g_sneakSentAt = g_now;
			g_topCrouchOurs = !g_run.sneakWas;
		} else if (!was)
			g_topCrouchOurs = !g_run.sneakWas;   // put on by SneakBack on the landing
		g_sneakOwed = true;   // SneakBack: again till the graph sneaks (a landing may put it up)
		g_sneakOwedAt = g_now;
		SKSE::log::info("grapple: {} - crouched (sneaking) and kept so (bTopStaySneak; the flag was {}{})", a_when, was ? "on" : "off",
			pc->IsInMidair() ? ", in the air: on the landing" : "");
	}
	void TopCrouchUndo(RE::PlayerCharacter* pc)   // fell back off the top onto the rope: the crouch put by us taken back
	{
		if (!pc || !g_gc.topStaySneak)
			return;
		g_sneakOwed = false;
		if (std::exchange(g_topCrouchOurs, false) && pc->AsActorState()->actorState1.sneaking) {
			pc->AsActorState()->actorState1.sneaking = 0;
			pc->NotifyAnimationGraph("SneakStop");
			SKSE::log::info("grapple: the top's crouch taken back (on the rope again)");
		}
	}

	void VaultCrouch(RE::PlayerCharacter* pc)   // the vault handed over
	{
		if (pc && g_gc.topStaySneak && !g_run.bridge) {   // 12-09 kept crouched (no VaultRise); 12-10 not at a bridge's end: TopCrouch skips a bridge, the old crouch-then-up there as before
			TopCrouch(pc, "the vault handed over");
			return;
		}
		if (!pc || g_gc.vaultCrouch <= 0.f || g_run.sneakWas)
			return;
		auto* as = pc->AsActorState();
		if (as->actorState1.sneaking)
			return;
		as->actorState1.sneaking = 1;
		pc->NotifyAnimationGraph("SneakStart");
		g_sneakSentAt = g_now;
		g_sneakOwed = true;   // SneakBack: again till the graph sneaks (a landing may put it up)
		g_sneakOwedAt = g_now;
		g_vaultRise = { g_now, -1. };
		SKSE::log::info("grapple: the vault handed over - crouched (sneaking) till {:.2f} s after the clip", g_gc.vaultCrouch);
	}
	void VaultRiseTick(RE::PlayerCharacter* pc)
	{
		auto& v = g_vaultRise;
		if (v.since < 0. || !pc)
			return;
		if (const char* why = pc->IsDead() ? "dead" : Interrupted(pc)) {
			v = {};
			// 12-08 the crouch was ours (VaultCrouch: only when not sneaking) - its flag off, the graph left to what took it (a kill keeps its own)
			if (std::string_view(why) != "dead" && std::string_view(why) != "a kill" && pc->AsActorState()->actorState1.sneaking) {
				pc->AsActorState()->actorState1.sneaking = 0;
				g_sneakOwed = false;
				SKSE::log::info("grapple: the vault's crouch cut short ({}) - its sneak flag taken off", why);
			}
			return;
		}
		const bool on = g_run.st == St::kTop || g_run.st == St::kCheck || g_run.st == St::kIdle;   // (fell back onto the rope: up now)
		bool       gs = false;
		const bool graphSneak = pc->GetGraphVariableBool("IsSneaking", gs) && gs;
		if (on && g_now - v.since < 3. && (v.at < 0. || g_now < v.at || !graphSneak))
			return;
		v = {};
		g_sneakOwed = false;
		auto* as = pc->AsActorState();
		if (as->actorState1.sneaking) {
			as->actorState1.sneaking = 0;
			pc->NotifyAnimationGraph("SneakStop");
		}
		SKSE::log::info("grapple: up out of the vault's crouch{}", on ? "" : " (on the rope again)");
		if (on)
			SettleArm(false, 2.5);   // 12-08 standing: watched that the flag and the body agree
	}

	void SettleTick(RE::PlayerCharacter* pc)   // 12-08 every frame after VaultRiseTick
	{
		auto& s = g_settle;
		if (s.until < 0. || !pc)
			return;
		if (const char* why = Interrupted(pc)) {
			SKSE::log::info("grapple: sneak check after the rope given up ({})", why);
			s = {};
			return;
		}
		if (g_run.st != St::kIdle && g_run.st != St::kTop && g_run.st != St::kCheck) {   // on a rope again: its own end arms it again
			s = {};
			return;
		}
		if (g_sneakKeyAt > s.keySeen) {   // 12-09 the player's own sneak key: what it leaves the flag at is wanted
			s.keySeen = g_sneakKeyAt;
			s.adopt = true;
			s.off = 0;
			s.until = std::max(s.until, g_now + 2.);
		}
		if (pc->IsInMidair()) {   // a jump / a fall: from its landing
			s.until = std::max(s.until, g_now + 1.);
			s.off = 0;
			return;
		}
		if (g_vaultRise.since > 0. || g_sneakOwed) {   // the vault's crouch / the sneak given back: theirs first
			s.until = std::max(s.until, g_now + 1.);
			s.off = 0;
			return;
		}
		if (g_now < s.next)
			return;
		s.next = g_now + 0.25;
		auto*        as = pc->AsActorState();
		const bool   flag = as->actorState1.sneaking;
		bool         gs = false;
		const bool   graphVar = pc->GetGraphVariableBool("IsSneaking", gs) && gs;
		std::int32_t inSneak = 0;
		pc->GetGraphVariableInt("iIsInSneak", inSneak);
		std::string names;
		const int   b = Body3PSneak(pc, &names);
		if (b == 2) {   // a jump / its landing clip: no telling
			s.until = std::max(s.until, g_now + 0.5);
			s.off = 0;
			return;
		}
		const bool body = b < 0 ? graphVar : b == 1;
		if (s.adopt) {   // 12-09 (a press the game ignored leaves the flag as it was: still wanted so)
			if (g_now - s.keySeen < 0.15)
				return;
			s.adopt = false;
			if (s.want != flag)
				SKSE::log::info("grapple: sneak check after the rope - the sneak key pressed: {} wanted now", flag ? "sneaking" : "standing");
			s.want = flag;
		}
		if (flag == body) {
			s.off = 0;
			if (g_now >= s.until) {
				SKSE::log::info("grapple: sneak check after the rope - {} (the flag {}, the body {} [{}], IsSneaking {}, iIsInSneak {}; {} fix(es))",
					flag ? "sneaking" : "standing", flag ? "on" : "off", body ? "sneaking" : "standing", names, graphVar, inSneak, s.fixes);
				s = {};
			}
			return;
		}
		if (++s.off < 3)   // held 0.5 s (the sneak key's own blend shorter)
			return;
		s.off = 0;
		if (s.fixes >= 4 || g_now - s.since > 8.) {
			SKSE::log::warn("grapple: sneak check after the rope - the flag {} but the body {} [{}] still, {} fix(es): given up", flag ? "on" : "off",
				body ? "sneaking" : "standing", names, s.fixes);
			s = {};
			return;
		}
		++s.fixes;
		if (s.want) {
			as->actorState1.sneaking = 1;
			if (!body)
				pc->NotifyAnimationGraph("SneakStart");
		} else {
			as->actorState1.sneaking = 0;
			if (body)
				pc->NotifyAnimationGraph("SneakStop");
		}
		s.until = std::max(s.until, g_now + 1.);   // watched on after it
		SKSE::log::info("grapple: sneak check after the rope - the flag {} but the body {} [{}] (IsSneaking {}, iIsInSneak {}) - {} as the rope began ({})",
			flag ? "on" : "off", body ? "sneaking" : "standing", names, graphVar, inSneak, s.want ? "sneaking" : "standing",
			s.want ? (body ? "the flag on" : "the flag on + SneakStart") : (body ? "SneakStop" : "the flag off"));
	}

	// clips with it: pulled up standing. bAscentNoCollision: the player's collision off while moved up / down the rope (SetCollision, as the kills'
	// refusals do; the ground never reached meanwhile - moved every frame), on again the moment the feet land on the top / the ground, at the end,
	// for a save, before a game loads
	bool g_colOff = false;
	void ColOn(RE::PlayerCharacter* pc)
	{
		if (g_colOff && pc) {
			pc->SetCollision(true);
			g_colOff = false;
		}
	}
	// 11-30 B2 (11-29 21:12:52: caught on the rope with 370 / s sideways still in the controller - drawn 4 out every frame of the catch; the
	// vault handed over the same way): the velocity cleared at a hand-over; a_keepZ: the sideways only (gravity's own kept: onto the top)
	double g_holdXYUntil = -1.;   // the sideways kept off till here (Update)
	void   ZeroVel(RE::PlayerCharacter* pc, bool a_keepZ)
	{
		auto* cc = pc ? pc->GetCharController() : nullptr;
		if (!cc)
			return;
		float z = 0.f;
		if (a_keepZ) {
			RE::hkVector4 hv;
			cc->GetLinearVelocityImpl(hv);
			float v[4]{};
			_mm_storeu_ps(v, hv.quad);
			z = v[2];
		}
		cc->SetLinearVelocityImpl(RE::hkVector4(0.f, 0.f, z, 0.f));
	}
	void ColOff(RE::PlayerCharacter* pc)
	{
		if (!g_colOff && pc && g_gc.noColAscent && pc->HasCollision()) {
			pc->SetCollision(false);
			g_colOff = true;
		}
	}
	void AscentColTick(RE::PlayerCharacter* pc)   // every frame a hook is out (the start of Update): off while on the rope, else on
	{
		const auto& r = g_run;
		const bool  want = (r.lifted && r.st == St::kHopOn) ||
						  r.lifted && !r.bridge &&
		                  (r.st == St::kReel || r.st == St::kHang || r.st == St::kCatch || r.st == St::kRappel || (r.st == St::kTop && !r.landed));
		if (want && g_af.st != 2 && !AscentFurnWaiting())   // 11-25 night: on while going into the way up's furniture (E4 / E5 went in with it on); 11-30 and while waiting to (on the ground)
			ColOff(pc);
		else
			ColOn(pc);
	}

	// step / the swing onto the wall had 3P in MT_JumpLand about 0.6 s into it - the engine landed the player on the wall (SetCollision(false)
	// keeps the ground's support: bAscentNoCollision did not stop it); 3P then walked / stood for the rest of the way (the fall slot's clips
	// gone; 1P kept them). bAscentRefall: while on the rope, 3P out of the fall = JumpFall again, and once 3P is back in it the fall clip's time
	inline bool StaggerSlot(int a) { return a == 37 || a == 38 || a == 45 || a == 46; }   // the launches, the jump off, the rappel's pin
	struct Refall
	{
		double at = -10.;      // JumpFall sent last
		bool   sync = false;   // ... its clip's time owed once 3P is in the fall again
		int    n = 0;          // this rope's
	};
	Refall g_refall;

	bool Fall3P(RE::PlayerCharacter* pc, float a_setTime = -1.f)   // 3P's graph has a fall clip active (a_setTime >= 0: its time put there)
	{
		RE::BSAnimationGraphManagerPtr manager;
		if (!pc || !pc->GetAnimationGraphManager(manager) || !manager)
			return true;   // nothing to tell
		static const std::uintptr_t vtClip = REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
		bool in = false, any = false;
		for (auto& graph : manager->graphs) {
			auto* behavior = graph ? graph->behaviorGraph : nullptr;
			if (!behavior || !behavior->activeNodes)
				continue;
			std::string pn = graph->projectName.c_str() ? graph->projectName.c_str() : "";
			for (auto& ch : pn)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			if (pn.find("first") != std::string::npos)
				continue;   // 1P's (it kept the clips)
			any = true;
			for (auto& node : *behavior->activeNodes) {
				auto* nd = node.nodeClone ? node.nodeClone : node.nodeTemplate;
				if (!nd || *reinterpret_cast<const std::uintptr_t*>(nd) != vtClip)
					continue;
				auto* c = static_cast<RE::hkbClipGenerator*>(static_cast<RE::hkbGenerator*>(nd));
				if (!ClipFix::IsFall(c))
					continue;
				in = true;
				if (a_setTime >= 0.f) {
					c->localTime = a_setTime;
					if (c->animationControl)
						c->animationControl->localTime = a_setTime;
				}
			}
		}
		return in || !any;
	}

	// 11-25 the watch: while a hook is out, the head's facing and the hands (off the root) from pass to pass; a jump of 12 deg / 12 units or
	// more within one frame logged (30 a rope at most) with what the pass did - the next test shows what twitches and why
	struct TwitchWatch   // under g_mx
	{
		bool         have = false;
		double       frame = -1.;
		int          passes = 0, logged = 0;
		RE::NiPoint3 headF, lh, rh;
	};
	TwitchWatch g_tw;
	void TwitchWatchPass(RE::PlayerCharacter* pc, bool a_late)
	{
		if (!g_active.load()) {
			g_tw.have = false;
			g_tw.logged = 0;
			return;
		}
		auto* r3 = pc->Get3D(false);
		auto* head = g_nodes.gunHead.get();
		auto* lh = g_nodes.block3P[7].get();
		auto* rh = r3 ? r3->GetObjectByName("NPC R Hand [RHnd]") : nullptr;
		if (!r3 || !head || !lh || !rh)
			return;
		const double now = g_now;
		g_tw.passes = g_tw.frame == now ? g_tw.passes + 1 : 1;
		g_tw.frame = now;
		auto       hf = head->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
		const auto lp = lh->world.translate - r3->world.translate;
		const auto rp = rh->world.translate - r3->world.translate;
		if (hf.Unitize() < 0.5f)
			return;
		if (g_tw.have) {
			const float dh = std::acos(std::clamp(hf.Dot(g_tw.headF), -1.f, 1.f)) * 57.29578f;
			const float dl = lp.GetDistance(g_tw.lh), dr = rp.GetDistance(g_tw.rh);
			if ((dh > 12.f || dl > 12.f || dr > 12.f) && g_tw.logged < 30) {
				++g_tw.logged;
				const auto& r = g_run;
				SKSE::log::info("grapple: a twitch? head {:.0f} deg, left hand {:.0f}, right hand {:.0f} since the last pass ({} pass this frame{}); {} {:.2f} s in, "
								"{}, phase {}; head look {:.2f}, lean {:.2f}, launch arm {} {:.2f}; JumpFall again {:.2f} s ago",
					dh, dl, dr, g_tw.passes, a_late ? ", the late one" : "", ClipName(g_anim.clip), now - g_anim.since, StName(r.st), r.phase, g_hl.w, g_tp.ang,
					g_lp.on ? "on" : "off", g_lp.w, now - g_refall.at);
			}
		}
		g_tw.headF = hf;
		g_tw.lh = lp;
		g_tw.rh = rp;
		g_tw.have = true;
	}

	void RefallTick(RE::PlayerCharacter* pc)   // Update, every frame a hook is out
	{
		const auto& r = g_run;
		const bool  want = g_gc.refall && !AscentFurnIn() && !AscentFurnWaiting() && r.lifted && !r.bridge && g_anim.clip > 0 && g_anim.rank > 0 && !StaggerSlot(g_anim.rank) &&
						  (r.st == St::kReel || r.st == St::kHang || r.st == St::kCatch || r.st == St::kRappel || (r.st == St::kTop && !r.landed));
		if (!want) {
			g_refall.sync = false;
			return;
		}
		const float t = static_cast<float>(g_now - g_anim.since);
		if (g_refall.sync) {
			if (Fall3P(pc, t)) {
				g_refall.sync = false;
				if (g_refall.n <= 6)
					SKSE::log::info("grapple: 3P back in the fall ({} at {:.2f} s)", ClipName(g_anim.clip), t);
			} else if (g_now - g_refall.at > 0.3)
				g_refall.sync = false;   // not taken: sent again below
			return;
		}
		if (g_refall.n >= 40 || g_now - g_refall.at < 0.25 || Fall3P(pc))
			return;
		pc->NotifyAnimationGraph("JumpFall");
		g_refall.at = g_now;
		g_refall.sync = true;
		if (++g_refall.n <= 6)
			SKSE::log::info("grapple: the engine landed the player mid-way (3P out of the fall; {} {:.2f} s in, {}) - JumpFall again ({})", ClipName(g_anim.clip), t,
				StName(r.st), g_refall.n);
	}

	// state - the engine's landing at the wall / the lip threw the player out of the furniture, and out of the fall slot's clips). Called from
	// main.cpp's PlayerNotifyGraph (any thread: only flags read). True = dropped
	std::atomic<int> g_guardDropped{ 0 };
	bool GraphGuard(const RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
	{
		const char* ev = a_event.c_str();
		if (!ev || !g_active.load())
			return false;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc || a_this != static_cast<const RE::IAnimationGraphManagerHolder*>(pc))
			return false;
		const bool land = _stricmp(ev, "JumpLand") == 0 || _stricmp(ev, "JumpLandDirectional") == 0 || _stricmp(ev, "JumpLandEnd") == 0;
		const bool fall = _stricmp(ev, "JumpFall") == 0 || _stricmp(ev, "JumpFallDirectional") == 0;
		if (!land && !fall)
			return false;
		const auto& r = g_run;
		const bool  furn = AscentFurnIn();
		const bool  rope = r.lifted && !r.bridge &&
						  (r.st == St::kReel || r.st == St::kHang || r.st == St::kCatch || r.st == St::kRappel || (r.st == St::kTop && !r.landed));
		if (!(furn || (rope && land)))
			return false;
		if (g_guardDropped.fetch_add(1) < 25)
			SKSE::log::info("grapple: '{}' dropped ({} - {} {:.2f} s in)", ev, furn ? "in the way up's furniture" : "on the rope", ClipName(g_anim.clip), g_now - g_anim.since);
		return true;
	}

	RE::BGSSoundDescriptorForm* GrFoot(int a_foot)
	{
		static bool                        looked = false;
		static RE::BGSSoundDescriptorForm* f[2] = { nullptr, nullptr };
		if (!looked) {
			looked = true;
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				f[0] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x0B5685, "Skyrim.esm");
				f[1] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x0B5686, "Skyrim.esm");
			}
			SKSE::log::info("grapple: the wall kicks' footsteps {}", f[0] && f[1] ? "found" : "NOT found");
		}
		return f[a_foot & 1];
	}

	// rope"; the bite "the vanilla arrow going into wood"): HiddenBlade.esp 0xE10 the fire (the launch + the rope out, 0.7 s), 0xE12 the pull
	// (a loop), 0xE14 the slide down (a loop: the zip line take, for the rappel); Skyrim.esm WPNImpactArrowVsWoodSD 0x03C852 the bite. All played
	// by the DLL (Play, or a handle of our own): no detection event - the NPCs do not hear them
	enum GrS
	{
		kGrSFire,
		kGrSPull,
		kGrSSlide,
		kGrSBite,
		kGrSPullEnd,
		kGrSSlideEnd,
		kGrSCount
	};
	RE::BGSSoundDescriptorForm* GrSnd(int a_s)
	{
		static bool                        looked = false;
		static RE::BGSSoundDescriptorForm* s[kGrSCount] = {};
		if (!looked) {
			looked = true;
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				s[kGrSFire] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE10, "HiddenBlade.esp");
				s[kGrSPull] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE12, "HiddenBlade.esp");
				s[kGrSSlide] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE14, "HiddenBlade.esp");
				s[kGrSBite] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03C852, "Skyrim.esm");
				s[kGrSPullEnd] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE16, "HiddenBlade.esp");
				s[kGrSSlideEnd] = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE18, "HiddenBlade.esp");
			}
			SKSE::log::info("grapple: the sounds - fire {}, pull {} (end {}), slide {} (end {}), bite {}", s[0] ? "found" : "NOT found",
				s[1] ? "found" : "NOT found", s[4] ? "found" : "NOT found", s[2] ? "found" : "NOT found", s[5] ? "found" : "NOT found",
				s[3] ? "found" : "NOT found");
		}
		return a_s >= 0 && a_s < kGrSCount ? s[a_s] : nullptr;
	}

	// the bite where the hook goes in - brought in to 700 off the player at most (the game's arrow impact fades out with the distance; far
	// off it was not heard): the same way, nearer
	void GrBite(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at)
	{
		auto at = a_at;
		if (pc) {
			const auto  me = pc->GetPosition() + RE::NiPoint3{ 0.f, 0.f, 90.f };
			const auto  d = at - me;
			const float l = d.Length();
			if (l > 700.f)
				at = me + d * (700.f / l);
		}
		Play(GrSnd(kGrSBite), nullptr, &at, g_gc.sndBite);
	}

	// the pull's / the slide's loop: a handle of our own (Play lets go of its handle), faded in and out as the state comes and goes, on the
	// player's chest (Spine2 of the third-person body, as Play's sounds near the player)
	struct GrLoop
	{
		RE::BSSoundHandle h;
		int               s = -1;   // which; -1 none
	};
	GrLoop g_grLoop;

	void GrLoopStop(bool a_now = false, std::uint16_t a_fadeMs = 250)
	{
		auto& L = g_grLoop;
		if (L.s >= 0 && L.h.IsValid()) {
			if (a_now)
				L.h.Stop();
			else
				L.h.FadeOutAndRelease(a_fadeMs);
		}
		L.h = RE::BSSoundHandle();
		L.s = -1;
	}

	// 11-24 the rope's end reached (the pull at the lip, the rappel on the ground): the loop out quickly (40 ms) and its end in over it - only
	// when that loop is the one playing (stopped on the way, it only fades out: GrLoopTick)
	void GrLoopFinish(RE::PlayerCharacter* pc, int a_loop, int a_end, float a_vol)
	{
		if (g_grLoop.s != a_loop)
			return;
		GrLoopStop(false, 40);
		RE::NiPoint3 at = pc ? pc->GetPosition() + RE::NiPoint3{ 0.f, 0.f, 90.f } : RE::NiPoint3{};
		Play(GrSnd(a_end), nullptr, &at, a_vol);   // (near the player: Play has it follow the chest / a hand)
	}

	void GrLoopSet(RE::PlayerCharacter* pc, int a_s, float a_vol)
	{
		auto& L = g_grLoop;
		if (a_s == L.s) {
			if (a_s >= 0 && L.h.IsValid())
				L.h.SetVolume(a_vol);
			return;
		}
		GrLoopStop();
		if (a_s < 0)
			return;
		L.s = a_s;   // (one that would not start is not tried again every frame - only when the state changes)
		auto* d = GrSnd(a_s);
		auto* am = RE::BSAudioManager::GetSingleton();
		if (!g_cfg.sound || !d || !am || !am->GetSoundHandle(L.h, d))
			return;
		auto* root = pc ? pc->Get3D(false) : nullptr;
		auto* node = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		if (node) {
			L.h.SetPosition(node->world.translate);
			L.h.SetObjectToFollow(node);
		} else if (pc)
			L.h.SetPosition(pc->GetPosition() + RE::NiPoint3{ 0.f, 0.f, 90.f });
		L.h.SetVolume(a_vol);
		if (!L.h.FadeInPlay(100))
			SKSE::log::info("grapple: the {} loop would not play", a_s == kGrSPull ? "pull" : "slide");
	}

	// crosshair's target - over every clip's head. IsNPC 0 is its own off switch (memory pc-head-tracking-isnpc): off while a hook is out, back at
	// the end, given back for a save (graph variables go into it) and off again the frame after
	bool g_npcWas = false;   // IsNPC was on when the hook went out (ours to give back)
	bool g_npcRe = false;    // ... given back for a save: off again next frame
	void HeadTrackOff(RE::PlayerCharacter* pc)
	{
		if (!pc || g_npcWas || !g_gc.headLook)
			return;
		bool b = false;
		if (pc->GetGraphVariableBool("IsNPC", b) && b) {
			pc->SetGraphVariableBool("IsNPC", false);
			g_npcWas = true;
			SKSE::log::info("grapple: the head tracking off (IsNPC 0) while the hook is out");
		}
	}
	void HeadTrackBack(RE::PlayerCharacter* pc)
	{
		if (!g_npcWas)
			return;
		g_npcWas = false;
		bool b = true;
		if (pc && pc->GetGraphVariableBool("IsNPC", b) && !b)
			pc->SetGraphVariableBool("IsNPC", true);
	}

	void QuietColPreSave(RE::PlayerCharacter* pc)   // kSaveGame: the collision on (AscentColTick takes it off again), the noise given back and taken again
	{
		ColOn(pc);
		if (g_npcWas) {   // 11-24 the head tracking back for the save
			HeadTrackBack(pc);
			g_npcRe = true;
		}
		if (g_quietMod != 0.f) {
			QuietOff(pc);
			g_quietRe = true;
		}
	}

	// The fall slot lets the engine land the player on the way up (the 20:17 - 20:25 log: 3P out of the fall at the Lift / Haul switch and
	// 0.7 s on, at a wall: MT_JumpLand blended in, the hands off the rope). E4 / E5 (iFurnTest 4 / 5): in a furniture the player moved up
	// 400 - 600 by SetPosition stays in it and never lands; our clips (OAR on mt_leverfloorpull by our rank) play and swap; IdleFurnitureExit
	// takes the player out. So in 3P (1P never lost the fall's clips: as before): HiddenBlade.esp 0xE04 HB_GrappleAscent (EVG's tall ladder
	// marker's keywords - ActivatorLever, FurnitureSpecial, FurnitureForce3rdPerson, RaceToScale; ascent_marker.nif: EVG's marker point) put
	// at the feet when the launch starts, used when the pull starts (the Lift waits for it, 0.45 s at most - not in by then: the fall state
	// as before), left over the top (moved to the feet first, so its exit is where the player is). bAscentFurniture
	RE::TESFurniture* AscentFurnBase()
	{
		static bool              looked = false;
		static RE::TESFurniture* base = nullptr;
		if (!looked) {
			looked = true;
			auto* dh = RE::TESDataHandler::GetSingleton();
			base = dh ? dh->LookupForm<RE::TESFurniture>(0xE04, "HiddenBlade.esp") : nullptr;
			SKSE::log::info("grapple: HB_GrappleAscent {}", base ? "found - the way up in a furniture state (3P)" : "NOT found (an older HiddenBlade.esp) - the way up in the fall state");
		}
		return base;
	}

	// the way's length or the clips swapped) - its graph's events logged while in it (at most 60 a way up), to see what ends it
	struct AscentFurnSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
	{
		int n = 0;
		RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
		{
			if (e && e->tag.c_str() && g_af.st >= 2 && n < 60) {
				++n;
				auto* pc = RE::PlayerCharacter::GetSingleton();
				SKSE::log::info("grapple: the way up's furniture +{:.2f} s - graph event '{}'{} (sit state {})", g_now - g_af.t, e->tag.c_str(),
					e->payload.c_str() && *e->payload.c_str() ? fmt::format(" ({})", e->payload.c_str()) : std::string(),
					pc ? static_cast<int>(pc->AsActorState()->GetSitSleepState()) : -1);
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};
	AscentFurnSink g_afSink;
	bool           g_afSinkOn = false;

	void AscentFurnDrop(const char* a_why)   // the marker taken away
	{
		if (g_afSinkOn) {
			g_afSinkOn = false;
			if (auto* pc = RE::PlayerCharacter::GetSingleton())
				pc->RemoveAnimationGraphEventSink(&g_afSink);
		}
		if (auto ref = g_af.ref.get()) {
			ref->Disable();
			ref->SetDelete(true);
		}
		if (g_af.st >= 2)
			g_afDropAt = g_now;
		if (g_af.st)
			SKSE::log::info("grapple: the way up's furniture taken away ({})", a_why);
		g_af = {};
	}

	void AscentFurnPlace(RE::PlayerCharacter* pc)   // StartShoot, a way up in 3P: the marker at the feet (its 3D in by the pull)
	{
		if (g_af.st)
			AscentFurnDrop("a new shot");
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (!g_gc.ascentFurn || !pc || !AnimFaction() || (cam && cam->IsInFirstPerson()) || pc->IsInMidair())   // (11-25 late night: not for a shot in the air)
			return;
		static int clips = -1;   // its clips in the OAR pack (the animation session's furniture copies: <state>Furn submods, 11-25 night): looked once
		if (clips < 0) {
			std::error_code ec;
			clips = std::filesystem::exists(R"(Data\meshes\OpenAnimationReplacer\HiddenBladeGrapple\LiftFurn\actors\character\animations\mt_leverfloorpull.hkx)", ec) ? 1 : 0;
			SKSE::log::info("grapple: the way up's furniture clips {}", clips ? "found (LiftFurn's mt_leverfloorpull.hkx)" : "NOT found - the way up in the fall state");
		}
		auto* base = AscentFurnBase();
		auto* dh = RE::TESDataHandler::GetSingleton();
		auto* cell = pc->GetParentCell();
		if (!clips || !base || !dh || !cell)
			return;
		auto h = dh->CreateReferenceAtLocation(base, pc->GetPosition(), RE::NiPoint3{ 0.f, 0.f, pc->GetAngleZ() }, cell, pc->GetWorldspace(), nullptr, nullptr,
			RE::ObjectRefHandle(), false, true);
		if (!h.get()) {
			SKSE::log::info("grapple: the way up's furniture could not be placed - the fall state");
			return;
		}
		g_af.st = 1;
		g_af.ref = h;
		g_af.t = g_now;
	}

	bool AscentFurnUse(RE::PlayerCharacter* pc)   // StartReel: into it (true: going in - the pull waits for it)
	{
		if (g_af.st != 1)
			return false;
		auto  ref = g_af.ref.get();
		auto* cam = RE::PlayerCamera::GetSingleton();
		const char* no = !ref ? "gone" : !ref->Get3D() ? "its 3D not in yet" : cam && cam->IsInFirstPerson() ? "1st person now" : g_now - g_af.t < 0.15 ? "too soon" : nullptr;
		if (no) {
			AscentFurnDrop(no);
			return false;
		}
		ref->SetPosition(pc->GetPosition());
		ref->SetAngle(RE::NiPoint3{ 0.f, 0.f, pc->GetAngleZ() });
		const bool took = ref->ActivateRef(pc, 0, nullptr, 1, false);
		SKSE::log::info("grapple: into the way up's furniture ({})", took ? "taken" : "NOT taken - the fall state");
		if (!took) {
			AscentFurnDrop("not taken");
			return false;
		}
		g_af.st = 2;
		g_af.t = g_now;
		g_af.useAt = g_now;   // 11-30 A2
		g_afSwallowed = 0;   // 11-26
		if (!g_afSinkOn) {   // 11-25 late night its events logged
			g_afSink.n = 0;
			pc->AddAnimationGraphEventSink(&g_afSink);
			g_afSinkOn = true;
		}
		return true;
	}

	void AscentFurnLeave(RE::PlayerCharacter* pc, const char* a_why)   // over the top / an end: out of it where the player is
	{
		if (g_af.st == 1) {
			AscentFurnDrop(a_why);
			return;
		}
		if (!pc || (g_af.st != 2 && g_af.st != 3))
			return;
		g_af.exitAt = pc->GetPosition();
		if (auto ref = g_af.ref.get()) {
			ref->SetPosition(g_af.exitAt);
			ref->SetAngle(RE::NiPoint3{ 0.f, 0.f, pc->GetAngleZ() });
		}
		const bool ok = pc->NotifyAnimationGraph("IdleFurnitureExit");
		g_af.st = 4;
		g_af.t = g_now;
		g_af.exit2 = g_af.exit3 = false;
		SKSE::log::info("grapple: out of the way up's furniture ({}): IdleFurnitureExit {}", a_why, ok ? "taken" : "NOT taken");
	}

	// 11-30 A2 (log only; 11-29 21:12:49: in the way up's furniture 0.10 s, the sit state back to 0 18 ms later with no graph event): the first
	// 0.6 s from the activation - the sit state, the stagger (the flag, IsStaggering), the knock state, the collision, in the air, the furniture
	// the engine has the player in (ours?), the feet off the marker. A line at the activation and whenever one of them changes (30 a way up)
	struct FurnProbeState
	{
		double useAt = -1.;
		int    logged = 0, sit = 0, knock = 0;
		bool   have = false, stag = false, isStag = false, col = false, air = false, ours = false;
	};
	FurnProbeState g_fp;
	void FurnProbe(RE::PlayerCharacter* pc)
	{
		if (g_af.useAt <= 0. || g_now - g_af.useAt > 0.6)
			return;
		auto& p = g_fp;
		if (p.useAt != g_af.useAt)
			p = { g_af.useAt };
		if (p.logged >= 30)
			return;
		auto*      as = pc->AsActorState();
		bool       gs = false;
		const int  sit = static_cast<int>(as->GetSitSleepState());
		const int  knock = static_cast<int>(as->GetKnockState());
		const bool stag = as->IsStaggered();
		const bool isStag = pc->GetGraphVariableBool("IsStaggering", gs) && gs;
		const bool col = pc->HasCollision();
		const bool air = pc->IsInMidair();
		auto       ref = g_af.ref.get();
		auto       occ = pc->GetOccupiedFurniture().get();
		const bool ours = ref && occ && occ.get() == ref.get();
		if (p.have && sit == p.sit && knock == p.knock && stag == p.stag && isStag == p.isStag && col == p.col && air == p.air && ours == p.ours)
			return;
		p.have = true;
		p.sit = sit;
		p.knock = knock;
		p.stag = stag;
		p.isStag = isStag;
		p.col = col;
		p.air = air;
		p.ours = ours;
		++p.logged;
		SKSE::log::info("grapple: furniture probe +{:.3f} s (ours {}) - sit state {}, staggered {}, IsStaggering {}, knock state {}, collision {}, in the air {}, the "
						"engine's furniture {}, the feet {:.0f} off the marker",
			g_now - g_af.useAt, g_af.st, sit, stag, isStag, knock, col, air, ours ? "ours" : occ ? "another" : "none",
			ref ? pc->GetPosition().GetDistance(ref->GetPosition()) : -1.f);
	}

	void AscentFurnTick(RE::PlayerCharacter* pc)   // every frame: out of it on the way (the fall state then), the exit's checks, taken away
	{
		if (!g_af.st || !pc)
			return;
		FurnProbe(pc);   // 11-30 A2
		const auto ss = pc->AsActorState()->GetSitSleepState();
		const bool in = ss != RE::SIT_SLEEP_STATE::kNormal;
		if (g_af.st == 1 && (g_now - g_af.t > 30. || g_run.st == St::kIdle)) {
			AscentFurnDrop("not used");
			return;
		}
		if (g_af.st == 3 && !in) {   // out of it on the way up (knocked down, ...): the fall state as before
			AscentFurnDrop("out of it on the way");
			if (g_run.lifted && !pc->IsInMidair()) {
				pc->NotifyAnimationGraph("JumpFall");
				g_refall.at = g_now;
				g_refall.sync = true;
			}
			return;
		}
		if (g_af.st != 4)
			return;
		const double t = g_now - g_af.t;
		if (in && t > 0.35 && !g_af.exit2) {
			g_af.exit2 = true;
			const bool ok = pc->NotifyAnimationGraph("IdleForceDefaultState");
			SKSE::log::info("grapple: still in the way up's furniture - IdleForceDefaultState {} (sit state {})", ok ? "taken" : "NOT taken", static_cast<int>(ss));
		}
		if (in && t > 0.7 && !g_af.exit3) {
			g_af.exit3 = true;
			if (auto ref = g_af.ref.get())
				ref->Disable();
			SKSE::log::info("grapple: still in the way up's furniture - it disabled (sit state {})", static_cast<int>(ss));
		}
		if (in && t > 1.5) {   // 11-25 night review: still in it - out by force (the sit state normal again)
			pc->NotifyAnimationGraph("IdleForceDefaultState");
			pc->AsActorState()->actorState1.sitSleepState = RE::SIT_SLEEP_STATE::kNormal;
			SKSE::log::info("grapple: still in the way up's furniture after 1.5 s (sit state {}) - out by force", static_cast<int>(ss));
		}
		if (!in || t > 1.5) {
			const float moved = pc->GetPosition().GetDistance(g_af.exitAt);
			if (moved > 40.f) {   // the exit put the player somewhere else (back to where it was used?): back where the exit was sent
				pc->SetPosition(g_af.exitAt, true);
				ResetFall(pc, g_af.exitAt.z);
			}
			SKSE::log::info("grapple: out of the way up's furniture after {:.2f} s{}", t, moved > 40.f ? fmt::format(" - the exit had moved the player {:.0f}: put back", moved) : std::string());
			AscentFurnDrop(in ? "1.5 s" : "out");
			if (g_anim.clip != kCNone && (g_run.st == St::kCheck || g_run.st == St::kIdle))
				SetClip(pc, kCNone);   // 11-26 the rank kept over the top till now (EnterCheck)
		}
	}

	// swap: LeverPushStart, PathTweenerEnd 0.5 s on - the second one, far from the marker, threw the player out of it 3 of 3 - and the lever's
	// sound) kept from the player's own sink (main.cpp PlayerGraphEvent: the engine does not see them). Not while leaving (our exit as it is)
	bool FurnEventSwallow(const RE::BSAnimationGraphEvent* a_event)
	{
		if (g_af.st != 3 || !a_event || !a_event->tag.c_str())
			return false;
		const std::string_view tag = a_event->tag.c_str();
		if (tag != "PathTweenerEnd" && tag != "LeverPushStart" && !tag.starts_with("SoundPlay.OBJLever"))
			return false;
		if (g_afSwallowed.fetch_add(1) < 20)
			SKSE::log::info("grapple: the way up's furniture +{:.2f} s - '{}' kept from the engine (the vanilla lever pull's own)", g_now - g_af.t, tag);
		return true;
	}

	void BridgeOnEnd(RE::PlayerCharacter* pc);   // 11-23 c grapple_bridge.inc
	void RappelOnEnd(RE::PlayerCharacter* pc);   // 11-24 grapple_rappel.inc
	double g_endRefallAt = -1.;   // 12-05 End in the air with a clip of ours: JumpFall owed the next frame (Tick)
	int    g_lookGen = 0;         // 12-06 Reset (a load / a new game): the look's and the mark's statics cleared on their next use
	void End(RE::PlayerCharacter* pc, const char* a_why)
	{
		auto& r = g_run;
		if (r.st == St::kIdle)
			return;
		SKSE::log::info("grapple: done ({}) after {:.2f} s, {} at the time{}", a_why, g_now - r.started, StName(r.st), r.lifted ? " - falls from here" : "");
		if (r.chute) {   // 12-05 a shot from under the parachute over before the pull: both hands on its bar again - in this call, with g_active off below
			r.chute = false;
			Chute::OneHand(false);
		}
		if (pc && r.lifted)
			ResetFall(pc, pc->GetPositionZ());   // the fall from here on is the player's own
		DropRope();
		// rank off under the fall's playing clip of ours - the packs' submods interruptible: swapped under it for one not loaded, the T-pose till
		// the next state. In the air: out of the fall and back in (JumpFallDirectional now, JumpFall the next frame), its clip picked and loaded
		// afresh
		// 12-06 review: not for an interruption (a kill - the air kill's own JumpStandingStart the same frame -, dead, knocked down, ...)
		const bool endRefall = pc && g_anim.clip != kCNone && !StaggerSlot(g_anim.rank) && !AscentFurnIn() && pc->IsInMidair() && !Interrupted(pc) &&
							   g_rankHold.at < 0.;   // 12-07 landed out of the fall (LandOutOfFall): not into it again
		SetClip(pc, kCNone);   // 11-23 the clips: out of the faction (the fall goes on in the vanilla clip)
		if (endRefall) {
			pc->NotifyAnimationGraph("JumpFallDirectional");
			g_endRefallAt = g_now;
			SKSE::log::info("grapple: ended in the air with a clip of ours on - the fall entered again (its own clip)");
		}
		LaunchOut();
		WalkStop();   // 11-23 the stick back
		StickOff();   // 11-23 b
		LeanOff();
		BridgeOnEnd(pc);   // 11-23 c
		RappelOnEnd(pc);   // 11-24
		ColOn(pc);         // 11-24
		AscentFurnLeave(pc, a_why);   // 11-25 night
		g_wbKeep = false;             // ... a shot from a bridge never pulled: the bridge stays (the treads still under the feet)
		QuietOff(pc);
		HeadTrackBack(pc);   // 11-24
		// 12-09 bTopStaySneak: stood on the top - crouched (sneaking) as well, unless the player's own sneak key since the top's crouch (theirs)
		const bool topped = g_gc.topStaySneak && r.st == St::kCheck && !r.bridge && std::string_view(a_why) == "stood on the top";
		const bool chose = topped && g_sneakKeyAt >= g_topCrouchAt && g_topCrouchAt >= r.started;
		const bool flagNow = pc && pc->AsActorState()->actorState1.sneaking;
		const bool want = chose ? flagNow : (r.sneakWas || topped);
		if (want && !chose && r.st != St::kStand) {   // standing on a bridge: it gives its own back (BridgeOnEnd)
			g_sneakOwed = true;
			g_sneakOwedAt = g_now;
		}
		if (topped)
			SKSE::log::info("grapple: on the top - {}", chose ? (flagNow ? "sneaking (the player's sneak key)" : "standing (the player's sneak key)") : "kept crouched (sneaking)");
		if (r.st != St::kStand)
			SettleArm(want, 2.5);   // 12-08 the flag and the body watched (after SneakBack / the vault's crouch)
		g_topCrouchOurs = false;   // 12-09
		r = {};
		g_active = false;
	}

	const char* Interrupted(RE::PlayerCharacter* pc)
	{
		if (!pc || pc->IsDead())
			return "dead";
		if (g_killActive || g_airRun.state != 0 || pc->IsInKillMove())
			return "a kill";
		if (pc->IsOnMount())
			return "mounted";
		auto* st = pc->AsActorState();
		if (st->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal && !AscentFurnOurs())   // 11-25 night review: our way up's own is no interruption
			return "furniture";
		if (pc->IsInRagdollState() || st->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal)
			return "knocked down";
		if (st->IsSwimming())
			return "in the water";
		if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME))
			return "a conversation";
		if (bh::g_slAnimating && pc->GetFactionRank(bh::g_slAnimating, true) >= 1)
			return "a scene";
		return nullptr;
	}

	// ---- 11-23 b: on the rope ---------------------------------------------------------------------------------------------------------------
	// rope out, down to the ground); LB + RB held = straight up and over. The pull with a yank at its start and eased in at the top, a bounce
	// when it stops. Nothing under the hook (no wall in reach) = a swing under it first, back and forth (a pendulum worked out here, no physics
	// engine). Stuck = hung there, not let fall: pushed off the way - the way worked out again on the next pull; fell back off the top - caught
	// on the rope, over it again higher and deeper in, then from beside, then hung under it (the stick down)
	enum Mode : int
	{
		kMPath,    // on the way's points (r.s)
		kMDrop,    // off them, straight down under where it is (paid out past the way's foot, pushed off it): the way worked out again on a pull
		kMSwing    // a pendulum under the bite (nothing under the hook)
	};
	constexpr float kStickDead = 0.25f;    // the left stick's dead zone
	constexpr float kTopPace = 350.f;      // the pull eased to this ...
	constexpr float kTopSlow = 80.f;       // ... over the way's last
	constexpr float kBobK = 320.f, kBobC = 12.5f, kBobMax = 14.f;   // the rope's give: a 0.35 s spring
	constexpr float kSwingReel = 140.f;    // the pull while it still swings
	constexpr float kSwingDampPull = 3.4f; // 1 / s: pulled, settled in about one swing there and back (11-23 c: 2.4 -> 3.4, "a sway, then up")
	constexpr float kSwingDampHang = 1.2f; // ... hanging: it swings on longer
	constexpr float kSwingVis = 0.61f;     // the body leans along the rope this far at most (35 deg)
	constexpr float kSwingMinR = 60.f;     // the bite to the hand, the shortest
	constexpr float kSwingIn = 1.3f;       // the swing onto the wall started this much earlier: it speeds up into the wall (its end 1.6 x the pace)
	constexpr double kCheckTime = 0.7;     // s on the top watched

	const char* ModeName(int m) { return m == kMSwing ? "swinging" : m == kMDrop ? "off the way" : "on the way"; }

	// the plain pull's pace: a yank at the start (over fReelSpeed a moment), eased in over the way's last stretch
	// the pace, back to it over 0.3 s (on the L's way its clock starts at the Lift's end - it was spent inside the Lift); into the top an even
	// brake (fReelBrake, down to kTopPace at the hang point - it was a straight line over the last kTopSlow, too short for the faster pace)
	float ReelPace(Run& r, float dt, float a_left)
	{
		const float tp = static_cast<float>(g_now - r.pullT0);
		const float yt = g_gc.reelYankTime;
		const float yank = tp < yt ? 1.f : std::max(0.f, 1.f - (tp - yt) / 0.3f);
		const float rv = r.reelV > 0.f ? r.reelV : g_gc.reelSpeed;   // 11-24 night: a long way pulled faster (StartReel)
		const float top = std::sqrt(kTopPace * kTopPace + 2.f * g_gc.reelBrake * std::max(a_left, 0.f));
		const float vmax = std::min(rv * (1.f + g_gc.reelYankOver * yank), top);
		const float acc = tp < yt ? g_gc.reelYankAccel : g_gc.reelAccel;
		r.speed = r.speed < vmax ? std::min(vmax, r.speed + acc * dt) : std::max(vmax, r.speed - g_gc.reelBrake * 1.3f * dt);
		return r.speed;
	}

	float StickPace(Run& r, float dt, float a_to)   // the winch's pace eased to a_to (+ = up)
	{
		const float a = 1500.f * dt;
		r.stickV = r.stickV < a_to ? std::min(a_to, r.stickV + a) : std::max(a_to, r.stickV - a);
		return r.stickV;
	}

	void Give(Run& r, float dt)   // the rope's give: a spring on the body's height off the way
	{
		const int   n = std::clamp(static_cast<int>(dt / 0.02f) + 1, 1, 8);
		const float h = dt / static_cast<float>(n);
		for (int i = 0; i < n; ++i) {
			r.bobV += (-kBobK * r.bob - kBobC * r.bobV) * h;
			r.bob = std::clamp(r.bob + r.bobV * h, -kBobMax, kBobMax);
		}
	}

	RE::NiPoint3 SwingHand(const Run& r)   // the rope's end
	{
		return r.bite + r.swU * (r.swR * std::sin(r.swTh)) - kUp * (r.swR * std::cos(r.swTh));
	}

	bool StartSwing(RE::PlayerCharacter* pc)
	{
		auto&       r = g_run;
		const auto  feet = pc->GetPosition();
		const auto  H = feet + kUp * r.hh;
		const auto  u = Flat(H - r.bite);
		const float out = (H - r.bite).Dot(u), dz = r.bite.z - H.z;
		if (u.SqrLength() < 0.5f || dz < 60.f || out < 40.f)
			return false;
		r.swU = u;
		r.swR = (H - r.bite).Length();
		r.swTh = std::atan2(out, dz);
		r.swW = 0.f;
		r.swFree = false;
		r.swH = H;
		float low = feet.z;   // the highest ground under it: out to where the feet are, and a little past the bite
		Hit   t;
		for (float f : { -0.4f, 0.f, 0.4f, 0.8f }) {
			const auto x = r.bite + u * (out * f) - kUp * 30.f;
			if (Ray(pc, x, x - kUp * (dz + r.hh + 600.f), t))
				low = std::max(low, t.p.z);
		}
		r.swLowZ = low;
		r.mode = kMSwing;
		r.heading = std::atan2(-u.x, -u.y);   // facing in, toward the bite
		r.kicksLeft = 0;
		SKSE::log::info("grapple: nothing under the hook within reach - a swing under it ({:.0f} deg out, the rope {:.0f}, the ground under it {:.0f} under the bite)",
			r.swTh * 57.2958f, r.swR, r.bite.z - low);
		return true;
	}

	// 11-30 B1 / B2 (11-29 21:12:52: the vault handed over at 1.15 s on the lip's very edge - slid back off it, 77 out and 44 down in 0.3 s,
	// caught on the rope, over it again): placed on while the feet are not on the top (kTopInMin past the lip, something under them at its
	// height); at the clip's end still not: glided in onto it (kTopFixTime). In the way up's furniture to the clip's end (the hand-over threw the
	// player out of it right after: 11-27, 2 of 3). Handed over with the controller's velocity cleared, its sideways kept off 0.25 s more
	constexpr float kTopInMin = 30.f;
	constexpr float kTopFixTime = 0.15f;
	bool OnTopAt(RE::PlayerCharacter* pc, const Run& r, const RE::NiPoint3& a_pos, float& a_topZ)
	{
		Hit        t;
		const bool hit = Ray(pc, a_pos + kUp * 60.f, a_pos - kUp * 60.f, t);
		a_topZ = hit ? t.p.z : a_pos.z;
		const float in = -(a_pos - r.e.lip).Dot(r.e.out);
		return in >= kTopInMin && hit && t.p.z > a_pos.z - 15.f && t.p.z > r.e.lip.z - 20.f;
	}
	void TopHandOver(RE::PlayerCharacter* pc, Run& r, const RE::NiPoint3& a_pos, float tau, float a_landAt, float a_len, float dt)
	{
		if (r.landed)
			return;
		auto pos = a_pos;
		bool ready = false;
		if (r.topFix) {
			r.topFixT += dt;
			const float u = std::clamp(r.topFixT / kTopFixTime, 0.f, 1.f);
			pos = r.topFixFrom + (r.topFixTo - r.topFixFrom) * Smooth(u);
			ready = u >= 1.f;
		} else if (tau >= a_landAt) {
			float      topZ = pos.z;
			const bool on = OnTopAt(pc, r, pos, topZ);
			if (on && (g_af.st != 3 || tau >= a_len))
				ready = true;
			else if (tau >= a_len) {
				const float inNow = -(pos - r.e.lip).Dot(r.e.out);
				auto        to = pos - r.e.out * std::max(0.f, kTopInMin + 15.f - inNow);
				Hit         t;
				to.z = Ray(pc, RE::NiPoint3{ to.x, to.y, std::max(pos.z, r.e.lip.z) + 60.f }, RE::NiPoint3{ to.x, to.y, r.e.lip.z - 60.f }, t) ? t.p.z + 1.f :
																																	   std::max(pos.z, r.e.lip.z);
				r.topFix = true;
				r.topFixT = 0.f;
				r.topFixFrom = pos;
				r.topFixTo = to;
				SKSE::log::info("grapple: the clip over the lip ended off the top ({:.0f} in past the lip, the top {:.0f} under the feet) - glided {:.0f} in onto it",
					inNow, pos.z - topZ, pos.GetDistance(to));
			}
		}
		Place(pc, r, pos, dt);
		if (!ready)
			return;
		r.landed = true;
		if (r.vault)
			VaultCrouch(pc);   // 12-07
		ZeroVel(pc, false);
		g_holdXYUntil = g_now + 0.25;
		ColOn(pc);   // 11-24 on the top
		ResetFall(pc, pos.z);
		r.lifted = false;   // on the top: nothing to fall from
		if (tau > a_landAt + 0.03f || r.topFix)
			SKSE::log::info("grapple: on the top - handed over at {:.2f} s of the clip (from {:.2f}){}", tau, a_landAt, r.topFix ? ", glided in" : "");
	}

	void StartTop(RE::PlayerCharacter* pc)
	{
		auto& r = g_run;
		GrLoopFinish(pc, kGrSPull, kGrSPullEnd, g_gc.sndPull);   // 11-24 the rope's end: the pull's sound ends here
		r.st = St::kTop;
		r.t0 = g_now;
		r.autoPull = false;
		// 11-23 the clip over the lip (no SkyParkour hand-over yet: stage 3). No clips, or the hang point far off the lip's plane (something
		// sticking out under it: the clip's way in is made for 40, it would land short of the lip): the plain arc. 11-23 b: a retry (it fell back
		// off the top): the plain arc - the first one higher and deeper in, the second from beside (Sideways)
		// wall clips on: the face + 64) is ~70 off any plain wall, at an angle it fell to PullL's plain arc (v5: no KickToVault to take it)
		r.vault = r.topTry == 0 && AnimFaction() != nullptr && r.hangObst <= 70.f;
		r.kickVault = false;   // 11-24 night
		r.landed = false;
		r.phaseT = 0.f;
		r.topFrom = r.lastSet;
		if (r.topTry == 1) {
			r.topMid = r.topMid0 + kUp * 40.f - r.e.out * 15.f;
			r.topTo = r.topTo0 - r.e.out * 30.f;
		}
		SetClip(pc, r.vault ? kCVault : kCPullL);
		SKSE::log::info("grapple: under the lip after {:.2f} s - over it{} (the hang point {:.0f} off, the wall's own {:.0f})", g_now - r.started,
			r.vault ? " (the vault)" : r.topTry == 1 ? " (again: higher, deeper in)" : r.topTry == 2 ? " (again: from beside)" : "", r.hangClear, r.hangObst);
	}

	void EnterCheck(RE::PlayerCharacter* pc)   // over the lip: the player's own again, watched a moment (fell back = caught on the rope)
	{
		auto& r = g_run;
		DropRope();
		if (!AscentFurnIn()) {
			LandOutOfFall(pc, "over the top");   // 12-07
			SetClip(pc, kCNone);
			TopCrouch(pc, "over the top");   // 12-09 bTopStaySneak (not in the way up's furniture: its End gives it)
		}
		if (g_vaultRise.since > 0. && g_vaultRise.at < 0.)
			g_vaultRise.at = g_now + g_gc.vaultCrouch;   // 12-07 up after this
		LaunchOut();
		StickOff();
		LeanOff();
		ColOn(pc);   // 11-24
		ResetFall(pc, pc->GetPositionZ());
		r.lifted = false;
		r.autoPull = false;
		AscentFurnLeave(pc, "over the top");   // 11-25 night
		r.st = St::kCheck;
		r.t0 = g_now;
		g_active = false;   // the keys the player's again
		SKSE::log::info("grapple: over the top after {:.2f} s (try {}) - watched {:.1f} s", g_now - r.started, r.topTry + 1, kCheckTime);
	}

#ifdef HB_GR_WALLKICK_CLIPS
	// 11-24 night the L-shaped way up: the last kick off the wall goes over the lip (KickToVault, kTop - the vault branch)
	void StartKickVault(RE::PlayerCharacter* pc)
	{
		auto& r = g_run;
		GrLoopFinish(pc, kGrSPull, kGrSPullEnd, g_gc.sndPull);   // the pull's sound ends here
		r.st = St::kTop;
		r.t0 = g_now;
		r.autoPull = false;
		r.vault = true;
		r.kickVault = true;
		r.landed = false;
		r.phase = kPhPull;
		r.phaseT = 0.f;
		r.topFrom = r.lastSet;
		SetClip(pc, kCKickVault);
		r.kickSnd = false;   // 11-25 its feet on the wall at kGrWallKickPlantFrom (kTop plays the footstep)
		SKSE::log::info("grapple: the last kick - over the lip from {:.0f} under it (KickToVault, its rise x {:.2f}) after {:.2f} s", r.e.lip.z - r.topFrom.z,
			std::clamp((r.e.lip.z - r.topFrom.z) / kGrKickVaultTop, 0.6f, 1.5f), g_now - r.started);
	}

	// OnRope, pulled on the L's way: the next plant reached = a WallKick (its rise onto the next plant), all done and the KickToVault's plant
	// reached = over the lip (true: kTop now); else the pull's clip - the Lift first, then the L on a wall in reach, else hanging (PullL)
	// at 0.73 s), x fKickPushOut, more on a longer kick (the root of its rise's scale): from the feet off (0.56 s - till then the ref's own, the
	// legs' push keeping the soles on the wall) out to 0.71 s, back in onto the wall by 1.0 s (the next plant at 1.07). Away from the wall: -
	float KickPushExtra(float tau, float k)
	{
		constexpr float a = 0.56f, top = 0.71f, b = 1.0f;
		if (tau <= a || tau >= b)
			return 0.f;
		const float w = tau < top ? Smooth((tau - a) / (top - a)) : 1.f - Smooth((tau - top) / (b - top));
		return -43.91f * (g_gc.kickPush - 1.f) * std::sqrt(std::clamp(k, 0.6f, 1.6f)) * w;
	}

	// 0.35 of it, swung back in softly; the clip's own way out at the feet's leaving faded over the stretch
	float KickArc(float u, float A)
	{
		u = std::clamp(u, 0.f, 1.f);
		if (u < 0.35f)
			return A * std::sin(1.5707963f * u / 0.35f);
		return A * 0.5f * (1.f + std::cos(3.14159265f * (u - 0.35f) / 0.65f));
	}
	float KickArcD(const Run& r, float s)
	{
		const float u = std::clamp((s - r.arcS0) / std::max(r.arcS1 - r.arcS0, 1.f), 0.f, 1.f);
		return r.arcD0 * (1.f - Smooth(u)) + KickArc(u, r.arcA);
	}

	bool ChainPull(RE::PlayerCharacter* pc, Run& r, bool a_arc, float a_total)
	{
		if (r.platS >= 0.f && !r.platDone && r.s >= r.platS - 0.5f) {   // 12-06 v5: a low platform's edge on the way in - a WallKick off it (to its apex)
			r.platDone = true;
			r.platKick = true;
			r.arcOn = false;
			r.phase = kPhKick;
			r.phaseT = 0.f;
			r.phaseS0 = r.s;
			r.kickK = 1.f;
			r.wkB = !r.wkB;
			SetClip(pc, r.wkB ? kCWallKick : kCWallKickB);
			r.kickSnd = false;
			SKSE::log::info("grapple: kicked off the low platform's edge ({:.0f} along the way)", r.s);
			return false;
		}
		if (!a_arc && r.actI < r.acts.size() && r.s >= r.acts[r.actI].s - 0.5f) {
			++r.actI;
			const bool  v5 = KickV5();   // 12-06 v5: the hang point next after the last kick, the rise x 1.0 at most (the rest hauled, in the arc)
			const float next = r.actI < r.acts.size() ? r.acts[r.actI].s : r.kvS >= 0.f ? r.kvS : v5 ? a_total : std::min(a_total, r.s + kGrWallKickRise);
			const float kk = std::clamp((next - r.s) / kGrWallKickRise, 0.6f, v5 ? 1.f : 1.6f);
			if (next - r.s > 60.f && LReach(r.e, PathAt(r, r.s + kGrWallKickPlantZ * kk))) {   // 11-25 the wall at its plant
				r.phase = kPhKick;
				r.phaseT = 0.f;
				r.phaseS0 = r.s;
				r.kickK = kk;
				r.platKick = false;
				if (v5) {
					const auto off = RefAt(kGrRefWallKick, kV5FeetOff);
					r.arcS0 = r.s + off.z * kk;
					r.arcS1 = next;
					r.arcD0 = -off.y;
					r.arcA = std::clamp(0.18f * (next - r.s), 90.f, 170.f);
					SKSE::log::info("grapple: a kick at {:.0f}, hauled on to {:.0f} off the wall in an arc ({:.0f} out at most)", r.s, next, r.arcA);
				}
				r.wkB = !r.wkB;
				SetClip(pc, r.wkB ? kCWallKick : kCWallKickB);
				r.kickSnd = false;   // 11-25 the feet on the wall at kGrWallKickPlantFrom: its footstep then
				return false;
			}
		}
		if (!a_arc && r.kvS >= 0.f && r.actI >= r.acts.size() && r.s >= r.kvS - 0.5f) {
			StartKickVault(pc);
			return true;
		}
		SetClip(pc, g_now < r.liftUntil ? kCLift : kCHaul);   // 11-25 Haul all the way (the anim session: for every pull and hang on the way)
		return false;
	}
#endif

	// off the way's points (swinging, paid out, pushed off): the way up worked out again from here. At most every 0.5 s (rays)
	bool ToPath(RE::PlayerCharacter* pc)
	{
		auto& r = g_run;
		if (g_now < r.retryAt)
			return false;
		r.retryAt = g_now + 0.5;
		const int   was = r.mode;
		const char* why = "";
		if (!BuildPath(pc, r, why)) {
			if (std::strcmp(why, "already up there") == 0) {
				r.mode = kMPath;
				r.path.assign(1, pc->GetPosition());
				r.cum.assign(1, 0.f);
				r.s = 0.f;
				StartTop(pc);
				return true;
			}
			SKSE::log::info("grapple: the way up from here ({}) - none ({})", ModeName(was), why);
			if (g_now - r.noteAt > 3.) {
				r.noteAt = g_now;
				GrappleNote(HbTr("gr_way_blocked", "Rope launcher: the way is blocked - left stick down to lower"));
			}
			return false;
		}
		r.mode = kMPath;
		r.s = 0.f;
		r.phase = kPhPull;
		r.kicksLeft = 0;
		PlanActs(pc, r);   // 11-23 c
		SKSE::log::info("grapple: on up from here ({}) - {:.0f} along {} points, {} kick(s) / step(s)", ModeName(was), r.cum.back(), r.path.size(), r.acts.size());
		return true;
	}

	void Rehang(RE::PlayerCharacter* pc, const char* a_why)   // moved off the way by something else: hung where it is now (it used to let go)
	{
		auto& r = g_run;
		r.mode = kMDrop;
		r.dropPos = pc->GetPosition();
		r.phase = kPhPull;
		r.kicksLeft = 0;
		r.speed = r.stickV = 0.f;
		r.bob = r.bobV = 0.f;
		r.autoPull = ++r.rehangs <= 3;   // 11-23 c one go: on up from there by itself (3 times), then it hangs - the stick down / Y
		r.retryAt = g_now + 0.4;
		r.lastSet = r.dropPos;
		SKSE::log::info("grapple: {} - to ({:.0f} {:.0f} {:.0f}): {}", a_why, r.dropPos.x, r.dropPos.y, r.dropPos.z,
			r.autoPull ? "on up from there" : "hangs there (pushed off too often - the stick down / Y)");
		if (!r.autoPull)
			StickOn();
		if (g_now - r.noteAt > 3.) {
			r.noteAt = g_now;
			GrappleNote(r.autoPull ? HbTr("gr_blocked", "Rope launcher: blocked") : HbTr("gr_blocked_lower", "Rope launcher: blocked - left stick down to lower"));
		}
	}

	// fell back off the top twice: the lip looked along to either side for a place it goes over, the hang point moved there along the wall
	bool Sideways(RE::PlayerCharacter* pc)
	{
		auto&              r = g_run;
		const auto&        e = r.e;
		const RE::NiPoint3 along{ -e.out.y, e.out.x, 0.f };
		const auto         H = r.path.empty() ? pc->GetPosition() : r.path.back();
		Hit                t;
		for (float off : { 60.f, -60.f, 120.f, -120.f }) {
			const auto stand = e.lip + along * off - e.out * 40.f;
			if (!Ray(pc, stand + kUp * 60.f, stand - kUp * 60.f, t) || std::abs(t.p.z - e.lip.z) > 30.f || t.n.z < 0.7f)
				continue;   // nowhere to stand
			const float topZ = t.p.z;
			if (Ray(pc, stand + kUp * 10.f, stand + kUp * 170.f, t))
				continue;   // no room over it
			const auto H2 = H + along * off;
			if (Ray(pc, H + kUp * 70.f, H2 + kUp * 70.f, t) || Ray(pc, H + kUp * 130.f, H2 + kUp * 130.f, t))
				continue;   // something on the wall between
			const auto   mid = r.topMid0 + along * off;
			RE::NiPoint3 to = stand - e.out * 5.f;
			to.z = topZ + 3.f;
			if (Ray(pc, mid + kUp * 60.f, to + kUp * 60.f, t) || Ray(pc, H2 + kUp * 130.f, mid + kUp * 130.f, t))
				continue;   // no way over there either
			r.path.clear();
			for (int i = 0; i <= 6; ++i)
				r.path.push_back(H + (H2 - H) * (static_cast<float>(i) / 6.f));
			r.cum.assign(r.path.size(), 0.f);
			for (std::size_t i = 1; i < r.path.size(); ++i)
				r.cum[i] = r.cum[i - 1] + r.path[i].GetDistance(r.path[i - 1]);
			r.mode = kMPath;
			r.s = 0.f;
			r.angled = false;
			r.arcEnd = 0.f;
			r.arcI = 14;        // 12-06 v5
			r.platS = -1.f;
			r.arcOn = false;
			r.kicksLeft = 0;
			r.acts.clear();   // 11-23 c
			r.actI = 0;
			r.wallAtArc = false;
			r.phase = kPhPull;
			r.topMid = mid;
			r.topTo = to;
			r.autoPull = true;
			r.st = St::kReel;
			r.pullT0 = g_now;
			r.wasPull = true;
			SKSE::log::info("grapple: a place over the lip {:+.0f} along the wall - along to it", off);
			return true;
		}
		return false;
	}

	void Stuck(RE::PlayerCharacter* pc)   // no way over the lip left: hung under it (the stick down / Y)
	{
		auto& r = g_run;
		r.topTry = 3;
		r.autoPull = false;
		r.mode = kMPath;
		r.st = St::kHang;
		r.wasPull = false;
		r.speed = r.stickV = 0.f;
		r.s = r.cum.empty() ? 0.f : r.cum.back();
		r.noteAt = g_now;
		SetClip(pc, kCHangL);
		StickOn();   // 11-23 c: the stick only now (down = let down)
		GrappleNote(HbTr("gr_no_way_up", "Rope launcher: no way up - left stick down to lower"));
		SKSE::log::info("grapple: no way over the lip found - hanging under it");
	}

	// a pendulum under the bite: drawn in along the rope until the lowest of the swing clears the ground, then swinging (damped) while the
	// winch draws it in slowly; settled (or drawn all in) and going up: the way worked out from there. The body hangs straight under the rope's
	// end in the game (the root kept off the ground), the 3rd-person body leaned along the rope by the pose (Lean)
	void Swing(RE::PlayerCharacter* pc, float dt, bool held, float up, float down)
	{
		auto& r = g_run;
		float rv;   // the rope's length: its pace (+ = paid out)
		if (held && !r.swFree)
			rv = -ReelPace(r, dt, 1e9f);
		else if (held)
			rv = -kSwingReel;
		else {
			r.speed = 0.f;
			rv = -StickPace(r, dt, up > 0.f ? g_gc.winchSpeed * up : down > 0.f ? -g_gc.lowerSpeed * down : 0.f);
		}
		const float R0 = r.swR;
		r.swR = std::clamp(r.swR + rv * dt, kSwingMinR, std::max(kSwingMinR, r.ropeMax - r.hh));
		const float rd = dt > 1e-4f ? (r.swR - R0) / dt : 0.f;
		if (!r.swFree && r.bite.z - r.swR - r.hh >= r.swLowZ + 30.f) {
			r.swFree = true;
			r.swT0 = g_now;
			SKSE::log::info("grapple: off the ground - swinging ({:.0f} deg out, the rope {:.0f})", r.swTh * 57.2958f, r.swR);
		}
		const float th0 = r.swTh, w0 = r.swW;
		if (r.swFree) {
			const float L = r.swR + 0.5f * r.hh;   // the body's middle swings
			const float damp = std::max(0.3f, (held ? kSwingDampPull : kSwingDampHang) + 2.f * rd / L);   // drawn in: it swings up (the pump), paid out: down
			const int   n = std::clamp(static_cast<int>(dt / 0.008f) + 1, 1, 16);
			const float h = dt / static_cast<float>(n);
			for (int i = 0; i < n; ++i) {
				r.swW += (-(g_gc.swingG / L) * std::sin(r.swTh) - damp * r.swW) * h;
				r.swTh = std::clamp(r.swTh + r.swW * h, -1.3f, 1.3f);
			}
		}
		auto H = SwingHand(r);
		Hit  t;
		if (r.swFree) {   // the body (its middle, its feet) into something on the way: back the way it came, slower
			const auto along = [&](const RE::NiPoint3& a_h, float k) {
				auto d = a_h - r.bite;
				d.Unitize();
				return a_h + d * (r.hh * k);
			};
			if (Ray(pc, along(r.swH, 0.5f), along(H, 0.5f), t) || Ray(pc, along(r.swH, 0.95f), along(H, 0.95f), t)) {
				if (std::abs(w0) > 0.3f)
					SKSE::log::info("grapple: the swing ran into something ({}) - back", LayerName(t.layer));
				r.swTh = th0;
				r.swW = -0.3f * w0;
				H = SwingHand(r);
			}
		}
		// the ground under the feet (the root, straight under the rope's end): paid out onto it = down there; swinging = kept off it
		auto root = H - kUp * r.hh;
		if (Ray(pc, root + kUp * 40.f, root - kUp * 4.f, t) && t.n.z > 0.5f) {
			if (!held && down > 0.f) {
				root.z = t.p.z + 1.f;
				Place(pc, r, root, dt);
				End(pc, "lowered to the ground");
				return;
			}
			if (r.swFree) {
				r.swR = std::max(kSwingMinR, r.swR - (t.p.z + 3.f - root.z));
				r.swW *= 0.5f;
				H = SwingHand(r);
				root = H - kUp * r.hh;
			}
		}
		r.swH = H;
		// settled under the bite (or drawn all in, or long enough) and going up: the wall's way from here, up and over
		const bool settled = r.swFree && ((std::abs(r.swTh) < (held ? 0.2f : 0.12f) && std::abs(r.swW) < (held ? 1.f : 0.6f)) || g_now - r.swT0 > (held ? 2.5 : 4.));
		if ((held || up > 0.f) && (r.swR <= kSwingMinR + 1.f || settled) && ToPath(pc))
			return;
		SetClip(pc, !r.swFree && (held || up > 0.f) ? kCPullL : kCHangL);
		auto*       cam = RE::PlayerCamera::GetSingleton();
		const bool  fp = cam && cam->IsInFirstPerson();   // 1st person: no lean (the camera would swing with the head)
		LeanTo(fp ? 0.f : std::clamp(r.swTh, -kSwingVis, kSwingVis), r.swU.Cross(kUp), dt);
		Place(pc, r, root, dt);
		DrawRope(pc, HandPos(pc), r.bite, 0.f);
	}

	// kReel / kHang, every frame: LB / RB (or a retry's own pull) = up the way with its swing onto the wall and kicks; the stick up = the winch
	// (plain); the stick down = paid out (down the way to its foot, then straight down to the ground); none = hangs (with the rope's give)
	void OnRope(RE::PlayerCharacter* pc, float dt)
	{
		auto&       r = g_run;
		const auto  hand = HandPos(pc);
		const float sy = g_stickOurs.load() ? g_stickY.load() : 0.f;   // 11-23 c: the stick is the rope's only once stuck
		const float up = sy > kStickDead ? (sy - kStickDead) / (1.f - kStickDead) : 0.f;
		const float down = sy < -kStickDead ? (-sy - kStickDead) / (1.f - kStickDead) : 0.f;
		const bool  held = r.autoPull;
		const bool  want = held || up > 0.f;
		if (want != r.wasPull) {
			SKSE::log::info("grapple: {} ({}, {:.2f} s in)", want ? (held ? "pulled" : "the winch up (the stick)") : "let go - hanging", ModeName(r.mode),
				g_now - r.started);
			if (want) {
				r.pullT0 = g_now;
				r.bobV -= 120.f;   // the rope snaps tight: a sag first
			} else
				r.bobV += std::min(r.speed + std::max(r.stickV, 0.f), 900.f) * 0.35f;   // stopped: the body runs on up a little, and back
			r.wasPull = want;
		}
		r.st = want ? St::kReel : St::kHang;
		{   // the hand over the feet, eased to the clip's
			RE::NiPoint3 ho;
			{
				std::scoped_lock lk(g_mx);
				ho = g_handOff;
			}
			if (ho.z > 110.f && ho.z < 230.f)
				r.hh += std::clamp(ho.z - r.hh, -60.f * dt, 60.f * dt);
		}
		if (r.mode == kMSwing) {
			Swing(pc, dt, held, up, down);
			return;
		}
		{
			// Lift, PullL, LPull, HangL - not a kick, a step, the swing onto the wall: those are the clips') the body turned about the left hand
			// toward the rope, fRopeLean of its angle off upright (fRopeLeanMax at most); 1st person none
			auto*        cam = RE::PlayerCamera::GetSingleton();
			const bool   fp = cam && cam->IsInFirstPerson();
			const int    c = g_anim.clip;
			const bool   free = r.phase == kPhPull && (c == kCLift || c == kCPullL || c == kCHaul || c == kCHangL || c == kCNone);
			auto         d = r.bite - hand;
			RE::NiPoint3 axis = kUp.Cross(d);
			float        ang = 0.f;
			if (!fp && free && d.Unitize() > 1.f && axis.Unitize() > 1e-3f)
				ang = std::min(std::acos(std::clamp(d.z, -1.f, 1.f)) * g_gc.leanK, g_gc.leanMax * 0.0174533f);
			LeanTo(ang, ang > 0.f ? axis : RE::NiPoint3{}, dt);
		}
		if (r.mode == kMDrop) {
			if (want && ToPath(pc))
				return;   // on the way from here next frame
			Give(r, dt);
			const float v = StickPace(r, dt, down > 0.f ? -g_gc.lowerSpeed * down : 0.f);
			if (v < 0.f) {
				auto        p = r.dropPos;
				const float dz = -v * dt;
				Hit         t;
				if (Ray(pc, p + kUp * 30.f, p - kUp * (dz + 4.f), t) && t.n.z > 0.5f) {
					p.z = t.p.z + 1.f;
					Place(pc, r, p, dt);
					End(pc, "lowered to the ground");
					return;
				}
				p.z -= dz;
				if (p.GetDistance(r.bite) <= r.ropeMax)
					r.dropPos = p;
				else
					r.stickV = 0.f;   // the rope all out
			}
			SetClip(pc, r.chain ? kCHaul : FaceAt(r.e, r.dropPos) <= kWallReach ? kCWallL : kCHangL);   // 11-25 the L way: Haul
			Place(pc, r, r.dropPos + kUp * r.bob, dt);
			DrawRope(pc, hand, r.bite, 0.f);
			return;
		}
		if (r.cum.empty()) {
			End(pc, "no way");
			return;
		}
		Give(r, dt);
		const float total = r.cum.back();
		const bool  inArc = r.angled && r.s < r.arcEnd - 0.5f;
		float       push = 0.f;   // 11-23 a kick's ref: the feet this far in toward the wall
		if (!held && r.phase != kPhPull)   // stuck: hangs
			r.phase = kPhPull;
		if (held) {
			r.stickV = 0.f;
			switch (r.phase) {
			case kPhSwing:
				{
					r.phaseT += dt;
					const float tau = r.phaseT;
					if (tau <= kSwingFeet) {   // onto the wall in kSwingFeet from the swing's start, speeding up (it started kSwingIn early)
						const float f = tau / kSwingFeet;
						const float sw = r.phaseS0 + r.swingV0 * tau + (r.swingD0 - r.swingV0 * kSwingFeet) * f * f;
						r.s = std::clamp(sw, r.s, r.arcEnd);
					} else   // on the wall: the reel's rise in the clip
						r.s = std::min(total, r.arcEnd + RefAt(kGrRefSwing, tau).z - RefAt(kGrRefSwing, kSwingFeet).z);
					if (tau >= kGrRefSwingLen) {
						r.phase = kPhPull;
						r.speed = 60.f;
					}
					break;
				}
			case kPhKick:
				{
					r.phaseT += dt;
					const float tau = r.phaseT;
#ifdef HB_GR_WALLKICK_CLIPS
					if (r.chain) {   // 11-24 night a WallKick: held on the wall kGrWallKickPlant (its ref still), pushed off and out, swung in onto the next plant
						const auto wk = RefAt(kGrRefWallKick, tau);
						const bool v5 = KickV5();
						r.s = std::min(total, r.phaseS0 + wk.z * r.kickK);
						push = wk.y + (v5 ? 0.f : KickPushExtra(tau, r.kickK));   // 12-05 (12-06 v5: the arc instead)
						if (v5 && !r.platKick && tau > kV5FeetOff)   // 12-06 v5: off the wall in the arc from the feet's leaving
							push = std::min(push, -KickArcD(r, r.s));
						if (!r.kickSnd && tau >= kGrWallKickPlantFrom) {   // 11-25 the feet on the wall (the rope still to kGrWallKickPlant: its ref): a vanilla footstep (the DLL's: no AI noise)
							r.kickSnd = true;
							const auto at = PathAt(r, r.s) - r.e.out * kGrWallKickWall + kUp * kGrWallKickFeetZ;
							Play(GrFoot(r.foot), nullptr, &at);
							r.foot ^= 1;
						}
						if (v5 && tau >= kV5Apex) {   // 12-06 v5: hauled on from the apex (Haul), in the arc to the next plant / the hang point
							r.phase = kPhPull;
							r.speed = 330.f;   // the clip's own pace there
							r.arcOn = !r.platKick;
							r.platKick = false;
							break;
						}
						if (tau >= kGrRefWallKickLen) {
							r.s = std::min(total, r.phaseS0 + kGrWallKickRise * r.kickK);
							push = 0.f;
							r.phase = kPhPull;
							r.speed = 0.f;
						}
						break;
					}
#endif
					RE::NiPoint3 ref;
					if (r.stepNow)   // 11-23 c a ledge's top stepped on: the feet a little in, so the foot comes down on it
						ref = RefAt(r.foot == 0 ? kGrRefStepL : kGrRefStepR, tau);
					else
						ref = RefAt(r.foot == 0 ? kGrRefKickL : kGrRefKickR, tau);
					const float len = r.stepNow ? kGrRefStepLLen : kGrRefKickLLen;
					r.s = std::min(total, r.phaseS0 + ref.z);
					push = ref.y + (r.stepNow ? kStepIn * (tau < 0.48f ? Smooth(tau / 0.18f) : 1.f - Smooth((tau - 0.48f) / 0.22f)) : 0.f);
					if (!r.kickSnd && tau >= 0.18f) {   // 11-24 the foot on the wall / the ledge (0.18 s in): a vanilla footstep there (the DLL's: no AI noise)
						r.kickSnd = true;
						const auto at = PathAt(r, r.s) - r.e.out * 30.f + kUp * 46.f;
						Play(GrFoot(r.foot), nullptr, &at);
					}
					if (tau >= len) {
						r.s = std::min(total, r.phaseS0 + kKickRise);
						push = 0.f;
						r.foot ^= 1;
						r.phase = kPhPull;
						r.speed = kKickRise / len;
					}
					break;
				}
			default:
#ifdef HB_GR_WALLKICK_CLIPS
				if (r.chain && g_now < r.liftUntil) {
					const float prev = r.s;
					const float lt = static_cast<float>(kGrLiftLen - (r.liftUntil - g_now));
					r.s = std::max(r.s, std::min(total, std::max(RefAt(kGrRefLift, lt).Length(), 25.f * Smooth(lt / 0.08f))));   // 11-25 off the ground at once (the engine landed the player in its slow start)
					r.speed = dt > 1e-4f ? (r.s - prev) / dt : r.speed;   // the pull goes on from the Lift's pace
					break;
				}
#endif
#ifdef HB_GR_WALLKICK_CLIPS
				if (r.chain && r.liftUntil > 0. && !r.liftYank) {   // 11-30 the Lift played out (it ends slowing to ~40 / s): the yank from here
					r.liftYank = true;
					r.pullT0 = g_now;
					r.speed = std::max(r.speed, 300.f);
				}
#endif
				r.s = std::min(total, r.s + ReelPace(r, dt, total - r.s) * dt);
				break;
			}
			if (r.phase == kPhPull) {
				const bool arc = r.angled && r.s < r.arcEnd - 0.5f;
#ifdef HB_GR_WALLKICK_CLIPS
				if (r.chain) {   // 11-24 night the L-shaped way up
					if (ChainPull(pc, r, arc, total))
						return;   // over the lip (kTop)
				} else
#endif
				if (arc && r.wallAtArc && r.arcEnd - r.s <= std::max(r.speed, 1.f) * kSwingFeet * kSwingIn) {
					// the swing: its feet meet the wall kSwingFeet in, started when the arc's rest takes about kSwingIn x that at this pace (so it
					// speeds up into the wall: the end 1.6 x the pace - gravity's way)
					r.phase = kPhSwing;
					r.phaseT = 0.f;
					r.phaseS0 = r.s;
					r.swingD0 = r.arcEnd - r.s;
					r.swingV0 = r.speed;
					SetClip(pc, kCSwingWallL);
				} else if (!arc && r.actI < r.acts.size() && r.s >= r.acts[r.actI].s - 0.5f) {
					// 11-23 c the next planned act: a kick off the wall / a step on a ledge's top (not enough way left, or the wall out of reach now:
					// skipped - the plain pull)
					const auto a = r.acts[r.actI++];
					if (total - r.s >= kKickRise + 30.f && (a.step || FaceAt(r.e, PathAt(r, r.s)) <= kWallReach)) {
						r.phase = kPhKick;
						r.phaseT = 0.f;
						r.phaseS0 = r.s;
						r.stepNow = a.step;
						r.kickSnd = false;
						SetClip(pc, a.step ? (r.foot == 0 ? kCStepL : kCStepR) : (r.foot == 0 ? kCKickL : kCKickR));
					} else
						SetClip(pc, kCPullL);
				} else
					SetClip(pc, kCPullL);
			}
		} else {
			r.speed = 0.f;
			const float v = StickPace(r, dt, up > 0.f ? g_gc.winchSpeed * up : down > 0.f ? -g_gc.lowerSpeed * down : 0.f);
			if (v > 0.f) {   // the winch up: plain (no swing onto the wall, no kicks)
				r.s = std::min(total, r.s + v * dt);
				SetClip(pc, r.chain ? kCHaul : kCPullL);
			} else {
				if (v < 0.f) {
					const float foot = r.angled ? r.arcEnd : 0.f;   // where the way meets the wall (or starts)
					if (r.s > foot + 0.5f)
						r.s = std::max(foot, r.s + v * dt);
					else {   // paid out past it: straight down from here
						r.mode = kMDrop;
						r.dropPos = PathAt(r, r.s);
						SKSE::log::info("grapple: paid out to the way's foot - straight down from here");
					}
				}
				SetClip(pc, r.chain ? kCHaul : !inArc && FaceAt(r.e, PathAt(r, r.s)) <= kWallReach ? kCWallL : kCHangL);
			}
		}
#ifdef HB_GR_WALLKICK_CLIPS
		if (r.arcOn && r.phase == kPhPull) {   // 12-06 v5: off the wall in the last kick's arc while hauled on
			if (r.s < r.arcS1 - 0.5f && r.s > r.arcS0 - 30.f)
				push = std::min(push, -KickArcD(r, r.s));
			else if (r.s >= r.arcS1 - 0.5f)
				r.arcOn = false;
		}
#endif
		Place(pc, r, PathAt(r, r.s) - r.e.out * push + kUp * r.bob, dt);
		DrawRope(pc, hand, r.bite, 0.f);
		if (want && r.s >= total - 0.5f) {
			if (r.topTry >= 3) {   // no way over it found: hangs here
				if (g_now - r.noteAt > 3.) {
					r.noteAt = g_now;
					GrappleNote(HbTr("gr_no_way_up", "Rope launcher: no way up - left stick down to lower"));
				}
			} else
				StartTop(pc);
		}
	}

	bool StartReel(RE::PlayerCharacter* pc)
	{
		auto&       r = g_run;
		const char* why = "";
		if (!BuildPath(pc, r, why)) {
			SKSE::log::info("grapple: no pull ({})", why);
			GrappleNote(fmt::format(fmt::runtime(HbTr("gr_note", "Rope launcher: {}")), std::strcmp(why, "something in the way up") == 0 ? HbTr("gr_why_blocked", "the way is blocked") :
			                                    std::strcmp(why, "no way over the lip") == 0     ? HbTr("gr_why_lip", "the way over the lip is blocked") :
			                                                                                       HbTr("gr_why_up", "already up there"))
			               .c_str());
			End(pc, why);
			return false;
		}
		r.s = 0.f;
		r.speed = 0.f;
		r.st = St::kReel;
		r.t0 = g_now;
		// 11-23 the clips: the pull's rank first, then into the fall state, so its first frame is ours; the launch's arm fades into it.
		// Angled: the swing onto the wall and two kicks up it before the plain pull (straight under it: pulled straight up)
		r.phase = kPhPull;
		r.foot = 0;
		r.kicksLeft = 0;
		r.autoPull = true;
		r.chain = LShape();
		PlanActs(pc, r);     // 11-23 c: the swing onto the wall (when it is in reach at the arc's end), kicks up it, steps on its ledges
		r.reelV = g_gc.reelSpeed + std::max(0.f, g_gc.reelLong - g_gc.reelSpeed) * std::clamp((r.cum.back() - 1000.f) / 2000.f, 0.f, 1.f);
		r.liftUntil = r.chain ? g_now + kGrLiftLen : 0.;
		bool stagCut = false;   // 11-30 A1
		{
			// off showed the vanilla stagger (H2H_StaggerBack*) and the furniture was not taken: staggerStop first, the launch's rank still on
			bool       gs = false;
			const bool stag = pc->AsActorState()->IsStaggered() || (pc->GetGraphVariableBool("IsStaggering", gs) && gs);
			if (stag) {
				stagCut = true;
				if (g_af.st == 1) {   // the way up's furniture (3P): only taken from the idle - the staggerStop as before (A1 waits for it)
					pc->NotifyAnimationGraph("staggerStop");
					pc->AsActorState()->actorState2.staggered = 0;
					SKSE::log::info("grapple: the launch's stagger not over at the pull - staggerStop sent (the furniture after it)");
				} else {
					// H2H_Idle t 0 - the staggerStop took the graph through the idle, the arms down, before the JumpFall): the flags off, no
					// staggerStop - the JumpFall below (a root wildcard) takes it straight out of the stagger into the fall, as the rappel's pin
					// (11-26 night). The OAR's LaunchUp stagger submods match Lift's rank too (the animation session, 12-05): the stagger's
					// blend-out shows LaunchUp's held last frame (= Lift's frame 0), not the vanilla stagger. The flags off: SetClip sends none
					pc->AsActorState()->actorState2.staggered = 0;
					pc->SetGraphVariableBool("IsStaggering", false);
					SKSE::log::info("grapple: the launch's stagger not over at the pull - left by the fall (no staggerStop)");
				}
			}
		}
		SetClip(pc, r.chain ? kCLift : kCPullL);   // 11-24 night: the Lift first on the L's way
		LaunchOut();
		if (r.chute) {   // 12-05 the pull from under the parachute: let go of it now (it drifts off from the right fist); out of the glide's fall clip
			// and back in (JumpFall next frame, kReel) - OAR picks the pull's clip, as a shot in the air's HangL (the glide's not interruptible)
			r.chute = false;
			Chute::Stop("the grapple's pull");
			pc->NotifyAnimationGraph("JumpFallDirectional");
			r.airRefall = true;
			SKSE::log::info("grapple: the pull from under the parachute - let go of it");
		}
		bool furn = AscentFurnIn();
		if (!furn && stagCut && g_af.st == 1) {   // 11-30 A1 (11-29 21:12:48: the staggerStop and the furniture in the same frame - in it 0.10 s, out of it
			// it once the stagger is over (kReel waits, kFurnStagWait at most)
			g_af.stagWait = g_now;
			furn = true;
			SKSE::log::info("grapple: the way up's furniture - after the stagger is over");
		} else if (!furn)
			furn = AscentFurnUse(pc);   // 11-25 night into the way up's furniture (3P): the pull waits for it (kReel)
		if (!furn && !pc->IsInMidair())
			pc->NotifyAnimationGraph("JumpFall");   // off the ground: the fall state (11-24: JumpFall, not JumpStandingStart - that one played the vanilla jump)
		r.lifted = true;
		r.lastSet = pc->GetPosition();
		if (g_wbKeep && !furn) {   // 11-25 night fired from a bridge: pulled off it now - the old bridge goes (11-25 late night: going into the furniture - once in it, kReel)
			g_wbKeep = false;
			WorldDestroy();
			SKSE::log::info("grapple: pulled up off the bridge - the bridge under it taken away");
		}
		int steps = 0;
		for (const auto& a : r.acts)
			steps += a.step;
		SKSE::log::info("grapple: pulling up {:.0f} along {} points ({:.0f} up, {}; the hang point {:.0f} off the lip's plane; {} top(s) under it on the way; "
		                "{} the swing onto the wall, {} kick(s), {} step(s) planned)",
			r.cum.back(), r.path.size(), r.path.back().z - r.path.front().z, r.angled ? "at an angle: in to the wall first" : "straight up", r.hangClear, r.e.tops,
			r.wallAtArc ? "with" : "no", static_cast<int>(r.acts.size()) - steps, steps);
		// 11-23 b: the rope's length, the pull's yank; nothing under the hook (no wall in reach where the arc ends): a sway under it first
		r.mode = kMPath;
		r.pullT0 = g_now;
		r.wasPull = true;
		r.ropeMax = r.bite.GetDistance(r.lastSet) + 200.f;
		if (g_gc.swing && r.angled && !r.wallAtArc && r.path.size() > r.arcI && FaceAt(r.e, r.path[r.arcI]) > kWallReach + 30.f)
			StartSwing(pc);
		return true;
	}

	// state from the press, the feet held where they are (a bridge: eased onto its exact spot) a hair over the ground; the DLL only turns the left
	// arm onto the bite. No faction (an older esp): the arm's table, as before
	constexpr float kLaunchLift = 4.f;
	void StartShoot(RE::PlayerCharacter* pc)
	{
		auto& r = g_run;
		r.hookFrom = HandPos(pc);
		r.hookAt = r.hookFrom;
		r.st = St::kShoot;
		r.t0 = g_now;
		r.shotAt = g_now;
		r.out = false;
		r.full = !r.air && AnimFaction() != nullptr && kGrHaveJumpOff;   // (11-25 late night: in the air the arm only)   // 11-24: the third round's pack (the launches in the stagger slot, JumpOff) - before it, the arm only
		r.launchFrom = pc->GetPosition();
		r.launchAt = r.launchFrom;
		const auto to = r.bridge ? Flat(r.e.rb - r.e.ra) : Flat(r.bite - r.launchFrom);
		r.heading = to.SqrLength() > 0.5f ? std::atan2(to.x, to.y) : pc->GetAngleZ();
		if (r.full) {
			// launch clip never showed. On the ground in the stagger slot now (OAR swaps its clips at ranks 37 / 38, as the flick's and the dual
			// kill's B): the player stays where they stand, staggerStop at the clip's end
			SetClip(pc, r.bridge ? kCLaunchFwd : kCLaunchUp);
			if (!pc->NotifyAnimationGraph("staggerStart")) {
				SKSE::log::info("grapple: the graph turned staggerStart down - the launch with the arm only");
				SetClip(pc, kCNone);
				r.full = false;
			}
		}
		r.fireAt = r.full ? (r.bridge ? kGrLaunchFwdFire : kGrLaunchUpFire) : kGrLaunchFire;
		r.gripAt = r.full ? (r.bridge ? kGrLaunchFwdGrip : kGrLaunchUpGrip) : kGrLaunchPulled;
		g_lr = { true, g_now, -1., r.bite, g_lr.active ? g_lr.lastW : 0.f, 0.f, r.full, r.fireAt, r.full ? r.gripAt : 99.f };
		r.lastSet = pc->GetPosition();
		if (!r.bridge && !r.air)
			AscentFurnPlace(pc);   // 11-25 night the way up's furniture at the feet (3P), used when the pull starts
		if (r.chute)   // 12-05 from under the parachute: its glide's clip and its fall go on (the left arm the launch table's, as any shot in the air)
			SKSE::log::info("grapple: a shot from under the parachute - the left hand only, still gliding till the pull");
		else if (r.air) {
			SetClip(pc, kCHangL);
			// OAR Female", 1P ours): already falling, the fall's node picked its clip at the jump / the chute - the gender pack's Female, not
			// interruptible - and a rank change does not make OAR pick again. Out of the fall state and back in (as the chute does):
			// JumpFallDirectional now, JumpFall next frame (kShoot)
			pc->NotifyAnimationGraph("JumpFallDirectional");
			r.airRefall = true;
			r.lifted = true;
			SKSE::log::info("grapple: a shot in the air - held here till the hook bites");
		}
	}

	void HoldLaunch(RE::PlayerCharacter* pc, float dt)   // kShoot / kWait with the full-body clip (on the ground, the stagger slot): turned to the aim
	{
		auto& r = g_run;
		if (!r.full)
			return;
		float dh = r.heading - pc->GetAngleZ();
		while (dh > 3.14159265f) dh -= 6.2831853f;
		while (dh < -3.14159265f) dh += 6.2831853f;
		pc->SetHeading(pc->GetAngleZ() + dh * std::min(1.f, dt * 10.f));
	}

#include "grapple_bridge.inc"   // 11-23 c the rope bridge
#include "grapple_test.inc"     // 11-24 the furniture experiment ([GrappleTest] iFurnTest, off by default)
#include "grapple_rappel.inc"

	// 11-24 the pull's loop while pulled up (and caught back under the lip), the slide's down a rappel (quieter while slow); none else
	void GrLoopTick(RE::PlayerCharacter* pc)
	{
		const auto& r = g_run;
		if (r.st == St::kReel || r.st == St::kCatch)
			GrLoopSet(pc, kGrSPull, g_gc.sndPull);
		else if (r.st == St::kRappel && g_rap.phase == 3 && g_rap.v < -5.f)
			GrLoopSet(pc, kGrSPull, g_gc.sndPull);
		else if (r.st == St::kRappel && g_rap.phase == 3 && g_rap.v > 5.f)   // (11-25 late night: on the way down only - not hanging / climbing)
			GrLoopSet(pc, kGrSSlide, g_gc.sndSlide * std::clamp(g_rap.v / std::max(1.f, g_gc.rappelSpeed), 0.35f, 1.f));
		else
			GrLoopSet(pc, -1, 0.f);
	}

	void Fired()   // main thread
	{
		g_flashUntil = g_now + 0.3;
		auto*       pc = RE::PlayerCharacter::GetSingleton();
		if (pc && g_run.st == St::kIdle && FurnTestStart(pc))   // 11-24 [GrappleTest] iFurnTest: the experiment instead of the rope
			return;
		const auto& e = g_edge;
		const bool  fromBridge = g_run.st == St::kStand && g_run.bridge;
		const bool  fromRappel = g_run.st == St::kRappel && g_rap.phase == 3;
		const bool  midAir = fromRappel || (pc && pc->IsInMidair());
		if (g_run.st != St::kIdle && !fromBridge && !fromRappel)
			return;   // one out already (LB + RB again on it: held = pulled, Update)
		if (fromRappel && (e.bridge || e.rappel))
			return;
		if (midAir && (e.bridge || e.rappel || e.walk)) {   // 11-25 late night review: a mark from the ground, now in the air
			SKSE::log::info("grapple: LB + RB in the air - the mark was one from the ground ({}): not taken", e.bridge ? "a bridge" : e.rappel ? "a rappel" : "a walk first");
			return;
		}
		if (fromBridge && (e.bridge || e.rappel || (pc && pc->IsInMidair()))) {   // 11-25 night review: no bridge / rappel from a bridge, no shot mid-jump
			SKSE::log::info("grapple: LB + RB on the bridge - {} (not from a bridge)", pc && pc->IsInMidair() ? "in the air" : e.bridge ? "a bridge" : "a rappel");
			return;
		}
		if (!e.ok || !pc) {
			SKSE::log::info("grapple: LB + RB - but the edge was gone by then");
			return;
		}
		// the left hand off its bar, the right keeps it, the glide going on till the pull (StartReel lets go); else let go first, as before
		const bool chuteShot = midAir && !fromRappel && !fromBridge && !e.rappel && !e.bridge && Chute::Gliding();
		if (chuteShot)
			Chute::OneHand(true);   // (g_active on below, in this call: its Tick lets go of it only when g_active is on and it is not one-handed)
		else
			Chute::Stop("the grapple fired");   // 11-26 (agreed with the grapple session): under the parachute - let go first, then the shot in the air
		g_firedAt = g_now;
		g_firedP = MarkPoint(e);
		g_firedKind = MarkKind(e);
		if (e.rappel) {
		}   // 11-24 RappelBegin says
		else if (e.bridge)
			SKSE::log::info("grapple: LB + RB - a bridge to ({:.0f} {:.0f} {:.0f}), {:.0f} off, {:+.0f} up, {} ({}), from the near edge at ({:.0f} {:.0f} {:.0f})", e.rb.x, e.rb.y,
				e.rb.z, e.ra.GetDistance(e.rb), e.rb.z - e.ra.z, LayerName(e.layer), static_cast<int>(e.layer), e.ra.x, e.ra.y, e.ra.z);
		else
			SKSE::log::info("grapple: LB + RB - the edge at ({:.0f} {:.0f} {:.0f}), {:.0f} up, {:.0f} out, {} ({}), {} ledge(s) on the way up, the lip {:.0f} over the wall, "
				"the farthest thing out {:.0f}; {} top(s) under it passed", e.lip.x, e.lip.y, e.lip.z, e.rise, e.flat, LayerName(e.layer), static_cast<int>(e.layer), e.kicks,
				e.overhang, e.ledgeOut, e.tops);
		auto& r = g_run;
		const bool brSneakWas = g_br.sneakWas;   // (11-25 night review: the sneak as before the bridge - not its forced one)
		if (fromRappel) {   // 11-25 late night: the rappel's own state off (the followers, the stick); its rope goes with the new one (RapDestroy)
			RappelOnEnd(pc);
			StickOff();
			SetClip(pc, kCNone);
			SKSE::log::info("grapple: LB + RB on the rappel - up a new rope from here");
		}
		if (fromBridge) {   // 11-25 night: the bridge's own state off (the stick, X, the followers); the bridge itself kept under the feet until pulled off it
			BridgeOnEnd(pc);
			SetClip(pc, kCNone);
			g_wbKeep = true;
			SKSE::log::info("grapple: LB + RB on the bridge - up a new rope (the bridge kept under the feet until pulled off it)");
		} else
			WorldDestroy();
		RapDestroy();     // ... and a rappel's rope
		DropRope();
		r = {};
		r.e = e;
		r.air = midAir;   // 11-25 late night
		r.chute = chuteShot;   // 12-05
		g_guardDropped = 0;
		g_refall = {};   // 11-24 night
		r.sneakWas = fromBridge ? brSneakWas : static_cast<bool>(pc->AsActorState()->actorState1.sneaking);   // 11-24 (11-25 night: from a bridge, as before it)
		g_sneakOwed = false;
		QuietOn(pc);
		HeadTrackOff(pc);   // 11-24 the head the clips' / ours, not PC Head Tracking's
		r.bite = e.bridge ? (e.rbStake.SqrLength() > 1.f ? e.rbStake : e.rb) : e.lip + e.out * 3.f + kUp * 2.f;   // 11-25 a bridge's hook to its stake past the far lip
		r.started = g_now;
		r.bridge = e.bridge;
		g_active = true;
		g_dropReq = false;
		g_walkCancel = false;
		g_xReq = false;
		HideIcon();
		if (e.bridge)
			BridgeBegin(pc, e);
		if (e.rappel) {   // 11-24 grapple_rappel.inc
			RappelBegin(pc);
			return;
		}
		// 11-23 c: where the shot goes from was found with the edge (the way up checked from there / the bridge's spot at its near edge) -
		// walked to first when it is not here
		const float away = FlatDist(e.from, pc->GetPosition());
		if (e.walk && away > (e.bridge ? 20.f : 30.f)) {
			r.st = St::kWalk;
			r.walkTo = e.from;
			r.t0 = g_now;
			r.walkBest = away;
			r.walkCheckAt = g_now + 0.3;   // the first stuck check at 0.65 s: turning round and setting off first
			SKSE::log::info("grapple: {} - walking {:.0f} to ({:.0f} {:.0f} {:.0f}) first", e.bridge ? "a bridge: to its near edge" : e.overhead ? "over the head" : "the way up",
				away, e.from.x, e.from.y, e.from.z);
			return;
		}
		StartShoot(pc);
	}

	// 12-05 a shot from under the parachute, the parachute gone before the pull (landed, the water: Chute::Gliding false; a kill ends it all):
	// on the ground - on as a shot from there; still in the air - called off
	void ChuteShotCheck(RE::PlayerCharacter* pc)
	{
		auto& r = g_run;
		if (!r.chute || Chute::Gliding())
			return;
		r.chute = false;
		Chute::OneHand(false);   // (the parachute over: its state cleared already - ignored there)
		if (pc->IsInMidair()) {
			End(pc, "the parachute gone before the pull, in the air");
			return;
		}
		r.air = false;
		r.launchFrom = pc->GetPosition();
		SKSE::log::info("grapple: the parachute gone before the pull (landed) - pulled from the ground");
	}

	void Update(RE::PlayerCharacter* pc, float dt)
	{
		auto& r = g_run;
		if (const char* why = Interrupted(pc)) {
			End(pc, why);
			g_sneakOwed = false;   // 11-24 QA: the sneak given back only after an end of its own
			return;
		}
		AscentColTick(pc);   // 11-24
		RefallTick(pc);     // 11-24 night
		if (g_now < g_holdXYUntil)
			ZeroVel(pc, true);   // 11-30 B2: just handed over on the top - no sideways off it
		if (g_dropReq.exchange(false)) {
			if (r.st == St::kStand)
				BridgeStepOff(pc);   // 11-23 c: off the bridge sideways
			else
				End(pc, "Y - let go");
			return;
		}
		g_helloUntil = g_now + kHelloTail;
		const auto hand = HandPos(pc);
		switch (r.st) {
		case St::kWalk:
			{
				if (g_walkCancel.exchange(false)) {
					End(pc, "the stick pushed - the walk called off");
					return;
				}
				if (pc->IsInMidair() && g_now - r.t0 > 0.5) {   // 11-24 night: not at once - an old bridge's treads taken from under the feet as this rope was fired (down onto the ground first)
					End(pc, "off the ground walking out");
					return;
				}
				const auto feet = pc->GetPosition();
				const auto d = Flat(r.walkTo - feet);
				const float dist = FlatDist(r.walkTo, feet);
				bool stop = dist < 30.f || g_now - r.t0 > g_gc.walkTime;
				if (g_now - r.walkCheckAt >= 0.35) {   // stuck (a wall, a rail, a crowd): no nearer than 10 in the last 0.35 s
					stop = stop || dist > r.walkBest - 10.f;
					r.walkBest = std::min(r.walkBest, dist);
					r.walkCheckAt = g_now;
				}
				if (!stop) {
					auto* cam = RE::PlayerCamera::GetSingleton();
					auto* root = cam ? cam->cameraRoot.get() : nullptr;
					auto  cf = root ? Flat(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }) : RE::NiPoint3{};
					if (cf.SqrLength() < 0.5f)
						cf = { std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
					const RE::NiPoint3 cr{ cf.y, -cf.x, 0.f };   // the camera's right (flat)
					const float mag = std::clamp(dist / 80.f, 0.45f, 1.f);   // slowing over the last steps
					WalkSet(d.Dot(cr) * mag, d.Dot(cf) * mag);
					return;
				}
				WalkStop();
				SKSE::log::info("grapple: walked out ({:.2f} s, {:.0f} short of the spot) - turning to the edge", g_now - r.t0, dist);
				if ((r.bridge && dist > 70.f) || (r.rappel && dist > 60.f)) {   // 11-23 c: a bridge goes from its spot at the edge (eased onto it in the launch: a short way only); 11-24 a rappel too
					GrappleNote(HbTr("gr_no_edge", "Rope launcher: the edge was not reached"));
					End(pc, r.rappel ? "the rappel's spot not reached" : "the bridge's spot not reached");
					return;
				}
				r.st = St::kTurn;
				r.t0 = g_now;
				if (r.bridge) {
					const auto u = Flat(r.e.rb - r.e.ra);
					r.heading = std::atan2(u.x, u.y);
				} else if (!r.rappel)   // 11-24 a rappel: the back to the drop (RappelBegin)
					r.heading = std::atan2(r.bite.x - feet.x, r.bite.y - feet.y);
				return;
			}
		case St::kTurn:
			{
				float dh = r.heading - pc->GetAngleZ();
				while (dh > 3.14159265f) dh -= 6.2831853f;
				while (dh < -3.14159265f) dh += 6.2831853f;
				if (std::abs(dh) > 0.06f && g_now - r.t0 < 0.4) {
					pc->SetHeading(pc->GetAngleZ() + dh * std::min(1.f, dt * 12.f));
					return;
				}
				if (r.hopOn) {
					StartHopOn(pc);
					return;
				}
				if (r.afterJump) {   // 11-24 at the edge, the rope pinned: the jump off it
					StartJumpOff(pc);
					return;
				}
				if (r.rappel) {   // 11-24 at the edge, the back to the drop: the pin
					RapPin(pc);
					return;
				}
				// the line from where the walk ended (it may have stopped short)
				Hit        t;
				const auto from = pc->GetPosition() + kUp * 110.f;
				if (!r.bridge && Ray(pc, from, r.bite + kUp * 2.f, t) && t.p.GetDistance(r.bite) > 80.f) {
					// now). Farther: the bite moved along the edge (30 / 60 either way, still a lip there); none open - shot anyway when what is in
					// the way is near the top (within 150 of the bite: the rope over the lip's corner), else called off
					const float        d0 = t.p.GetDistance(r.bite);
					const RE::NiPoint3 along{ r.e.out.y, -r.e.out.x, 0.f };
					bool               moved = false;
					for (const float o : { 30.f, -30.f, 60.f, -60.f }) {
						const auto lip = r.e.lip + along * o;
						const auto bite = lip + r.e.out * 3.f + kUp * 2.f;
						if (!LipHere(pc, r.e, lip) || (Ray(pc, from, bite + kUp * 2.f, t) && t.p.GetDistance(bite) > 80.f))
							continue;
						r.e.lip = lip;
						r.bite = bite;
						moved = true;
						SKSE::log::info("grapple: the rope's line blocked from here ({:.0f} from the bite) - the bite moved {:+.0f} along the edge", d0, o);
						break;
					}
					if (!moved && d0 > 150.f) {
						SKSE::log::info("grapple: the rope's line still blocked from here ({} at {:.0f} from the bite)", LayerName(t.layer), d0);
						GrappleNote(HbTr("gr_no_spot", "Rope launcher: no spot to hook from was reached"));
						End(pc, "the line blocked after the walk");
						return;
					}
					if (!moved)
						SKSE::log::info("grapple: the rope's line blocked {:.0f} from the bite (by the lip's corner) - shot anyway", d0);
				}
				StartShoot(pc);
				return;
			}
		case St::kShoot:
			{
				ChuteShotCheck(pc);   // 12-05
				if (r.st == St::kIdle)
					return;
				if (r.air && !r.chute)   // (12-05 from under the parachute: its glide)
					Place(pc, r, r.launchFrom, dt);   // 11-25 late night held in the air
				if (r.airRefall) {   // 11-26 the second half: back into the fall - its node active anew, OAR picks our HangL
					r.airRefall = false;
					pc->NotifyAnimationGraph("JumpFall");
				}
				HoldLaunch(pc, dt);   // 11-23 c
				if (!r.out) {   // 11-23 the arm coming up to the aim: the hook not out yet
					if (g_now - r.shotAt < r.fireAt)
						return;
					r.out = true;
					r.hookFrom = r.hookAt = hand;
					r.flight = std::clamp(static_cast<double>(r.hookFrom.GetDistance(r.bite) / g_gc.hookSpeed), 0.08, 0.8);
					Play(GrSnd(kGrSFire), nullptr, &hand, g_gc.sndFire);   // 11-24 the launch + the rope out
					r.t0 = g_now;
				}
				const float u = static_cast<float>(std::clamp((g_now - r.t0) / r.flight, 0., 1.));
				r.hookAt = r.hookFrom + (r.bite - r.hookFrom) * u;
				DrawRope(pc, hand, r.hookAt, 1.f - u * 0.7f);
				if (u >= 1.f) {
					SKSE::log::info("grapple: the hook bit after {:.2f} s", g_now - r.t0);
					GrBite(pc, r.bite);   // 11-24 the hook in: the vanilla arrow into wood
					r.st = St::kWait;
					r.t0 = g_now;
				}
				return;
			}
		case St::kWait:
			ChuteShotCheck(pc);   // 12-05
			if (r.st == St::kIdle)
				return;
			if (r.air && !r.chute)   // (12-05 from under the parachute: its glide)
				Place(pc, r, r.launchFrom, dt);   // 11-25 late night held in the air
			HoldLaunch(pc, dt);   // 11-23 c
			if (r.bridge) {
				BridgeWait(pc, dt);   // pinned at the near edge at the clip's grip, then off the edge onto it
				return;
			}
			DrawRope(pc, hand, r.bite, std::max(0.f, 0.3f - static_cast<float>(g_now - r.t0)));
			if (r.full ? g_now - r.shotAt >= kGrLaunchUpLen - 0.03 : LaunchPulled())   // 11-24: the clip played out (the stagger over), then off the ground
				StartReel(pc);
			else if (g_now - r.t0 > g_gc.waitTime)
				End(pc, "nobody pulled");
			return;
		case St::kReel:
		case St::kHang:
			{
				if (r.airRefall) {   // 12-05 the pull from under the parachute (StartReel): the second half - back into the fall, OAR picks the pull's clip
					r.airRefall = false;
					pc->NotifyAnimationGraph("JumpFall");
				}
				if (AscentFurnWaiting() && r.st == St::kReel) {   // 11-30 A1: the launch's stagger over first, then into the furniture (else the fall state)
					bool         gs = false;
					const bool   stag = pc->AsActorState()->IsStaggered() || (pc->GetGraphVariableBool("IsStaggering", gs) && gs);
					const double w = g_now - g_af.stagWait;
					if (!stag || w > kFurnStagWait) {
						g_af.stagWait = 0.;
						bool in = false;
						if (stag) {
							SKSE::log::info("grapple: still staggering {:.2f} s after the staggerStop - no furniture, the fall state", w);
							AscentFurnDrop("the stagger not over");
						} else {
							SKSE::log::info("grapple: the stagger over after {:.2f} s - into the way up's furniture", w);
							in = AscentFurnUse(pc);
						}
						if (!in) {   // the fall state as before: the pull from now
							if (!pc->IsInMidair())
								pc->NotifyAnimationGraph("JumpFall");
							if (g_wbKeep) {
								g_wbKeep = false;
								WorldDestroy();
								SKSE::log::info("grapple: pulled up off the bridge - the bridge under it taken away");
							}
							r.t0 = g_now;
							r.pullT0 = g_now;
							if (r.chain)
								r.liftUntil = g_now + kGrLiftLen;
							g_anim.since = g_now;
						}
					}
					DrawRope(pc, hand, r.bite, 0.f);
					return;
				}
				if (g_af.st == 2 && r.st == St::kReel) {   // 11-25 night going into the way up's furniture: the pull waits (0.45 s at most)
					const auto ss = pc->AsActorState()->GetSitSleepState();
					const bool in = ss == RE::SIT_SLEEP_STATE::kIsSitting;
					if (!in && ss == RE::SIT_SLEEP_STATE::kNormal && ((!g_af.retried && g_now - g_af.t > 0.2) || (g_af.retried && !g_af.retried2 && g_now - g_af.t > 0.4))) {   // 11-25 late night (21:59:00: taken, never in): again (11-26: twice)
						if (g_af.retried)
							g_af.retried2 = true;
						g_af.retried = true;
						auto       ref = g_af.ref.get();
						const bool took = ref && ref->ActivateRef(pc, 0, nullptr, 1, false);
						SKSE::log::info("grapple: not in the way up's furniture after 0.2 s (sit state 0) - activated again ({})", took ? "taken" : "NOT taken");
					}
					if (in || g_now - g_af.t > (g_af.retried2 ? 0.65 : g_af.retried ? 0.55 : 0.45)) {
						if (in) {
							SKSE::log::info("grapple: in the way up's furniture after {:.2f} s - pulled up in it", g_now - g_af.t);
							g_af.st = 3;
							g_af.t = g_now;
							LeverRestart(pc);
						} else {
							SKSE::log::info("grapple: not in the way up's furniture after 0.45 s (sit state {}) - the fall state as before", static_cast<int>(ss));
							if (ss != RE::SIT_SLEEP_STATE::kNormal)
								pc->NotifyAnimationGraph("IdleForceDefaultState");
							AscentFurnDrop("not in");
							if (!pc->IsInMidair())
								pc->NotifyAnimationGraph("JumpFall");
						}
						if (g_wbKeep) {   // 11-25 late night fired from a bridge: its treads kept under the feet till now
							g_wbKeep = false;
							WorldDestroy();
							SKSE::log::info("grapple: pulled up off the bridge - the bridge under it taken away");
						}
						r.t0 = g_now;   // the pull (the Lift) from now
						r.pullT0 = g_now;
						if (r.chain)
							r.liftUntil = g_now + kGrLiftLen;
						g_anim.since = g_now;
					}
					DrawRope(pc, hand, r.bite, 0.f);
					return;
				}
				if (pc->GetPosition().GetDistance(r.lastSet) > 80.f) {   // moved by something else (pushed, a spell, another mod) - 11-23 b: hung there (was: let go)
					Rehang(pc, "moved off the way");
					return;
				}
				OnRope(pc, dt);
				return;
			}
		case St::kTop:
			{
				if (r.vault) {
#ifdef HB_GR_WALLKICK_CLIPS
					if (r.kickVault) {   // 11-24 night the KickToVault: its rise scaled onto this lip (0.6 - 1.5), its way in onto this ref's distance off the lip's plane (32 past it)
						r.phaseT += dt;
						const float        tau = r.phaseT;
						const auto         kv = RefAt(kGrRefKickVault, std::min(tau, kGrRefKickVaultLen));   // 11-30 B1: on to its end while not handed over
						const float        kz = std::clamp((r.e.lip.z - r.topFrom.z) / kGrKickVaultTop, 0.6f, 1.5f);
						const float        ky = std::max(((r.topFrom - r.e.lip).Dot(r.e.out) + kGrKickVaultIn - kGrWallKickWall) / kGrKickVaultIn, 0.6f);
						const RE::NiPoint3 fwd = r.e.out * -1.f;
						const RE::NiPoint3 right{ fwd.y, -fwd.x, 0.f };
						const auto         pos = r.topFrom + right * kv.x + fwd * (kv.y * ky) + kUp * (kv.z * kz);
						if (!r.kickSnd && tau >= kGrWallKickPlantFrom) {   // 11-25 the feet on the wall
							r.kickSnd = true;
							const auto at = pos - r.e.out * kGrWallKickWall + kUp * kGrWallKickFeetZ;
							Play(GrFoot(r.foot), nullptr, &at);
						}
						TopHandOver(pc, r, pos, tau, kGrKickVaultOnTop, kGrRefKickVaultLen, dt);   // 11-30 B1 / B2
						TopRope(pc, hand, tau < kGrKickVaultLetGo);   // the left hand off the rope at 0.48 s
						if (r.landed && tau >= kGrRefKickVaultLen)
							EnterCheck(pc);
						return;
					}
#endif
					// 11-23 the vault clip's way (made for the top 110 over the feet and the wall 40 ahead): its rise scaled onto this lip, its way in
					// onto this hang point's distance from the wall; on the top from kVaultLanded (the player's own from there), done at its end
					r.phaseT += dt;
					const float tau = r.phaseT;
					const auto  ref = RefAt(kGrRefVault, std::min(tau, kGrRefVaultLen));   // 11-30 B1: on to its end while not handed over
					const float kz = std::clamp((r.e.lip.z - r.topFrom.z) / kVaultTop, 0.6f, 1.5f);
					const float ky = std::max((r.hangClear + kVaultIn - 40.f) / kVaultIn, 0.6f);
					const RE::NiPoint3 fwd = r.e.out * -1.f;
					const RE::NiPoint3 right{ fwd.y, -fwd.x, 0.f };
					const auto pos = r.topFrom + right * ref.x + fwd * (ref.y * ky) + kUp * (ref.z * kz);
					TopHandOver(pc, r, pos, tau, kVaultLanded, kGrRefVaultLen, dt);   // 11-30 B1 / B2
					TopRope(pc, hand, tau < 0.25f);   // the palms onto the top at 0.25 s: the rope let go of (11-23 c: a bridge's stays up)
					if (r.landed && tau >= kGrRefVaultLen)
						EnterCheck(pc);   // 11-23 b: watched a moment (was: done)
					return;
				}
				const float u = static_cast<float>(std::clamp((g_now - r.t0) / g_gc.topTime, 0., 1.));
				const auto  pos = u < 0.55f ? r.topFrom + (r.topMid - r.topFrom) * Smooth(u / 0.55f) :
				                              r.topMid + (r.topTo - r.topMid) * Smooth((u - 0.55f) / 0.45f);
				Place(pc, r, pos, dt);
				TopRope(pc, hand, u < 0.5f);
				if (u >= 1.f) {
					ZeroVel(pc, false);   // 11-30 B2
					g_holdXYUntil = g_now + 0.25;
					ColOn(pc);   // 11-24 on the top
					ResetFall(pc, pos.z);
					EnterCheck(pc);   // 11-23 b
				}
				return;
			}
		case St::kCheck:   // 11-23 b: the player's own on the top; fallen back under the lip near it = caught on the rope, tried over it another way
			{
				const auto p = pc->GetPosition();
				const bool fell = p.z < r.e.lip.z - 35.f && (p - r.e.lip).Dot(r.e.out) > -45.f && FlatDist(p, r.e.lip) < 200.f;
				if (r.bridge) {   // 11-23 c: a bridge's end - the rope stays drawn; fell back = caught on the bridge again
					TopRope(pc, hand, false);
					if (fell && BridgeCatch(pc))
						return;
				} else if (fell && r.topTry < 3 && !r.path.empty()) {
					TopCrouchUndo(pc);   // 12-09
					++r.topTry;
					r.catchTo = r.path.back();
					r.topFrom = p;
					r.st = St::kCatch;
					r.t0 = g_now;
					r.lifted = true;
					r.lastSet = p;
					g_active = true;
					ZeroVel(pc, false);   // 11-30 B2
					StickOn();
					if (!pc->IsInMidair())
						pc->NotifyAnimationGraph("JumpFall");
					SetClip(pc, kCHangL);
					SKSE::log::info("grapple: fell back off the top ({:.0f} under the lip) - caught on the rope, try {} over it", r.e.lip.z - p.z, r.topTry + 1);
					return;
				}
				if (g_now - r.t0 >= kCheckTime)
					End(pc, "stood on the top");
				return;
			}
		case St::kCatch:   // 11-23 b: drawn back under the lip, then over it another way
			{
				const float u = static_cast<float>(std::clamp((g_now - r.t0) / 0.3, 0., 1.));
				ZeroVel(pc, false);   // 11-30 B2: the fall's sideways kept off (it drew the player 4 out every frame)
				Place(pc, r, r.topFrom + (r.catchTo - r.topFrom) * Smooth(u), dt);
				DrawRope(pc, hand, r.bite, 0.f);
				if (u < 1.f)
					return;
				r.mode = kMPath;
				r.s = r.cum.empty() ? 0.f : r.cum.back();
				r.wasPull = false;
				if (r.topTry == 1)
					StartTop(pc);
				else if (r.topTry != 2 || !Sideways(pc))
					Stuck(pc);
				return;
			}
		case St::kEnter:
		case St::kBRope:
		case St::kFlipUp:
		case St::kStand:
		case St::kFlipDown:
		case St::kJumpOff:
		case St::kHopOn:   // 11-25
			BridgeUpdate(pc, dt);   // 11-23 c
			return;
		case St::kRappel:
			RappelUpdate(pc, dt);   // 11-24
			return;
		default:
			return;
		}
	}

	// 11-25 night Y (or the keyboard's jump) standing on a bridge: its press held back; held fBridgeOffHold = off it (g_dropReq: BridgeStepOff);
	// let go sooner = a tap: the game's jump (this release goes out as the press, its release next poll - g_tapY, ThrowDispatch)
	void YOnBridge(RE::ButtonEvent* b)
	{
		if (b->IsDown()) {
			g_yOurs = true;
			g_yFired = false;
			g_yDev = b->GetDevice();
			ThrowNeutralise(b);
			return;
		}
		if (!g_yOurs)
			return;   // pressed before (the game's): left as it is
		if (b->IsPressed()) {
			if (!g_yFired && b->GetRuntimeData().heldDownSecs >= g_gc.bridgeOffHold) {
				g_yFired = true;
				g_dropReq = true;
			}
			ThrowNeutralise(b);
			return;
		}
		g_yOurs = false;
		if (g_yFired || !g_standing.load()) {
			ThrowNeutralise(b);
			return;
		}
		g_tapY.dev = b->GetDevice();
		g_tapY.ev = b->GetUserEvent();
		g_tapY.id = b->GetIDCode();
		b->GetRuntimeData().value = 1.f;
		b->GetRuntimeData().heldDownSecs = 0.f;
		g_tapY.pendUp = true;
	}

	// before ThrowFilter: LB / RB taken here are nobody's further on (their code is 0 then)
	void Filter(RE::InputEvent* const* a_events)
	{
		if (!a_events || !g_gc.on)
			return;
		RE::ButtonEvent* downNow[2] = { nullptr, nullptr };   // 11-23 this poll's LB / RB press (still in the list: taken back for a chord)
		for (auto* ev = *a_events; ev; ev = ev->next) {
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kButton) {
				RevealInput(ev);     // 12-07 the mark shown while LB / the keyboard's reveal key is held
				SneakKeyInput(ev);   // 12-09
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kThumbstick && g_walkOn.load()) {   // 11-23 walking out: the left stick is ours
				auto* ts = static_cast<RE::ThumbstickEvent*>(ev);
				if (ts->GetIDCode() == RE::ThumbstickEvent::InputType::kLeftThumbstick) {
					if (std::hypot(ts->xValue, ts->yValue) > 0.6f)
						g_walkCancel = true;   // the player's own way: theirs again (Update ends it)
					ts->xValue = g_walkX.load();
					ts->yValue = g_walkY.load();
				}
				continue;
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kThumbstick && g_stickOurs.load()) {   // 11-23 b: on the rope - up / down is the winch's
				auto* ts = static_cast<RE::ThumbstickEvent*>(ev);
				if (ts->GetIDCode() == RE::ThumbstickEvent::InputType::kLeftThumbstick) {
					g_stickRealX = ts->xValue;
					g_stickRealY = ts->yValue;
					g_stickY = ts->yValue;
					ts->xValue = 0.f;
					ts->yValue = 0.f;
				}
				continue;
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kThumbstick && g_stickProj.load()) {   // 11-23 c standing on a bridge: the stick only along it
				auto* ts = static_cast<RE::ThumbstickEvent*>(ev);
				if (ts->GetIDCode() == RE::ThumbstickEvent::InputType::kLeftThumbstick) {
					const float px = g_projX.load(), py = g_projY.load();
					const float m = ts->xValue * px + ts->yValue * py;
					ts->xValue = px * m;
					ts->yValue = py * m;
				}
				continue;
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kButton && ev->GetDevice() == RE::INPUT_DEVICE::kKeyboard && g_stickOurs.load()) {
				auto* kb = ev->AsButtonEvent();
				if (const auto* ue = RE::UserEvents::GetSingleton(); ue && (kb->QUserEvent() == ue->forward || kb->QUserEvent() == ue->back)) {
					(kb->QUserEvent() == ue->forward ? g_kbFwd : g_kbBack) = kb->IsPressed();
					if (kb->IsPressed())   // (11-25 late night review: its release the game's - it may have had the press)
						ThrowNeutralise(kb);
					continue;
				}
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kButton && ev->GetDevice() == RE::INPUT_DEVICE::kKeyboard &&
				((g_active.load() && g_standing.load()) || (g_yOurs && g_yDev == RE::INPUT_DEVICE::kKeyboard))) {
				// 11-25 night the keyboard's jump standing on a bridge: as Y (a tap = a jump on it, held = off it)
				auto* kb = ev->AsButtonEvent();
				if (const auto* ue = RE::UserEvents::GetSingleton(); ue && kb->QUserEvent() == ue->jump) {
					YOnBridge(kb);
					continue;
				}
			}
			if (ev->GetEventType() == RE::INPUT_EVENT_TYPE::kButton && (ev->GetDevice() == RE::INPUT_DEVICE::kKeyboard || ev->GetDevice() == RE::INPUT_DEVICE::kMouse)) {
				// 12-06 iFireKey = LB + RB; a hook out: the keyboard's jump = Y (lets go)
				auto*         kb = ev->AsButtonEvent();
				const auto    id = kb->GetIDCode();
				const auto    dev = ev->GetDevice();
				const int     kc = dev == RE::INPUT_DEVICE::kKeyboard ? static_cast<int>(id) : id < 16 ? static_cast<int>(id) + 256 : -1;
				if (g_gc.fireKey > 0 && kc == g_gc.fireKey) {
					if (kb->IsDown()) {
						const bool hooked = g_active.load() && !g_standing.load();
						if (hooked ? (g_rapAir.load() && Armed()) : ((Armed() || g_furnTestIni > 0) && !g_ltRaw)) {
							g_kbFireTaken = true;
							ThrowNeutralise(kb);
							SKSE::log::info("grapple: the fire key ({})", kc);
							Fire();
							continue;
						}
						if (hooked) {   // on the rope: the key is ours, nothing to do with it
							g_kbFireTaken = true;
							ThrowNeutralise(kb);
							continue;
						}
						if (!g_ltRaw)
							g_whyReq = true;   // nothing to hook: the main thread logs why (as LB + RB)
						continue;   // the game's
					}
					if (g_kbFireTaken) {
						if (!kb->IsPressed()) {
							g_kbFireTaken = false;
							g_chord = false;
						}
						ThrowNeutralise(kb);
					}
					continue;
				}
				if (dev == RE::INPUT_DEVICE::kKeyboard && g_active.load() && !g_standing.load() && !(g_yOurs && g_yDev == RE::INPUT_DEVICE::kKeyboard)) {
					if (const auto* ue = RE::UserEvents::GetSingleton(); ue && kb->QUserEvent() == ue->jump) {
						if (kb->IsDown())
							g_dropReq = true;
						ThrowNeutralise(kb);
						continue;
					}
				}
			}
			if (ev->GetEventType() != RE::INPUT_EVENT_TYPE::kButton || ev->GetDevice() != RE::INPUT_DEVICE::kGamepad)
				continue;
			auto*      b = ev->AsButtonEvent();
			const auto code = ThrowPadCode(b->GetIDCode());
			if (code == static_cast<std::uint32_t>(g_gc.padBridge) && g_xOurs.load()) {   // 11-23 c X: on a bridge - up onto it / down under it (nobody else's then)
				if (b->IsDown())
					g_xReq = true;
				ThrowNeutralise(b);
				continue;
			}
			const bool chordKey = code == static_cast<std::uint32_t>(g_gc.padHold) || code == static_cast<std::uint32_t>(g_gc.padFire);   // 3.0.1
			if (code == static_cast<std::uint32_t>(g_gc.padDrop)) {   // Y (jump): with a hook out it lets go, and is nobody else's
				// the throw / wrist layer held (D-pad + Y: an item chosen) - the layer's, not ours; standing on a bridge - a tap is a jump on it
				// (the game's, given on the release), held fBridgeOffHold = off it to the side
				if (g_yOurs && g_yDev == RE::INPUT_DEVICE::kGamepad) {   // 11-25 night review: its press taken on a bridge - its held events and release too (the bridge may be over)
					YOnBridge(b);
					continue;
				}
				if (g_thHeld || g_wrHeld)
					continue;
				if (g_active.load() && g_standing.load()) {
					YOnBridge(b);
					continue;
				}
				if (g_active.load()) {
					if (b->IsDown())
						g_dropReq = true;
					ThrowNeutralise(b);
					continue;
				}
			}
			if (!chordKey)
				continue;
			const bool lb = code == static_cast<std::uint32_t>(g_gc.padHold);
			Key&       k = lb ? g_kLB : g_kRB;
			Key&       o = lb ? g_kRB : g_kLB;
			LayerTap&  tap = lb ? g_tapLB : g_tapRB;
			const bool up = !b->IsPressed();
			if (g_active.load() && !g_standing.load()) {   // a hook out: LB / RB are its; kept from the game until they are up (11-23 c: standing on a bridge - the game's)
				if (b->IsDown()) {
					k.held = true;
					k.taken = true;
					k.pend = false;
				}
				if (up) {
					k.held = false;
					k.given = false;
					k.taken = false;
				}
				if (k.owedUp) {   // the game had LB's press (sprinting when RB came): this event is its release - as a long hold (no dodge)
					k.owedUp = false;
					b->GetRuntimeData().value = 0.f;
					b->GetRuntimeData().heldDownSecs = std::max(b->GetRuntimeData().heldDownSecs, kNoDodgeHold);
				} else
					ThrowNeutralise(b);
				g_reelHeld = g_kLB.held || g_kRB.held;
				if (b->IsDown() && g_rapAir.load() && g_kLB.held && g_kRB.held && Armed() && ChordFree())   // 11-25 late night review: on a rappel's rope - a new rope from there
					Fire();
				continue;
			}
			// So nothing is held back any more: LB and RB go to the game at once. The chord is RB pressed while LB is down (with an edge to hook):
			// RB is taken, and LB's release (the game had its press) goes to the game with LB's next event, as a hold of kNoDodgeHold or more -
			// DodgeFramework's tap (fSprintHoldDuration 0.25) reads it as the end of a sprint, not a dodge. RB first and LB after: RB's own (a
			// shout) - but inside one poll (both pressed together) both presses are taken back and it is the chord
			if (b->IsDown()) {
				k = {};
				k.held = true;
				downNow[lb ? 0 : 1] = b;
				const bool ready = (Armed() || g_furnTestIni > 0) && !g_ltRaw && ChordFree();   // 11-24 the furniture test: no edge needed
				if (!ready && !g_ltRaw && ((!lb && o.held) || (lb && downNow[1])))
					g_whyReq = true;   // 11-24 LB + RB with nothing to hook: the main thread logs why
				if (!ready && g_graceRB.load() && !g_ltRaw && ChordFree() && ((!lb && o.held) || (lb && downNow[1] && !o.taken))) {
					// 11-25 the mark went a moment ago (fChordGrace): RB's press (and its release) kept from the game - no power by mistake
					Key& kr = lb ? o : k;   // RB's
					ThrowNeutralise(lb ? downNow[1] : b);
					kr.given = false;
					kr.taken = true;
					g_lostNoteReq = true;
					if (!lb)
						continue;
				}
				const bool together = ready && lb && downNow[1] && !o.taken;   // RB came first in this same poll: still ours to take back
				if (ready && ((!lb && o.held) || together)) {
					auto& kl = lb ? k : o;   // LB's
					auto& kr = lb ? o : k;   // RB's
					if (downNow[0]) {   // LB's press is in this poll: taken back, nothing owed
						ThrowNeutralise(downNow[0]);
						kl.given = false;
					} else if (kl.given && !kl.taken) {   // LB is the game's (sprinting): its release owed, as a long hold
						kl.owedUp = true;
						kl.given = false;
					}
					if (downNow[1])
						ThrowNeutralise(downNow[1]);
					kr.given = false;
					kl.taken = kr.taken = true;
					Fire();
					continue;
				}
				k.given = true;   // the game's, at once
				g_reelHeld = g_kLB.held || g_kRB.held;
				continue;
			}
			if (up) {
				k.held = false;
				k.given = false;
				g_reelHeld = g_kLB.held || g_kRB.held;
			}
			if (k.taken) {
				if (k.owedUp) {   // the game had its press: this event is its release, as a long hold (no dodge)
					k.owedUp = false;
					b->GetRuntimeData().value = 0.f;
					b->GetRuntimeData().heldDownSecs = std::max(b->GetRuntimeData().heldDownSecs, kNoDodgeHold);
					if (up)
						k.taken = false;
				} else {
					if (up)
						k.taken = false;
					ThrowNeutralise(b);
				}
				if (up && !o.taken && g_chord) {
					g_chord = false;
					SKSE::log::info("grapple: LB + RB let go");
				}
				continue;
			}
			(void)tap;   // 11-23 no tap held back any more (g_tapLB / g_tapRB stay idle)
		}
	}

	// 11-25: where a mark sits (a bridge's: its far end) and how far off the crosshair it is (deg; 180: no camera)
	RE::NiPoint3 MarkAt(const Edge& e) { return e.bridge ? e.rb : e.lip; }
	float AimOff(const RE::NiPoint3& p)
	{
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		if (!root)
			return 180.f;
		auto        to = p - root->world.translate;
		const float l = to.Unitize();
		if (l < 1.f)
			return 180.f;
		return std::acos(std::clamp(to.Dot(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }), -1.f, 1.f)) * 57.29578f;
	}

	// ---- every frame ----------------------------------------------------------------------------------------------------------------
	// 11-30 the rope probe (log only): the launcher's end as drawn in the frame's update vs after the camera (the lag), the left fist of the
	// 1st-person skeleton vs the 3rd person's (IC: whose arms are seen), the 1P arms culled or not. A line every 0.5 s a rope is out (60 a load)
	struct FistProbeState
	{
		double at = -1.;
		int    n = 0, lines = 0;
		float  sum = 0.f, most = 0.f;
	};
	FistProbeState g_fpr;
	void FistProbe(RE::PlayerCharacter* pc, const RE::NiPoint3& a_late)
	{
		auto& p = g_fpr;
		if (p.lines >= 60)
			return;
		const float lag = a_late.GetDistance(g_ropeLast.from);
		++p.n;
		p.sum += lag;
		p.most = std::max(p.most, lag);
		if (p.at < 0. || g_now - p.at > 2.)
			p.at = g_now;
		if (g_now - p.at < 0.5)
			return;
		auto*        cam = RE::PlayerCamera::GetSingleton();
		auto*        r1 = pc->Get3D(true);
		RE::NiPoint3 f1, f3;
		const bool   h1 = Fist(r1, true, true, f1);
		const bool   h3 = Fist(pc->Get3D(false), true, false, f3);
		SKSE::log::info("grapple: rope probe ({}) - the launcher's end {:.1f} on average, {:.1f} at most off where the frame's update drew it ({} frames); the left fist "
						"1P vs 3P {}; the 1P arms {}; {} {:.2f} s in",
			cam && cam->IsInFirstPerson() ? "1st person" : "3rd person", p.sum / static_cast<float>(p.n), p.most, p.n,
			h1 && h3 ? fmt::format("{:.1f} apart", f1.GetDistance(f3)) : std::string("-"), r1 ? (r1->GetAppCulled() ? "culled" : "drawn") : "none",
			ClipName(g_anim.clip), g_now - g_anim.since);
		++p.lines;
		p.at = g_now;
		p.n = 0;
		p.sum = p.most = 0.f;
	}

	// the last frame's hands (the pull ~700 / s: ~6 a frame, 6 - 9 deg in 1st person, the hands 40 - 60 off the eye). Drawn again here, after the
	// camera's update (main.cpp FirstPersonUpdate / ThirdPersonUpdate), from this frame's: the main rope, the rappel's through the fists
	void RopeLate()
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc)
			return;
		std::scoped_lock lk(g_mx);
		g_ropeLateNow = true;
		if (g_ropeLast.at == g_now && g_gfx.root) {
			const auto from = HandPos(pc);
			FistProbe(pc, from);
			DrawRope(pc, from, g_ropeLast.to, g_ropeLast.wave);
		}
		RapLate(pc);
		g_ropeLateNow = false;
	}

	void Tick(RE::PlayerCharacter* pc, float delta)
	{
		if (g_endRefallAt > 0. && g_now > g_endRefallAt) {   // 12-05 End's second half
			g_endRefallAt = -1.;
			if (g_run.st == St::kIdle && pc->IsInMidair() && !Interrupted(pc))   // 12-06 review: not into a kill / dead / knocked down
				pc->NotifyAnimationGraph("JumpFall");
		}
		ClipFix::Tick(pc);   // 11-24 the clip probes due
		FurnTestTick(pc, std::clamp(delta, 0.f, 0.1f));   // 11-24 the furniture experiment
		AscentFurnTick(pc);   // 11-25 night the way up's furniture: out of it on the way / its exit / taken away
		GrLoopTick(pc);   // 11-24 the pull's / the slide's loop on or off
		if (g_quietRe) {   // 11-24 given back for a save
			g_quietRe = false;
			if (g_run.st != St::kIdle)
				QuietOn(pc);
		}
		if (g_npcRe) {   // 11-24 the head tracking given back for a save
			g_npcRe = false;
			if (g_run.st != St::kIdle)
				HeadTrackOff(pc);
		}
		HeadLookTick(std::clamp(delta, 0.f, 0.1f));   // 11-24 the head onto the hook
		if (g_sneakKeyHit.exchange(false)) {   // 12-09 the player's own sneak key: the crouch given back no more
			g_sneakKeyAt = g_now;
			if (g_sneakOwed) {
				g_sneakOwed = false;
				SKSE::log::info("grapple: the sneak key pressed - the player's own sneak / stand from here (the flag {})",
					pc && pc->AsActorState()->actorState1.sneaking ? "on" : "off");
			}
		}
		SneakBack(pc);   // 11-24
		VaultRiseTick(pc);   // 12-07
		SettleTick(pc);      // 12-08
		if (g_rankHold.at > 0. && g_now >= g_rankHold.at) {   // 12-07 LandOutOfFall's rank off (or the clip set meanwhile on)
			const int held = g_rankHold.held, next = g_rankHold.next;
			g_rankHold = {};
			if (g_anim.clip == held)
				SetClip(pc, next);
		}
		if (g_whyReq.exchange(false)) {
			if (!GrappleEarned()) {
				static int quietN = 0;
				if (g_gc.on && WearsBracer(pc) && quietN < 5) {
					++quietN;
					SKSE::log::info("grapple: LB + RB - the rope launcher not unlocked yet (9 recruits): nothing shown");
				}
			} else {
				std::string s;
				for (const auto& j : g_rejects)
					s += fmt::format(" [({:.0f} {:.0f} {:.0f}) {}]", j.p.x, j.p.y, j.p.z, j.why);
				SKSE::log::info("grapple: LB + RB with nothing to hook - the crosshair: {}; round it:{}", g_lastBad.why && *g_lastBad.why ? g_lastBad.why : "-",
					s.empty() ? " nothing hit" : s);
			}
		}
		if (!g_anim.clean && g_run.st == St::kIdle) {   // 11-23 a save made while on the rope: its rank came back with the game
			if (auto* f = AnimFaction(); f && pc->GetFactionRank(f, true) >= 1) {
				pc->AddToFaction(f, -1);
				SKSE::log::info("grapple: a clip's rank left on the player from the save - taken off");
			}
			WorldSweep(pc);   // 11-24 a bridge in the save (its two hooks, its treads): drawn again / taken away
			g_anim.clean = true;
		}
		if (g_lostNoteReq.exchange(false)) {   // 11-25 LB + RB just after the mark went: RB was kept from the game
			GrappleNote(HbTr("gr_point_gone", "Rope launcher: the hook point just went"));
			SKSE::log::info("grapple: LB + RB {:.2f} s after the mark went - RB kept from the game (no power)", g_now - g_lostAt);
		}
		if (g_fireReq.exchange(false))
			Fired();
		const bool fromBridge = g_run.st == St::kStand && g_run.bridge && g_standing.load() && !pc->IsInMidair();
		const bool jumping = g_run.st == St::kStand && g_run.bridge && pc->IsInMidair();
		const bool fromRappel = g_run.st == St::kRappel && g_rap.phase == 3;
		if (jumping) {   // 11-25 night review: a jump on the bridge - its update, no aiming meanwhile
			g_armed = false;
			g_edge.ok = false;
			HideIcon();
			hbui::g_grapplePrompt = false;
			MarkHud(nullptr);
			Update(pc, std::clamp(delta, 0.f, 0.1f));
			AnimTick(pc);
			LaunchTick();
			return;
		}
		if (g_run.st != St::kIdle && !fromBridge && !fromRappel) {   // a hook out: no aiming meanwhile
			g_armed = false;
			g_edge.ok = false;
			HideIcon();
			hbui::g_grapplePrompt = false;
			MarkHud(nullptr);   // 11-25 (the shot's shrink)
			Update(pc, std::clamp(delta, 0.f, 0.1f));
			AnimTick(pc);
			LaunchTick();
			return;
		}
		if (fromBridge || fromRappel) {
			Update(pc, std::clamp(delta, 0.f, 0.1f));
			AnimTick(pc);
			LaunchTick();
			if (fromBridge ? g_run.st != St::kStand : !(g_run.st == St::kRappel && g_rap.phase == 3)) {   // off the bridge / the rappel's rope this frame
				g_armed = false;
				g_edge.ok = false;
				HideIcon();
				hbui::g_grapplePrompt = false;
				MarkHud(nullptr);
				return;
			}
		} else {
			LaunchTick();   // 11-23 the launch's arm fading out after the end
			BridgeIdleTick(pc);   // 11-23 c a bridge's rope left up a while
			RappelIdleTick(pc);   // 11-24 a rappel's rope left hanging
		}
		if (!CanAim(pc)) {
			if (g_edge.ok)
				SKSE::log::info("grapple: no aim now (menu, mount, a kill, no bracer ...)");
			g_edge.ok = false;
			g_armed = false;
			g_graceRB = false;   // 11-25 (a menu, a mount, a kill: RB the game's)
			g_logged = false;
			HideIcon();
			hbui::g_grapplePrompt = false;
			MarkHud(nullptr);   // 11-25
			return;
		}
		if (g_now - g_lookAt >= 0.1) {
			g_lookAt = g_now;
			Edge e;
			const bool had = g_edge.ok;
			g_bridgeLook = g_run.st == St::kStand && g_run.bridge;   // 11-25 night (review: at look time - BridgeIdleTick may have put the player on it this frame)
			g_airLook = !g_bridgeLook && (pc->IsInMidair() || (g_run.st == St::kRappel && g_rap.phase == 3));   // 11-25 late night: falling / on a rappel's rope
			if (g_bridgeLook && g_edge.ok && (g_edge.bridge || g_edge.rappel)) {   // a bridge / rappel mark from before it: gone
				g_edge.ok = false;
				g_armed = false;
			}
			if (g_airLook && g_edge.ok && (g_edge.bridge || g_edge.rappel || g_edge.walk)) {   // 11-25 late night review: in the air, a mark from the ground: gone
				g_edge.ok = false;
				g_armed = false;
			}
			bool found = LookFor(pc, e);
			if (!found && g_gc.overhead) {   // 11-23 none under the crosshair: over the head (every 0.3 s; kept in between)
				if (g_now - g_overAt >= 0.3) {
					g_overAt = g_now;
					found = LookOverhead(pc, e);
				} else if (had && g_edge.overhead) {
					found = true;
					e = g_edge;
				}
			}
			if (!found && g_gc.rappel && !g_bridgeLook && !g_airLook)   // 11-24 at an edge: a rappel (grapple_rappel.inc) - the last choice
				found = RappelLook(pc, e);
			g_bridgeLook = false;
			g_airLook = false;
			if (found) {
				// the mark's place only when it is clearly nearer the crosshair (fMarkSwitch) or the current one was not found again for 0.4 s; one
				// under the crosshair over an over-the-head one at once
				const bool same = had && e.shifted == g_edge.shifted && e.lip.GetDistance(g_edge.lip) < 30.f;
				// over-the-head mark's place while that one is still found (0.4 s), whatever the aim; it gives way to one found on two looks in a row
				// (0.25 s) - was at once: one under the crosshair found on every other look (the rings take turns) and the rappel at the feet took
				// turns on the mark
				bool rapHold = false;
				if (had && !same && e.rappel != g_edge.rappel) {
					if (e.rappel)
						rapHold = g_now - g_edge.at < 0.4;
					else {
						static RE::NiPoint3 pend{ 1e9f, 0.f, 0.f };
						static double       pendAt = -10.;
						static int          pendGen = -1;
						if (pendGen != g_lookGen) {   // 12-06 review: cleared after a load
							pendGen = g_lookGen;
							pend = { 1e9f, 0.f, 0.f };
							pendAt = -10.;
						}
						const auto m = MarkAt(e);
						// 12-06 review: held only while the rappel was found within 0.4 s (as the other way round - was: no limit, a crosshair one
						// found 30+ off the last on each look kept the old rappel's mark), the confirming window 0.35 s (was 0.25: 30 - 40 fps)
						rapHold = g_now - g_edge.at < 0.4 && !(g_now - pendAt < 0.35 && m.GetDistance(pend) < 30.f);
						pend = m;
						pendAt = g_now;
					}
				}
				const bool hold = rapHold || (had && !same && g_now - g_edge.at < 0.4 && !(g_edge.overhead && !e.overhead) && !(g_edge.rappel && !e.rappel) &&   // 11-25 night: a rappel's gives way (12-05: on a second look)
								  (e.overhead || AimOff(MarkAt(e)) > AimOff(MarkAt(g_edge)) - g_gc.markSwitch));
				// the same edge again (a hair off): the mark stays put
				if (hold) {
					// the current one stays (not refreshed: not found again for 0.4 s, it goes)
				} else if (same) {   // 11-24 QA: not over a moved hook point (it put the blocked one back)
					const auto keep = g_edge.lip;
					g_edge = e;
					g_edge.lip = keep;
				} else {
					static int swLog = 0;   // 12-05 the next test: a rappel's mark changing hands (40 lines a game at most)
					static int swGen = -1;  // 12-06 review: a game's (was the process's)
					if (swGen != g_lookGen) {
						swGen = g_lookGen;
						swLog = 0;
					}
					if (had && (e.rappel || g_edge.rappel) && swLog < 40) {
						++swLog;
						const auto a0 = MarkAt(g_edge), a1 = MarkAt(e);
						const auto kind = [](const Edge& x) { return x.rappel ? "a rappel" : x.bridge ? "a bridge" : x.overhead ? "over the head" : "an edge"; };
						SKSE::log::info("grapple: the mark - {} at ({:.0f} {:.0f} {:.0f}) -> {} at ({:.0f} {:.0f} {:.0f}), {:.0f} apart, the old one found {:.2f} s ago",
							kind(g_edge), a0.x, a0.y, a0.z, kind(e), a1.x, a1.y, a1.z, a0.GetDistance(a1), g_now - g_edge.at);
					}
					g_edge = e;
					g_logged = false;
				}
				if (!g_logged && g_now - g_logAt >= 1.) {   // looking round a town finds a new edge every moment: one line a second at most
					g_logged = true;
					g_logAt = g_now;
					SKSE::log::info("grapple: an edge at ({:.0f} {:.0f} {:.0f}) - {:.0f} up, {:.0f} out, {}, {} ledge(s) below, lip over {:.0f}, farthest out {:.0f}{}",
						g_edge.lip.x, g_edge.lip.y, g_edge.lip.z, g_edge.rise, g_edge.flat, LayerName(g_edge.layer), g_edge.kicks, g_edge.overhang, g_edge.ledgeOut,
						g_edge.bridge ? " - a bridge over to it from the edge here" : g_edge.overhead ? " - over the head (the prompt)" :
						g_edge.rappel ? " - a rappel down from the edge here" : "");
				}
			} else if (had && g_now - g_edge.at < g_gc.markHold) {
			} else if (had && !g_edge.overhead && g_now - g_edge.at < 0.35 && [&] {   // 11-24 kept a moment: the rings take turns (it may be on the other one)
				           auto* cam = RE::PlayerCamera::GetSingleton();
				           auto* root = cam ? cam->cameraRoot.get() : nullptr;
				           if (!root)
					           return false;
				           auto to = g_edge.lip - root->world.translate;
				           const float l = to.Unitize();
				           return l > 1.f && to.Dot(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }) > std::cos(g_gc.cone * 0.6f * 3.14159265f / 180.f);
			           }()) {
				// still near the crosshair: as it was
			} else {
				if (had)
					g_lostAt = g_now;   // 11-25 (fChordGrace from here)
				if (had && g_now - g_logAt >= 1.) {
					g_logAt = g_now;
					SKSE::log::info("grapple: no edge now ({})", g_lastBad.why && *g_lastBad.why ? g_lastBad.why : "-");
				}
				g_edge.ok = false;
				g_logged = false;
			}
		}
		g_armed = g_edge.ok;
		g_graceRB = !g_edge.ok && g_now - g_lostAt < g_gc.chordGrace;   // 11-25
		// prompt without SKSE Menu Framework's lines / bHudMark off
		const bool hud = HudMarkOn() && g_gc.icon;
		const bool shown = g_gc.markShow != 2 || RevealHeld();   // 12-07 iMarkShow 2: the 3D dot and the old prompt only while held too
		if (g_edge.ok && g_gc.icon && !g_edge.overhead && !hud && shown)   // 11-23 over the head: no mark on it (not where the player looks) - the prompt instead
			ShowIcon(pc, g_edge);
		else
			HideIcon();
		MarkHud(g_edge.ok && hud ? &g_edge : nullptr);
		hbui::g_grapplePrompt = g_edge.ok && g_edge.overhead && !hud && shown;
	}

	void Reset()   // a game loading / a new one: the hook (its 3D goes with the player's), the keys
	{
		HideIcon();
		DropRope();
		if (auto* pc = RE::PlayerCharacter::GetSingleton())   // 11-24 before the load (kPreLoadGame), as the kills' collision
			ColOn(pc);
		// 11-24 QA: the noise modifier only forgotten, not given back - a new game after quitting to the menu mid-hook gets no kPreLoadGame, and
		// QuietOff then put +1 MovementNoiseMult on the new character for good; a load brings the save's own values. The same for IsNPC
		g_colOff = false;
		g_quietMod = 0.f;
		g_quietRe = false;
		g_sneakOwed = false;
		g_vaultRise = {};   // 12-08
		g_settle = {};
		g_sneakKeyHit = false;   // 12-09
		g_sneakKeyAt = -10.;
		g_topCrouchAt = -10.;
		g_topCrouchOurs = false;
		g_npcWas = false;
		g_npcRe = false;
		g_headW = 0.f;
		g_ft = {};   // 11-24 QA: the furniture experiment (its marker goes with the old game)
		g_af = {};   // 11-25 night the way up's furniture (one in the save: WorldSweep takes it away)
		g_wbKeep = false;
		g_bridgeLook = false;
		g_airLook = false;   // 11-25 late night
		g_rapAir = false;
		g_endRefallAt = -1.;   // 12-06 review
		++g_lookGen;           // 12-06 review: RappelLook's ways, the mark's pend / swLog
		g_kbFwd = g_kbBack = false;
		if (g_afSinkOn) {
			g_afSinkOn = false;
			if (auto* p2 = RE::PlayerCharacter::GetSingleton())
				p2->RemoveAnimationGraphEventSink(&g_afSink);
		}
		RapDestroy();
		g_rap = {};
		GrLoopStop(true);   // 11-24 the pull's / the slide's loop
		g_run = {};
		g_active = false;
		g_reelHeld = false;
		g_dropReq = false;
		g_edge = {};
		g_armed = false;
		g_fireReq = false;
		g_kLB = {};
		g_kRB = {};
		g_tapLB.pendUp = g_tapRB.pendUp = g_tapY.pendUp = false;
		g_yOurs = g_yFired = false;   // 11-25 night
		g_afDropAt = -10.;
		g_bridgeAim = false;
		g_chord = false;
		g_flashUntil = -1.;
		g_anim.clip = g_anim.rank = kCNone;   // 11-23 the player's rank in the save is looked at on the first frame (Tick)
		WalkStop();   // 11-23
		g_walkCancel = false;
		g_over = {};
		hbui::g_grapplePrompt = false;
		g_firedAt = -10.;
		g_markWas = { 1e9f, 0.f, 0.f };
		g_revPad = g_revKb = false;   // 12-07
		g_revealA = 0.f;
		g_revealT = -1.;
		g_revealWas = false;
		{
			std::scoped_lock lk(hbui::g_grMx);
			hbui::g_gr = {};
		}
		g_anim.clean = false;
		g_lr = {};
		g_stickOurs = false;   // 11-23 b
		g_stickBack = false;
		g_stickY = 0.f;
		g_tiltAng = 0.f;
		BridgeReset();   // 11-23 c
		std::scoped_lock lk(g_mx);
		g_lp = {};
		g_tp = {};
		g_hl = {};   // 11-24
	}
}
