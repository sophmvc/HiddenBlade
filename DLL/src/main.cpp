// Hidden Blade
// Copyright (C) 2026 stonicat
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any
// later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program (LICENSE.txt). If not,
// see <https://www.gnu.org/licenses/>.
//
// Additional permission under GNU GPL version 3 section 7: the Modding Exception and the GPL-3.0 Linking Exception of
// CommonLibSSE-NG (see licenses/CommonLibSSE-NG_EXCEPTIONS.md) also apply to this program.

// HiddenBlade
// The hidden-blade bracers of HiddenBlade.esp (slot 59; bracer_l.nif / bracer_r.nif, each with the shapes
// HiddenBlade_Bracer_<S>, HiddenBlade_BladeIn_<S> and HiddenBlade_BladeOut_<S>, S = L|R).
//
// With weapons drawn the hands stay plain fists. A blade comes out only while its hand is empty and that hand's
// attack/block button is held (left = "Left Attack/Block" = LT, right = "Right Attack/Block" = RT), plus fLinger s
// after release so a tapped punch still lands with the blade out. The hand opens first (fingers eased toward the
// skeleton's straight bind pose over fOpenTime; the wrist bends back fWristBend degrees on a damped spring -
// fWristStiffness / fWristDamping - so it flicks back with a slight overshoot instead of snapping),
// the blade springs out once the hand is fBladeAt open; on release the
// blade goes in at once and the hand closes. Each change plays HB_BladeOut / HB_BladeIn at the hand.
// The nif shows both blade shapes; the plugin culls one of them every frame on the player (3rd and 1st person
// skeleton) and culls BladeOut on every NPC wearing the bracer.
//
// Unarmed hits by the player while a blade is out deal fBladeDamage + OneHanded * fSkillMult extra (sneak hit:
// x fSneakMult, or a kill with bSneakOneHitKill) and play HB_Stab.
// When another slot-59 item pushes the bracer off and later comes off itself, the bracer is put back on.
// Side pose: with weapons sheathed and the left blade out, the left arm is taken off the idle/walk animation and
// held at the side (upper arm down, a little out and forward; forearm down-forward), so the blade points down
// beside the leg whatever the idle does with that arm (e.g. a hand-on-hip idle would put the blade in the hip).
// First person: the 1st-person biped never loads a slot-59 armor, so the worn bracer's model is loaded, cloned,
// its skin rebound by bone name to the 1st-person skeleton and hung on that root (HiddenBlade_1P).
// LT with an empty left hand and the left blade worn does nothing but the blade (no block, no weapon draw):
// wrist back, blade out while held - in or out of combat (bLTBladeOnly); RT the same for the right blade while the
// weapons are sheathed (bRTBladeOnly; drawing stays on the Ready Weapon key).
// Combat (bLTBlock): weapons drawn, LT is also the guard. A press opens a parry window (fParryWindow, at most one per
// fParryCooldown): a melee hit from in front (fParryAngle) landing in it is cancelled whole, the attacker recoils.
// A press while an attacker in front is already winding up / swinging also catches that swing whenever it lands
// (within fParryLead s - the wind-up is longer than the window)
// (staggers if its graph has no recoil) and HB_Deflect plays. Held, LT blocks: with a weapon in the right hand the
// game's own block; with fists / a spell the bracer takes it - fBlockReduce of the damage off, for fBlockStaminaBase +
// that much x fBlockStaminaMult stamina (not enough stamina: no block). Hooks: the melee collision's call of the hit
// (37650+0x38B; cancels it) and that hit's call of the hit-data apply (37673+0x3C0). With Precision installed its own
// collisions make the hits and never reach those: its API's pre-hit callback (ignore the hit = parried; damage x
// (1 - fBlockReduce), stagger x 0 = the bracer block) and post-hit callback (the block's stamina) do it there.
// Air assassination ([AirKill]): standing on a ledge (not in the air), a humanoid in sight at least fMinHeight below and
// within reach (fRange, and 0.8 x the drop + 120) in front gets the marker; LT / RT (that blade out, that hand empty)
// leaps: the player is carried on an arc (the jump animation playing) onto the spot where the air kill's first frame
// has the body (42 in front of the victim / 152 up; the clip pairs both on the victim's own spot, the player facing it,
// so the victim keeps its place and facing), fall damage reset all the way, hung there while the markers go on (HB_*AirKillFX:
// put on the reference spot and the killmove played in the same frame; at its end the player is put where the clip
// leaves the body standing (13 on from where the victim stood). From behind the victim (kAirBack, build_air_back.py)
// the player faces the way it does and it is pushed forward onto its face; from in front (kAir) it falls back.
// of iLoudness at the player; the nearest iListeners who heard it are put into HB_LureQuest's aliases, whose package
// walks them to an XMarker placed where the player stood (calmed enemies ignore the detection event, not a package) -
// the quest stops after fTime and they go back to their own AI. Humanoids within fRange are "lured" for fTime s: LT/RT
// assassinate them from fReach away (the killmove pulls them in), within fCone, whatever they see or whether they are
// searching for the player - not while they attack.
// Riposte (bRiposte): fRiposteDelay after a parry, for fRiposteWindow, the parried attacker carries the marker; LT (left blade) or RT
// (right blade, or a one-handed weapon in the right hand: the vanilla killmove with that weapon) kills it at once -
// the assassination's killmove (front / back by its facing), no reach / detection / combat checks. Not with a spell or
// a staff in the right hand.
//
// Assassination: a humanoid in front of the player with its back turned (backstab) or facing the player within
// fFrontFacing (front kill: pa_1HMKillMoveShortB, grab + stab), not fighting the player (sneaking,
// or standing with weapons drawn - like Standing Stealth's standing sneak attacks),
// pressing LT/RT with that hand empty and that blade worn: the press is swallowed (AttackBlockHandler hook) and the
// vanilla one-handed backstab killmove pa_1HMKillMoveBackStab (right hand, paired) is played on the target with
// that blade out. HB_Stab plays on the player's stab sound/HitFrame event; the target is killed on PairEnd /
// KillMoveEnd (or after fTimeout) if the animation's own KillActor did not do it.
// The killer and the victim each cast HB_LeftKillSpell / HB_RightKillSpell (hidden 4 s marker) on themselves and the
// backstab starts fLeftKillDelay later; OAR (HiddenBlade\LeftBackstab / RightBackstab, HasMagicEffect) then serves
// the hidden-blade version of paired_1hmkillmovebackstab (left: the whole scene mirrored; the forearm pushes the
// (with its sound) at fRetractAt, when the clip draws it out.
// Marker: while LT/RT would start an assassination right now, a hostile target gets meshes\HiddenBlade\
// target_mark.nif (unlit quads: the crest + a pulsing halo, drawn on top of everything) hung on its 3D in front of
// the chest (NPC Spine2, fForward toward the camera) and turned to face the camera every frame - only in the player's
// line of sight. Friendly actors never get it (calmed enemies do).
// The backstab is time-warped on both actors (their UpdateAnimation delta is scaled): the aim/wind-up runs
// fWindupSpeed x faster, the blade stays in fHoldSpeed x slower. Times are pa_1HMKillMoveBackStab's
// (3.17 s; hand speed sampled from the vanilla hkx: grab 0-0.2, aim 0.2-1.03, thrust 1.03-1.33, hold 1.33-2.0).
//
// Hooks: PlayerCharacter::Update (0xAD; state, culling, sounds, bracer, assassination), PlayerCharacter::
// UpdateAnimation (0x7D; hand pose after the graph wrote the bones; kill time warp), Character::UpdateAnimation
// (0x7D; the victim's time warp), AttackBlockHandler::ProcessButton (4; the
// assassination trigger). Sinks: InputEvent, TESHitEvent, the player's BSAnimationGraphEvent (during a kill).
//
// Throwables (MISC items, used up on the throw; the smoke bomb's cloud calms who is in it and opens them to the blade like a whistle): bracer worn, RB held,
// doing, the model (meshes\HiddenBlade\throw) in the hand from the grab to the release. RB is
// the shout / power key, so the slot decides: a shout in it leaves RB and ABXY entirely alone (tap and multi-word hold as
// in vanilla, no throwing); a lesser power or nothing opens the layer, a tap of RB fires on release. The buttons are
// taken at the call that hands the input events to the sinks (BSInputDeviceManager poll, RelocationID 67315/68617 + 0x7B,
// the same as ArcherPadSkills): Wheeler hooks it at plugin load, this one at data loaded, so this one runs first and
// has to stand aside while a wheel is open (RB = next wheel, B = exit); Wheeler slows time then.
// Config: SKSE\Plugins\HiddenBlade.ini, then any SKSE\Plugins\HiddenBlade_*.ini on top (compatibility patches, e.g.
// HiddenBlade_JellyFishFP.ini: only the keys a patch file has replace the main file's)
#include <random>
#include "SKSE/SKSE.h"
#include "RE/Skyrim.h"

#include <array>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <unordered_set>   // 11-19 smp_guard.inc
#include <nlohmann/json.hpp>   // 3.0.1 menu.inc


// Precision's plugin API (src/PrecisionAPI.h of ersh1/Precision, interface V1 - the slot order is the ABI)
namespace PRECISION_API
{
	enum class InterfaceVersion : uint8_t { V1, V2, V3, V4 };
	enum class APIResult : uint8_t { OK, AlreadyRegistered, NotRegistered };
	struct PreHitModifier
	{
		enum class ModifierType : uint8_t { Damage, Stagger };
		enum class ModifierOperation : uint8_t { Additive, Multiplicative };
		ModifierType      modifierType;
		ModifierOperation modifierOperation;
		float             modifierValue;
	};
	struct PreHitCallbackReturn
	{
		bool                        bIgnoreHit = false;
		std::vector<PreHitModifier> modifiers;
	};
	struct PrecisionHitData
	{
		RE::Actor*         attacker;
		RE::TESObjectREFR* target;
		RE::hkpRigidBody*  hitRigidBody;
		RE::hkpRigidBody*  hittingRigidBody;
		RE::NiPoint3       hitPos;
		RE::NiPoint3       separatingNormal;
		RE::NiPoint3       hitPointVelocity;
		RE::hkpShapeKey    hitBodyShapeKey;
		RE::hkpShapeKey    hittingBodyShapeKey;
	};
	enum class CollisionFilterComparisonResult : uint8_t { Continue, Collide, Ignore };
	enum class RequestedAttackCollisionType : uint8_t { Default, Current, RightWeapon, LeftWeapon };
	using PreHitCallback = std::function<PreHitCallbackReturn(const PrecisionHitData&)>;
	using PostHitCallback = std::function<void(const PrecisionHitData&, const RE::HitData&)>;
	using PrePhysicsStepCallback = std::function<void(RE::bhkWorld*)>;
	using CollisionFilterComparisonCallback = std::function<CollisionFilterComparisonResult(RE::bhkCollisionFilter*, uint32_t, uint32_t)>;
	class IVPrecision1
	{
	public:
		virtual APIResult AddPreHitCallback(SKSE::PluginHandle a_myPluginHandle, PreHitCallback&& a_preHitCallback) noexcept = 0;
		virtual APIResult AddPostHitCallback(SKSE::PluginHandle a_myPluginHandle, PostHitCallback&& a_postHitCallback) noexcept = 0;
		virtual APIResult AddPrePhysicsStepCallback(SKSE::PluginHandle a_myPluginHandle, PrePhysicsStepCallback&& a_prePhysicsStepCallback) noexcept = 0;
		virtual APIResult AddCollisionFilterComparisonCallback(SKSE::PluginHandle a_myPluginHandle, CollisionFilterComparisonCallback&& a_collisionFilterComparisonCallback) noexcept = 0;
		virtual APIResult RemovePreHitCallback(SKSE::PluginHandle a_myPluginHandle) noexcept = 0;
		virtual APIResult RemovePostHitCallback(SKSE::PluginHandle a_myPluginHandle) noexcept = 0;
		virtual APIResult RemovePrePhysicsStepCallback(SKSE::PluginHandle a_myPluginHandle) noexcept = 0;
		virtual APIResult RemoveCollisionFilterComparisonCallback(SKSE::PluginHandle a_myPluginHandle) noexcept = 0;
		virtual float     GetAttackCollisionCapsuleLength(RE::ActorHandle a_actorHandle, RequestedAttackCollisionType a_collisionType = RequestedAttackCollisionType::Default) const noexcept = 0;
	};
	using _RequestPluginAPI = void* (*)(const InterfaceVersion);
	inline void* RequestPluginAPI(const InterfaceVersion a_version)
	{
		auto* dll = REX::W32::GetModuleHandleA("Precision.dll");
		auto  req = dll ? reinterpret_cast<_RequestPluginAPI>(REX::W32::GetProcAddress(dll, "RequestPluginAPI")) : nullptr;
		return req ? req(a_version) : nullptr;
	}
}

namespace
{
	constexpr const char* kPlugin = "HiddenBlade.esp";
	constexpr RE::FormID kKeywordID = 0x800, kSndOutID = 0x810, kSndInID = 0x812, kSndStabID = 0x814;
	constexpr RE::FormID kSndKillBGID = 0x816, kSndKillGroundID = 0x818;   // assassination sting + ground-kill layer
	constexpr RE::FormID kSndDeflectID = 0x81A, kSndBlockHitID = 0x81C, kSndDeflectHeavyID = 0x81E;   // parry / block
	constexpr RE::FormID kSndWhistleID = 0x870;   // lure
	constexpr RE::FormID kSndDrawKnifeID = 0x880, kSndDrawSmokeID = 0x882, kSndThrowID = 0x884;   // throwables
	constexpr RE::FormID kSndKnifeFlyHitID = 0x886, kSndKnifeHitID = 0x888, kSndNeedleHitID = 0x88A;
	// clash + blade on a weapon), the wrist crossbow's shot and its bolt in someone. 0x818 (ground layer) and 0x81E (heavy parry) are gone
	constexpr RE::FormID kSndSwingID = 0x876, kSndBladeHitID = 0x878, kSndBladeClashID = 0x87A, kSndXbowFireID = 0x87C, kSndXbowHitID = 0x87E;
	constexpr RE::FormID kSndXbowReloadID = 0x894;   // 11-30 HB_XbowReload: Dawnguard's reload file, no HasPerk condition (gun.inc)
	constexpr RE::FormID kThrowBowID = 0x8A0;
	constexpr RE::FormID kThrowAmmoID[5] = { 0x8A1, 0x8A2, 0x8A3, 0x908, 0x8A9 };   // knife, sleep needle, frenzy needle, smoke bomb, 11-21 throwing star
	constexpr RE::FormID kThrowProjID[5] = { 0x8A4, 0x8A5, 0x8A6, 0x909, 0x8AA };
	constexpr RE::FormID kThrowMiscID[5] = { 0x900, 0x901, 0x902, 0x903, 0x8AB };   // by item: knife, smoke, sleep, frenzy, throwing star
	constexpr RE::FormID kSndSmokeBurstID = 0x88C, kSndSmokeHissID = 0x88E, kSndCoughMID = 0x890, kSndCoughFID = 0x892, kSmokeExplID = 0x90A, kSmokeCalmID = 0x90D, kSmokeFxID = 0x913;
	constexpr RE::FormID kNeedleSpellID[2] = { 0x8A7, 0x8A8 };        // sleep, frenzy
	constexpr RE::FormID kLureQuestID = 0x872;    // HB_LureQuest: alias 0 = the spot, 1-8 = listeners (HB_LureTravel)
	constexpr RE::FormID kXMarkerID = 0x00003B;   // Skyrim.esm XMarker
	constexpr RE::FormID kUnarmedID = 0x1F4;
	constexpr RE::FormID kSneakKillIdleID = 0x0F465A;   // pa_1HMKillMoveBackStab (Skyrim.esm), no conditions
	constexpr RE::FormID kShortAKillIdleID = 0x0F469A;  // pa_1HMKillMoveShortA (Skyrim.esm): the quick sets' slot (Paired_1HMKillMove_Short_A.hkx)
	constexpr RE::FormID kFrontKillIdleID = 0x0F469B;   // pa_1HMKillMoveShortB (Skyrim.esm): grab + stab, front
	constexpr RE::FormID kActorTypeNPCID = 0x013794;
	constexpr RE::FormID kActorTypeGhostID = 0x0D205E;   // 11-30 Skyrim.esm ActorTypeGhost (bSkipGhosts)
	constexpr RE::FormID kKillSpellID[2] = { 0x851, 0x853 };   // HiddenBlade.esp HB_LeftKillSpell / HB_RightKillSpell
	constexpr RE::FormID kSitSpellID[2] = { 0x855, 0x857 };    // HB_LeftSitKillSpell / HB_RightSitKillSpell
	constexpr RE::FormID kAirSpellID[2] = { 0x859, 0x85B };    // HB_LeftAirKillSpell / HB_RightAirKillSpell
	constexpr RE::FormID kAirBackSpellID[2] = { 0x85D, 0x85F };   // HB_LeftAirBackKillSpell / HB_RightAirBackKillSpell
	constexpr RE::FormID kAirIdleID = 0x100EF8;                // H2HKillMoveSlamA00 (Skyrim.esm, no conditions): OAR swaps the clip
	constexpr RE::FormID kSndKillAirID = 0x874;                // HB_KillBGAir: the air kill's rush of air, from the leap

	struct Config
	{
		bool  enable = true;
		bool  debugLog = false;     // [General] bDebugLog: the troubleshooting lines (every LT press, every hit taken, ...)
		bool  debugNotify = false;  // [General] bDebugNotify: the minor top-left messages (item counts, refusals, whistle) - 11-14
		bool  deadSubtitles = true;   // 11-20 [General] bClearDeadSubtitles: someone killed mid-sentence takes its subtitle with it
		bool  talkProbe = false;    // 11-20 [General] bTalkProbe: the talk probe (talk_probe.inc) writes its lines - off unless asked for
		bool  logKillPos = false;   // [Debug] bLogKillPos: 11-11 corner-drag test - where the player and the victim are, every 0.1 s of a kill
		float linger = 0.6f;
		float rescan = 0.25f;
		float npcRescan = 1.0f;
		bool  openHand = true;
		float openTime = 0.08f;
		float bladeAt = 0.75f;
		float straighten = 0.85f;
		float wristBend = 60.f;
		float wristStiff = 18.f;   // spring angular frequency (rad/s): higher = snappier
		float wristDamp = 0.55f;   // damping ratio: < 1 overshoots a little and settles
		bool  sidePose = true;
		float sideTime = 0.12f;
		float sideOut = 0.38f;      // side pose: upper arm away from the body (x of its model-space direction)
		float sideForward = 0.55f;  // side pose: forearm forward (y of its direction)
		float lift1P = 0.f;        // 1st person, weapon drawn: raise the left forearm this many degrees while its blade is out
		bool  lift1PDagger = true;  // ... only with a dagger in the right hand (JellyFishFP DAGGER holds the left arm across the chest)
		bool  logPose = false;
		bool  guard1P = true;       // 1st person, one-handed weapon drawn, left hand empty: left fist up (boxing guard)
		bool  guardDagger = false;  // ... with a dagger too (JellyFishFP DAGGER already holds the left arm in front)
		float guardTime = 0.35f;
		float guardDagger3 = 0.f;     // dagger, LT held: this fraction of the way to the guard (0 = none; JellyFishFP patch)
		bool  guardDropAttack = true;   // lower the guard while the right hand attacks
		bool  damage = true;
		float bladeDamage = 12.f;
		float rightSword = 14.f;
		float skillMult = 0.15f;
		float sneakMult = 3.f;
		bool  sneakKill = false;
		bool  reequip = true;
		bool  firstPerson = true;
		bool  ltBladeOnly = true;
		bool  sound = true;
		bool  kill = true;
		bool  killSting = true;   // AC assassination background sound on the stab
		float killRange = 110.f;
		float killCone = 50.f;
		float killBehind = 60.f;
		bool  killUndetected = true;
		int   essential = 1;          // essential targets: 0 = skip, 1 = assassinate but only knock out (bleedout)
		bool  oneHitKill = true;      // 0: damage = blade damage x sneak multiplier; not lethal = a stab + stagger
		bool  witnessBounty = true;   // seen killing a non-enemy = murder bounty (knocking one out = assault)
		bool  killUnseen = true;      // 11-18 nobody notices the player while a kill plays (not a riposte / chain: those are fights)
		bool  killSkipFollowers = true;
		bool  killSkipGhosts = false;   // 11-30 [Assassinate] bSkipGhosts: ghosts (ActorTypeGhost / the Is Ghost flag) are no targets of any kill
		float killTimeout = 8.f;
		bool  killNotTargeting = true;
		bool  placeVictim = true;       // 11-20 [Assassinate] bPlaceVictim: every ground kill of ours puts its victim on the clip's spot before the killmove
		bool  killCombatBack = true;    // 11-20 [Assassinate] bBackKillInCombat: from behind, one in a fight can always be killed (hunting the player or not, seen or not)
		float killChaseReach = 160.f;   // 11-20 [Assassinate] fChaseReach: the reach on one running away from the player, its back turned
		float killSprintReach = 200.f;  // 11-25 [Assassinate] fSprintReach: the reach while sprinting with the running kills on (bRun)
		bool  leapEnable = true;        // 11-21 [Leap] bEnable: the leap of faith (leap.inc) - after Ezio's fourth quest's ceremony
		float leapMinDrop = 500.f;      // [Leap] fMinDrop: this far above the water at least
		bool  leapEagle = true;         // [Leap] bEagleCry: the eagle's cry with it
		int   questRunMode = 1;         // 11-20 night [QuestRun] iMode: 1 = put on the route every frame (the run kept up in his graph), 2 = he runs, we steer
		bool  soundFollow = true;       // 11-20 [Sound] bAttachKillSounds: a kill's sounds follow a bone of the player (as the blade out / in do)
		bool  noFriendFights = true;    // 11-20 [General] bNoFriendlyFights: followers / recruits / summons never fight each other
		int   stabLayers = 2;           // 11-20 [Sound] iStabLayers: the blade-in sound played this many times at once (1-3)
		float killLayerVol = 0.6f;      // 11-20 [Sound] fKillLayerVolume: the ground kill's background layer, played with the stab (0-1)
		float stabVol = 0.7f;
		float bladeHitVol = 0.6f;
		                                // 35 % louder, the fight's hit as it was)
		bool  gameStab = false;
		                                // two stab sounds at once heard as one played twice - 0 = the blade's alone)
		bool  sneakLostSight = true;  // a target fighting the player that does not detect them right now is fair game, standing or sneaking
		float detectedGrace = 0.8f;   // ... and for this long after it has just gone from that to hunting the player (0 = no)
		float combatLostTime = 1.0f;  // fCombatLostSightTime: "does not detect" has to hold this long without a break (0 = that way off)
		bool  protectKill = true;     // a kill under way: interrupting graph events dropped, others' hits do not break it
		bool  playerUntouchable = true;   // a kill under way: nothing hurts or knocks the player
		bool  noCollideRetry = true;  // bRetryNoCollision: a refused killmove is tried again with the two not colliding with characters, then with no collision (11-07)
		bool  killNoCharCollide = true;   // bKillNoCharCollision: the whole kill, the player and the victims (the double kill's B too) neither bump into nor are pushed by characters
		int   victimReset = 2;        // the graph reset of the victim a moment before the kill: 0 never, 1 only if it is mid-attack, 2 always (11-06 default)
		bool  cornerReturn = true;    // bCornerReturn: 11-11 a kill in a corner / flat against a wall: after the stab the player and the victim are moved
		                              // back to where the player stood (the pairing pulls the player 60-80 toward the victim)
		float cornerGrace = 0.2f;     // fCoverGrace: 11-12 the player in cover (a cover clip playing) or out of it no longer than this = a corner kill
		// 11-19 [Disguise]: in Assassin's Creed robes enemies do not attack on sight (disguise.inc)
		bool        disguise = true;            // bEnable
		bool        disguiseWarn = true;        // bWarn: they warn the player off inside fWarnRadius (the game's aggro radius warning); 0 = they just do not attack
		float       disguiseWarnRadius = 450.f; // fWarnRadius
		std::string disguisePlugins = "HiddenBlade_ACBroGear.esp";   // sPlugins: body armor from one of these plugins is "the robes"
		bool        disguiseEnchant = true;     // bAutoEnchant: those robes get the enchantment (HiddenBlade.esp 0xA51) at load, if they have none
		bool        disguiseFollowers = true;   // 11-20 bFollowersHold: while the robes work, the followers start no fight of their own
		bool        disguiseSkipQuest = false;  // 11-19 c bSkipQuestActors: one a quest holds in an alias still attacks on sight (0: only if a script starts its fight)
		std::string coverKeys = "hide_";   // sCoverReplacers: OAR replacements that are cover (lower case, anywhere in its mod / submod / path)
		float cornerTime = 0.6f;      // fCornerReturnTime: s, the move back
		float cornerDelay = 0.1f;     // fCornerReturnDelay: s after the stab it starts
		bool  retryAllOff = false;    // bRetryAllCollisionOff: a second refusal turns the references' collision off too (11-11: off - it broke the ground check)
		bool  drawBeforeKill = false;
		bool  killNeedSneak = false;
		bool  killStandingDrawn = true;
		bool  sleepPick = true;         // 12-15 [Throw] bSleepPickpocket: the needle's sleeper can be pickpocketed (sleep_pick.inc)
		float sleepPickReach = 170.f;   // fSleepPickReach
		bool  spareBystanders = true;   // 12-15 bSpareBystanders: a contract target near - only fair game is assassinated
		float spareRange = 700.f;       // fSpareRange
		bool  leftMirror = true;
		float leftDelay = 0.06f;
		bool  marker = true;
		float markerSize = 10.f;
		float markerForward = 14.f;
		float markerRescan = 0.1f;
		float windupStart = 0.20f, windupEnd = 1.03f, windupSpeed = 2.2f;
		float stabAt = 1.27f, holdStart = 1.33f, holdEnd = 2.0f, holdSpeed = 0.6f, animLength = 3.17f;
		float retractBeforeEnd = 0.4f;
		bool  bladeSlide = true;      // [Blade] bSlide: the blade slides along the rail (blade_slide.inc), not swapped in a frame
		float slideOutTime = 0.1f;    // fSlideOutTime: out, s
		float slideInTime = 0.35f;    // fSlideInTime: back in, s   // fRetractBeforeEnd: the blade goes in this long before the kill's clip ends (11-11; < 0: when the clip draws it out)
		float retractAt = 2.03f;   // the blade-stab clips draw the blade out at frame 60-65: the blade goes in here
		bool  front = true;        // assassinate from the front too (the target faces the player)
		bool  sideKill = true;     // 11-19 bSideKill: a target side-on can be assassinated too - it is turned (the player stays), back or front whichever is nearer
		bool  holdRestrain = true; // 11-19 bHoldRestrain: a victim held for a kill is restrained (cannot walk off); 0 = only kept on its spot
		bool  holdNoSpeed = true;  // 11-19 bHoldNoSpeed: ... and its movement speed is taken to 0 while it is held (one already walking walked on)
		float frontFacing = 70.f;  // degrees: how squarely the target must face the player
		bool  noGore = true;       // dispel gore mods' death effects (noGorePlugins) on the victim before the killmove
		std::vector<std::string> noGorePlugins;
		bool  bedKill = true;      // assassinate sleepers in their bed / bedroll (the vampire-feed lean, a blade stab)
		bool  getUpKill = true;    // 11-19 bGetUpKill: someone getting up from a knock-down can be assassinated, fight or no fight - put down again, the stab of the needle's sleeper
		float bedRange = 110.f;    // how far the player may stand from the bedside spot the kill moves them to
		// the throat / nape, 1.47 s) and the side stab (on one knee by its chest, the blade down into the chest / back, 1.43 s). bGetUpPin: one
		// getting up gets one (0: the old bedroll lean). bLyingKill: one lying still on the floor (a ragdoll / knocked down, not getting up) is a
		// target too, not moved (as the needle's sleeper). iLyingStyle (those) / iNeedleStyle (the needle's sleeper): 0 the old bedroll lean,
		// 1 a ground kill (iGroundPinStyle picks which), 2 always the side stab. iGroundPinStyle: 0 by where the player is (by its chest on the
		// blade's side: the side stab, else the ride), 1 the ride, 2 the side stab, 3 either at random
		bool  getUpPin = true;
		bool  lyingKill = true;
		// stays down (its knock-down's get-up is called off for the corpse); fStuckDownTime - one we left on the floor (cut down / a kill
		// that came to nothing) whose knock-down has not moved on for this long is knocked again so it gets up (0: off); bStuckDownReload -
		// still stuck after that: its 3D reloaded (disable / enable, as the console's fix)
		bool  deadStayDown = true;
		float stuckDownTime = 8.f;
		bool  stuckReload = true;
		float deadWatchTime = 12.f;   // 12-09 fDeadWatchTime: s a corpse of a floor kill / the slide is kept down (bDeadStayDown)
		int   lyingStyle = 1;
		int   needleStyle = 0;
		int   groundPinStyle = 0;
		float bedFastSpeed = 2.5f; // the feed clip's long lean over the body after the draw-out plays this much faster
		float bedMove = 0.25f;     // seconds to slide the player onto the bedside spot
		bool  sitKill = true;      // assassinate the seated from behind the chair (a hand over the mouth, the blade across the throat)
		int   levelRetries = 2;    // the killmove refused (a step / slope between the two): bring the victim level, retry
		float levelMin = 4.f;      // ... moving it only when it stands at least this far above / below the player
		float sitRange = 110.f;    // how far the player may stand from the spot behind the chair the kill moves them to
		float sitBehind = 70.f;    // degrees: how squarely behind the seated one the player must be
		bool  rtBladeOnly = true;  // weapons sheathed, right hand empty: RT pops the right blade (no weapon draw)
		bool  ltBlock = true;      // weapons drawn: LT parries on the press and blocks while held
		bool  parry = true;
		bool  dualParryOnly = false;  // [Combat] bDualParryOnly: 11-17 (user) parry only with both blades worn - one bracer keeps LT as the right weapon's block
		float parryWindow = 0.3f;     // seconds after the LT press a hit is parried
		float parryLead = 1.0f;       // a press during an attacker's wind-up / swing catches that swing up to this long
		float parryCooldown = 0.6f;   // a press this soon after the last one opens no window (no mashing)
		float parryAngle = 75.f;      // degrees: the attacker must be this close to straight ahead
		bool  parryPower = true;      // power attacks can be parried too
		bool  parryShake = true;
		bool  parrySwipe = true;        // [Combat] bParrySwipe: 11-14 a parry sweeps the left arm up and out to the left (0.26 s, parry_swipe.inc)
		float parrySwipeScale = 1.f;    // [Combat] fParrySwipe: how far (1 = parry_swipe.py's angles)
		float blockReduce = 0.7f;     // bracer block: this share of the damage taken off
		float blockStaminaBase = 8.f;
		float blockStaminaMult = 1.f; // stamina per point of damage blocked
		float blockAngle = 75.f;
		bool  blockPose = true;       // bracer block: the left forearm up in front (3rd + 1st person)
		float blockPoseTime = 0.12f;
		float blockPose1P = 0.45f;    // 1st person: how far from the fists guard toward the full (3rd-person) block pose
		bool  throwEnable = true;     // [Throw] bEnable: RB + ABXY
		// LT + RB uses the tool, LT + RT fires the wrist's; LB held must not dodge (a dodge is a tap)"
		// double tap of D-pad right". 11-22 later: "the old LT + ABX can go" (kept only with iWristModifier=0)
		int   ezioStart = 2;          // [Quest] iEzioStart (3.0.1): Ezio's first quest - 0 at once, after 1 Bleak Falls Barrow, 2 Dragon Rising, 3 The Way of the Voice
		int   throwMod = 269;         // iModifier: gamepad code of the tools' layer (269 D-pad right; 274 LB, 275 RB the old ways)
		int   padUse = 275;           // iUseButton (3.0.1): with LT held, the tool's use (275 RB)
		int   wristMod = 268;         // iWristModifier: the wrist's layer (268 D-pad left; 0 = none: LT + ABX instead)
		float modDTap = 0.f;          // fModifierDoubleTap: a lone tap of the tools' layer's button goes to the game only after this long; a second tap
		                              // (11-22 QA: 0 with no key in the ini - an ini of LB's days made every dodge tap 0.35 s late; the ini here says 0.35)
		float wristDTap = 0.f;        // fWristModifierDoubleTap: the same for the wrist's
		int   toolKey[4] = { 276, 277, 278, 279 };   // [Throw] iSelSmoke A, iSelKnife B, iSelCrossbow X, iSelShuriken Y (kToolOfKey)
		int   wristKey[4] = { 276, 277, 278, 279 };  // [Throw] iWristGun A, iWristSleep B, iWristFrenzy X, iWristChute Y (11-26 the parachute)
		float starDamage = 0.4f;      // 11-21 [Throw] fStarDamage: the throwing star's damage, x a knife's thrown without a wind-up (no wind-up of its own)
		float starStagger = 0.5f;     // fStarStagger: a star that hits staggers this hard (0 = none)
		float starLureRange = 900.f;  // fStarLureRange: a star that hits no one draws who is this near where it lands (0 = none)
		int   starLureCount = 2;      // iStarLureCount: this many of them, the nearest
		float modPass = 0.3f;         // fModifierHold: the layer's button held this long with nothing chosen is the game's (LB: sprint); a shorter tap is replayed (LB: the dodge)
		int   throwKb[4] = { 0, 0, 0, 0 };            // keyboard (DirectInput codes): iKeyKnife, iKeySmoke, iKeySleep, iKeyFrenzy; <= 0 = none
		int   kbWristKey = 47;        // [Throw] iKbWristKey: the wrist's bar (47 = V; a mouse button = 256 + its number); <= 0 = none
		int   kbToolKey = 48;         // iKbToolKey: the tools' bar (48 = B)
		int   kbUseMod = 42;          // iKbUseModifier: held with a bar's key = its use (42 = Shift, either side); <= 0 = none
		float kbMouseSelect = 60.f;   // fKbMouseSelect: the mouse's travel that points at a side (about a pixel of a 1080 high screen each)
		bool  previewEnable = true;   // [HUD] bPreview: the four-way preview (keyboard and gamepad)
		float previewDelay = 0.15f;   // fPreviewDelay: shown after the key / D-pad has been held this long (a tap shows nothing)
		float previewSize = 1.f;      // fPreviewSize: x fSize
		float triggerDebounce = 0.06f; // fTriggerDebounce: the triggers bounce (Down, Up 0.02 s later, Down again): a release only counts after this long
		float chordGrace = 0.10f;      // fChordGrace: the left blade waits this long after LT goes down: LT + RB / RT comes within it and no blade shows
		bool  gunEnable = true;        // [Gun] bEnable: LT + RT
		float gunDamage = 150.f;       // fDamage: scaled by Archery, Archery perks, a bow's sneak bonus, then the armor
		float xbowBonus = 40.f;        // 11-22 [Gun] fCrossbowBonus: the crossbow bolt's hit adds this, as the gun's damage (Archery, perks, sneak, armor) - on top of the
		float xbowScale = 0.667f;
		float gunRange = 2000.f;       // fRange
		float gunCooldown = 0.5f;      // fCooldown: between shots, whatever the reload is doing (11-09: it is only a recovery animation)
		float gunLockTime = 1.2f;
		float gunArchery = 0.005f;     // fArcherySkill: the shot's damage x (1 + Archery x this)
		float needleAim = 0.5f;        // fNeedleAimTime: 11-11 a needle goes only after this long on the aim (the arm up); its line of the shot closes over it
		float gunStagger = 0.7f;       // fStagger: a shot that does not kill staggers its target this hard (0 = none)
		bool  throwSneakKill = false;      // 11-21 [Throw] bSneakKill (MCM, off by default): a knife / shot unseen (sneak attack) kills a humanoid (people, draugr, falmer); off = the sneak bonus only (knife: a dagger's, gun: a bow's)
		bool  killUnarmed = true;      // [Throw] bKillUnarmed: a humanoid with no weapon drawn dies to one shot or one knife (an essential one is knocked out)
		bool  gunTrace = true;         // bTrace: while aiming, short white lines round the line of the shot close in on it as the aim locks
		int   gunTraceLines = 12;      // iTraceLines
		float gunTraceSpread = 30.f;   // fTraceSpread: how far round the line they start (units at the target's end; less near the hand)
		float gunCone = 6.f;           // fCone: how far off the crosshair a target is taken, degrees
		float gunLoudness = 100.f;     // fLoudness
		float gunSmokeScale = 25.f;    // fSmokeScale: the puff, percent of the smoke bomb's
		bool  iconEnable = true;       // [HUD] bEnable: the selected throwable, bottom right
		bool  iconAlways = true;       // bAlways: shown (dimmed) all the time, not only when in use
		float iconRight = 36.f;        // fRight, fBottom, fSize: at a height of 1440
		float iconBottom = 170.f;
		float iconSize = 72.f;
		float throwSpeed = 1.f;       // fSpeed: the arm's time scale
		bool  throwHideWeapon = true; // bHideWeapon: the drawn weapon is hidden while the hand is busy
		bool  throwFree = false;      // bFree: nothing is used up (testing)
		float throwKnifeDamage = 42.f;   // fKnifeDamage: the knife as a weapon: this, scaled by One-Handed like a weapon, One-Handed perks, a dagger's sneak bonus
		float knifeOneHanded = 0.005f;   // fKnifeOneHandedSkill: x (1 + One-Handed x this)
		float knifeSneakSkill = 0.005f;  // fKnifeSneakSkill: x (1 + Sneak x this), seen or not (the unseen sneak attack's multiplier comes on top)
		float throwChargeMult = 3.f;     // fChargeMult: a full wind-up does this many times the damage; a needle's effect lasts this much longer
		float throwKnifeTap = 1.8f;
		float throwSmokeRange = 1400.f;  // fSmokeRange: how far the aimed smoke bomb goes (RB + Y held)
		float throwAimDelay = 0.22f;     // fSmokeAimDelay: Y held this long is aiming; shorter is the drop at the feet
		bool  throwTrails = true;        // bTrails: knives, needles and the aimed bomb leave a streak in the air
		float throwSmokeRadius = 340.f;  // fSmokeRadius: who counts as in the cloud (cough, the blade's reach)
		float throwSmokeTime = 10.f;     // fSmokeTime: how long the DLL's cloud holds them (the smoke nif / hazard last 10 s on their own)
		float throwSmokeDensity = 1.7f;  // fSmokeDensity: the smoke bomb's opacity, 1 = the game's ambient smoke
		bool  smokeHidesKill = true;     // 12-08 bSmokeHidesKill: a kill / stab in the cloud is seen by nobody (no witness bounty, the game's own refunded)
		bool  cutDownUnseen = true;      // 12-08 [SlideCut] bDownUnseen: the one the slide cut put down finds nobody until it is up (CutDown)
		bool  riposte = true;         // a parry leaves a short window: LT / RT kills the parried attacker (a killmove)
		bool  airKill = true;         // falling onto someone: LT / RT drops onto them (build_air.py's killmove)
		bool  airVictimTurns = true;  // 11-19 b [AirKill] bVictimTurns: the leap goes straight at the victim from where the player is, the victim is turned for it
		float airMinHeight = 120.f;   // the target at least this far below the player
		float airRange = 800.f;       // ... and at most this far out (11-30: 400 -> 800; and fRangeBase + fRangePerHeight x the drop)
		float airRangeBase = 120.f;   // 11-30 [AirKill] fRangeBase / fRangePerHeight: the higher the ledge, the farther (was 120 + 0.8 x the drop)
		float airRangePerHeight = 1.f;
		float airLeapMax = 1.2f;      // 11-30 [AirKill] fMaxLeapTime: the leap at 650 units a second, at most this long (was 0.8)
		float airCone = 75.f;         // ... this far off the player's facing
		bool  icHeadView = true;
		bool  kitEnable = true;       // [KillSets] bEnable: ground kills pick at random from the sets below
		bool  kitPlain = true;        // ... the single stab
		bool  kitDouble = true;       // ... two quick stabs
		bool  kitThroat = true;       // ... the blade up under the jaw into the head
		bool  kitTackle = true;       // ... bears it to the ground
		bool  kitQuick = true;        // bQuick: ... a quick slash across the throat, back in the stance at once (front and back)
		bool  kitRun = true;          // bRun: 11-21 running / sprinting: the two running kills (shoved off the blade, carried and driven down) and the tackle only
		bool  kitTurn = true;        // ... spins it round first, then one of the others (not the tackle)
		float kitTurnChance = 0.3f;   // fTurnChance
		bool  kitCreatures = true;    // bCreatures: draugr / skeletons (the undead) can be assassinated too (11-25: falmer split off)
		bool  kitFalmer = true;
		bool  creatureSets = true;    // 11-18 bCreatureSets: their kills are the human sets re-made on them; 0 = their one kill from before
		bool  kitLeaning = true;      // bLeaning: someone leaning on a wall (or at any standing furniture) can be assassinated
		bool  kitWallFit = true;      // bWallFit: a clip that needs more room than there is before the wall is swapped / the player steps back
		bool  lure = true;            // whistle (a tap of whistleKey): who hears it comes to look, and is easier to assassinate
		int   whistleKey = 0x40;      // DirectInput code (F6)
		float whistleTap = 0.5f;
		float whistleCooldown = 3.f;
		int   lureLoudness = 80;      // the detection event's sound level
		float lureRange = 1500.f;     // humanoids this close count as lured
		float lureTime = 30.f;
		float lureReach = 180.f;      // a lured one: assassinate from this far (the killmove pulls it in)
		float lureCone = 100.f;       // ... this far off the player's facing (it comes round the corner)
		bool  whistleCover = true;    // whistle only sneaking or with a wall beside / behind / before the player
		float whistleWall = 70.f;     // ... within this
		bool  lureNotify = false;     // after a whistle: who heard it, on screen (the log always has it)
		int   lureListeners = 8;      // this many of the nearest who heard it walk to the spot (HB_LureQuest has 8 aliases)
		float riposteWindow = 0.4f;
		float riposteDelay = 0.2f;    // ... opening this long after the parry (the recoil gets going first)
		// [DualKill] the double kill's P1 prototype (dual_kill.inc): off unless asked for
		// [Chain] 11-11: after a riposte kill another enemy in reach - a window as the kill ends (chain_flick.inc)
		bool  chain = true;           // bEnable
		float chainDelay = 0.f;       // fDelay: after the kill's end
		float chainWindow = 0.4f;     // fWindow
		float chainWindowFlick = 0.4f;
		float chainRange = 200.f;     // fRange
		float chainMaxHeight = 60.f;  // fMaxHeight
		float chainAngleWeight = 1.f; // fAngleWeight: score = distance + this x degrees off the facing
		int   chainMax = 0;           // iMax: chained kills after one riposte, 0 = no limit
		// [Flick] 11-11: both blades, LT held through a kill: a knife at its end, curving onto a humanoid enemy and killing it
		bool  flick = true;           // bEnable
		bool  flickSpecial = false;   // bSpecial: air / bed / seated kills too
		int   flickTiming = 1;
		float flickCrouch = 8.f;      // fCrouch: the backhand throws from a crouch - the hips this far down (feet kept where they are, knees bent)
		float flickLean = 15.f;       // fLean: ... the back bent this many degrees toward the target
		float throwTwist = 22.f;      // [Throw] fTwist: 11-11 a knife throw (the plain overhead one and the flick's backhand) turns the trunk with the arm, degrees
		float throwLean = 6.f;        // [Throw] fLean: ... the overhead one also leans back on the wind-up and forward into the throw, degrees
		// 11-11 the gun branch (iTiming 1): a bullet in the hidden gun and a knife both: this chance of the gun, from a half kneel (the left knee down)
		float flickGunChance = 0.5f;  // fGunChance (only bullets: always the gun; only knives: never)
		float kneelDrop = 24.f;       // fKneelDrop: the hips this far down
		float kneelStep = 20.f;       // fKneelStep: the right foot this far forward
		float kneelKnee = 8.f;        // fKneelKnee: the left knee this high off the ground
		float kneelToe = 60.f;        // fKneelToe: the left foot's toes turned down (degrees)
		float kneelLean = 6.f;        // fKneelLean: the back bent forward (degrees)
		float flickHoldMin = 0.35f;   // fHoldMin
		float flickLead = 0.3f;       // fLead: real s before the kill's clip ends the knife leaves the hand (the arm and a turn start before that)
		float flickStartT = 0.30f;    // fStartT: where in the overhead knife clip the arm starts (LT / left-blade kills)
		float flickSpeed = 1.6f;      // fSpeed: ... its time scale
		float flickSpeedL = 1.f;      // fSpeedL: the backhand (either arm), its time scale
		bool  flickAnim = true;       // bAnimClip: 11-12 in 3rd person the flick after a kill plays as an animation file (OAR Flick_*, through the player's
		                              // stagger) instead of the per-frame overlays; 1st person keeps the overlays (its own arm tables)
		bool  aimWalk = true;         // [Gun] bAimWalk: 11-12 aiming the gun / the needles, a knife's wind-up and throw, the recoil and the reload: at a walk
		bool  smpGuard = true;        // [Smp] bGuard: 11-13 FSMP's physics (written into the bones' world only) kept through our arm / spine passes (smp_guard.inc)
		bool  capeHelper = true;      // [Smp] bCapeHelper: 11-26 the robe capes' helper bones follow the upper arms' lift only so far (cape_helper.inc)
		float capeLiftKnee = 45.f;    // [Smp] fCapeLiftKnee: degrees of lift (0 = arm hanging) the helpers follow fully ...
		float capeLiftSpan = 8.f;     // [Smp] fCapeLiftSpan: ... then easing out, never more than knee + span
		bool  skirtGuard = true;      // [Smp] bSkirtGuard: 11-26 the player's robe skirt / cape chains checked every 0.5 s, reset when stretched or flipped
		bool  smpAirReset = false;    // [Smp] bAirReset: 11-19 the air kill's DynamicHDT.ResetPhysics on the player (PlayerSmpReset); 0 = never called
		float flickMinRange = 0.f;
		float flickRange = 2000.f;    // fRange
		float flickCone = 180.f;      // fCone: degrees off the facing
		float flickArmCone = 100.f;   // fArmCone: a target farther round than this: the body turns till it is this far round, then throws
		float flickTurnSpeed = 300.f; // fTurnSpeed: degrees a second
		int   flickEssential = 0;     // iEssential: 0 skipped, 1 knocked out
		float flickCurve = 30.f;      // fCurve: degrees off the target it leaves
		float flickHomingStart = 240.f, flickHomingEnd = 900.f;   // fHomingStart / fHomingEnd: degrees a second it steers
		float flickFlySpeed = 2800.f; // fFlySpeed
		bool  flickGuarantee = true;  // bGuarantee
		float flickCamAfterHit = 0.3f;   // fCamAfterHit: 0 = no camera lock
		float flickCamMax = 1.5f;     // fCamMax
		float flickCamTurn = 6.f;     // fCamTurn: how fast the view eases onto the target (1/s)
		float flickLockTurn = 14.f;   // fLockTurn: 11-12 the lock (from the target's pick): how fast the view follows it (1/s, TDM-like)
		bool  dualProto = false;      // bPrototype
		bool  dualThroat = true;      // bThroat: the variants picked at random (11-11): the two throat stabs ...
		bool  dualPush = true;        // bPush: ... then both shoved down
		bool  dualPushRoom = false;
		int   dualFreeze = 1;         // iFreeze: what keeps B on its spot - 1 the killmove flag, 2 + pinned every frame, 3 + its AI off
		float dualSide = 44.f;        // fSide: B's spot this far to the player's right
		float dualGapMin = 40.f, dualGapMax = 150.f;   // fGapMin / fGapMax: how far apart side to side the two may stand (B not an enemy)
		float dualReach = 160.f;      // fReach: an enemy B this near the player, facing any way
		float dualCone = 70.f;        // fCone: ... and within this many degrees either side of where the player faces
	} g_cfg;

	// 11-14: a minor message (an item count, why an action was refused, who heard the whistle): on screen only with
	// [General] bDebugNotify (MCM General, Debug); always in the log
	// 11-18: what the player has to know - always on screen
	void PlayerNote(const char* a_text)
	{
		SKSE::log::info("note: {}", a_text);
		RE::SendHUDMessage::ShowHUDMessage(a_text);
	}

	void MinorNote(const char* a_text)
	{
		SKSE::log::info("note{}: {}", g_cfg.debugNotify ? "" : " (not shown)", a_text);
		if (g_cfg.debugNotify)
			RE::SendHUDMessage::ShowHUDMessage(a_text);
	}

	// 11-12 the Brotherhood (brotherhood.inc)
	bool BhIsRecruit(RE::Actor* a);
	bool IsFriend(RE::Actor* a);   // 11-20: on the player's side (a follower, the player's summon / thrall, a recruit)
	namespace QuestRun
	{
		bool Holds(RE::Actor* a);   // 11-20 night (quest_run.inc): the quest's runner, carried along its route now
	}
	bool BhInKill(RE::Actor* a);
	bool BhStormHit(const RE::TESHitEvent* e);   // 11-14: a lethal storm arrow's hit (HitSink)
	bool BhStormSpare(RE::Actor* a_victim, const RE::HitData& a_hit);   // 11-24: a storm arrow on anyone but an enemy: dropped (ApplyHitOther)
	bool BhGuard(const RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event);
	void BhLoadConfig(const char* p);
	namespace Grapple   // 11-22 the rope launcher (grapple.inc)
	{
		void LoadConfig(const char* p);
		void Tick(RE::PlayerCharacter* pc, float delta);
		bool Busy();   // 11-23 a hook out (HeadingGuard: TDM kept off the heading)
		void Pose();   // 11-23 the launch's left arm (under g_mx, PoseFingersPass)
		void PoseLate();   // 11-25 its turns put back when the graph wrote their bones again (under g_mx, PoseFingersLate)
		void RopeLate();   // 11-30 the ropes drawn again after the camera's update from this frame's hands (takes g_mx)
		void PreSave();   // 11-23 no clip rank in a save
		bool RappelAirFrom(RE::NiPoint3& a_out);   // 11-25 late night (grapple_rappel.inc) hanging on a rappel's rope: the air kill from there (its way out)
	}
	namespace Chute   // 11-26 the parachute (chute.inc)
	{
		void LoadConfig(const char* p);
		void Tick(RE::PlayerCharacter* pc, float a_dt);
		bool Ask(RE::PlayerCharacter* pc);        // LT + RT / Shift + V with it chosen (any thread): true = the press is the parachute's
		bool AirFrom(RE::NiPoint3& a_dir);        // open: the air kill may leap from it (its way)
		bool Active();
		RE::TESObjectMISC* Item();
		RE::TESObjectMISC* Bomb();                // 11-30 the hot-air bomb (the HUD's count on the parachute's square)
		bool NeedBomb();                          // 11-30 bUpdraftNeedsBomb
		void Stop(const char* a_why);             // main thread: let go (the grapple fired ...)
		void PreSave();
		void Reset();
		void Lean();                              // 11-26 e the pose pass: the body swung under the bar toward the stick
		bool Earned();                            // 11-26 g 3 Brotherhood recruits (or the MCM's craft-without-the-quests)
	}
	namespace SlideCut   // 12-07 (2.1.1) the slide cut (slide_cut.inc): LT / RT during SkyParkour's slide, the blade across an ankle
	{
		void LoadConfig(const char* p);
		void Tick(RE::PlayerCharacter* pc, float a_dt);
		bool Ask(RE::PlayerCharacter* pc, int s);   // TryAssassinate (any thread): true = the press is the slide cut's
		void Pose();                                // the pose pass (under g_mx): the blade arm
		bool BladeOut(int s);                       // the blade of side s held out for the cut (Wanted)
		bool Active();
		void Stop(const char* a_why);
	}

	// troubleshooting lines: only with bDebugLog=1 (they come with every press / hit in a fight)
#define HB_DEBUG(...)                         \
	do {                                      \
		if (g_cfg.debugLog)                   \
			SKSE::log::info(__VA_ARGS__);     \
	} while (0)

	std::vector<std::string> g_patchInis;   // HiddenBlade_*.ini, read after the main file

	// 12-19: each patch file parsed here (FindPatchInis), not through GetPrivateProfileString: MCM Helper writes its settings file with a
	// UTF-8 BOM, which the profile API glues onto the first section's name (that section's keys were never read), and a key changed in
	// the MCM was still the old one after the reload (iKbWristKey: V kept its bar). Section and key without case, as the profile API.
	// file -> "section\x1fkey" (lower case) -> value
	std::vector<std::unordered_map<std::string, std::string>> g_patchVals;

	std::string IniLower(std::string a_s)
	{
		for (auto& c : a_s)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return a_s;
	}

	std::string IniTrim(const std::string& a_s)
	{
		const auto b = a_s.find_first_not_of(" \t\r\n");
		if (b == std::string::npos)
			return {};
		const auto e = a_s.find_last_not_of(" \t\r\n");
		return a_s.substr(b, e - b + 1);
	}

	// a_rows (3.0.1): every line too, as {section, key, value} with the names as written
	std::unordered_map<std::string, std::string> ParseIni(const std::string& a_path, std::vector<std::array<std::string, 3>>* a_rows = nullptr)
	{
		std::unordered_map<std::string, std::string> m;
		std::ifstream                                f(a_path, std::ios::binary);
		if (!f)
			return m;
		std::string line, sec, secName;
		bool        first = true;
		while (std::getline(f, line)) {
			if (first && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF && static_cast<unsigned char>(line[1]) == 0xBB &&
				static_cast<unsigned char>(line[2]) == 0xBF)
				line.erase(0, 3);   // the BOM
			first = false;
			line = IniTrim(line);
			if (line.empty() || line[0] == ';' || line[0] == '#')
				continue;
			if (line[0] == '[') {
				const auto e = line.find(']');
				secName = IniTrim(line.substr(1, e == std::string::npos ? std::string::npos : e - 1));
				sec = IniLower(secName);
				continue;
			}
			const auto eq = line.find('=');
			if (eq == std::string::npos || sec.empty())
				continue;
			auto k = IniLower(IniTrim(line.substr(0, eq)));
			if (k.empty())
				continue;
			auto v = IniTrim(line.substr(eq + 1));
			if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') || (v.front() == '\'' && v.back() == '\'')))
				v = v.substr(1, v.size() - 2);   // as the profile API: one pair of quotes round the value goes
			if (a_rows)
				a_rows->push_back({ secName, IniTrim(line.substr(0, eq)), v });
			m.insert_or_assign(sec + '\x1f' + k, std::move(v));   // a key twice in a section: the profile API takes the first, MCM Helper / we never write two
		}
		return m;
	}

#include "settings.inc"   // 3.0.1: what was changed in the settings menu
#include "pad.inc"        // 3.0.1: the gamepad buttons' codes and names

	std::unordered_map<std::string, std::string> g_setVals;   // 3.0.1: settings::Load's, over every file

	// a patch file's value for sec/key, if it has one (the last patch file that sets it wins); 3.0.1: the menu's own settings over them
	// (a_menu false: without those)
	bool PatchValue(const char* sec, const char* key, std::string& out, bool a_menu = true)
	{
		bool       found = false;
		const auto k = IniLower(sec) + '\x1f' + IniLower(key);
		for (auto& m : g_patchVals) {
			if (auto it = m.find(k); it != m.end()) {
				out = it->second;
				found = true;
			}
		}
		if (a_menu)
			if (auto it = g_setVals.find(k); it != g_setVals.end()) {
				out = it->second;
				found = true;
			}
		return found;
	}

	float ReadF(const char* sec, const char* key, float def, const char* path)
	{
		char buf[64]{};
		GetPrivateProfileStringA(sec, key, std::to_string(def).c_str(), buf, sizeof(buf), path);
		std::string v = buf;
		PatchValue(sec, key, v);
		return static_cast<float>(atof(v.c_str()));
	}

	std::string ReadS(const char* sec, const char* key, const char* def, const char* path)
	{
		char buf[2048]{};   // 11-19: [Disguise] sPlugins is a long list
		GetPrivateProfileStringA(sec, key, def, buf, sizeof(buf), path);
		std::string v = buf;
		PatchValue(sec, key, v);
		return v;
	}

	// given up for it, so the robes did nothing and half the noise was heard). It is still a call: ours goes on top and hands on to theirs
	// (write_call gives back whatever the site called). Who they are, for the log: such a call goes to a trampoline stub
	// (jmp [rip+0] + the address) into their DLL
	struct CallSiteInfo
	{
		bool        call = false, vanilla = false;
		std::string owner;
	};
	CallSiteInfo LookAtCallSite(std::uintptr_t a_site, std::uintptr_t a_expected)
	{
		CallSiteInfo r;
		if (*reinterpret_cast<const std::uint8_t*>(a_site) != 0xE8)
			return r;
		r.call = true;
		std::uintptr_t to = a_site + 5 + *reinterpret_cast<const std::int32_t*>(a_site + 1);
		r.vanilla = to == a_expected;
		if (r.vanilla)
			return r;
		const auto* b = reinterpret_cast<const std::uint8_t*>(to);
		if (b[0] == 0xFF && b[1] == 0x25 && *reinterpret_cast<const std::int32_t*>(b + 2) == 0)
			to = *reinterpret_cast<const std::uintptr_t*>(b + 6);
		HMODULE mod = nullptr;
		char    name[MAX_PATH]{};
		if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(to), &mod) && mod &&
			GetModuleFileNameA(mod, name, MAX_PATH)) {
			r.owner = name;
			if (const auto cut = r.owner.find_last_of("\\/"); cut != std::string::npos)
				r.owner = r.owner.substr(cut + 1);
		} else
			r.owner = "another plugin";
		return r;
	}

	int ReadI(const char* sec, const char* key, int def, const char* path)
	{
		const int v = static_cast<int>(GetPrivateProfileIntA(sec, key, def, path));
		std::string pv;
		return PatchValue(sec, key, pv) ? atoi(pv.c_str()) : v;
	}

	void FindPatchInis()
	{
		g_patchInis.clear();
		std::error_code ec;
		for (auto& e : std::filesystem::directory_iterator("Data\\SKSE\\Plugins", ec)) {
			const auto name = e.path().filename().string();
			if (name.size() > 16 && _strnicmp(name.c_str(), "HiddenBlade_", 12) == 0 &&
				_stricmp(name.c_str() + name.size() - 4, ".ini") == 0)
				g_patchInis.push_back(e.path().string());
		}
		std::sort(g_patchInis.begin(), g_patchInis.end());
		g_patchVals.clear();
		for (auto& f : g_patchInis)
			g_patchVals.push_back(ParseIni(f));   // 12-19: read now, as it is on disk (see PatchValue)
		g_setVals = settings::Load();   // 3.0.1: what the player set in the menu, over them all (before 3.0.1: the MCM's file)
	}

	void LoadConfig()
	{
		FindPatchInis();
		for (auto& f : g_patchInis)
			SKSE::log::info("config patch: {}", f);
		SKSE::log::info("settings: {} changed in the menu", g_setVals.size());
		const char* p = "Data\\SKSE\\Plugins\\HiddenBlade.ini";
		g_cfg.enable = ReadI("General", "bEnable", 1, p) != 0;
		g_cfg.debugLog = ReadI("General", "bDebugLog", 0, p) != 0;
		g_cfg.debugNotify = ReadI("General", "bDebugNotify", 0, p) != 0;
		g_cfg.talkProbe = ReadI("General", "bTalkProbe", 0, p) != 0;
		g_cfg.deadSubtitles = ReadI("General", "bClearDeadSubtitles", 1, p) != 0;
		g_cfg.logKillPos = ReadI("Debug", "bLogKillPos", 0, p) != 0;
		g_cfg.linger = std::clamp(ReadF("Blade", "fLinger", 0.6f, p), 0.f, 5.f);
		g_cfg.bladeSlide = ReadI("Blade", "bSlide", 1, p) != 0;
		g_cfg.slideOutTime = std::clamp(ReadF("Blade", "fSlideOutTime", 0.1f, p), 0.f, 2.f);
		g_cfg.slideInTime = std::clamp(ReadF("Blade", "fSlideInTime", 0.35f, p), 0.f, 3.f);
		g_cfg.rescan = std::clamp(ReadF("Blade", "fRescan", 0.25f, p), 0.05f, 5.f);
		g_cfg.npcRescan = std::clamp(ReadF("Blade", "fNpcRescan", 1.0f, p), 0.2f, 10.f);
		g_cfg.openHand = ReadI("Hand", "bOpenHand", 1, p) != 0;
		g_cfg.openTime = std::clamp(ReadF("Hand", "fOpenTime", 0.08f, p), 0.01f, 1.f);
		g_cfg.bladeAt = std::clamp(ReadF("Hand", "fBladeAt", 0.75f, p), 0.f, 1.f);
		g_cfg.straighten = std::clamp(ReadF("Hand", "fStraighten", 0.85f, p), 0.f, 1.f);
		g_cfg.wristBend = std::clamp(ReadF("Hand", "fWristBend", 60.f, p), -90.f, 90.f);
		g_cfg.wristStiff = std::clamp(ReadF("Hand", "fWristStiffness", 18.f, p), 4.f, 80.f);
		g_cfg.wristDamp = std::clamp(ReadF("Hand", "fWristDamping", 0.55f, p), 0.2f, 2.f);
		g_cfg.sidePose = ReadI("Hand", "bSidePose", 1, p) != 0;
		g_cfg.sideTime = std::clamp(ReadF("Hand", "fSidePoseTime", 0.12f, p), 0.01f, 1.f);
		g_cfg.sideOut = std::clamp(ReadF("Hand", "fSidePoseOut", 0.38f, p), 0.f, 1.5f);
		g_cfg.sideForward = std::clamp(ReadF("Hand", "fSidePoseForward", 0.55f, p), 0.f, 1.5f);
		g_cfg.lift1P = std::clamp(ReadF("Hand", "f1PLeftArmLift", 0.f, p), 0.f, 80.f);
		g_cfg.lift1PDagger = ReadI("Hand", "b1PLiftDaggerOnly", 1, p) != 0;
		g_cfg.logPose = ReadI("Hand", "bLogPose", 0, p) != 0;
		g_cfg.guard1P = ReadI("Hand", "b1PGuard", 1, p) != 0;
		g_cfg.guardDagger = ReadI("Hand", "b1PGuardDagger", 0, p) != 0;
		g_cfg.guardDagger3 = std::clamp(ReadF("Hand", "f1PGuardDaggerAmount", 0.f, p), 0.f, 1.f);
		g_cfg.guardDropAttack = ReadI("Hand", "b1PGuardDropOnAttack", 1, p) != 0;
		g_cfg.guardTime = std::clamp(ReadF("Hand", "f1PGuardTime", 0.35f, p), 0.01f, 2.f);
		g_cfg.damage = ReadI("Damage", "bEnable", 1, p) != 0;
		g_cfg.bladeDamage = std::max(0.f, ReadF("Damage", "fBladeDamage", 12.f, p));
		g_cfg.rightSword = std::max(0.f, ReadF("Damage", "fRightBladeSword", 14.f, p));
		g_cfg.skillMult = std::max(0.f, ReadF("Damage", "fSkillMult", 0.15f, p));
		g_cfg.sneakMult = std::max(1.f, ReadF("Damage", "fSneakMult", 3.f, p));
		g_cfg.sneakKill = ReadI("Damage", "bSneakOneHitKill", 0, p) != 0;
		g_cfg.reequip = ReadI("Bracer", "bAutoReequip", 1, p) != 0;
		g_cfg.firstPerson = ReadI("Bracer", "bFirstPersonModel", 1, p) != 0;
		g_cfg.ltBladeOnly = ReadI("Blade", "bLTBladeOnly", 1, p) != 0;
		g_cfg.sound = ReadI("Sound", "bEnable", 1, p) != 0;
		g_cfg.kill = ReadI("Assassinate", "bEnable", 1, p) != 0;
		g_cfg.killRange = std::clamp(ReadF("Assassinate", "fRange", 110.f, p), 40.f, 400.f);
		g_cfg.killCone = std::clamp(ReadF("Assassinate", "fCone", 50.f, p), 5.f, 180.f);
		g_cfg.killBehind = std::clamp(ReadF("Assassinate", "fBehind", 60.f, p), 5.f, 180.f);
		g_cfg.killUndetected = ReadI("Assassinate", "bRequireUndetected", 0, p) != 0;
		g_cfg.killNotTargeting = ReadI("Assassinate", "bSkipIfFightingPlayer", 1, p) != 0;
		g_cfg.killCombatBack = ReadI("Assassinate", "bBackKillInCombat", 1, p) != 0;
		g_cfg.placeVictim = ReadI("Assassinate", "bPlaceVictim", 1, p) != 0;
		g_cfg.killChaseReach = std::clamp(ReadF("Assassinate", "fChaseReach", 160.f, p), 0.f, 400.f);
		g_cfg.killSprintReach = std::clamp(ReadF("Assassinate", "fSprintReach", 200.f, p), 0.f, 400.f);
		g_cfg.sneakLostSight = ReadI("Assassinate", "bSneakLostSight", 1, p) != 0;
		g_cfg.detectedGrace = std::clamp(ReadF("Assassinate", "fDetectedGrace", 0.8f, p), 0.f, 5.f);
		g_cfg.combatLostTime = std::clamp(ReadF("Assassinate", "fCombatLostSightTime", 1.0f, p), 0.f, 10.f);
		g_cfg.protectKill = ReadI("Assassinate", "bProtectKill", 1, p) != 0;
		g_cfg.playerUntouchable = ReadI("Assassinate", "bPlayerUntouchable", 1, p) != 0;
		g_cfg.victimReset = std::clamp(ReadI("Assassinate", "iVictimReset", 2, p), 0, 2);
		g_cfg.retryAllOff = ReadI("Assassinate", "bRetryAllCollisionOff", 0, p) != 0;
		g_cfg.cornerReturn = ReadI("Assassinate", "bCornerReturn", 1, p) != 0;
		g_cfg.cornerGrace = std::clamp(ReadF("Assassinate", "fCoverGrace", 0.2f, p), 0.f, 2.f);
		g_cfg.coverKeys = ReadS("Assassinate", "sCoverReplacers", "hide_", p);
		g_cfg.disguise = ReadI("Disguise", "bEnable", 1, p) != 0;
		g_cfg.disguiseWarn = ReadI("Disguise", "bWarn", 1, p) != 0;
		g_cfg.disguiseWarnRadius = std::clamp(ReadF("Disguise", "fWarnRadius", 450.f, p), 0.f, 4000.f);
		g_cfg.disguisePlugins = ReadS("Disguise", "sPlugins", "HiddenBlade_ACBroGear.esp", p);
		g_cfg.disguiseEnchant = ReadI("Disguise", "bAutoEnchant", 1, p) != 0;
		g_cfg.disguiseSkipQuest = ReadI("Disguise", "bSkipQuestActors", 0, p) != 0;
		g_cfg.disguiseFollowers = ReadI("Disguise", "bFollowersHold", 1, p) != 0;
		g_cfg.cornerTime = std::clamp(ReadF("Assassinate", "fCornerReturnTime", 0.6f, p), 0.1f, 2.f);
		g_cfg.cornerDelay = std::clamp(ReadF("Assassinate", "fCornerReturnDelay", 0.1f, p), 0.f, 1.5f);
		g_cfg.noCollideRetry = ReadI("Assassinate", "bRetryNoCollision", 1, p) != 0;
		g_cfg.killNoCharCollide = ReadI("Assassinate", "bKillNoCharCollision", 1, p) != 0;
		g_cfg.drawBeforeKill = ReadI("Assassinate", "bDrawBeforeKill", 0, p) != 0;
		g_cfg.essential = std::clamp(ReadI("Assassinate", "iEssential", 1, p), 0, 1);
		g_cfg.oneHitKill = ReadI("Assassinate", "bOneHitKill", 1, p) != 0;
		g_cfg.witnessBounty = ReadI("Assassinate", "bWitnessBounty", 1, p) != 0;
		g_cfg.killUnseen = ReadI("Assassinate", "bUnseenDuringKill", 1, p) != 0;
		g_cfg.noGore = ReadI("Assassinate", "bNoGore", 1, p) != 0;
		g_cfg.noGorePlugins.clear();
		{
			std::string list = ReadS("Assassinate", "sNoGorePlugins", "MaximumCarnage.esp", p), item;
			for (char c : list + ",") {
				if (c == ',') {
					while (!item.empty() && item.back() == ' ')
						item.pop_back();
					if (!item.empty())
						g_cfg.noGorePlugins.push_back(item);
					item.clear();
				} else if (c != ' ' || !item.empty())
					item += c;
			}
		}
		g_cfg.killSkipFollowers = ReadI("Assassinate", "bSkipFollowers", 1, p) != 0;
		g_cfg.killSkipGhosts = ReadI("Assassinate", "bSkipGhosts", 0, p) != 0;
		g_cfg.killTimeout = std::clamp(ReadF("Assassinate", "fTimeout", 8.f, p), 1.f, 30.f);
		g_cfg.killSting = ReadI("Sound", "bKillSting", 1, p) != 0;
		g_cfg.stabLayers = std::clamp(ReadI("Sound", "iStabLayers", 2, p), 1, 3);
		g_cfg.soundFollow = ReadI("Sound", "bAttachKillSounds", 1, p) != 0;
		g_cfg.questRunMode = std::clamp(ReadI("QuestRun", "iMode", 1, p), 1, 2);
		g_cfg.leapEnable = ReadI("Leap", "bEnable", 1, p) != 0;
		g_cfg.leapMinDrop = std::clamp(ReadF("Leap", "fMinDrop", 500.f, p), 150.f, 20000.f);
		g_cfg.leapEagle = ReadI("Leap", "bEagleCry", 1, p) != 0;
		g_cfg.noFriendFights = ReadI("General", "bNoFriendlyFights", 1, p) != 0;
		g_cfg.killLayerVol = std::clamp(ReadF("Sound", "fKillLayerVolume", 0.6f, p), 0.f, 1.f);
		g_cfg.stabVol = std::clamp(ReadF("Sound", "fStabVolume", 0.7f, p), 0.f, 1.f);
		g_cfg.bladeHitVol = std::clamp(ReadF("Sound", "fBladeHitVolume", 0.6f, p), 0.f, 1.f);
		g_cfg.gameStab = ReadI("Sound", "bGameStab", 0, p) != 0;
		g_cfg.killNeedSneak = ReadI("Assassinate", "bRequireSneak", 0, p) != 0;
		g_cfg.killStandingDrawn = ReadI("Assassinate", "bStandingNeedsDrawnWeapon", 1, p) != 0;
		g_cfg.sleepPick = ReadI("Throw", "bSleepPickpocket", 1, p) != 0;
		g_cfg.sleepPickReach = std::clamp(ReadF("Throw", "fSleepPickReach", 170.f, p), 60.f, 400.f);
		g_cfg.spareBystanders = ReadI("Assassinate", "bSpareBystanders", 1, p) != 0;
		g_cfg.spareRange = std::clamp(ReadF("Assassinate", "fSpareRange", 700.f, p), 150.f, 3000.f);
		g_cfg.leftMirror = ReadI("Assassinate", "bLeftHandMirrored", 1, p) != 0;
		g_cfg.leftDelay = std::clamp(ReadF("Assassinate", "fLeftKillDelay", 0.06f, p), 0.f, 0.5f);
		g_cfg.dualProto = ReadI("DualKill", "bPrototype", 0, p) != 0;
		g_cfg.dualThroat = ReadI("DualKill", "bThroat", 1, p) != 0;
		g_cfg.dualPush = ReadI("DualKill", "bPush", 1, p) != 0;
		g_cfg.dualPushRoom = ReadI("DualKill", "bPushRoomCheck", 0, p) != 0;
		g_cfg.dualFreeze = std::clamp(ReadI("DualKill", "iFreeze", 1, p), 0, 3);
		g_cfg.dualSide = std::clamp(ReadF("DualKill", "fSide", 44.f, p), 20.f, 90.f);
		g_cfg.dualGapMin = std::clamp(ReadF("DualKill", "fGapMin", 40.f, p), 0.f, 300.f);
		g_cfg.dualGapMax = std::clamp(ReadF("DualKill", "fGapMax", 150.f, p), g_cfg.dualGapMin, 400.f);
		g_cfg.dualReach = std::clamp(ReadF("DualKill", "fReach", 160.f, p), 50.f, 400.f);
		g_cfg.dualCone = std::clamp(ReadF("DualKill", "fCone", 70.f, p), 10.f, 180.f);
		g_cfg.marker = ReadI("Marker", "bEnable", 1, p) != 0;
		g_cfg.markerSize = std::clamp(ReadF("Marker", "fSize", 10.f, p), 1.f, 100.f);
		g_cfg.markerForward = std::clamp(ReadF("Marker", "fForward", 14.f, p), 0.f, 60.f);
		g_cfg.markerRescan = std::clamp(ReadF("Marker", "fRescan", 0.1f, p), 0.02f, 1.f);
		g_cfg.windupStart = ReadF("Timing", "fWindupStart", 0.20f, p);
		g_cfg.windupEnd = ReadF("Timing", "fWindupEnd", 1.03f, p);
		g_cfg.windupSpeed = std::clamp(ReadF("Timing", "fWindupSpeed", 2.2f, p), 0.2f, 5.f);
		g_cfg.stabAt = ReadF("Timing", "fStabAt", 1.27f, p);
		g_cfg.holdStart = ReadF("Timing", "fHoldStart", 1.33f, p);
		g_cfg.holdEnd = ReadF("Timing", "fHoldEnd", 2.0f, p);
		g_cfg.holdSpeed = std::clamp(ReadF("Timing", "fHoldSpeed", 0.6f, p), 0.2f, 5.f);
		g_cfg.animLength = ReadF("Timing", "fAnimLength", 3.17f, p);
		g_cfg.retractAt = ReadF("Timing", "fRetractAt", 2.03f, p);
		g_cfg.retractBeforeEnd = std::clamp(ReadF("Timing", "fRetractBeforeEnd", 0.4f, p), -1.f, 3.f);
		g_cfg.front = ReadI("Assassinate", "bFrontKill", 1, p) != 0;
		g_cfg.sideKill = ReadI("Assassinate", "bSideKill", 1, p) != 0;
		g_cfg.holdRestrain = ReadI("Assassinate", "bHoldRestrain", 1, p) != 0;
		g_cfg.holdNoSpeed = ReadI("Assassinate", "bHoldNoSpeed", 1, p) != 0;
		g_cfg.frontFacing = std::clamp(ReadF("Assassinate", "fFrontFacing", 70.f, p), 5.f, 180.f);
		g_cfg.bedKill = ReadI("Assassinate", "bBedKill", 1, p) != 0;
		g_cfg.getUpKill = ReadI("Assassinate", "bGetUpKill", 1, p) != 0;
		g_cfg.bedRange = std::clamp(ReadF("Assassinate", "fBedRange", 110.f, p), 20.f, 300.f);
		g_cfg.getUpPin = ReadI("Assassinate", "bGetUpPin", 1, p) != 0;
		g_cfg.lyingKill = ReadI("Assassinate", "bLyingKill", 1, p) != 0;
		g_cfg.deadStayDown = ReadI("Assassinate", "bDeadStayDown", 1, p) != 0;   // 12-08 b
		g_cfg.stuckDownTime = std::clamp(ReadF("Assassinate", "fStuckDownTime", 8.f, p), 0.f, 60.f);
		g_cfg.stuckReload = ReadI("Assassinate", "bStuckDownReload", 1, p) != 0;
		g_cfg.deadWatchTime = std::clamp(ReadF("Assassinate", "fDeadWatchTime", 12.f, p), 2.f, 60.f);   // 12-09
		g_cfg.lyingStyle = std::clamp(ReadI("Assassinate", "iLyingStyle", 1, p), 0, 2);
		g_cfg.needleStyle = std::clamp(ReadI("Assassinate", "iNeedleStyle", 0, p), 0, 2);
		g_cfg.groundPinStyle = std::clamp(ReadI("Assassinate", "iGroundPinStyle", 0, p), 0, 3);
		g_cfg.bedFastSpeed = std::clamp(ReadF("Timing", "fBedHoldSpeed", 2.5f, p), 0.5f, 6.f);
		g_cfg.bedMove = std::clamp(ReadF("Timing", "fBedMoveTime", 0.25f, p), 0.f, 2.f);
		g_cfg.sitKill = ReadI("Assassinate", "bSitKill", 1, p) != 0;
		g_cfg.levelRetries = std::clamp(ReadI("Assassinate", "iLevelRetries", 2, p), 0, 5);
		g_cfg.levelMin = std::clamp(ReadF("Assassinate", "fLevelMin", 4.f, p), 0.f, 200.f);
		g_cfg.sitRange = std::clamp(ReadF("Assassinate", "fSitRange", 110.f, p), 20.f, 300.f);
		g_cfg.sitBehind = std::clamp(ReadF("Assassinate", "fSitBehind", 70.f, p), 10.f, 180.f);
		g_cfg.rtBladeOnly = ReadI("Blade", "bRTBladeOnly", 1, p) != 0;
		g_cfg.ltBlock = ReadI("Combat", "bLTBlock", 1, p) != 0;
		g_cfg.parry = ReadI("Combat", "bParry", 1, p) != 0;
		g_cfg.dualParryOnly = ReadI("Combat", "bDualParryOnly", 0, p) != 0;
		g_cfg.parryWindow = std::clamp(ReadF("Combat", "fParryWindow", 0.3f, p), 0.05f, 1.5f);
		g_cfg.parryLead = std::clamp(ReadF("Combat", "fParryLead", 1.0f, p), 0.f, 3.f);
		g_cfg.parryCooldown = std::clamp(ReadF("Combat", "fParryCooldown", 0.6f, p), 0.f, 5.f);
		g_cfg.parryAngle = std::clamp(ReadF("Combat", "fParryAngle", 75.f, p), 10.f, 180.f);
		g_cfg.parryPower = ReadI("Combat", "bParryPowerAttacks", 1, p) != 0;
		g_cfg.parryShake = ReadI("Combat", "bCameraShake", 1, p) != 0;
		g_cfg.parrySwipe = ReadI("Combat", "bParrySwipe", 1, p) != 0;
		g_cfg.parrySwipeScale = std::clamp(ReadF("Combat", "fParrySwipe", 1.f, p), 0.f, 2.f);
		g_cfg.blockReduce = std::clamp(ReadF("Combat", "fBlockReduce", 0.7f, p), 0.f, 1.f);
		g_cfg.blockStaminaBase = std::max(0.f, ReadF("Combat", "fBlockStaminaBase", 8.f, p));
		g_cfg.blockStaminaMult = std::max(0.f, ReadF("Combat", "fBlockStaminaMult", 1.f, p));
		g_cfg.blockAngle = std::clamp(ReadF("Combat", "fBlockAngle", 75.f, p), 10.f, 180.f);
		g_cfg.blockPose = ReadI("Combat", "bBlockPose", 1, p) != 0;
		g_cfg.blockPoseTime = std::clamp(ReadF("Combat", "fBlockPoseTime", 0.12f, p), 0.01f, 1.f);
		g_cfg.blockPose1P = std::clamp(ReadF("Combat", "f1PBlockPose", 0.45f, p), 0.f, 1.f);
		g_cfg.throwEnable = ReadI("Throw", "bEnable", 1, p) != 0;
		g_cfg.ezioStart = std::clamp(ReadI("Quest", "iEzioStart", 2, p), 0, 3);
		g_cfg.throwMod = ReadI("Throw", "iModifier", 269, p);
		g_cfg.wristMod = ReadI("Throw", "iWristModifier", 268, p);
		g_cfg.padUse = PadOr(ReadI("Throw", "iUseButton", 275, p), 275);   // 3.0.1
		g_cfg.modDTap = std::clamp(ReadF("Throw", "fModifierDoubleTap", 0.f, p), 0.f, 1.f);
		g_cfg.wristDTap = std::clamp(ReadF("Throw", "fWristModifierDoubleTap", 0.f, p), 0.f, 1.f);
		g_cfg.toolKey[0] = ReadI("Throw", "iSelSmoke", 276, p);
		g_cfg.toolKey[1] = ReadI("Throw", "iSelKnife", 277, p);
		g_cfg.toolKey[2] = ReadI("Throw", "iSelCrossbow", 278, p);
		g_cfg.toolKey[3] = ReadI("Throw", "iSelShuriken", 279, p);
		g_cfg.wristKey[0] = ReadI("Throw", "iWristGun", 276, p);
		g_cfg.wristKey[1] = ReadI("Throw", "iWristSleep", 277, p);
		g_cfg.wristKey[2] = ReadI("Throw", "iWristFrenzy", 278, p);
		g_cfg.wristKey[3] = ReadI("Throw", "iWristChute", 279, p);   // 11-26
		g_cfg.modPass = std::clamp(ReadF("Throw", "fModifierHold", 0.3f, p), 0.1f, 2.f);
		g_cfg.starDamage = std::clamp(ReadF("Throw", "fStarDamage", 0.4f, p), 0.f, 5.f);
		g_cfg.starStagger = std::clamp(ReadF("Throw", "fStarStagger", 0.5f, p), 0.f, 1.f);
		g_cfg.starLureRange = std::clamp(ReadF("Throw", "fStarLureRange", 900.f, p), 0.f, 5000.f);
		g_cfg.starLureCount = std::clamp(ReadI("Throw", "iStarLureCount", 2, p), 0, 6);
		g_cfg.throwKb[0] = ReadI("Throw", "iKeyKnife", 0, p);
		g_cfg.throwKb[1] = ReadI("Throw", "iKeySmoke", 0, p);
		g_cfg.throwKb[2] = ReadI("Throw", "iKeySleep", 0, p);
		g_cfg.throwKb[3] = ReadI("Throw", "iKeyFrenzy", 0, p);
		g_cfg.kbWristKey = ReadI("Throw", "iKbWristKey", 47, p);
		g_cfg.kbToolKey = ReadI("Throw", "iKbToolKey", 48, p);
		SKSE::log::info("keyboard bars: the wrist's key {}, the tools' key {}", g_cfg.kbWristKey, g_cfg.kbToolKey);   // 12-19: the MCM's key seen
		g_cfg.kbUseMod = ReadI("Throw", "iKbUseModifier", 42, p);
		g_cfg.kbMouseSelect = std::clamp(ReadF("Throw", "fKbMouseSelect", 60.f, p), 5.f, 1000.f);
		g_cfg.previewEnable = ReadI("HUD", "bPreview", 1, p) != 0;
		g_cfg.previewDelay = std::clamp(ReadF("HUD", "fPreviewDelay", 0.15f, p), 0.f, 1.f);
		g_cfg.previewSize = std::clamp(ReadF("HUD", "fPreviewSize", 1.f, p), 0.3f, 3.f);
		g_cfg.triggerDebounce = std::clamp(ReadF("Throw", "fTriggerDebounce", 0.06f, p), 0.f, 0.3f);
		g_cfg.chordGrace = std::clamp(ReadF("Throw", "fChordGrace", 0.10f, p), 0.f, 0.4f);
		g_cfg.gunEnable = ReadI("Gun", "bEnable", 1, p) != 0;
		g_cfg.gunDamage = std::max(0.f, ReadF("Gun", "fDamage", 150.f, p));
		g_cfg.xbowBonus = std::max(0.f, ReadF("Gun", "fCrossbowBonus", 40.f, p));
		g_cfg.xbowScale = std::clamp(ReadF("Gun", "fCrossbowScale", 0.667f, p), 0.3f, 1.5f);
		g_cfg.gunRange =std::clamp(ReadF("Gun", "fRange", 2000.f, p), 200.f, 12000.f);
		g_cfg.gunCooldown = std::clamp(ReadF("Gun", "fCooldown", 0.5f, p), 0.f, 30.f);
		g_cfg.gunLockTime = std::clamp(ReadF("Gun", "fLockTime", 1.2f, p), 0.05f, 5.f);
		g_cfg.gunArchery = std::clamp(ReadF("Gun", "fArcherySkill", 0.005f, p), 0.f, 0.1f);
		g_cfg.needleAim = std::clamp(ReadF("Gun", "fNeedleAimTime", 0.5f, p), 0.f, 5.f);
		g_cfg.gunStagger = std::clamp(ReadF("Gun", "fStagger", 0.7f, p), 0.f, 1.f);
		g_cfg.killUnarmed = ReadI("Throw", "bKillUnarmed", 1, p) != 0;
		g_cfg.throwSneakKill = ReadI("Throw", "bSneakKill", 0, p) != 0;
		g_cfg.gunTrace = ReadI("Gun", "bTrace", 1, p) != 0;
		g_cfg.gunTraceLines = std::clamp(ReadI("Gun", "iTraceLines", 12, p), 2, 32);
		g_cfg.gunTraceSpread = std::clamp(ReadF("Gun", "fTraceSpread", 30.f, p), 0.f, 300.f);
		g_cfg.gunCone = std::clamp(ReadF("Gun", "fCone", 6.f, p), 0.5f, 45.f);
		g_cfg.gunLoudness = std::clamp(ReadF("Gun", "fLoudness", 100.f, p), 0.f, 200.f);
		g_cfg.gunSmokeScale = std::clamp(ReadF("Gun", "fSmokeScale", 25.f, p), 5.f, 300.f);
		g_cfg.iconEnable = ReadI("HUD", "bEnable", 1, p) != 0;
		g_cfg.iconAlways = ReadI("HUD", "bAlways", 1, p) != 0;
		g_cfg.iconRight = std::clamp(ReadF("HUD", "fRight", 36.f, p), 0.f, 3000.f);
		g_cfg.iconBottom = std::clamp(ReadF("HUD", "fBottom", 170.f, p), 0.f, 3000.f);
		g_cfg.iconSize = std::clamp(ReadF("HUD", "fSize", 72.f, p), 16.f, 300.f);
		g_cfg.throwSpeed = std::clamp(ReadF("Throw", "fSpeed", 1.f, p), 0.25f, 4.f);
		g_cfg.throwHideWeapon = ReadI("Throw", "bHideWeapon", 1, p) != 0;
		g_cfg.throwFree = ReadI("Throw", "bFree", 0, p) != 0;
		g_cfg.throwKnifeDamage = std::max(0.f, ReadF("Throw", "fKnifeDamage", 42.f, p));
		g_cfg.knifeOneHanded = std::clamp(ReadF("Throw", "fKnifeOneHandedSkill", 0.005f, p), 0.f, 0.1f);
		g_cfg.knifeSneakSkill = std::clamp(ReadF("Throw", "fKnifeSneakSkill", 0.005f, p), 0.f, 0.1f);
		g_cfg.throwChargeMult = std::clamp(ReadF("Throw", "fChargeMult", 3.f, p), 1.f, 20.f);
		g_cfg.throwKnifeTap = std::clamp(ReadF("Throw", "fKnifeTapMult", 1.8f, p), 0.1f, 20.f);
		g_cfg.throwSmokeRadius = std::clamp(ReadF("Throw", "fSmokeRadius", 340.f, p), 50.f, 2000.f);
		g_cfg.throwSmokeTime = std::clamp(ReadF("Throw", "fSmokeTime", 10.f, p), 1.f, 30.f);
		g_cfg.throwSmokeDensity = std::clamp(ReadF("Throw", "fSmokeDensity", 1.7f, p), 0.2f, 4.f);
		g_cfg.smokeHidesKill = ReadI("Throw", "bSmokeHidesKill", 1, p) != 0;
		g_cfg.cutDownUnseen = ReadI("SlideCut", "bDownUnseen", 1, p) != 0;     // 12-08
		g_cfg.throwSmokeRange = std::clamp(ReadF("Throw", "fSmokeRange", 1400.f, p), 200.f, 4000.f);
		g_cfg.throwAimDelay = std::clamp(ReadF("Throw", "fSmokeAimDelay", 0.22f, p), 0.08f, 1.f);
		g_cfg.throwTrails = ReadI("Throw", "bTrails", 1, p) != 0;
		g_cfg.riposte = ReadI("Combat", "bRiposte", 1, p) != 0;
		g_cfg.riposteWindow = std::clamp(ReadF("Combat", "fRiposteWindow", 0.4f, p), 0.1f, 2.f);
		g_cfg.riposteDelay = std::clamp(ReadF("Combat", "fRiposteDelay", 0.2f, p), 0.f, 1.5f);
		g_cfg.chain = ReadI("Chain", "bEnable", 1, p) != 0;
		g_cfg.chainDelay = std::clamp(ReadF("Chain", "fDelay", 0.f, p), 0.f, 2.f);
		g_cfg.chainWindow = std::clamp(ReadF("Chain", "fWindow", 0.4f, p), 0.05f, 3.f);
		g_cfg.chainWindowFlick = std::clamp(ReadF("Chain", "fWindowAfterFlick", 0.4f, p), 0.05f, 3.f);
		g_cfg.chainRange = std::clamp(ReadF("Chain", "fRange", 200.f, p), 60.f, 600.f);
		g_cfg.chainMaxHeight = std::clamp(ReadF("Chain", "fMaxHeight", 60.f, p), 10.f, 300.f);
		g_cfg.chainAngleWeight = std::clamp(ReadF("Chain", "fAngleWeight", 1.f, p), 0.f, 20.f);
		g_cfg.chainMax = std::clamp(ReadI("Chain", "iMax", 0, p), 0, 100);
		g_cfg.flick = ReadI("Flick", "bEnable", 1, p) != 0;
		g_cfg.flickSpecial = ReadI("Flick", "bSpecial", 0, p) != 0;
		g_cfg.flickTiming = std::clamp(ReadI("Flick", "iTiming", 1, p), 0, 1);
		g_cfg.flickCrouch = std::clamp(ReadF("Flick", "fCrouch", 8.f, p), 0.f, 25.f);
		g_cfg.flickLean = std::clamp(ReadF("Flick", "fLean", 15.f, p), 0.f, 45.f);
		g_cfg.throwTwist = std::clamp(ReadF("Throw", "fTwist", 22.f, p), 0.f, 60.f);
		g_cfg.throwLean = std::clamp(ReadF("Throw", "fLean", 6.f, p), 0.f, 30.f);
		g_cfg.flickGunChance = std::clamp(ReadF("Flick", "fGunChance", 0.5f, p), 0.f, 1.f);
		g_cfg.kneelDrop = std::clamp(ReadF("Flick", "fKneelDrop", 24.f, p), 0.f, 45.f);
		g_cfg.kneelStep = std::clamp(ReadF("Flick", "fKneelStep", 20.f, p), 0.f, 45.f);
		g_cfg.kneelKnee = std::clamp(ReadF("Flick", "fKneelKnee", 8.f, p), 0.f, 40.f);
		g_cfg.kneelToe = std::clamp(ReadF("Flick", "fKneelToe", 60.f, p), 0.f, 90.f);
		g_cfg.kneelLean = std::clamp(ReadF("Flick", "fKneelLean", 6.f, p), 0.f, 30.f);
		g_cfg.flickHoldMin = std::clamp(ReadF("Flick", "fHoldMin", 0.35f, p), 0.f, 3.f);
		g_cfg.flickLead = std::clamp(ReadF("Flick", "fLead", 0.3f, p), 0.f, 1.f);
		g_cfg.flickStartT = std::clamp(ReadF("Flick", "fStartT", 0.30f, p), 0.f, 0.9f);
		g_cfg.flickSpeed = std::clamp(ReadF("Flick", "fSpeed", 1.6f, p), 0.5f, 4.f);
		g_cfg.flickSpeedL = std::clamp(ReadF("Flick", "fSpeedL", 1.f, p), 0.5f, 3.f);
		g_cfg.flickAnim = ReadI("Flick", "bAnimClip", 1, p) != 0;
		g_cfg.aimWalk = ReadI("Gun", "bAimWalk", 1, p) != 0;
		g_cfg.smpGuard = ReadI("Smp", "bGuard", 1, p) != 0;
		g_cfg.capeHelper = ReadI("Smp", "bCapeHelper", 1, p) != 0;   // 11-26
		g_cfg.capeLiftKnee = std::clamp(ReadF("Smp", "fCapeLiftKnee", 45.f, p), 0.f, 180.f);
		g_cfg.capeLiftSpan = std::clamp(ReadF("Smp", "fCapeLiftSpan", 8.f, p), 1.f, 90.f);
		g_cfg.skirtGuard = ReadI("Smp", "bSkirtGuard", 1, p) != 0;
		g_cfg.smpAirReset = ReadI("Smp", "bAirReset", 0, p) != 0;
		g_cfg.flickMinRange = std::clamp(ReadF("Flick", "fMinRange", 0.f, p), 0.f, 2000.f);
		g_cfg.flickRange = std::clamp(ReadF("Flick", "fRange", 2000.f, p), 200.f, 5000.f);
		g_cfg.flickCone = std::clamp(ReadF("Flick", "fCone", 180.f, p), 10.f, 180.f);
		g_cfg.flickArmCone = std::clamp(ReadF("Flick", "fArmCone", 100.f, p), 0.f, 180.f);
		g_cfg.flickTurnSpeed = std::clamp(ReadF("Flick", "fTurnSpeed", 300.f, p), 60.f, 3000.f);
		g_cfg.flickEssential = std::clamp(ReadI("Flick", "iEssential", 0, p), 0, 1);
		g_cfg.flickCurve = std::clamp(ReadF("Flick", "fCurve", 30.f, p), 0.f, 60.f);
		g_cfg.flickHomingStart = std::clamp(ReadF("Flick", "fHomingStart", 240.f, p), 0.f, 3000.f);
		g_cfg.flickHomingEnd = std::clamp(ReadF("Flick", "fHomingEnd", 900.f, p), 0.f, 5000.f);
		g_cfg.flickFlySpeed = std::clamp(ReadF("Flick", "fFlySpeed", 2800.f, p), 500.f, 8000.f);
		g_cfg.flickGuarantee = ReadI("Flick", "bGuarantee", 1, p) != 0;
		g_cfg.flickCamAfterHit = std::clamp(ReadF("Flick", "fCamAfterHit", 0.3f, p), 0.f, 3.f);
		g_cfg.flickLockTurn = std::clamp(ReadF("Flick", "fLockTurn", 14.f, p), 1.f, 60.f);
		g_cfg.flickCamMax = std::clamp(ReadF("Flick", "fCamMax", 1.5f, p), 0.2f, 5.f);
		g_cfg.flickCamTurn = std::clamp(ReadF("Flick", "fCamTurn", 6.f, p), 1.f, 40.f);
		SKSE::log::info("chain: {} delay {} window {} / {} after a knife, range {} height {} angle weight {} max {} | flick: {} special {} hold {} lead {} "
						"arm {} x{} range {}-{} cone {} arm cone {} turn {} deg/s essential {} curve {} homing {}-{} speed {} guarantee {} cam {} / {} turn {}",
			g_cfg.chain, g_cfg.chainDelay, g_cfg.chainWindow, g_cfg.chainWindowFlick, g_cfg.chainRange, g_cfg.chainMaxHeight, g_cfg.chainAngleWeight,
			g_cfg.chainMax, g_cfg.flick, g_cfg.flickSpecial, g_cfg.flickHoldMin, g_cfg.flickLead, g_cfg.flickStartT, g_cfg.flickSpeed, g_cfg.flickMinRange,
			g_cfg.flickRange, g_cfg.flickCone, g_cfg.flickArmCone, g_cfg.flickTurnSpeed, g_cfg.flickEssential, g_cfg.flickCurve, g_cfg.flickHomingStart,
			g_cfg.flickHomingEnd, g_cfg.flickFlySpeed, g_cfg.flickGuarantee, g_cfg.flickCamAfterHit, g_cfg.flickCamMax, g_cfg.flickCamTurn);
		g_cfg.airKill = ReadI("AirKill", "bEnable", 1, p) != 0;
		g_cfg.airVictimTurns = ReadI("AirKill", "bVictimTurns", 1, p) != 0;
		g_cfg.airMinHeight = std::clamp(ReadF("AirKill", "fMinHeight", 120.f, p), 40.f, 2000.f);
		g_cfg.airRange = std::clamp(ReadF("AirKill", "fRange", 800.f, p), 60.f, 2000.f);
		g_cfg.airRangeBase = std::clamp(ReadF("AirKill", "fRangeBase", 120.f, p), 0.f, 1000.f);
		g_cfg.airRangePerHeight = std::clamp(ReadF("AirKill", "fRangePerHeight", 1.f, p), 0.f, 4.f);
		g_cfg.airLeapMax = std::clamp(ReadF("AirKill", "fMaxLeapTime", 1.2f, p), 0.4f, 2.5f);
		g_cfg.airCone = std::clamp(ReadF("AirKill", "fCone", 75.f, p), 10.f, 180.f);
		g_cfg.icHeadView = ReadI("Camera", "bICHeadView", 1, p) != 0;
		g_cfg.kitEnable = ReadI("KillSets", "bEnable", 1, p) != 0;
		g_cfg.kitPlain = ReadI("KillSets", "bPlain", 1, p) != 0;
		g_cfg.kitDouble = ReadI("KillSets", "bDouble", 1, p) != 0;
		g_cfg.kitThroat = ReadI("KillSets", "bThroat", 1, p) != 0;
		g_cfg.kitTackle = ReadI("KillSets", "bTackle", 1, p) != 0;
		g_cfg.kitQuick = ReadI("KillSets", "bQuick", 1, p) != 0;
		g_cfg.kitRun = ReadI("KillSets", "bRun", 1, p) != 0;
		g_cfg.kitTurn = ReadI("KillSets", "bTurn", 1, p) != 0;
		g_cfg.kitTurnChance = std::clamp(ReadF("KillSets", "fTurnChance", 0.3f, p), 0.f, 1.f);
		g_cfg.kitCreatures = ReadI("KillSets", "bCreatures", 1, p) != 0;
		g_cfg.kitFalmer = ReadI("KillSets", "bFalmer", 1, p) != 0;   // 11-25
		g_cfg.creatureSets = ReadI("KillSets", "bCreatureSets", 1, p) != 0;
		g_cfg.kitLeaning = ReadI("KillSets", "bLeaning", 1, p) != 0;
		g_cfg.kitWallFit = ReadI("KillSets", "bWallFit", 1, p) != 0;
		g_cfg.lure = ReadI("Lure", "bEnable", 1, p) != 0;
		g_cfg.whistleKey = std::clamp(ReadI("Lure", "iWhistleKey", 0x40, p), 0, 0xFF);   // 0 = unbound (the MCM writes -1); 11-21 was 1 = Esc
		g_cfg.whistleTap = std::clamp(ReadF("Lure", "fTapTime", 0.5f, p), 0.1f, 2.f);
		g_cfg.whistleCooldown = std::clamp(ReadF("Lure", "fCooldown", 3.f, p), 0.f, 60.f);
		g_cfg.lureLoudness = std::clamp(ReadI("Lure", "iLoudness", 80, p), 1, 200);
		g_cfg.lureRange = std::clamp(ReadF("Lure", "fRange", 1500.f, p), 100.f, 8000.f);
		g_cfg.lureTime = std::clamp(ReadF("Lure", "fTime", 30.f, p), 1.f, 300.f);
		g_cfg.lureReach = std::clamp(ReadF("Lure", "fReach", 180.f, p), 40.f, 400.f);
		g_cfg.lureCone = std::clamp(ReadF("Lure", "fCone", 100.f, p), 10.f, 180.f);
		g_cfg.whistleCover = ReadI("Lure", "bNeedCover", 1, p) != 0;
		g_cfg.whistleWall = std::clamp(ReadF("Lure", "fWallReach", 70.f, p), 20.f, 300.f);
		g_cfg.lureNotify = ReadI("Lure", "bNotify", 0, p) != 0;
		g_cfg.lureListeners = std::clamp(ReadI("Lure", "iListeners", 8, p), 0, 8);
		SKSE::log::info("lure: {} key {:X} tap < {} s loudness {} range {} for {} s | reach {} cone {}", g_cfg.lure,
			g_cfg.whistleKey, g_cfg.whistleTap, g_cfg.lureLoudness, g_cfg.lureRange, g_cfg.lureTime, g_cfg.lureReach, g_cfg.lureCone);
		SKSE::log::info("combat: rtBladeOnly {} ltBlock {} parry {} window {} cooldown {} angle {} power {} | block -{:.0f}% "
						"stamina {} + {}/pt angle {}", g_cfg.rtBladeOnly, g_cfg.ltBlock, g_cfg.parry, g_cfg.parryWindow,
			g_cfg.parryCooldown, g_cfg.parryAngle, g_cfg.parryPower, g_cfg.blockReduce * 100.f, g_cfg.blockStaminaBase,
			g_cfg.blockStaminaMult, g_cfg.blockAngle);
		SKSE::log::info("assassinate: enable {} range {} cone {} behind {} undetected {} skipEssential {} "
						"skipFollowers {} needSneak {} standingDrawn {} sneakLostSight {} | windup {}-{} x{} stab {} hold {}-{} x{} len {}",
			g_cfg.kill, g_cfg.killRange, g_cfg.killCone, g_cfg.killBehind, g_cfg.killUndetected, g_cfg.essential,
			g_cfg.killSkipFollowers, g_cfg.killNeedSneak, g_cfg.killStandingDrawn, g_cfg.sneakLostSight, g_cfg.windupStart, g_cfg.windupEnd,
			g_cfg.windupSpeed, g_cfg.stabAt, g_cfg.holdStart, g_cfg.holdEnd, g_cfg.holdSpeed, g_cfg.animLength);
		SKSE::log::info("assassinate: skipIfFightingPlayer {} detectedGrace {} combatLostSightTime {} protectKill {} victimReset {} playerUntouchable {} skipGhosts {}", g_cfg.killNotTargeting,
			g_cfg.detectedGrace, g_cfg.combatLostTime, g_cfg.protectKill, g_cfg.victimReset, g_cfg.playerUntouchable, g_cfg.killSkipGhosts);
		SKSE::log::info("air kill: below {}+, out at most min({}, {} + {} x the drop), cone {}, leap at most {:.2f} s", g_cfg.airMinHeight, g_cfg.airRange,
			g_cfg.airRangeBase, g_cfg.airRangePerHeight, g_cfg.airCone, g_cfg.airLeapMax);
		SKSE::log::info("config: enable {} linger {} openHand {} openTime {} bladeAt {} straighten {} wrist {} damage {} "
						"({} + skill*{}, sneak x{} kill {}) reequip {} sound {}",
			g_cfg.enable, g_cfg.linger, g_cfg.openHand, g_cfg.openTime, g_cfg.bladeAt, g_cfg.straighten, g_cfg.wristBend,
			g_cfg.damage, g_cfg.bladeDamage, g_cfg.skillMult, g_cfg.sneakMult, g_cfg.sneakKill, g_cfg.reequip,
			g_cfg.sound);
		BhLoadConfig(p);
		Grapple::LoadConfig(p);   // 11-22
		Chute::LoadConfig(p);     // 11-26
		SlideCut::LoadConfig(p);  // 12-07 (2.1.1)
	}

	// ---- rotation helpers (one consistent matrix<->quaternion pair; slerp in between) -------------------------
	struct Quat
	{
		float w, x, y, z;
	};

	Quat ToQuat(const RE::NiMatrix3& m)
	{
		const auto& e = m.entry;
		Quat q{};
		const float tr = e[0][0] + e[1][1] + e[2][2];
		if (tr > 0.f) {
			float s = std::sqrt(tr + 1.f) * 2.f;
			q = { 0.25f * s, (e[2][1] - e[1][2]) / s, (e[0][2] - e[2][0]) / s, (e[1][0] - e[0][1]) / s };
		} else if (e[0][0] > e[1][1] && e[0][0] > e[2][2]) {
			float s = std::sqrt(1.f + e[0][0] - e[1][1] - e[2][2]) * 2.f;
			q = { (e[2][1] - e[1][2]) / s, 0.25f * s, (e[0][1] + e[1][0]) / s, (e[0][2] + e[2][0]) / s };
		} else if (e[1][1] > e[2][2]) {
			float s = std::sqrt(1.f + e[1][1] - e[0][0] - e[2][2]) * 2.f;
			q = { (e[0][2] - e[2][0]) / s, (e[0][1] + e[1][0]) / s, 0.25f * s, (e[1][2] + e[2][1]) / s };
		} else {
			float s = std::sqrt(1.f + e[2][2] - e[0][0] - e[1][1]) * 2.f;
			q = { (e[1][0] - e[0][1]) / s, (e[0][2] + e[2][0]) / s, (e[1][2] + e[2][1]) / s, 0.25f * s };
		}
		return q;
	}

	RE::NiMatrix3 ToMat(const Quat& q)
	{
		RE::NiMatrix3 m;
		auto& e = m.entry;
		const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
		const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z, wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
		e[0][0] = 1.f - 2.f * (yy + zz);
		e[0][1] = 2.f * (xy - wz);
		e[0][2] = 2.f * (xz + wy);
		e[1][0] = 2.f * (xy + wz);
		e[1][1] = 1.f - 2.f * (xx + zz);
		e[1][2] = 2.f * (yz - wx);
		e[2][0] = 2.f * (xz - wy);
		e[2][1] = 2.f * (yz + wx);
		e[2][2] = 1.f - 2.f * (xx + yy);
		return m;
	}

	RE::NiMatrix3 AxisAngle(RE::NiPoint3 axis, float ang)
	{
		axis.Unitize();
		const float s = std::sin(ang * 0.5f);
		return ToMat({ std::cos(ang * 0.5f), axis.x * s, axis.y * s, axis.z * s });
	}

	RE::NiMatrix3 Slerp(const RE::NiMatrix3& a, const RE::NiMatrix3& b, float t)
	{
		Quat qa = ToQuat(a), qb = ToQuat(b);
		float d = qa.w * qb.w + qa.x * qb.x + qa.y * qb.y + qa.z * qb.z;
		if (d < 0.f) {
			qb = { -qb.w, -qb.x, -qb.y, -qb.z };
			d = -d;
		}
		float ka, kb;
		if (d > 0.9995f) {
			ka = 1.f - t;
			kb = t;
		} else {
			const float th = std::acos(std::min(d, 1.f)), s = std::sin(th);
			ka = std::sin((1.f - t) * th) / s;
			kb = std::sin(t * th) / s;
		}
		Quat q{ ka * qa.w + kb * qb.w, ka * qa.x + kb * qb.x, ka * qa.y + kb * qb.y, ka * qa.z + kb * qb.z };
		const float n = std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
		if (n > 1e-6f)
			q = { q.w / n, q.x / n, q.y / n, q.z / n };
		return ToMat(q);
	}

	// ---- open-hand pose: local rotations of NPC L Finger<f><j>, skeleton_female.nif bind pose (bl_finger_bind.py)
	constexpr float kBindL[15][9] = {
		{ 0.130481f, -0.843689f, -0.520734f, 0.749193f, 0.427911f, -0.505571f, 0.649373f, -0.324163f, 0.687920f },  // LF00
		{ 0.987688f, 0.051059f, 0.147867f, 0.000000f, 0.945235f, -0.326390f, -0.156434f, 0.322372f, 0.933598f },     // LF01
		{ 0.998806f, 0.004261f, 0.048664f, -0.000000f, 0.996188f, -0.087233f, -0.048850f, 0.087128f, 0.994999f },    // LF02
		{ 0.993573f, 0.103985f, -0.044728f, -0.113014f, 0.888795f, -0.444151f, -0.006431f, 0.446352f, 0.894835f },   // LF10
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.964614f, -0.263668f, 0.000000f, 0.263668f, 0.964614f },    // LF11
		{ 1.000000f, -0.000000f, -0.000000f, 0.000000f, 0.967169f, -0.254135f, 0.000000f, 0.254135f, 0.967169f },    // LF12
		{ 0.982430f, 0.185807f, -0.017511f, -0.170610f, 0.856107f, -0.487824f, -0.075649f, 0.482241f, 0.872766f },   // LF20
		{ 1.000000f, -0.000000f, -0.000000f, 0.000000f, 0.956801f, -0.290742f, 0.000000f, 0.290742f, 0.956801f },    // LF21
		{ 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.956845f, -0.290600f, 0.000000f, 0.290600f, 0.956845f },     // LF22
		{ 0.935437f, 0.353240f, 0.013354f, -0.292394f, 0.794430f, -0.532340f, -0.198653f, 0.494066f, 0.846425f },    // LF30
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.947136f, -0.320833f, -0.000000f, 0.320833f, 0.947136f },   // LF31
		{ 1.000000f, -0.000000f, -0.000000f, 0.000000f, 0.976188f, -0.216928f, 0.000000f, 0.216928f, 0.976188f },    // LF32
		{ 0.892947f, 0.445061f, 0.067566f, -0.363033f, 0.800711f, -0.476517f, -0.266180f, 0.400976f, 0.876565f },    // LF40
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.952666f, -0.304020f, 0.000000f, 0.304020f, 0.952666f },    // LF41
		{ 1.000000f, -0.000000f, 0.000000f, 0.000000f, 0.903490f, -0.428609f, -0.000000f, 0.428609f, 0.903490f },    // LF42
	};
	RE::NiMatrix3 g_open[2][15];   // [side][finger*3+joint]
	// NPC L Hand local rotation in the bind pose (straight wrist), skeleton_female.nif; the right one is mirrored
	constexpr float kHandBindL[9] = { 0.067619f, 0.992083f, -0.105828f, -0.997527f, 0.069266f, 0.011962f, 0.019197f, 0.104758f, 0.994312f };
	RE::NiMatrix3 g_handBind[2];
	RE::NiMatrix3 g_handBind1P[2];   // the same from the 1st-person skeleton (read at runtime; 3rd person's until then)
	RE::NiMatrix3 g_open1P[2][15];
	// left-arm bind pose, skeleton_female.nif (tools\bl_arm_bind.py): model-space rotation of the upper arm / forearm,
	// bone directions (joint -> next joint) and the twist bones' local rotations; the right side is mirrored
	constexpr float kUpperModelL[9] = { -0.907319f, -0.077140f, -0.413306f, -0.087384f, 0.996157f, 0.005906f, 0.411262f, 0.041475f, -0.910573f };
	constexpr float kForeModelL[9] = { -0.907319f, 0.105845f, -0.406902f, -0.087384f, 0.899187f, 0.428750f, 0.411262f, 0.424570f, -0.806600f };
	constexpr float kUpperDirL[3] = { -9.4375f, 0.1349f, -20.7920f };
	constexpr float kForeDirL[3] = { -6.5294f, 6.8800f, -12.9433f };
	constexpr float kTwistLocalL[4][9] = {
		{ 0.f, 0.f, 1.f, 0.f, -1.f, 0.f, 1.f, 0.f, 0.f },                                                 // UpperarmTwist1
		{ 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f },                                                  // UpperarmTwist2
		{ 0.000003f, 0.067632f, 0.997710f, -0.000002f, -0.997710f, 0.067632f, 1.f, -0.000002f, -0.000003f },  // ForearmTwist1
		{ 0.000003f, 0.088074f, 0.996114f, -0.000001f, -0.996114f, 0.088074f, 1.f, -0.000001f, -0.000003f },  // ForearmTwist2
	};
	// 1st-person left-arm guard (fists up, like hand-to-hand): h2h_idle.hkx frame 0 (tools\guard_pose.py): local rotations, parents before children
	constexpr const char* kGuardBones[23] = {
		"NPC L Clavicle [LClv]",
		"NPC L UpperArm [LUar]",
		"NPC L UpperarmTwist1 [LUt1]",
		"NPC L UpperarmTwist2 [LUt2]",
		"NPC L Forearm [LLar]",
		"NPC L ForearmTwist1 [LLt1]",
		"NPC L ForearmTwist2 [LLt2]",
		"NPC L Hand [LHnd]",
		"NPC L Finger00 [LF00]",
		"NPC L Finger01 [LF01]",
		"NPC L Finger02 [LF02]",
		"NPC L Finger10 [LF10]",
		"NPC L Finger11 [LF11]",
		"NPC L Finger12 [LF12]",
		"NPC L Finger20 [LF20]",
		"NPC L Finger21 [LF21]",
		"NPC L Finger22 [LF22]",
		"NPC L Finger30 [LF30]",
		"NPC L Finger31 [LF31]",
		"NPC L Finger32 [LF32]",
		"NPC L Finger40 [LF40]",
		"NPC L Finger41 [LF41]",
		"NPC L Finger42 [LF42]",
	};
	constexpr float kGuardL[23][9] = {
		{ -0.267599f, 0.062750f, -0.961485f, 0.355591f, 0.933868f, -0.038020f, 0.895514f, -0.352069f, -0.272216f },   // LClv
		{ 0.372524f, 0.907479f, 0.194186f, -0.353959f, -0.054489f, 0.933672f, 0.857869f, -0.416549f, 0.300912f },   // LUar
		{ -0.000828f, 0.619371f, 0.785098f, -0.000287f, -0.785098f, 0.619371f, 1.000000f, 0.000287f, 0.000828f },   // LUt1
		{ 1.000000f, -0.000000f, 0.000000f, 0.000000f, 0.944785f, 0.327690f, -0.000000f, -0.327690f, 0.944785f },   // LUt2
		{ 0.968448f, 0.222341f, -0.112575f, 0.048767f, 0.273913f, 0.960517f, 0.244398f, -0.935701f, 0.254428f },   // LLar
		{ 0.000342f, 0.360190f, 0.932879f, 0.000064f, -0.932879f, 0.360190f, 1.000000f, -0.000064f, -0.000342f },   // LLt1
		{ 0.000508f, 0.235742f, 0.971816f, 0.000061f, -0.971816f, 0.235742f, 1.000000f, -0.000061f, -0.000508f },   // LLt2
		{ 0.344142f, 0.903641f, -0.254950f, -0.890104f, 0.400406f, 0.217694f, 0.298801f, 0.152014f, 0.942130f },   // LHnd
		{ 0.085923f, -0.781553f, -0.617894f, 0.713102f, 0.481356f, -0.509688f, 0.695775f, -0.396827f, 0.598686f },   // LF00
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.308672f, -0.951169f, 0.000000f, 0.951169f, 0.308672f },   // LF01
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.403475f, -0.914991f, 0.000000f, 0.914991f, 0.403475f },   // LF02
		{ 0.991855f, 0.121706f, -0.037565f, -0.007941f, -0.235265f, -0.971899f, -0.127124f, 0.964281f, -0.232382f },   // LF10
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.061551f, -0.998104f, 0.000000f, 0.998104f, 0.061551f },   // LF11
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, -0.190262f, -0.981733f, 0.000000f, 0.981733f, -0.190262f },   // LF12
		{ 0.982825f, 0.125014f, -0.135741f, -0.096477f, -0.278956f, -0.955445f, -0.157310f, 0.952132f, -0.262104f },   // LF20
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.061551f, -0.998104f, 0.000000f, 0.998104f, 0.061551f },   // LF21
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.061551f, -0.998104f, 0.000000f, 0.998104f, 0.061551f },   // LF22
		{ 0.969121f, 0.087166f, -0.230665f, -0.181461f, -0.381282f, -0.906475f, -0.166962f, 0.920340f, -0.353691f },   // LF30
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.061551f, -0.998104f, 0.000000f, 0.998104f, 0.061551f },   // LF31
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, -0.464464f, -0.885592f, 0.000000f, 0.885592f, -0.464464f },   // LF32
		{ 0.867041f, 0.317674f, -0.383827f, -0.227378f, -0.433182f, -0.872154f, -0.443327f, 0.843467f, -0.303354f },   // LF40
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.061551f, -0.998104f, 0.000000f, 0.998104f, 0.061551f },   // LF41
		{ 1.000000f, 0.000000f, -0.000000f, -0.000000f, -0.606545f, -0.795049f, 0.000000f, 0.795049f, -0.606545f },   // LF42
	};
	RE::NiMatrix3 g_guard[std::size(kGuardBones)];
	// LT held with fists / a spell drawn (the bracer block): the left forearm up in front of the chest - the first 8
	// adxp_shd_blockidle.hkx frame 0 (tools\block_pose.py)
	constexpr float kBlock3P[8][9] = {
		{ -0.292845f, -0.201718f, -0.934640f, 0.085903f, 0.967990f, -0.235831f, 0.952293f, -0.149350f, -0.266143f },   // LClv
		{ 0.428843f, 0.833817f, -0.347624f, 0.366982f, 0.190827f, 0.910445f, 0.825480f, -0.518010f, -0.224161f },   // LUar
		{ 0.000000f, 0.000000f, 1.000000f, -0.000000f, -1.000000f, 0.000000f, 1.000000f, -0.000000f, -0.000000f },   // LUt1
		{ 1.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f },   // LUt2
		{ 0.979167f, -0.149028f, 0.137920f, -0.169196f, -0.223274f, 0.959959f, -0.112267f, -0.963296f, -0.243837f },   // LLar
		{ 0.000077f, 0.067592f, 0.997713f, 0.000003f, -0.997713f, 0.067592f, 1.000000f, -0.000003f, -0.000077f },   // LLt1
		{ 0.000010f, 0.088054f, 0.996116f, 0.000000f, -0.996116f, 0.088054f, 1.000000f, -0.000000f, -0.000010f },   // LLt2
		{ -0.909684f, 0.413420f, -0.039478f, -0.365260f, -0.751215f, 0.549783f, 0.197635f, 0.514548f, 0.834374f },   // LHnd
	};
	// 1st person: the h2h_idle (1P) frame 0 arm; the pose is f1PBlockPose of the way from it to kBlock3P (the full
	// 3rd-person pose puts the fist right in front of the camera)
	constexpr float kBlock1PFrom[8][9] = {
		{ -0.267599f, 0.062750f, -0.961485f, 0.355591f, 0.933868f, -0.038020f, 0.895514f, -0.352069f, -0.272216f },   // LClv
		{ 0.372524f, 0.907479f, 0.194186f, -0.353959f, -0.054489f, 0.933672f, 0.857869f, -0.416549f, 0.300912f },   // LUar
		{ -0.000828f, 0.619371f, 0.785098f, -0.000287f, -0.785098f, 0.619371f, 1.000000f, 0.000287f, 0.000828f },   // LUt1
		{ 1.000000f, -0.000000f, 0.000000f, 0.000000f, 0.944785f, 0.327690f, -0.000000f, -0.327690f, 0.944785f },   // LUt2
		{ 0.968448f, 0.222341f, -0.112575f, 0.048767f, 0.273913f, 0.960517f, 0.244398f, -0.935701f, 0.254428f },   // LLar
		{ 0.000342f, 0.360190f, 0.932879f, 0.000064f, -0.932879f, 0.360190f, 1.000000f, -0.000064f, -0.000342f },   // LLt1
		{ 0.000508f, 0.235742f, 0.971816f, 0.000061f, -0.971816f, 0.235742f, 1.000000f, -0.000061f, -0.000508f },   // LLt2
		{ 0.344142f, 0.903641f, -0.254950f, -0.890104f, 0.400406f, 0.217694f, 0.298801f, 0.152014f, 0.942130f },   // LHnd
	};
	constexpr std::size_t kBlockBones = std::size(kBlock3P);
	RE::NiMatrix3 g_block[2][kBlockBones];   // [3rd / 1st person]
#include "throw_pose.inc"
#include "throw_pinch.inc"   // 11-22 the throwing knife pinched by the blade (pinch_pose.py): kPinchGrip / kPinchHold
#include "throw_flick.inc"   // 11-11 the left-arm backhand flick after a right-blade kill (flick_pose.py)
#include "star_pose.inc"     // 11-22 the star's right backhand in 1st person, the wind-up under the left fist (star_pose.py): kStarR1P

	struct ArmBind
	{
		RE::NiMatrix3 upper, fore, twist[4];
		RE::NiPoint3  upperDir, foreDir;
		RE::NiMatrix3 spine;           // NPC Spine2 (model space, bind): the side pose rides on the torso
		bool          haveSpine = false;
	} g_armBind[2];

	void BuildOpenPose()
	{
		RE::NiMatrix3 ident;
		for (int k = 0; k < 15; ++k) {
			RE::NiMatrix3 l, r;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j) {
					l.entry[i][j] = kBindL[k][i * 3 + j];
					// right hand = left mirrored across X: M * R * M with M = diag(-1, 1, 1)
					r.entry[i][j] = ((i == 0) != (j == 0)) ? -kBindL[k][i * 3 + j] : kBindL[k][i * 3 + j];
				}
			// the bind pose is a relaxed, slightly curled hand; straighten the finger joints (not the knuckle base)
			const bool joint = (k % 3) != 0;
			g_open[0][k] = joint ? Slerp(l, ident, g_cfg.straighten) : l;
			g_open[1][k] = joint ? Slerp(r, ident, g_cfg.straighten) : r;
		}
		auto load = [](const float* m, RE::NiMatrix3& l, RE::NiMatrix3& r) {
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j) {
					l.entry[i][j] = m[i * 3 + j];
					r.entry[i][j] = ((i == 0) != (j == 0)) ? -m[i * 3 + j] : m[i * 3 + j];   // mirrored across X
				}
		};
		load(kUpperModelL, g_armBind[0].upper, g_armBind[1].upper);
		load(kForeModelL, g_armBind[0].fore, g_armBind[1].fore);
		for (int k = 0; k < 4; ++k)
			load(kTwistLocalL[k], g_armBind[0].twist[k], g_armBind[1].twist[k]);
		for (int s = 0; s < 2; ++s) {
			const float m = s == 0 ? 1.f : -1.f;
			g_armBind[s].upperDir = { kUpperDirL[0] * m, kUpperDirL[1], kUpperDirL[2] };
			g_armBind[s].foreDir = { kForeDirL[0] * m, kForeDirL[1], kForeDirL[2] };
		}
		for (std::size_t k = 0; k < kBlockBones; ++k)
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j) {
					g_block[0][k].entry[i][j] = kBlock3P[k][i * 3 + j];
					g_block[1][k].entry[i][j] = kBlock1PFrom[k][i * 3 + j];
				}
		for (std::size_t k = 0; k < kBlockBones; ++k)
			g_block[1][k] = Slerp(g_block[1][k], g_block[0][k], g_cfg.blockPose1P);
		for (std::size_t k = 0; k < std::size(kGuardBones); ++k)
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					g_guard[k].entry[i][j] = kGuardL[k][i * 3 + j];
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j) {
				g_handBind[0].entry[i][j] = kHandBindL[i * 3 + j];
				g_handBind[1].entry[i][j] = ((i == 0) != (j == 0)) ? -kHandBindL[i * 3 + j] : kHandBindL[i * 3 + j];
			}
	}

	// ---- state -----------------------------------------------------------------------------------------------
	enum Side
	{
		kL = 0,
		kR = 1
	};
	constexpr char kTag[2] = { 'L', 'R' };

	struct SideState
	{
		bool   held = false;
		double lastEvent = -1e9;     // last button event while held
		double released = -1e9;      // when the button came up
		double lastOut = -1e9;       // last time the blade was out
		float  open = 0.f;           // hand open weight 0..1
		float  side = 0.f;           // side-pose weight 0..1 (left arm, weapons sheathed)
		float  guard = 0.f;          // 1st-person guard weight 0..1 (left arm, one-handed weapon drawn)
		float  guardCap = 1.f;       // how far toward the guard (a dagger: part way, the full guard crosses the dagger)
		float  block = 0.f;          // bracer-block pose weight 0..1 (left arm, LT held, fists / a spell drawn)
		float  wrist = 0.f;          // wrist bend 0..1 (a damped spring: overshoots a touch, then settles)
		float  wristVel = 0.f;
		bool   bladeOut = false;
		double pressAt = -1e9;       // last press (any)
		double windowAt = -1e9;      // last press that opened a parry window (LT)
	};

	struct PlayerNodes
	{
		RE::NiAVObject* root[2]{};                                  // identity only: 3rd / 1st person roots
		std::vector<RE::NiPointer<RE::NiAVObject>> in[2], out[2];   // [side]
		RE::NiPointer<RE::NiAVObject> finger[2][2][15];             // [root][side][finger*3+joint]
		RE::NiPointer<RE::NiAVObject> hand[2][2];                   // [root][side]; [0][side] also places the sounds
		RE::NiPointer<RE::NiAVObject> upper[2], fore[2];            // 3rd-person upper arm / forearm [side]
		RE::NiPointer<RE::NiAVObject> twist[2][4];                  // UpperarmTwist1/2, ForearmTwist1/2 [side]
		RE::NiPointer<RE::NiAVObject> fore1P[2];                   // 1st-person forearm [side]
		RE::NiPointer<RE::NiAVObject> spine;                       // 3rd-person NPC Spine2
		std::vector<RE::NiPointer<RE::NiAVObject>> in1P[2];         // retracted blades of the 1st-person bracer
		RE::NiPointer<RE::NiAVObject> npcRoot;                     // 3rd person "NPC Root [Root]": the flick's turn (chain_flick.inc)
		RE::NiPointer<RE::NiAVObject> bodyCom, bodySpine[3], bodyLeg[2][3];   // 3rd person COM, Spine..Spine2, [side] thigh / calf / foot: the flick's crouch
		RE::NiPointer<RE::NiAVObject> guard[std::size(kGuardBones)];   // 1st-person left arm, kGuardBones order
		RE::NiPointer<RE::NiAVObject> block3P[kBlockBones];            // 3rd-person left arm, kGuardBones order
		RE::NiPointer<RE::NiAVObject> throwArm[2][std::size(kThrowBones)];   // [root] right arm, kThrowBones order
		RE::NiPointer<RE::NiAVObject> flickArm[2][std::size(kFlickBones)];   // [root] left arm, kFlickBones order (the backhand flick)
		RE::NiPointer<RE::NiAVObject> gunSpine[2];   // 3rd person: Spine1, Spine2
		RE::NiPointer<RE::NiAVObject> gunHead;
		RE::NiPointer<RE::NiAVObject> gunNeck;
		RE::NiPointer<RE::NiAVObject> gunCom;   // 11-21 3rd person: the crossbow's side-on turn
		RE::NiPointer<RE::NiAVObject> throwWeapon[2];                  // [root] the WEAPON node: a drawn right-hand weapon
		RE::NiMatrix3 liftedLocal[2];                              // 1st-person forearm local rotation written last frame
		bool          lifted[2]{};
		RE::NiMatrix3 bentLocal[2][2];                              // hand local rotation written last frame
		bool          bent[2][2]{};
	};

	std::mutex g_mx;   // UpdateAnimation may run off the main thread

	// The texts the player reads: English here. A translation's Data\SKSE\Plugins\HiddenBlade_Strings.ini (UTF-8, key = text,
	// a text in double quotes keeps its leading / trailing spaces) replaces them by key.
	const char* HbTr(const char* a_key, const char* a_en)
	{
		static const std::unordered_map<std::string, std::string> table = [] {
			std::unordered_map<std::string, std::string> t;
			std::ifstream f("Data/SKSE/Plugins/HiddenBlade_Strings.ini", std::ios::binary);
			const auto trim = [](const std::string& a) {
				const auto b = a.find_first_not_of(" \t");
				return b == std::string::npos ? std::string() : a.substr(b, a.find_last_not_of(" \t") - b + 1);
			};
			std::string line;
			while (std::getline(f, line)) {
				if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF && static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
					line.erase(0, 3);
				if (!line.empty() && line.back() == '\r')
					line.pop_back();
				const auto eq = line.find('=');
				if (line.empty() || line[0] == ';' || line[0] == '[' || eq == std::string::npos)
					continue;
				auto v = trim(line.substr(eq + 1));
				if (v.size() >= 2 && v.front() == '"' && v.back() == '"')
					v = v.substr(1, v.size() - 2);
				t[trim(line.substr(0, eq))] = v;
			}
			return t;
		}();
		const auto it = table.find(a_key);
		return it == table.end() || it->second.empty() ? a_en : it->second.c_str();
	}

	// The gadgets (throwing knives, smoke bombs, needles, the hidden gun) and the corner kill unlock with Ezio's second
	// quest (HiddenBlade_Ezio.esp quest 0xC00 completed), or with the MCM's "Craft without Ezio's quest" (global 0x801 = 1)
	bool HbUnlocked()
	{
		static RE::TESQuest*  quest = nullptr;
		static RE::TESGlobal* skip = nullptr;
		static bool           looked = false;
		static bool           noQuests = false;   // without HiddenBlade_Ezio.esp nothing is locked (as its recipes)
		if (!looked) {
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh)
				return false;
			looked = true;
			if (dh->LookupModByName("HiddenBlade_Ezio.esp")) {
				quest = dh->LookupForm<RE::TESQuest>(0xC00, "HiddenBlade_Ezio.esp");
				skip = dh->LookupForm<RE::TESGlobal>(0x801, "HiddenBlade_Ezio.esp");
			} else
				noQuests = true;
			SKSE::log::info("unlock: {}", noQuests ? "HiddenBlade_Ezio.esp not loaded - the gadgets are not locked" :
				fmt::format("Ezio's second quest {}, skip global {}", quest ? "found" : "MISSING", skip ? "found" : "MISSING"));
		}
		const bool on = noQuests || (quest && (quest->IsCompleted() || quest->GetCurrentStageID() >= 200)) || (skip && skip->value >= 1.f);
		// 11-19 its state in the log each time it changes (a report: "the gadgets do nothing" - locked, or something else?)
		static std::atomic<int> said{ -1 };
		if (!noQuests && said.exchange(on ? 1 : 0) != (on ? 1 : 0))
			SKSE::log::info("unlock: the gadgets are {} - Ezio's second quest at stage {}{}, skip global {}", on ? "UNLOCKED" : "LOCKED",
				quest ? static_cast<int>(quest->GetCurrentStageID()) : -1, quest && quest->IsCompleted() ? " (completed)" : "",
				skip ? static_cast<int>(skip->value) : -1);
		return on;
	}

	// 1.2.0: the twin blades' kills (double kills, chained kills, the flick) unlock with Ezio's third quest (HiddenBlade_Ezio.esp
	// quest 0xC40 completed), or with the MCM's "Craft without Ezio's quest"; without HiddenBlade_Ezio.esp nothing is locked
	bool HbUnlocked3()
	{
		static RE::TESQuest*  quest = nullptr;
		static RE::TESGlobal* skip = nullptr;
		static bool           looked = false;
		static bool           noQuests = false;
		if (!looked) {
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh)
				return false;
			looked = true;
			if (dh->LookupModByName("HiddenBlade_Ezio.esp")) {
				quest = dh->LookupForm<RE::TESQuest>(0xC40, "HiddenBlade_Ezio.esp");
				skip = dh->LookupForm<RE::TESGlobal>(0x801, "HiddenBlade_Ezio.esp");
			} else
				noQuests = true;
			SKSE::log::info("unlock: {}", noQuests ? "HiddenBlade_Ezio.esp not loaded - the twin blades' kills are not locked" :
				fmt::format("Ezio's third quest {}, skip global {}", quest ? "found" : "MISSING", skip ? "found" : "MISSING"));
		}
		const bool on = noQuests || (quest && (quest->IsCompleted() || quest->GetCurrentStageID() >= 200)) || (skip && skip->value >= 1.f);
		static std::atomic<int> said{ -1 };
		if (!noQuests && said.exchange(on ? 1 : 0) != (on ? 1 : 0))
			SKSE::log::info("unlock: the twin blades' kills are {} - Ezio's third quest at stage {}{}, skip global {}", on ? "UNLOCKED" : "LOCKED",
				quest ? static_cast<int>(quest->GetCurrentStageID()) : -1, quest && quest->IsCompleted() ? " (completed)" : "",
				skip ? static_cast<int>(skip->value) : -1);
		return on;
	}

	// 2.0.0: HiddenBlade_Ezio.esp not loaded (the installer's "Ezio's quests" unticked) - nothing is locked, the Brotherhood
	// open from the start (with the quests it opens in Ezio's fourth quest, or with "Craft without Ezio's quest")
	bool HbNoQuests()
	{
		static int no = -1;
		if (no < 0) {
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh)
				return false;
			no = dh->LookupModByName("HiddenBlade_Ezio.esp") ? 0 : 1;
		}
		return no == 1;
	}
	SideState  g_side[2];
	PlayerNodes g_nodes;
	struct ThrowRun
	{
		int   clip = -1;   // kThrowClips, -1 = none
		int   item = 0;    // what is thrown (0 knife, 1 smoke, 2 sleep needle, 3 frenzy needle)
		float t = 0.f;
		bool  grabbed = false, released = false;
		bool  thrown = false;     // past the wind-up
		float charge = 0.f;       // how full the wind-up was, 0..1
		float fromT = 0.f;        // the wind-up left early: fading from this moment of the clip
		float blend = 0.f;        // seconds of that fade left
		bool  aim = false;        // the aimed smoke bomb (kThrowClips[2]): held low while Y is, the range on the ground
		float quit = -1.f;        // >= 0: called off (aim cancelled), the arm fading out over kThrowQuit
		bool  flick = false;      // 11-11 the knife flicked at the end of a kill: from fStartT at fSpeed, at its target (chain_flick.inc)
		float speed = 1.f;        // ... the flick's time scale (the overhead one fSpeed, the backhand fSpeedL)
		float in = -1.f;          // >= 0: the flick's arm fading in (it starts mid-clip)
		RE::NiPointer<RE::NiAVObject> held[2];   // [3rd / 1st person] the item's model on the hand, from the grab to the release
	} g_throw;             // under g_mx
	constexpr float kThrowQuit = 0.18f;
	constexpr float kFlickIn = 0.15f;
	constexpr int   kClipFlickL = 3;   // g_throw.clip: the left-arm backhand (kFlickClip, throw_flick.inc), not one of kThrowClips
	constexpr int   kClipFlickR = 4;   // ... the right-arm backhand (kFlickClipR: the right arm's bones, its own grip and knife place)
	const ThrowClip& ThrowClipOf(int a_clip) { return a_clip == kClipFlickL ? kFlickClip : a_clip == kClipFlickR ? kFlickClipR : kThrowClips[a_clip]; }
	// 11-11 the chain kill and the flick (chain_flick.inc). Main thread unless said
	struct ChainRun
	{
		double          armAt = -1.;    // a riposte / chain kill ended: the window may open fDelay after this
		int             count = 0;      // chained kills after the riposte so far
		bool            flicked = false;   // a knife went at the end of that kill: the longer window
		RE::ActorHandle last;           // its victim
		double          until = -1e9;   // the last window closed at
	} g_chain;
	struct FlickRun   // one kill's flick
	{
		int             state = 0;      // 0 waiting for its moment, 1 turning / the arm going, 2 thrown, 3 none this kill
		RE::ActorHandle target, pre;
		float           turn = 0.f, preTurn = 0.f;   // the root's yaw wanted (rad); for the target picked ahead
		double          turnAt = 0., turnDur = 0., armAt = 0., nextPick = 0., nextDiag = 0.;
		bool            armStarted = false;
		bool            released = false;
		int             key = -1;       // the key that started the kill: RT held flicks too when it was RT (LT always does)
		int             clip = 0;       // 0 the overhead knife throw (right arm), kClipFlickL the backhand (left arm, after a right-blade kill)
		bool            after = false;  // iTiming 1: decided as the kill ended - the actor itself turns (no victim to keep in place)
		bool            gun = false;    // the gun branch: the hidden gun from a half kneel, not a knife
		float           heading0 = 0.f; // ... its heading then
		double          releaseAt = 0.; // when the knife is to leave the hand (the chain window opens then)
		bool            turnDone = false;   // 11-12 the kill over: the turn written to its end - the heading is the camera's / the player's again
	} g_flick;
	struct FlickShot   // the knife in the air (outlives the kill: a chain kill may start before it lands)
	{
		bool                 active = false;
		RE::ActorHandle      target;
		RE::ProjectileHandle proj;
		double               releaseAt = -1., eta = -1., hitAt = -1.;
		bool                 resolved = false;
	} g_shot;
	std::atomic<float>  g_flickYaw{ 0.f };       // the 3rd-person skeleton root's yaw now (PoseFingers, under g_mx)
	std::atomic<double> g_flickHitAt{ -1e9 };    // HitSink: a sure knife killed someone
	std::atomic<bool>   g_flickCamOn{ false };   // the camera held on the knife's target (UpdateICView keeps the head view)
	std::atomic<double> g_ltDownAt{ -1e9 };      // LT went down (ChordLT / LTTrack)
	std::atomic<bool>   g_flickGunOn{ false };   // the gun branch from its decision until the arm is down (GunEnd): the left hand is the gun's
	std::atomic<double> g_swipeAt{ -1e9 };       // 11-14 the parry's left-arm swipe started then (parry_swipe.inc)
	std::atomic<bool>   g_flickAnimOn{ false };  // 11-12 the flick's clip has the 3rd-person body (chain_flick.inc FlickAnim): the overlays leave it alone
	std::atomic<double> g_flickAnimStopAt{ -1e9 };   // ... it was stopped for a kill: the killmove waits a moment for the graph to leave the stagger
	std::atomic<bool>   g_flickRedraw{ false };   // 11-12 a cut-short kill's weapons are drawn again only after the flick's clip (the draw turned staggerStart down)
	// has started down (it outlives the gun's own state). The arm comes up a moment after the knees go, holds the aim, the shot, a beat after the recoil
	constexpr double kKneelDown = 0.45, kKneelUpLag = 0.10, kKneelUp = 0.55;
	constexpr double kFlickGunRaiseLag = 0.12, kFlickGunRaise = 0.45, kFlickGunSteady = 0.80;   // the arm from 0.12 over 0.45; the shot not before 0.80
	constexpr float  kFlickGunHold = 0.12f, kFlickGunLower = 0.50f;   // after the recoil, still on the aim; then the arm down over this
	std::atomic<double> g_kneelAt{ -1. }, g_kneelRiseAt{ -1. };
	RE::ActorHandle     g_gunSure;               // the gun branch's shot: who it hits dies (GunApply), main thread
	double              g_gunSureUntil = -1e9;
	std::atomic<double> g_rtDownAt{ -1e9 };      // RT went down (ChordRT / RTTrack)
	std::atomic<int>    g_pressKey{ -1 };        // the key of the last press that went to a kill (AttackButton): kL / kR
	std::atomic<bool>   g_rtHoldEat{ false };    // a kill started with RT: RT's held events are the game's no more until it comes up (no power attack out of it)
	std::atomic<int> g_throwReq{ -1 };   // input -> frame: the item asked for (0 knife, 1 smoke, 2 sleep, 3 frenzy)
	std::atomic<bool> g_thCharging{ false };   // that button still held: the wind-up goes on
	std::atomic<bool> g_thAimHeld{ false };    // the smoke bomb's button (Y) still held, whatever RB does
	// 11-08 RB + ABXY chooses the throwable, LT + RB uses it, LT + RT is the gun: ThrowFilter (input), UpdateChord (gun.inc)
	std::atomic<int>  g_thSel{ 0 };            // the tool chosen (LB + ABXY): 0 knife, 1 smoke, 4 throwing star, 5 crossbow; HB_ThrowSelected keeps it in the save
	std::atomic<int>  g_wristSel{ -1 };        // 11-21 the wrist's (LT + ABX): -1 the gun, 2 sleep needle, 3 frenzy needle; in HB_ThrowSelected too (x 8)
	std::atomic<double> g_hudPingW{ -1e9 };    // when the wrist's was chosen
	// The Brotherhood's members (HB_BrotherhoodMemberFaction 0xA04) less Laura (HiddenBlade_Ezio.esp NPC_ 0xC68): bh::RecruitCountTick, once a second
	std::atomic<int>    g_bhRecruits{ 0 };
	constexpr int       kStarRecruits = 6, kXbowRecruits = 6;
	constexpr int       kGrappleRecruits = 9;
	std::atomic<bool> g_rtNeedleHeld{ false }; // 11-21 LT + RT with a needle chosen: RT still held (the aim goes on; let go = fired)
	constexpr int     kToolOfKey[4] = { 1, 0, 5, 4 };   // toolKey[i] chooses this tool
	constexpr int     kWristOfKey[4] = { -1, 2, 3, 6 };    // wristKey[i] chooses this (11-26: 6 the parachute)
	inline int        WristIdx(int a_w) { return a_w == 2 ? 1 : a_w == 3 ? 2 : a_w == 6 ? 3 : 0; }
	std::atomic<bool> g_ltChord{ false };      // LT is in a chord, until it comes up: not the blade, the block or the game's
	std::atomic<bool> g_chRB{ false };         // RB is taken by LT + RB, until it comes up
	std::atomic<bool> g_chThrowing{ false };   // ... and winding up: LT let go now calls it off
	std::atomic<bool> g_chBlockStop{ false };  // the game's block, started by this LT, to be let go
	std::atomic<bool> g_throwCancel{ false };
	std::atomic<bool> g_thRestart{ false };    // another throwable chosen in the hand: the one there goes back
	std::atomic<bool> g_rtSwallow{ false };    // RT is taken by LT + RT, until it comes up
	std::atomic<bool> g_gunFireReq{ false };
	std::atomic<bool> g_gunCancelReq{ false };
	std::atomic<bool> g_ltRaw{ false }, g_rtRaw{ false };   // as they come, before the debounce
	std::atomic<bool> g_rtNeedle{ false };     // RT went down while a needle was up: swallowed until it comes up
	std::atomic<double> g_ltSeen{ -1e9 }, g_rtSeen{ -1e9 }, g_ltUpAt{ -1e9 }, g_rtUpAt{ -1e9 };
	std::atomic<double> g_hudPing{ -1e9 };     // when the throwable was chosen
	double              g_hudSaid = -1e9;
	RE::TESGlobal*      g_selGlobal = nullptr;
	bool                GunBusy();
	bool                ThrowInGame();
	constexpr float kThrowMinHold = 0.3f, kThrowCross = 0.1f;   // at least this long above the shoulder; the fade into the throw when it was not held to the end
	struct Thrown
	{
		int             item;
		float           charge;
		double          at;
		bool            sure = false;     // the flick's knife: whoever humanoid enemy it hits dies
		RE::ActorHandle target;
		double          expire = 0.;      // ... dropped from the queue after this (a miss on a wall may make no hit event)
		RE::ProjectileHandle proj{};      // 11-22 QA: which one this is (a hit on an actor names none: the one near it is taken)
	};
	std::vector<Thrown> g_thrownQ;   // under g_mx: in the air, oldest first. TESHitEvent says no projectile when it hits an actor, so a hit takes the oldest
	// one caught in the smoke: held where they stand (no walking, no swings), out of the fight, coughing on and on until the cloud is gone
	struct Choke
	{
		RE::ActorHandle who;
		double nextCough = 0.;
		double stopAt = 0.;              // next StopCombat
		bool   held = false;             // our bits are on it now
		bool   hadBlock = false, hadNoAttack = false;   // its own bits before ours: left as they were
		bool   freed = false;            // let go for good this cloud (a kill on it, dead, unloaded)
		double freedAt = -1.;            // let go for a kill at: held again if no killmove came of it
		bool   hostile = false;          // hostile to the player when caught: back into the fight on the player when the cloud is gone
		bool   calmed = false;           // our calm cast on it (ChokeCalm)
		int    stage = 0;                // 0 caught, 1 putting its weapon away, 2 still (its AI off) and coughing
		double stageAt = 0.;
		bool   aiOff = false;            // put on the do-nothing package by us (its own packages back whenever it is let go)
	};
	struct SmokeCloud
	{
		RE::NiPoint3 pos;
		double       until = -1e9;
		double       nextScan = 0.;
		std::vector<Choke> choked;
	} g_smoke;                       // under g_mx
	double g_now = 0.;
	float  g_heading = 0.f;   // player yaw, for the side pose (under g_mx)
	float  g_rescanAcc = 1e9f, g_npcAcc = 0.f, g_bracerAcc = 0.f;
	std::atomic<bool> g_clear{ false };

	RE::BGSKeyword*            g_kw = nullptr;
	RE::BGSSoundDescriptorForm* g_sndOut = nullptr;
	RE::BGSSoundDescriptorForm* g_sndIn = nullptr;
	RE::BGSSoundDescriptorForm* g_sndStab = nullptr;
	RE::BGSSoundDescriptorForm* g_sndDrawKnife = nullptr;
	RE::BGSSoundDescriptorForm* g_sndDrawSmoke = nullptr;
	RE::BGSSoundDescriptorForm* g_sndThrow = nullptr;
	RE::BGSSoundDescriptorForm* g_sndKnifeFlyHit = nullptr;
	RE::BGSSoundDescriptorForm* g_sndKnifeHit = nullptr;
	RE::BGSSoundDescriptorForm* g_sndNeedleHit = nullptr;
	RE::TESObjectWEAP* g_throwBow = nullptr;

	// 12-25 (a player: "the knives drop a lot"): what the player launches off a bow gets the power of the last bow draw (Projectile::Launch);
	// with none it is the least there is, fArrowMinPower - a slow arrow (with the game's own settings 0.14 of its speed), and one with
	// little power falls (fArrowWeakGravity: 1.14 times gravity on a projectile whose own is 0). A bow mod's settings had hidden it here.
	// So: full power, and the speed we mean, whatever the settings are. Right after the launch: the engine works the velocity out from
	// these when the model is there (the projectile manager's next update). a_speed: units a second. The engine's sum: the base's speed x the
	// power's part (1 at full power) x the bow's (0.7 at the hidden bows' speed 1) x speedMult. No virtual asked: their places may move with
	// a game version. Main thread
	constexpr float kHiddenBowPart = 0.7f;
	constexpr float kThrowFlySpeed = 3330.f;   // the knife's and the star's, as they flew where they were tuned
	constexpr float kGunFlySpeed = 4160.f;     // the gun's
	void FlyStraight(const RE::ProjectileHandle& a_h, float a_speed)
	{
		auto  pp = a_h.get();
		auto* p = pp.get();
		auto* base = p && p->GetBaseObject() ? p->GetBaseObject()->As<RE::BGSProjectile>() : nullptr;
		if (!base || base->data.speed < 1.f)
			return;
		auto&       rt = p->GetProjectileRuntimeData();
		const float power = rt.power;
		rt.power = 1.f;
		rt.speedMult = a_speed / (base->data.speed * kHiddenBowPart);
		HB_DEBUG("flight: power {:.2f} -> 1, speed x{:.3f} for {:.0f} a second", power, rt.speedMult, a_speed);
	}
	RE::TESAmmo*       g_throwAmmo[5]{};
	RE::BGSProjectile* g_throwProj[5]{};
	RE::TESObjectMISC* g_throwMisc[5]{};
	RE::BGSExplosion*  g_smokeExpl = nullptr;
	RE::SpellItem*     g_smokeCalm = nullptr;   // HB_SmokeCalm: 30 s calm, cast once on whoever the cloud catches
	RE::TESBoundObject* g_smokeFx = nullptr;    // HB_SmokeFX: the movable static that shows the cloud
	RE::BGSSoundDescriptorForm* g_sndSmokeBurst = nullptr;
	RE::BGSSoundDescriptorForm* g_sndSmokeHiss = nullptr;
	RE::BGSSoundDescriptorForm* g_sndCoughM = nullptr;
	RE::BGSSoundDescriptorForm* g_sndCoughF = nullptr;
	RE::TESIdleForm*   g_coughIdle = nullptr;
	RE::SpellItem*     g_needleSpell[2]{};
	RE::BGSSoundDescriptorForm* g_sndKillBG = nullptr;
	RE::BGSSoundDescriptorForm* g_sndKillGround = nullptr;
	RE::BGSSoundDescriptorForm* g_sndKillAir = nullptr;
	RE::BGSSoundDescriptorForm* g_sndVanShove = nullptr;      // 11-21 the running kills: Skyrim.esm NPCKillShove (0E0D24) ...
	RE::BGSSoundDescriptorForm* g_sndVanBodyfall = nullptr;   // ... and NPCKillBodyfall (0DAB80), the vanilla killmoves' own
	RE::SpellItem*              g_airSpell[2] = {};
	RE::SpellItem*              g_airBackSpell[2] = {};
	RE::TESIdleForm*            g_airIdle = nullptr;
	RE::BGSSoundDescriptorForm* g_sndDeflect = nullptr;
	RE::BGSSoundDescriptorForm* g_sndBlockHit = nullptr;
	RE::BGSSoundDescriptorForm* g_sndDeflectHeavy = nullptr;
	RE::BGSSoundDescriptorForm* g_sndWhistle = nullptr;
	RE::BGSSoundDescriptorForm* g_sndSwing = nullptr;        // 11-25 HB_Swing: the blade swung (the player's weaponSwing / weaponLeftSwing, that blade out)
	RE::BGSSoundDescriptorForm* g_sndBladeHit = nullptr;     // 11-25 HB_BladeHit: the blade hits someone in a fight (was the stab's)
	RE::BGSSoundDescriptorForm* g_sndBladeClash = nullptr;   // 11-25 HB_BladeClash: the blade blocked (the metal clash's files + blade on a weapon)
	RE::BGSSoundDescriptorForm* g_sndXbowFire = nullptr;     // 11-25 HB_XbowFire: the wrist crossbow's shot (was Dawnguard's crossbow's)
	RE::BGSSoundDescriptorForm* g_sndXbowHit = nullptr;      // 11-25 HB_XbowHit: its bolt in someone
	RE::BGSSoundDescriptorForm* g_sndXbowReload = nullptr;   // 11-30 HB_XbowReload: its reload (Dawnguard's file; their record's perk condition never passed)
	RE::TESQuest*               g_lureQuest = nullptr;
	RE::TESBoundObject*         g_xmarker = nullptr;
	RE::TESIdleForm*            g_killIdle = nullptr;
	RE::TESIdleForm*            g_shortAIdle = nullptr;   // the quick sets (KitClip::slot 1)
	RE::TESIdleForm*            g_frontIdle = nullptr;
	enum KillType
	{
		kBack = 0,
		kFront = 1,
		kBed = 2,
		kSit = 3,
		kAir = 4,       // the air kill, landing in front of the victim (it falls back, face up)
		kAirBack = 5    // ... landing on its back (it is pushed forward onto its face): build_air_back.py
	};
	bool IsAir(int type) { return type == kAir || type == kAirBack; }
	// the air kill (build_air.py v4, 2.83 s): the blade into the throat on impact (f7), in while they go down, drawn out
	// f40-44. The victim's reference is the player's (it is neither moved nor turned): the body starts 42 in front of it
	// (kAirStartFwd < 0: against the player's facing) and 152 up, and ends standing 13 behind where it stood
	constexpr float kAirStabAt = 0.23f, kAirRetractAt = 1.47f, kAirLength = 2.83f;
	constexpr float kAirBackStabAt = 0.67f;   // from behind the blade reaches the nape at f19-21 (read off the clip)
	// up again (frame 67: head 104 of 114): the rest of the clip (hands down to the hips, build_air.py v7) at kAirTailSpeed.
	// Not cut there: the victim's half of the paired idle went with it - dead on the ground it stood up into its default
	// pose (alive, the reset stood it up and killed it standing). The clip's own end lays it down / kills it
	constexpr float kAirStoodAt = 2.23f, kAirTailSpeed = 2.5f;
	constexpr float kAirStartFwd = -42.f, kAirStartUp = 152.f, kAirEndFwd = 13.f;
	// the front clip (shortb, 2.67 s): stab in at 0.2-0.5 s, held to 1.33 s (the victim slumps after that), the
	// hidden-blade version draws out at 1.33-1.5 s
	constexpr float kFrontStabAt = 0.45f, kFrontRetractAt = 1.36f, kFrontLength = 2.67f;
	// a sleeper: the player plays a vampire-feed clip (Skyrim.esm *_Loose idles, no conditions) that OAR swaps, under
	// lean over, the blade in, held, drawn out, the feed's own long lean and standing up. The sleeper is not touched
	// (it keeps its sleep pose; dead, the bed's own death pose). Variant = bedroll * 2 + back. Placement in the
	// sleeper's 3D root frame (x across the bed, y along it; a sleeper lies on its left side, chest toward -x): the
	// player root sits (x, y) from the sleeper's Spine2 and faces +x (front) / -x (back)
	struct BedClip
	{
		RE::FormID  idle;
		float       x, y;
		float       stab, retract, fastStart, fastEnd, length;
		const char* name;
	};
	// 12-07 (2.1.1) rows 4 / 5: the ground pin on its back / on its face (pin_table.inc): the same bedroll feed idles, swapped by the pin's
	// own OAR markers (HB_KitPin L / R, Kit_pin_*), placed by kPinRows (PlanGroundKill), no fast part. Rows 6 / 7: the one-knee side stab,
	// the same idles under its own markers (HB_KitSide L / R, Kit_side_*), placed by kSideRows
#include "pin_table.inc"
	constexpr int     kBedPin = 4;
	constexpr int     kBedSide = 6;
	constexpr int     kBedClipCount = 8;
	constexpr BedClip kBedClips[kBedClipCount] = {
		{ 0x02361F, -77.0f - 4.5f, -9.1f + 22.0f, 0.73f, 1.20f, 1.87f, 3.00f, 4.33f, "bed, front" },
		{ 0x023621, 77.3f - 4.5f, -3.8f + 22.0f, 0.87f, 1.33f, 2.00f, 3.00f, 4.33f, "bed, back" },
		{ 0x023622, -53.7f - 3.6f, 6.2f + 25.3f, 1.17f, 1.63f, 2.30f, 3.67f, 5.00f, "bedroll, front" },
		{ 0x023623, 60.8f - 3.6f, 7.2f + 25.3f, 1.43f, 1.90f, 2.57f, 4.00f, 5.33f, "bedroll, back" },
		{ 0x023622, 0.f, 0.f, kPinStab, kPinRetract, 0.f, 0.f, kPinLength, "pin, on its back" },
		{ 0x023623, 0.f, 0.f, kPinStab, kPinRetract, 0.f, 0.f, kPinLength, "pin, on its face" },
		{ 0x023622, 0.f, 0.f, kSideStab, kSideRetract, 0.f, 0.f, kSideLength, "side stab, on its back" },
		{ 0x023623, 0.f, 0.f, kSideStab, kSideRetract, 0.f, 0.f, kSideLength, "side stab, on its face" },
	};
	RE::TESIdleForm* g_bedIdle[kBedClipCount] = {};
	constexpr RE::FormID kPinSpellID[2] = { 0x969, 0x96B };   // HB_KitPinLSpell / HB_KitPinRSpell (MGEF 0x968 / 0x96A, esp_add_pin_markers.py)
	RE::SpellItem*       g_pinSpell[2] = {};
	constexpr RE::FormID kSideSpellID[2] = { 0x96D, 0x96F };   // HB_KitSideLSpell / HB_KitSideRSpell (MGEF 0x96C / 0x96E)
	RE::SpellItem*       g_sideSpell[2] = {};
	// the ground kill's style (the pin flag carried to the start): 0 none, 1 the ride, 2 the side stab
	constexpr int kGroundNone = 0, kGroundRide = 1, kGroundSide = 2;
	// someone seated: the same feed idle (VampireFeedingBedLeft), swapped by OAR under HB_*SitKillFX for the
	// over the chair back, one hand over the mouth, the blade drawn across the throat. Placement per blade hand in the
	// seated one's 3D root frame: the player root sits (x, y) from its neck, turned yaw degrees (counter-clockwise)
	// from its facing. The clip holds the 2.5 s vanilla scene on the feed clip's 4.33 s of frames: played kSitSpeed fast
	struct SitClip
	{
		float yaw, x, y;
	};
	constexpr SitClip kSitClips[2] = { { 30.f, 20.82f, -76.72f }, { -30.f, -20.82f, -76.72f } };   // kL, kR
	constexpr float kSitCut = 1.56f, kSitRetract = 1.96f, kSitLength = 4.33f, kSitSpeed = 1.7333f;
	RE::SpellItem* g_sitSpell[2] = {};

	bool FurnitureKill(int type) { return type == kBed || type == kSit; }

	// where our clips put the victim, relative to the player (their '2_' track: x right, y ahead of the player's
	// reference, z; its turn): read off the installed hkx files (10-31). The front kill's victim comes 8 closer at
	// 1.0-1.33 s (the clip's own pull)
	struct PairPin
	{
		float x, y0, y1, t0, t1, z, yaw;
	};
	// slot: the DLL plays g_killIdle and the clip's own '2_' says how the victim stands. They have no warp and no first-person
	// clip (first person they play from the head, ICHead). A creature's clip takes its own idle (below)
	struct KitClip
	{
		float       stab, stab2, retract, length;
		float       reach;     // how far ahead of the player's root the victim's body gets in the clip (the room it needs)
		PairPin     pin;       // the right-blade clip's (the left one is the mirror)
		const char* name;
		int         slot = 0;  // 0 the backstab's (pa_1HMKillMoveBackStab, its kill at 2.26 s), 1 ShortA's (pa_1HMKillMoveShortA, its kill at 0.93 s)
	};
	enum Kit
	{
		kKitNone = -1,
		kKitDoubleBack = 0, kKitDoubleFront, kKitThroatBack, kKitThroatFront, kKitTackleBack, kKitTackleFront,
		kKitTurnStdAway, kKitTurnDoubleAway, kKitTurnThroatAway, kKitTurnStdFace, kKitTurnDoubleFace, kKitTurnThroatFace,
		kKitQuickThroatFront, kKitQuickThroatBack,   // the quick throat slash (ShortA's slot), 11-11
		kKitDualRipJaw, kKitDualRipChest,            // 11-17 the ripostes with both blades (front only; build_dualrip.py, kDualRip* in kit_table.inc)
		kKitRunShoveFront, kKitRunShoveBack,         // 11-21 the running kills (build_run.py, run_kit.inc): shoved off the blade (ShortA's slot) ...
		kKitRunCarryFront, kKitRunCarryBack,         // ... carried two steps on it and driven down (the backstab's); the DLL moves the player
		kKitCount,
		kKitCreature = kKitCount   // + (kind: 0 draugr, 1 falmer) * 2 + (back ? 1 : 0)
	};
#include "kit_table.inc"
#include "run_kit.inc"
	static_assert(kKitRunCarryBack - kKitRunShoveFront + 1 == kRunKitCount);
	bool IsRunKit(int kit) { return kit >= kKitRunShoveFront && kit <= kKitRunCarryBack; }
	// (run_kit.inc), the player still running; its victim (down by then) killed as it lies
	float RunRelease(int kit) { return IsRunKit(kit) ? kRunInfo[kit - kKitRunShoveFront].release : 0.f; }
	constexpr RE::FormID kKitSpellBase = 0x8B1;      // HB_Kit<clip><hand> SPEL: + (clip * 2 + side) * 2 - the first 12 sets
	constexpr RE::FormID kKitSpellBase2 = 0x931;      // set 12 on: + ((clip - 12) * 2 + side) * 2 (the old formula ran into the creature markers)
	constexpr RE::FormID kKitSpellBase3 = 0x951;      // 11-17 set 14 on: + ((clip - 14) * 2 + side) * 2 (0x938-0x94D are the push double kill's and the flick's)
	constexpr RE::FormID KitSpellID(int i, int h)
	{
		if (i >= 14)
			return kKitSpellBase3 + static_cast<RE::FormID>(((i - 14) * 2 + h) * 2);
		return i < 12 ? kKitSpellBase + static_cast<RE::FormID>((i * 2 + h) * 2) : kKitSpellBase2 + static_cast<RE::FormID>(((i - 12) * 2 + h) * 2);
	}
	// 11-17 the both-blade ripostes: the other blade springs out at kDualRipPop, a blade-in sound at each kDualRipSounds from its hand
	static_assert(kKitDualRipChest - kKitDualRipJaw + 1 == kDualRipCount);
	bool IsDualRip(int kit) { return kit >= kKitDualRipJaw && kit <= kKitDualRipChest; }
	constexpr RE::FormID kCreatureSpellBase = 0x8E1;  // + ((back ? 1 : 0) * 2 + side) * 2
	constexpr RE::FormID kCreatureIdleID[2] = { 0x0F4664, 0x0F4666 };   // pa_KillMoveDraugrShortA, pa_KillMove1HMFalmerA (Skyrim.esm)
	RE::SpellItem*   g_kitSpell[kKitCount][2] = {};
	RE::SpellItem*   g_creatureSpell[2][2] = {};
	RE::TESIdleForm* g_creatureIdle[2] = {};
	// mirrored; B plays a vanilla victim half beside them. One marker for both, OAR Dual_throat
	constexpr int kKitDual = kKitCreature + 4;
#include "dual_clip.inc"
	RE::SpellItem*   g_dualSpell = nullptr;
	// the high double kill's clip (air_dual.inc, build_air_dual.py): player + A, not mirrored; B posed by the DLL. OAR Dual_air
	constexpr int kKitAirDual = kKitCreature + 5;
#include "air_dual_clip.inc"
	RE::SpellItem*   g_airDualSpell = nullptr;
	RE::SpellItem*   g_airDualBSpell = nullptr;   // the high double kill's B: its stagger swapped for its clip (OAR Dual_B_air)
#include "air_dual_B_clip.inc"   // kAirDualBMarkerID, kAirDualBStaggerKillAt
	// the double kill from the front (both facing the player): its own clip and marker (kDual*F in dual_clip.inc, OAR Dual_throat_front)
	constexpr int kKitDualFront = kKitCreature + 6;
	RE::SpellItem*   g_dualSpellF = nullptr;
	RE::SpellItem*   g_flickAnimSpell[6] = {};   // 11-12 the flick as clips: [L knife, R knife, gun] + 3 sneaking (MGEF 0x940 + 2 i, OAR Flick_*)
	RE::SpellItem*   g_dualBSpell[2] = {};   // the double kill's B (from behind, front): its stagger swapped for its clip (OAR Dual_B_back / _front)
	// 11-11 the push double kill: the two throat stabs, then both shoved down - from behind face down ahead, from the front onto their backs
	// (kDualPush* in dual_push_clip.inc, build_dual_push.py; OAR Dual_push / Dual_push_front, B: Dual_B_push_back / Dual_B_push_front)
	constexpr int kKitDualPush = kKitCreature + 7;
	constexpr int kKitDualPushFront = kKitCreature + 8;
#include "dual_push_clip.inc"
	constexpr float kDualPushRoom = 140.f, kDualPushRoomF = 140.f;   // clear, level ground ahead of both (DualFitRoom): they go down along the player's facing
	RE::SpellItem*   g_dualPushSpell[2] = {};    // A's marker (from behind, front)
	RE::SpellItem*   g_dualPushBSpell[2] = {};   // B's
	bool IsCreatureKit(int kit) { return kit >= kKitCreature && kit < kKitDual; }
	bool IsGroundDual(int kit) { return kit == kKitDual || kit == kKitDualFront || kit == kKitDualPush || kit == kKitDualPushFront; }
	// (pa_1HMKillMoveDraugrA's slot, 4 s) / a falmer (pa_1HMKillMove1HMFalmerC's, 2.5 s), swapped in by the set's own marker (its OAR folder
	// has the creature's file too). kit = kKitCSet + kind * kCreatureSetCount + set
#include "creature_sets.inc"
	constexpr int kKitCSet = kKitDualPushFront + 1;
	bool IsCreatureSet(int kit) { return kit >= kKitCSet && kit < kKitCSet + 2 * kCreatureSetCount; }
	int  CSetSet(int kit) { return (kit - kKitCSet) % kCreatureSetCount; }
	int  CSetKind(int kit) { return (kit - kKitCSet) / kCreatureSetCount; }
	RE::TESIdleForm* g_creatureSetIdle[2] = {};
	// (HiddenBlade Corner Stand), that clip playing; out of it up to fCoverGrace still counts). A kill from cover takes the plain front / back
	// stab - never a set or the double kill - and after the stab the player and the victim are moved back to the cover spot. Every other kill
	// keeps the sets. Read off OAR's Animations API (as WaitSit v1.2: OpenAnimationReplacer.dll RequestPluginAPI_Animations, vtable slot 0 =
	// GetCurrentReplacementAnimationInfo(hkbClipGenerator*), five BSStrings) for each active clip of the player's graphs, main thread
	namespace Cover
	{
		struct Info
		{
			RE::BSString path, project, variant, subMod, replacer;
		};
		static_assert(sizeof(RE::BSString) == 0x10 && sizeof(Info) == 0x50);
		struct OARVersion
		{
			std::uint16_t v[4];
		};
		using Request_t = void* (*)(std::uint8_t, const char*, OARVersion);
		using GetInfo_t = Info* (*)(void*, Info*, RE::hkbClipGenerator*);
		void*               api = nullptr;
		bool                tried = false;
		std::atomic<double> seen{ -1e9 };   // g_now the player was last in a cover clip
		bool                in = false;
		std::vector<std::string> keys;

		std::string Lower(std::string a_s)
		{
			for (auto& c : a_s)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return a_s;
		}
		// the cover replacement playing on the player, empty = none
		std::string Playing(RE::PlayerCharacter* pc)
		{
			if (!tried) {
				tried = true;
				auto* dll = GetModuleHandleA("OpenAnimationReplacer.dll");
				auto* req = dll ? reinterpret_cast<Request_t>(GetProcAddress(dll, "RequestPluginAPI_Animations")) : nullptr;
				if (req)
					api = req(0, "HiddenBlade", OARVersion{ { 1, 2, 0, 0 } });
				std::string all = Lower(g_cfg.coverKeys);
				for (std::size_t a = 0; a < all.size();) {
					auto b = all.find(',', a);
					if (b == std::string::npos)
						b = all.size();
					auto k = all.substr(a, b - a);
					while (!k.empty() && k.front() == ' ') k.erase(k.begin());
					while (!k.empty() && k.back() == ' ') k.pop_back();
					if (!k.empty())
						keys.push_back(k);
					a = b + 1;
				}
				SKSE::log::info("cover: OAR Animations API {}, cover replacers '{}'", api ? "found" : "NOT found - no cover kills", g_cfg.coverKeys);
			}
			if (!api || keys.empty())
				return {};
			RE::BSAnimationGraphManagerPtr manager;
			if (!pc->GetAnimationGraphManager(manager) || !manager)
				return {};
			static const std::uintptr_t vtClip = REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
			const auto fn = reinterpret_cast<GetInfo_t>((*reinterpret_cast<void***>(api))[0]);
			for (auto& graph : manager->graphs) {
				auto* behavior = graph ? graph->behaviorGraph : nullptr;
				if (!behavior || !behavior->activeNodes)
					continue;
				for (auto& node : *behavior->activeNodes) {
					auto* n = node.nodeClone ? node.nodeClone : node.nodeTemplate;
					if (!n || *reinterpret_cast<const std::uintptr_t*>(n) != vtClip)
						continue;
					alignas(8) std::byte buf[sizeof(Info)]{};
					auto* info = reinterpret_cast<Info*>(buf);
					fn(api, info, static_cast<RE::hkbClipGenerator*>(static_cast<RE::hkbGenerator*>(n)));   // constructs all five
					std::string text;
					for (auto* s : { &info->replacer, &info->subMod, &info->path })
						if (!s->empty())
							text += std::string(text.empty() ? "" : " | ") + s->c_str();
					std::destroy_at(info);
					if (text.empty())
						continue;
					const auto low = Lower(text);
					for (auto& k : keys)
						if (low.find(k) != std::string::npos)
							return text;
				}
			}
			return {};
		}
		void Update(RE::PlayerCharacter* pc)   // every frame (not while a kill runs: its decision is taken when it is armed)
		{
			if (!g_cfg.cornerReturn || !HbUnlocked())
				return;
			const auto what = Playing(pc);
			if (!what.empty())
				seen = g_now;
			if (in != !what.empty()) {
				in = !what.empty();
				SKSE::log::info("cover: {}{}", in ? "in - " : "out", what);
			}
		}
		bool Recent() { return g_cfg.cornerReturn && HbUnlocked() && g_now - seen.load() <= g_cfg.cornerGrace; }
	}
	bool         g_coverKill = false;   // main thread: set by the pending kill around its StartKill (a kill armed in cover)
	RE::NiPoint3 g_coverAt;
	const KitClip& KitOf(int kit)
	{
		switch (kit) {
		case kKitDual:          return kDualClip;
		case kKitDualFront:     return kDualClipF;
		case kKitDualPush:      return kDualPushClip;
		case kKitDualPushFront: return kDualPushClipF;
		case kKitAirDual:       return kAirDualClip;
		default:                return IsCreatureSet(kit) ? kCreatureSetClips[CSetKind(kit)][CSetSet(kit)] : IsCreatureKit(kit) ? kCreatureClips[kit - kKitCreature] : kKitClips[kit];
		}
	}
	constexpr double kQuickPopAt = 0.267;   // 11-11 the quick throat slash: the blade springs out as the swing starts (build_slash.py 'pop'), not from the start
	float DualPopAtOf(int kit)   // the ground double kills: both blades spring out with the thrust
	{
		return kit == kKitDualFront ? kDualPopAtF : kit == kKitDualPush ? kDualPushPopAt : kit == kKitDualPushFront ? kDualPushPopAtF : kDualPopAt;
	}
	RE::SpellItem*              g_killSpell[2] = {};   // OAR markers: left = mirrored, right = vanilla side
	RE::BGSKeyword*             g_kwNPC = nullptr;
	RE::BGSKeyword*             g_kwGhost = nullptr;   // 11-30 ActorTypeGhost

	struct KillState
	{
		bool            active = false;
		RE::ActorHandle target;
		int             side = 0;
		double          start = 0.;
		bool            stabbed = false;
		double          animT = 0.;    // position in the (unwarped) animation
		bool            sheatheAfter = false;   // we drew the weapons for this kill
		bool            sheathed = false;       // started with weapons sheathed: reset the graph afterwards
		bool            magic = false;          // started with a spell drawn: the killmove leaves a 1H fist stance
		bool            knockout = false;       // essential target: it goes down in bleedout, it does not die
		RE::TESFaction* crime = nullptr;        // the victim's crime faction when killing it is a crime (non-enemy)
		std::uint32_t   goldBefore = 0;         // the player's bounty with it before the kill
		bool            smoked = false;         // 12-08 in the smoke bomb's cloud at that moment (bSmokeHidesKill): nobody saw it
		bool            retracted = false;      // the blade was drawn out of the body: it goes back in
		int             type = kBack;
		int             bed = 0;                // kBed: the kBedClips variant
		bool            placed = false;         // kBed: the player has reached the bedside spot
		RE::NiPoint3    moveFrom, moveTo;       // kBed / kSit: the slide onto the spot
		float           moveTime = 0.25f;       // 12-07 (2.1.1) s of that slide (fBedMoveTime; the pin's spot may be further: up to 0.4)
		float           headFrom = 0.f, headTo = 0.f;
		float           bedDmg = 0.f;           // kBed, bOneHitKill = 0: the stab's damage when it does not kill
		bool            floor = false;          // 11-19 kBed on one that was getting up: kept down until the stab, seen (a fight's kill), a ragdoll when dead
		bool            rising = false;         // 12-08 b floor: it was getting up (a fight's kill); floor alone (lying): kept down, unseen as before
		bool            killed = false;         // kBed: the stab already killed / hurt the sleeper
		bool            redraw = false;         // kBed: we sheathed the weapons for it: draw them again afterwards
		bool            pin = false;            // our clip (the OAR marker on both): the victim held on its paired spot
		bool            checked = false;        // the victim was seen in the killmove (or the kill was cut short)
		bool            pinStarted = false;
		RE::NiPoint3    pinFrom;                // where the victim was when the killmove started (eased off over kPinEase)
		float           pinFromYaw = 0.f;
		bool            pinAdjSet = false;      // 11-13: the engine's own offset off the measured spot (the player's frame), learned once
		float           pinAdjX = 0.f, pinAdjY = 0.f;
		int             putBacks = 0;
		bool            weapon = false;        // riposte with the right hand's weapon: the vanilla clip, no blade
		bool            ownIdle = false;        // ... that weapon's own vanilla killmove (WeaponKillIdle): its graph says when it hits / ends
		RE::NiPoint3    airEnd;                 // kAir: where the clip leaves the body standing (the player goes there at the end)
		int             kit = kKitNone;         // one of the kill sets
		bool            stabbed2 = false;       // its second stab went in
		int             ripNext = 1;            // 11-17 a both-blade riposte: its next blade-in sound (kDualRipSounds; the first is the stab's)
		bool            riposte = false;        // 11-11: a riposte's kill (the chain window after it)
		bool            chain = false;          // ... a chained one
		bool            flickSlow = false;      // a quick set with a knife flicked at its end: its tail at kFlickQuickTail, not x3
		bool            runInit = false;        // 11-21 a running kill (IsRunKit): where it began and the facing then (the move is off them)
		RE::NiPoint3    runFrom;
		float           runHeading = 0.f;
		int             runSounds = 0;          // ... its shove (1) / body-down (2) sounds played
		bool            runBeganLogged = false; // ... the victim's KillMoveStart logged at that clock
		bool            runBeganChecked = false;   // ... "its half never began" looked at (late: the stab comes before KillMoveStart)
		bool            corner = false;         // 11-11 bCornerReturn: moved back to cornerAt after the stab
		RE::NiPoint3    cornerAt;             // where the player stood before the pairing pulled it
		RE::NiPoint3    cornerFrom;             // where the move back starts (the pulled spot)
		int             cornerStage = 0;        // 0 waiting for the stab, 1 moving, 2 done
		bool            cornerMoving = false;   // this frame: the victim follows the player every frame (PinVictim)
	} g_kill;   // under g_mx
	std::atomic<bool> g_killActive{ false };
	std::atomic<bool> g_airBusy{ false };
	std::atomic<bool> g_magicPutAway{ false };   // the player's spell hands were put down for the killmove: raise them after   // the air kill is steering / hanging (g_killActive with nothing playing yet)
	// request): the engine's sneak flag kept on through the killmove, and sneaking again once it is over (UpdateSneakKeep)
	std::atomic<bool> g_killSneak{ false };
	std::atomic<double> g_killSneakAt{ -1. };   // when it was set (the press): UpdateSneakKeep leaves it alone a moment
	void KillSneakMark(RE::PlayerCharacter* pc)
	{
		g_killSneakAt = g_now;
		g_killSneak = pc->IsSneaking();
	}
	double            g_sneakAgainAt = -1.;    // main thread: sneaking again from then
	double            g_sneakAirUntil = -1.;   // 12-19 main thread: still in the air after the kill - wait for the landing until then
	// 11-19 (a player's 1.1.1 log: every sneak kill with the weapons sheathed ended standing, and the enemies near came at the player): the
	// kill's end sent IdleForceDefaultState to the player's graph - it stands then, but iIsInSneak is a graph variable the jump to the default
	// state does not touch: it still read 1, so "still sneaking" sent no SneakStart. Set wherever the end resets the graph, read once after it
	bool              g_endGraphReset = false;  // main thread

	// 11-30 scheme A (a players report: a weapon put away after a riposte): a kill's end leaves the pair by the slot's own pairedStop (the end below; PairExitUpdate)
	struct PairExit
	{
		bool        active = false;
		double      at = 0.;
		int         frames = 0;
		bool        took = false;
		const char* why = "";
	} g_pairExit;   // main thread
	std::atomic<bool> g_pairExitWatch{ false };   // the player's graph sink (PlayerGraphEvent) looks for PairEnd while on
	std::atomic<bool> g_pairExitSeen{ false };    // ... and saw it: KillMoveState's PairEnd_OnDeactivateMod - out of the pair
	bool PairExitPending() { return g_pairExit.active; }
	bool              g_sneakKeptLogged = false;
	std::atomic<bool>        g_mutePlayer{ false };          // = g_killHidden, for the threads the engine's noise comes from
	std::atomic<RE::Actor*>  g_muteVictim{ nullptr };        // identity only
	std::atomic<double>      g_muteVictimUntil{ -1. };       // after the kill (its body coming down, its weapon dropping)
	std::atomic<int>         g_mutedCount{ 0 };
	void AirHoldKeep();                    // 11-18 the air kill's victim held still from the leap (below UpdateAir)
	void AirHoldOff(const char* a_why);
	void AirHoldOn(RE::Actor* a);          // 11-19 again after a refused air kill (UpdateKill)
	bool AirLeapVictim(RE::ActorHandle a_who);   // 11-24 the one the player is leaping / hanging at (ai_restore.inc: not put back meanwhile)
	struct PendingKill
	{
		bool            armed = false;
		bool            marked = false;   // marker cast on both actors
		bool            left = false;     // mirrored (left-blade) kill: needs the marker
		bool            draw = false;     // weapons were sheathed: draw them first (the killmove ends in a drawn stance)
		bool            drawing = false;
		bool            sheathe = false;  // a bed / seated kill with weapons out: sheathe them first (the feed clip is unarmed)
		bool            sheathing = false;
		float           bedDmg = 0.f;
		int             type = kBack;
		RE::ActorHandle target;
		int             side = 0;
		double          at = 0.;
		int             retries = 0;      // PlayIdle refused: the victim was brought level with the player, tried again
		bool            weapon = false;   // riposte with the right hand's weapon
		RE::TESIdleForm* weaponIdle = nullptr;   // ... its own vanilla killmove, picked once (main thread); null = the plain ShortB / BackStab
		bool            weaponPicked = false;
		bool            riposte = false;  // a riposte: the victim is still recoiling - keep retrying a little longer
		bool            lured = false;    // came to the whistle: let out of the lure package, retried a little longer too
		bool            whistled = false;
		bool            smoked = false;
		double          since = 0.;       // when it was armed
		RE::NiPoint3    airR, airQ;       // kAir: the reference spot on the ground / where the first frame has the body
		int             kit = kKitNone;   // one of the kill sets
		bool            leaning = false;  // leaning on a wall: out of its furniture first, retried a little longer
		int             leadWait = 0;     // 12-06: 1 = the next try is the one after waiting on a lead NO, 2 = that wait is spent
		bool            step = false;     // the player steps back first (the wall): over kStepTime after the marker
		RE::NiPoint3    stepFrom, stepTo;
		float           airHeading = 0.f;
		bool            prepped = false;  // PrepVictim done (reset / cough stopped): the killmove waits a moment for the victim's graph
		double          prepAt = 0.;
		double          turnSince = -1.;  // the victim found turning to walk off: since when (it is let out of the turn, the kill waits up to kTurnMax)
		bool            chain = false;    // 11-11: a chained kill (after a riposte's): waits for the weapons drawn again
		bool            chainWaitLogged = false;
		bool            cover = false;    // 11-12: armed in cover (Cover::Recent): the plain stab, moved back to coverAt after it
		double          wait = 0.;        // 11-19: the victim is being turned for the kill (VictimTurnStart): the killmove this long after the marker at least
		bool            placed = false;   // 11-19 b: its victims were put where the pairing wants them (this try) ...
		bool            fit = false;      // 11-20 its victim was drawn onto the clip's spot (VictimFitStart): put exactly there again before the killmove
		int             placeFrames = 0;  // ... and the killmove waits this many frames more: the pairing reads where a body was drawn last
		bool            floor = false;    // 11-19: it was getting up - put down again first (main thread) and kept down, the kill is the needle sleeper's
		bool            floored = false;
		bool            rising = false;   // 12-08 b floor from getting up (floor alone: lying - kept down only if it starts to rise)
		int             pin = 0;          // 12-07 (2.1.1) kBed: the ground kill's clip (kGroundRide / kGroundSide: its marker, its spot)
		RE::NiPoint3    coverAt;
	} g_pending;   // under g_mx: a left-hand kill waits for its OAR marker to be on both actors
	struct Riposte
	{
		RE::ActorHandle target;   // the attacker just parried
		double          from = -1e9;    // the window opens (fRiposteDelay after the parry) ...
		double          until = -1e9;   // ... and closes
		bool            shown = false;  // the marker was told to look again when it opened
		bool            chain = false;  // 11-11: a chain window (opened as a riposte's kill ended), not a parry's
	} g_riposte;   // under g_mx
	// chain_flick.inc
	void ChainArm(const KillState& k, RE::Actor* a_victim, bool a_flicked);
	bool FlickKillEnd(RE::PlayerCharacter* pc);
	void FlickOnKillStart();
	bool FlickAnimArmed();
	void FlickAnimStop(RE::PlayerCharacter* pc, const char* why);
	bool FlickLaunch(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from);
	void ChainPressLog(int s, bool a_early);
	// 11-11 a hand the flick has (under g_mx): the knife's arm from the decision until the clip is over, the left one through the gun branch
	bool FlickHandBusy(int s)
	{
		if (g_flickGunOn)
			return s == kL;
		if (g_throw.flick && g_throw.clip >= 0)
			return (g_throw.clip == kClipFlickL ? kL : kR) == s;
		return g_flick.state == 1 && !g_flick.gun && (g_flick.clip == kClipFlickL ? kL : kR) == s;   // decided, the arm not yet going
	}
	void FlickGunFired(RE::PlayerCharacter* pc);
	bool FlickGunGo();
	std::atomic<bool> g_markNow{ false };   // rescan the marker on the next frame (a riposte window opened)
	struct Lured
	{
		RE::ActorHandle who;
		double          until;
	};
	std::vector<Lured> g_lured;   // under g_mx: heard the whistle
	// HB_LureQuest (main thread only): started once and left running. A whistle points alias 0 at the spot and aliases
	// 1-8 at the listeners (their package walks them there); letting them go points those aliases at the spot marker
	// instead (not an actor: no package). Never stopped / restarted: CommonLib's TESQuest::IsRunning() is true for a
	// quest that was never started, and its Stop() only clears the enabled flag
	struct LureRun
	{
		RE::ObjectRefHandle          spot;        // the XMarker (placed once, moved to each whistle)
		std::vector<RE::ActorHandle> listeners;   // to be put into the aliases
		bool                         fill = false;     // a whistle asked for them
		bool                         active = false;   // they are in the aliases
		double                       at = 0.;          // fill: asked at; active: until
	} g_lureRun;
	std::atomic<bool> g_lureLoaded{ false };   // a game was loaded: let go of whoever the saved quest still holds
	double             g_whistleAt = -1e9;
	std::atomic<bool>  g_whistleReq{ false };   // F6 tapped: OnFrame (main thread) whistles - SKSE tasks ran on job threads

	RE::ActorHandle g_unlure;   // under g_mx: a lured one about to be killed - UpdateLure lets it out of its alias

	bool IsLured(RE::Actor* a)
	{
		std::scoped_lock lk(g_mx);
		for (auto& l : g_lured)
			if (g_now <= l.until && l.who.get().get() == a)
				return true;
		// in the smoke: blind to it, like one who came to a whistle (one caught in it is held there, so counts wherever the edge is)
		if (g_now > g_smoke.until)
			return false;
		for (auto& c : g_smoke.choked)
			if (!c.freed && c.who.get().get() == a)
				return true;
		return a->GetPosition().GetDistance(g_smoke.pos) <= g_cfg.throwSmokeRadius;
	}

	// Asked when the kill is armed: UpdateKill lets a lured one out of its lure (its time ended) before the killmove starts
	bool Whistled(RE::Actor* a)
	{
		std::scoped_lock lk(g_mx);
		return std::any_of(g_lured.begin(), g_lured.end(), [a](const Lured& l) { return g_now <= l.until && l.who.get().get() == a; });
	}
	// ... the smoke: the victim caught in the smoke bomb's cloud (still held or let go for this kill), or it or the player inside the
	// cloud while it lasts. Not under g_mx
	bool InSmoke(RE::Actor* a_victim, RE::Actor* a_player)
	{
		std::scoped_lock lk(g_mx);
		if (g_now > g_smoke.until)
			return false;
		for (auto& c : g_smoke.choked)
			if (a_victim && c.who.get().get() == a_victim)
				return true;
		const float r = g_cfg.throwSmokeRadius;
		return (a_victim && a_victim->GetPosition().GetDistance(g_smoke.pos) <= r) || (a_player && a_player->GetPosition().GetDistance(g_smoke.pos) <= r);
	}

	// under g_mx. Movement blocked (Papyrus SetDontMove's bit) and attacking disabled, only the bits that were not on it already
	void ChokeHold(RE::Actor* a, Choke& c, bool a_on)
	{
		using BF = RE::Actor::BOOL_FLAGS;
		auto& f = a->GetActorRuntimeData().boolFlags;
		if (a_on && !c.held) {
			c.hadBlock = f.all(BF::kMovementBlocked);
			c.hadNoAttack = f.all(BF::kAttackingDisabled);
			f.set(BF::kMovementBlocked, BF::kAttackingDisabled);
			c.held = true;
		} else if (!a_on && c.held) {
			if (!c.hadBlock)
				f.reset(BF::kMovementBlocked);
			if (!c.hadNoAttack)
				f.reset(BF::kAttackingDisabled);
			c.held = false;
		}
		if (!a_on && c.aiOff) {
			a->EvaluatePackage(true, false);   // its own packages again
			c.aiOff = false;
		}
	}

	// fight, drew, were stopped, sheathed... and an idle does not play over that. The calm again, as one cast of its own (30 s, taken off when the cloud is gone
	// or the kill comes) instead of the hazard's every 0.2 s: out of the fight they stay, and cough. The calm never was what turned the kills down
	// 11-20 (two reports: a crash a few seconds after a smoke bomb; a crash out of the stuck-killmove sweep - its stack: RestoreAI ->
	// MagicTarget::DispelEffectsWithArchetype -> VisitActiveEffects -> the game). CommonLib-NG's DispelEffectsWithArchetype walks the
	// effects through a game function it names by its 1.5.97 ID alone (REL::ID(33756) in MagicTarget.h's ForEachActiveEffect, where
	// VisitEffects has RELOCATION_ID(33756, 34540)): on a game newer than 1.5.97 that number is some other function, and calling it
	// crashed. The list itself comes from a virtual call, the same on every version - every effect of the archetype dispelled over it
	void DispelArchetype(RE::Actor* a, RE::EffectArchetypes::ArchetypeID a_type)
	{
		auto* mt = a ? a->AsMagicTarget() : nullptr;
		auto* list = mt ? mt->GetActiveEffectList() : nullptr;
		if (!list)
			return;
		std::vector<RE::ActiveEffect*> hit;
		for (auto* e : *list) {
			auto* mgef = e ? e->GetBaseObject() : nullptr;
			if (mgef && mgef->GetArchetype() == a_type)
				hit.push_back(e);
		}
		for (auto* e : hit)   // after the walk: a dispel takes its node out of the list
			e->Dispel(true);
	}

	// 11-20 the engine's "this one is in a killmove, its killer is X" (what it does to both of a paired kill), for the second victim of
	// a double kill. The game function is known to this build by its 1.5.97 number alone (37659: CommonLib has no entry for it, and
	// there is no newer exe here to read its number off) - on a newer game that number is some other function. On 1.5.97 the engine's
	// own is called, as it always was. On any other version the same is done by hand, as read off the 1.5.97 function: only for one in
	// the high or middle-high process; its killmove timer (fKillMoveMaxDuration) and deferred-kill timer (fBetaDeferredKillTimer)
	// started; the flag; its killer. The engine's extra step for the player as the victim is left out: it is never the player here
	void SetInKillMove(RE::Actor* a, RE::Actor* a_killer)
	{
		if (!a || a == RE::PlayerCharacter::GetSingleton())
			return;
		if (REL::Module::IsSE()) {
			static REL::Relocation<void (*)(RE::Actor*, RE::Actor*)> func{ REL::ID(37659) };
			func(a, a_killer);
			return;
		}
		auto& rd = a->GetActorRuntimeData();
		auto* proc = rd.currentProcess;
		if (!proc || (proc->processLevel != RE::PROCESS_TYPE::kHigh && proc->processLevel != RE::PROCESS_TYPE::kMiddleHigh))
			return;
		if (auto* mh = proc->middleHigh) {
			auto* gs = RE::GameSettingCollection::GetSingleton();
			auto* is = RE::INISettingCollection::GetSingleton();
			auto* maxDur = gs ? gs->GetSetting("fKillMoveMaxDuration") : nullptr;
			auto* deferred = is ? is->GetSetting("fBetaDeferredKillTimer:General") : nullptr;
			mh->killMoveTimer = maxDur ? maxDur->GetFloat() : 10.f;
			if (mh->unk2F8 == 0)
				mh->unk2F8 = 1;
			mh->deferredKillTimer = deferred ? deferred->GetFloat() : 15.f;
		}
		rd.boolFlags.set(RE::Actor::BOOL_FLAGS::kIsInKillMove);
		rd.myKiller = a_killer ? a_killer->GetHandle() : RE::ActorHandle{};
	}

	void ChokeCalm(RE::Actor* a, bool a_on)
	{
		if (a_on) {
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (auto* caster = g_smokeCalm && pc ? pc->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant) : nullptr)
				caster->CastSpellImmediate(g_smokeCalm, false, a, 1.f, false, 0.f, pc);
		} else {
			DispelArchetype(a, RE::EffectArchetypes::ArchetypeID::kCalm);
		}
	}

	// under g_mx. a_forget: the cloud is done with them (gone, a new one, a load); otherwise only the bits come off (a save: none kept in it, back on the next scan)
	void ReleaseChoked(bool a_forget, const char* a_why)
	{
		int n = 0;
		for (auto& c : g_smoke.choked)
			if (auto ap = c.who.get(); ap && c.held) {
				ChokeHold(ap.get(), c, false);
				++n;
			}
		if (a_forget)
			g_smoke.choked.clear();
		if (n)
			SKSE::log::info("throw: {} let go from the smoke ({})", n, a_why);
	}

	// caught in this cloud and still held (not let go for a kill yet)
	bool SmokeHeld(RE::Actor* a)
	{
		std::scoped_lock lk(g_mx);
		if (g_now > g_smoke.until)
			return false;
		for (auto& c : g_smoke.choked)
			if (!c.freed && c.who.get().get() == a)
				return true;
		return false;
	}

	// default state (PrepVictim / the turn wait / a retry) and nothing put its AI back in step with it. Whoever got that is noted here; once no kill
	// is on it, ai_restore.inc puts it back (UpdateAiTouched)
	struct AiTouch
	{
		RE::ActorHandle who;
		double          at = 0.;
		bool            fought = false;   // in combat when touched: back into the fight afterwards (an unaware one is left unaware)
		bool            graph = false;    // its graph was sent to its default state / an idle by us: the weapon state to match afterwards
		double          first = 0.;
	};
	std::vector<AiTouch> g_aiTouched;   // under g_mx

	// a_graph: we reset its graph (or play something on it). a_fought: -1 = in combat right now, 0 / 1 as given (a knocked-out enemy: 1)
	void MarkVictimTouched(RE::Actor* a, bool a_graph = true, int a_fought = -1)
	{
		if (!a)
			return;
		const bool fought = a_fought < 0 ? a->IsInCombat() : a_fought > 0;
		std::scoped_lock lk(g_mx);
		const auto h = a->GetHandle();
		for (auto& t : g_aiTouched)
			if (t.who == h) {
				t.at = g_now;
				t.fought = t.fought || fought;
				t.graph = t.graph || a_graph;
				return;
			}
		g_aiTouched.push_back({ h, g_now, fought, a_graph, g_now });
	}

	// 0.3 s: kMovementBlocked (Papyrus SetDontMove) only keeps others from pushing it, its own AI walks on. Held now = restrained (the life
	// state Papyrus SetRestrained sets: no moving, no acting; [Assassinate] bHoldRestrain) + not pushed + no attacks (only what it did not
	// have). a_keep: kept on its spot and facing, turned there over a moment if asked (HoldTurn). Never held into a killmove: let go in
	// the frame it is asked for (the pair moves it), when no kill runs any more, before a save, on a load, and by itself after kHoldMax.
	// Main thread
	enum HoldKind { kHoldAir, kHoldTurn, kHoldRetry, kHoldDualB };
	constexpr double kHoldMax = 4.0;
	struct VictimHold
	{
		RE::ActorHandle who;
		int             kind = kHoldAir;
		bool            hadBlock = false, hadNoAttack = false, restrained = false, keep = true;
		float           speedTaken = 0.f;   // SpeedMult taken off it (a temporary modifier), given back when it is let go
		RE::NiPoint3    at;
		RE::NiPoint3    atFrom;             // 11-19 b: drawn from here onto `at` while it turns (slide)
		bool            slide = false;
		float           yaw = 0.f, yawFrom = 0.f;
		double          turnT0 = -1., turnDur = 0.;
		double          since = 0.;
		int             putBack = 0;
	};
	std::vector<VictimHold> g_holds;
	constexpr const char* kHoldName[] = { "the air kill", "turned for the kill", "between tries", "the double kill's other one" };

	float HoldWrap(float d)
	{
		while (d > 3.14159265f) d -= 6.2831853f;
		while (d < -3.14159265f) d += 6.2831853f;
		return d;
	}

	// game's Actor::SetHeading (ID 36248) does nothing at all on a restrained actor that is not sitting - and a held one is restrained
	// (HoldOn), so no held victim was ever turned: not the side-on one, not the double kills' two. An NPC's heading is set through this:
	// as a living one's for the call, whatever state the hold has it in
	bool g_dualFaceMoved = false;   // DualFaceA moved / turned someone this frame (UpdateKill waits two frames for the pairing to see it)
	void FaceYaw(RE::Actor* a, float a_yaw)
	{
		if (!a)
			return;
		auto&      st = a->AsActorState()->actorState1;
		const bool held = st.lifeState == RE::ACTOR_LIFE_STATE::kRestrained;
		if (held)
			st.lifeState = RE::ACTOR_LIFE_STATE::kAlive;
		a->SetHeading(a_yaw);
		if (held)
			st.lifeState = RE::ACTOR_LIFE_STATE::kRestrained;
	}
	template <class T>
	void FaceYaw(const RE::NiPointer<T>& a, float a_yaw) { FaceYaw(a.get(), a_yaw); }

	// times): restrained keeps it from STARTING to move - the game's own SetRestrained asks its movement controller to come to a stop over
	// a second (StopMoving(1.0) = a stop path, ID 40584), so one already under way walks on through a hold of a third of a second. Its
	// movement speed to 0 for as long as it is held: SpeedMult down by what it has (a temporary modifier), and the carry weight touched so
	// the game works its speed out again - the way every script slows or stops an actor. Given back the same way when it is let go
	void HoldSpeed(RE::Actor* a, float a_delta)
	{
		auto* av = a->AsActorValueOwner();
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kSpeedMult, a_delta);
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kCarryWeight, 0.1f);
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kCarryWeight, -0.1f);
	}

	int HoldIndex(RE::Actor* a)
	{
		if (a)
			for (std::size_t i = 0; i < g_holds.size(); ++i)
				if (g_holds[i].who.get().get() == a)
					return static_cast<int>(i);
		return -1;
	}

	void HoldRelease(VictimHold& h, const char* a_why)
	{
		using BF = RE::Actor::BOOL_FLAGS;
		auto p = h.who.get();
		if (p) {
			auto& f = p->GetActorRuntimeData().boolFlags;
			if (!h.hadBlock)
				f.reset(BF::kMovementBlocked);
			if (!h.hadNoAttack)
				f.reset(BF::kAttackingDisabled);
			if (h.restrained && p->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kRestrained)
				p->AsActorState()->actorState1.lifeState = RE::ACTOR_LIFE_STATE::kAlive;
			if (h.speedTaken > 0.f)   // its speed back (dead or not: nothing of ours stays on it)
				HoldSpeed(p.get(), h.speedTaken);
		}
		SKSE::log::info("hold: {:08X} let go ({}: {}), held {:.2f} s, put back {} time(s)", p ? p->GetFormID() : 0, kHoldName[h.kind], a_why, g_now - h.since, h.putBack);
	}

	void HoldOffActor(RE::Actor* a, const char* a_why)
	{
		const int i = HoldIndex(a);
		if (i < 0)
			return;
		HoldRelease(g_holds[i], a_why);
		g_holds.erase(g_holds.begin() + i);
	}

	void HoldOffKind(int a_kind, const char* a_why)   // a_kind < 0: every one
	{
		for (std::size_t i = 0; i < g_holds.size();)
			if (a_kind < 0 || g_holds[i].kind == a_kind) {
				HoldRelease(g_holds[i], a_why);
				g_holds.erase(g_holds.begin() + i);
			} else
				++i;
	}

	// a_graph: its graph to its default state too (out of its walk / turn / swing; never in the frame of a killmove)
	void HoldOn(RE::Actor* a, int a_kind, bool a_graph, bool a_keep = true)
	{
		if (!a || a->IsDead())
			return;
		using BF = RE::Actor::BOOL_FLAGS;
		int i = HoldIndex(a);
		const bool fresh = i < 0;
		if (fresh) {
			VictimHold h;
			h.who = a->GetHandle();
			auto& f = a->GetActorRuntimeData().boolFlags;
			h.hadBlock = f.all(BF::kMovementBlocked);
			h.hadNoAttack = f.all(BF::kAttackingDisabled);
			f.set(BF::kMovementBlocked, BF::kAttackingDisabled);
			if (g_cfg.holdRestrain && a->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kAlive) {
				// as the game's own Actor::SetRestrained (ID 36489): the life state, then StopMoving(1.0). The state written as bits, not
				// through SetLifeState (36604): that marks the change for the save, and nobody is saved held
				a->AsActorState()->actorState1.lifeState = RE::ACTOR_LIFE_STATE::kRestrained;
				a->StopMoving(1.f);
				h.restrained = true;
			}
			if (g_cfg.holdNoSpeed) {
				const float sm = a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeedMult);
				if (sm > 0.f) {
					HoldSpeed(a, -sm);
					h.speedTaken = sm;
				}
			}
			g_holds.push_back(h);
			i = static_cast<int>(g_holds.size()) - 1;
		}
		auto& h = g_holds[i];
		h.kind = a_kind;
		h.keep = a_keep;
		h.at = a->GetPosition();
		h.yaw = a->GetAngleZ();
		h.turnT0 = -1.;
		h.since = g_now;
		const bool moving = a->IsMoving();
		const int  attack = static_cast<int>(a->AsActorState()->GetAttackState());
		a->InterruptCast(false);
		MarkVictimTouched(a, a_graph);
		if (a_graph)
			a->NotifyAnimationGraph("IdleForceDefaultState");
		SKSE::log::info("hold: {:08X} held ({}{}; was moving {}, attack state {}, restrained {}, speed taken {:.0f}, graph reset {}, kept on its spot {})", a->GetFormID(),
			kHoldName[a_kind], fresh ? "" : ", again", moving, attack, h.restrained, h.speedTaken, a_graph, a_keep);
	}

	void HoldSpot(RE::Actor* a, const RE::NiPoint3& a_at, float a_yaw)
	{
		if (const int i = HoldIndex(a); i >= 0) {
			g_holds[i].at = a_at;
			g_holds[i].yaw = a_yaw;
			g_holds[i].turnT0 = -1.;
			g_holds[i].slide = false;
		}
	}

	// turned over a_dur where it stands - or, with a spot, drawn onto that spot while it turns (its own height kept)
	void HoldTurn(RE::Actor* a, float a_yaw, double a_dur, const RE::NiPoint3* a_spot = nullptr)
	{
		if (const int i = HoldIndex(a); i >= 0) {
			g_holds[i].yawFrom = a->GetAngleZ();
			g_holds[i].yaw = a_yaw;
			g_holds[i].turnT0 = g_now;
			g_holds[i].turnDur = a_dur;
			g_holds[i].slide = a_spot != nullptr;
			if (a_spot) {
				g_holds[i].atFrom = a->GetPosition();
				g_holds[i].at = { a_spot->x, a_spot->y, g_holds[i].atFrom.z };
			}
		}
	}

	// every frame, and wherever a held one has to be on its spot right now
	void HoldTick()
	{
		for (std::size_t i = 0; i < g_holds.size();) {
			auto& h = g_holds[i];
			auto  p = h.who.get();
			const char* off = !p ? "it is gone" : p->IsDead() ? "it is dead" : (!g_killActive && !g_airBusy) ? "no kill runs any more" :
			                  g_now - h.since > kHoldMax ? "held too long" : nullptr;
			if (off) {
				HoldRelease(h, off);
				g_holds.erase(g_holds.begin() + i);
				continue;
			}
			if (h.keep) {
				// between tries only where it stands: put level with the player it may be inside a step, its controller lifts it out - its
				// height is left to that (pressed back every frame it bobbed up and down)
				const auto pos = p->GetPosition();
				const bool flat = h.kind == kHoldRetry || h.kind == kHoldTurn;   // a side-on one stays on its own ground too
				float      want = h.yaw;
				bool       sliding = false;
				if (h.turnT0 >= 0.) {
					const float u = static_cast<float>(std::clamp((g_now - h.turnT0) / std::max(h.turnDur, 1e-3), 0., 1.));
					const float e = u * u * (3.f - 2.f * u);
					want = h.yawFrom + HoldWrap(h.yaw - h.yawFrom) * e;
					if (h.slide && u < 1.f) {   // 11-19 b drawn onto the pairing's spot while it turns - not counted as put back
						sliding = true;
						const auto to = h.atFrom + (h.at - h.atFrom) * e;
						p->SetPosition({ to.x, to.y, pos.z }, true);
					}
					if (u >= 1.f) {
						h.turnT0 = -1.;
						h.slide = false;
					}
				}
				if (!sliding && (std::hypot(pos.x - h.at.x, pos.y - h.at.y) > 2.f || (!flat && std::abs(pos.z - h.at.z) > 8.f))) {
					p->SetPosition(flat ? RE::NiPoint3{ h.at.x, h.at.y, pos.z } : h.at, true);
					++h.putBack;
				}
				if (std::abs(HoldWrap(p->GetAngleZ() - want)) > 0.02f)
					FaceYaw(p.get(), want);   // 11-19 b: SetHeading itself does nothing on a restrained one
			}
			++i;
		}
	}

	// the air kill's victim (11-18): held still from the leap on, let go the frame the killmove is asked for
	void AirHoldOff(const char* a_why) { HoldOffKind(kHoldAir, a_why); }
	void AirHoldOn(RE::Actor* a)
	{
		HoldOffKind(kHoldAir, "a new air kill");
		HoldOn(a, kHoldAir, true);
	}
	void AirHoldKeep() { HoldTick(); }

	// a kill starts: its victim (and whoever stands right by it - the double kill's second one) let go, the killmove moves them.
	// True = the victim is one the smoke caught (this cloud, let go now or for an earlier try)
	// its health + 1 up to four times (the difficulty's half / quarter of the player's damage), then outright. An essential one cannot die: the damage drops
	// it into bleedout. True = dead
	void ColRestore(RE::Actor* a_who, bool a_char, bool a_ref, const char* a_why);
	bool SureKill(RE::Actor* t, RE::Actor* a_by)
	{
		if (!t || t->IsDead())
			return t != nullptr;
		ColRestore(t, true, true, "it dies");   // its own collision back before it goes limp
		if (!t->IsEssential())
			t->KillImpl(a_by, 0.f, true, false);
		// no more damage than it takes: health + 1 at a time, looked at after each (the difficulty may take half or three quarters off) - what is
		// left below zero stays on the body, and one brought back would come back at that
		for (int i = 0; i < 4 && !t->IsDead(); ++i) {
			const float hp = t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
			if (hp <= 0.f)
				break;
			t->DoDamage(hp + 1.f, a_by, true);
		}
		if (!t->IsDead() && !t->IsEssential())
			t->KillImmediate();
		return t->IsDead();
	}

	// its own damage in (the engine's hit alone is not looked at) and the one hit is dead, or out of health and not essential: ModEvent
	// HB_RangedKill, strArg the kind ("knife" / "star" / "gun" / "xbow"), sender the dead. The player's only (the callers are). Once a death
	// (a FormID told is not told again for a minute). Main thread (the hit's tasks, the gun's)
	void RangedKillEvent(RE::Actor* a_victim, const char* a_kind)
	{
		if (!a_victim || !a_kind)
			return;
		const bool dead = a_victim->IsDead() || (a_victim->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) <= 0.f && !a_victim->IsEssential());
		if (!dead)
			return;
		static std::unordered_map<RE::FormID, double> told;
		std::erase_if(told, [](const auto& kv) { return g_now - kv.second > 60.; });
		const auto id = a_victim->GetFormID();
		if (told.contains(id))
			return;
		told[id] = g_now;
		SKSE::ModCallbackEvent ev{ "HB_RangedKill", a_kind, 0.f, a_victim };
		if (auto* src = SKSE::GetModCallbackEventSource())
			src->SendEvent(&ev);
		SKSE::log::info("ranged kill: HB_RangedKill sent ({}, {:08X} '{}')", a_kind, id, a_victim->GetName());
	}
	// ... asked as the damage's function or task is left, whichever way (put in after its "nothing to do" returns)
	struct RangedKillOnExit
	{
		RE::Actor*  who;
		const char* kind;
		~RangedKillOnExit() { RangedKillEvent(who, kind); }
	};

	bool FreeChokedFor(RE::Actor* a_target)
	{
		std::scoped_lock lk(g_mx);
		if (g_smoke.choked.empty())
			return false;
		bool       mine = false;
		const auto tp = a_target->GetPosition();
		for (auto& c : g_smoke.choked) {
			auto ap = c.who.get();
			if (!ap)
				continue;
			if (ap.get() == a_target)
				mine = true;
			if (!c.freed && (ap.get() == a_target || ap->GetPosition().GetDistance(tp) < 150.f)) {
				ChokeHold(ap.get(), c, false);
				c.freed = true;
				c.freedAt = g_now;
				SKSE::log::info("throw: {:08X} '{}' let go from the smoke for the kill", ap->GetFormID(), ap->GetName());
			}
		}
		return mine;
	}
	struct ParryArm
	{
		RE::ActorHandle attacker;   // was winding up / swinging when LT was pressed: that swing is parried when it lands
		double          until = 0.;
		double          at = 0.;
	};
	std::vector<ParryArm> g_parryArmed;   // under g_mx
	// the last Precision hit on the player (its pre-hit callback ran: the vanilla-path hit data leaves it alone)
	struct PrecisionHit
	{
		RE::ActorHandle attacker;
		double          at = -1e9;
		bool            blocked = false;   // the bracer block took it: the post-hit callback charges the stamina
	} g_precHit;   // under g_mx

	bool Attacking(RE::Actor* a)
	{
		using AS = RE::ATTACK_STATE_ENUM;
		const auto st = a->AsActorState()->GetAttackState();
		return st == AS::kDraw || st == AS::kSwing || st == AS::kNextAttack || st == AS::kBash;
	}

	// main thread, every frame: an armed swing that ended without landing (attack state back to none) is no longer armed
	void UpdateParryArms()
	{
		std::vector<ParryArm> arms;
		{
			std::scoped_lock lk(g_mx);
			if (g_parryArmed.empty())
				return;
			arms.swap(g_parryArmed);
		}
		std::vector<ParryArm> keep;
		for (auto& p : arms) {
			auto ap = p.attacker.get();
			auto* a = ap.get();
			if (!a || a->IsDead() || g_now > p.until)
				continue;
			if (g_now - p.at > 0.1 && a->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kNone)
				continue;
			keep.push_back(p);
		}
		std::scoped_lock lk(g_mx);
		for (auto& p : g_parryArmed)   // armed meanwhile (another thread)
			keep.push_back(p);
		g_parryArmed.swap(keep);
	}
	std::atomic<float> g_killSpeed{ 1.f };                 // animation speed both actors play at right now
	std::atomic<RE::Actor*> g_killVictim{ nullptr };       // identity only, for the Character hook
	std::atomic<RE::Actor*> g_dualVictim{ nullptr };       // the double kill's second victim (dual_kill.inc): identity only, as g_killVictim
	thread_local bool g_guardPassOwn = false;   // our own event to a guarded actor is under way (the double kill's B: its stagger) - the kill guard lets it pass
	std::atomic<bool> g_killStab{ false }, g_killEnd{ false };   // set from the player's graph events
	// our clips play in slots whose graph triggers keep the slot's own times (StabIn always 1.12 s, whatever the clip does): while one
	// plays the graph's blade sounds are held back and the DLL plays them on the clip's own frames
	std::atomic<bool> g_holdGraphStab{ false };
	std::atomic<bool> g_holdSlotSounds{ false };   // 11-18 a set in a creature's slot: all its NPCKill sounds held (chop, slash, shove ...)
	// 11-25 bGameStab 0: in any of our kills but a weapon's, the graph's own SoundPlay.NPCKillStabIn is dropped too - the old creature kits
	// (graph not held, its stab at the slot's time) would still have had the game's stab next to the blade's
	std::atomic<bool> g_holdGameStabIn{ false };
	// the player cannot be hit: until this time. Pushed on every frame while a kill or the air kill's leap runs (UpdateFall), so it runs out by
	// itself on every way out of a kill, and no flag on the actor can stay behind or go into a save. The tail: the graph reset and the
	// weapons coming up again after the clip, and a swing already on its way, should not land in the first moment
	constexpr double    kUntouchTail = 0.3;
	std::atomic<double> g_untouchUntil{ -1. };
	std::atomic<double> g_untouchStart{ 0. };
	inline bool Untouchable() { return g_cfg.playerUntouchable && g_now <= g_untouchUntil.load(); }
	// a kill under way: see GuardDrops. Off on every way out of a kill; g_guardUntil is the limit behind that, so nobody can stay locked
	std::atomic<bool>                            g_guardOn{ false };
	std::atomic<double>                          g_guardUntil{ 0. };
	std::atomic<double>                          g_guardStart{ 0. };
	std::atomic<RE::Actor*>                      g_guardVictim{ nullptr };   // identity only
	// swings the blade through the victim: the game takes that as an ordinary melee hit of the player's (the log: "blade hit ... dmg 20.7",
	// not even a sneak attack) - the victim is "attacked by the player", starts combat (Actor::StartCombat has no check for one in a
	// killmove) and its allies are called to it. In a kill nobody is to notice (g_mutePlayer = the player is unseen and unheard), that blow
	// never lands as a hit: dropped where the game hands it on (the melee collision, its hit data, Precision's pre-hit). The victim dies of
	// the killmove as it always did
	std::atomic<int> g_quietHits{ 0 };
	bool KillHitQuiet(RE::Actor* a_aggressor, RE::Actor* a_victim)
	{
		if (!g_mutePlayer.load() || !a_aggressor || !a_victim || a_aggressor != RE::PlayerCharacter::GetSingleton())
			return false;
		if (a_victim != g_guardVictim.load() && a_victim != g_muteVictim.load() && a_victim != g_dualVictim.load())   // 11-21 B too
			return false;
		++g_quietHits;
		return true;
	}

	RE::TESObjectARMO* g_wanted = nullptr;   // our bracer, last seen worn
	bool g_lastOurs = false, g_displaced = false;

	RE::NiAVObject* Find(RE::NiAVObject* root, const std::string& name)
	{
		return root ? root->GetObjectByName(RE::BSFixedString(name.c_str())) : nullptr;
	}

	// 0 played, 1 sound off / no descriptor, 2 no audio manager, 3 no handle, 4 Play() refused
	// sounds are checked again 0.3 s later (still playing?) and the log gets the category's real volume with it (SoundProbeTick)
	struct SoundProbe
	{
		RE::BSSoundHandle h;
		double            at = 0.;
		const char*       name = "";
		float             dist = 0.f;   // from the camera
		std::string       follows;      // 11-20 the node it follows, if any
	};
	std::mutex              g_probeMx;
	std::vector<SoundProbe> g_probes;

	const char* KillSoundName(RE::BGSSoundDescriptorForm* d)
	{
		return d == g_sndKillBG ? "sting" : d == g_sndStab ? "stab" : d == g_sndKillGround ? "ground layer" : d == g_sndKillAir ? "air rush" : nullptr;
	}

	std::string CategoryChain(RE::BGSSoundDescriptorForm* d)
	{
		std::string out;
		auto* sd = d ? d->soundDescriptor : nullptr;
		auto* c = sd ? sd->category : nullptr;
		for (int i = 0; c && i < 8; ++i, c = c->parentCategory)
			out += fmt::format("{}{:08X} vol {:.2f} (menu {:.2f} static {:.2f})", i ? " <- " : "", c->GetFormID(), c->GetCategoryVolume(),
				c->volumeMult, c->staticMult / 65535.f);
		return out.empty() ? std::string("no category") : out;
	}

	// every category at 1.00, inside the full-volume distance) and its files are as loud as a file gets (peaks at 0 dB). What it had
	// against it: the ground kill's background layer, as loud and 2.4 s long, started in the same frame. So the stab is played
	// iStabLayers times at once (the descriptor picks one of its four files each time: a thicker, louder hit) and that layer at
	// fKillLayerVolume. a_vol: the handle's own volume, 0-1
	// every one of them plays (playing, valid, all volumes 1.00, inside the full-volume distance), and the files are sound 16-bit PCM.
	// The one difference between what is heard and what is not: the blade out / in follow a node of the player (SetObjectToFollow);
	// every kill sound - ours and the game's own stab, which we play in place of the graph's - was put at a point only. So a sound
	// asked for at a point near the player follows the player's bone nearest to it now. Taken as the cause, not proven
	RE::NiAVObject* NearPlayerNode(const RE::NiPoint3& a_pos)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* root = pc ? pc->Get3D(false) : nullptr;
		if (!root || !g_cfg.soundFollow)
			return nullptr;
		RE::NiAVObject* best = nullptr;
		float           bestD = 250.f;
		for (const char* n : { "NPC R Hand [RHnd]", "NPC L Hand [LHnd]", "NPC Head [Head]", "NPC Spine2 [Spn2]" })
			if (auto* o = root->GetObjectByName(n)) {
				const float dCand = o->world.translate.GetDistance(a_pos);
				if (dCand < bestD) {
					bestD = dCand;
					best = o;
				}
			}
		return best;
	}

	int Play(RE::BGSSoundDescriptorForm* d, RE::NiAVObject* at, const RE::NiPoint3* pos = nullptr, float a_vol = 1.f)
	{
		if (!at && pos)
			at = NearPlayerNode(*pos);
		if (!g_cfg.sound || !d)
			return 1;
		static thread_local bool t_layering = false;
		if (d == g_sndStab && !t_layering && g_cfg.stabLayers > 1) {
			t_layering = true;
			for (int i = 1; i < g_cfg.stabLayers; ++i)
				Play(d, at, pos, a_vol);
			t_layering = false;
		}
		if (d == g_sndStab)
			a_vol *= g_cfg.stabVol;   // 11-21 each layer once (the layers above come back through here)
		auto* am = RE::BSAudioManager::GetSingleton();
		if (!am)
			return 2;
		RE::BSSoundHandle h;
		if (!am->GetSoundHandle(h, d))
			return 3;
		RE::NiPoint3 where{};
		if (at) {
			h.SetPosition(at->world.translate);
			h.SetObjectToFollow(at);
			where = at->world.translate;
		} else if (pos) {
			h.SetPosition(*pos);
			where = *pos;
		}
		if (a_vol < 0.999f)
			h.SetVolume(a_vol);
		const bool ok = h.Play();
		if (const char* nm = ok ? KillSoundName(d) : nullptr) {
			float dist = -1.f;
			if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->cameraRoot)
				dist = cam->cameraRoot->world.translate.GetDistance(where);
			std::scoped_lock l(g_probeMx);
			if (g_probes.size() < 32)
				g_probes.push_back({ h, g_now + 0.3, nm, dist, at ? std::string(at->name.c_str()) : std::string() });
		}
		return ok ? 0 : 4;
	}

	void SoundProbeTick()
	{
		std::vector<SoundProbe> due;
		{
			std::scoped_lock l(g_probeMx);
			for (auto it = g_probes.begin(); it != g_probes.end();) {
				if (g_now >= it->at || g_now + 5. < it->at) {   // (a load resets the clock)
					due.push_back(*it);
					it = g_probes.erase(it);
				} else
					++it;
			}
		}
		for (auto& p : due) {
			auto* d = p.name == std::string_view("sting") ? g_sndKillBG : p.name == std::string_view("stab") ? g_sndStab :
				p.name == std::string_view("ground layer") ? g_sndKillGround : g_sndKillAir;
			SKSE::log::info("sound check 0.3 s after: {} playing {} (state {}, valid {}), {:.0f} from the camera, {}; category {}", p.name,
				p.h.IsPlaying(), static_cast<int>(p.h.state.get()), p.h.IsValid(), p.dist,
				p.follows.empty() ? std::string("at a point") : "following '" + p.follows + "'", CategoryChain(d));
		}
	}

	// a vanilla sound by the name the graph uses for it (SoundPlay.<name>)
	int PlayNamed(const char* a_name, const RE::NiPoint3& a_pos)
	{
		if (!g_cfg.sound)
			return 1;
		auto* am = RE::BSAudioManager::GetSingleton();
		if (!am)
			return 2;
		RE::BSSoundHandle h;
		am->GetSoundHandleByName(h, a_name, 0x1A);
		if (!h.IsValid())
			return 3;
		h.SetPosition(a_pos);
		if (auto* o = NearPlayerNode(a_pos))   // 11-20 as Play: following a bone of the player
			h.SetObjectToFollow(o);
		return h.Play() ? 0 : 4;
	}

	// where a stab is heard: the blade hand, right by the listener in either view (a point 90 over the victim's feet was far from a
	// sleeper in a bedroll and from a body on the ground)
	RE::NiPoint3 BladeSoundPos(RE::PlayerCharacter* pc, RE::Actor* a_target, int s)
	{
		auto* root = pc->Get3D(false);
		if (auto* hand = root ? root->GetObjectByName(s == kL ? "NPC L Hand [LHnd]" : "NPC R Hand [RHnd]") : nullptr)
			return hand->world.translate;
		auto pos = a_target->GetPosition();
		pos.z += 90.f;
		return pos;
	}

	// ---- first-person copy of the bracer ---------------------------------------------------------------------
	struct FirstPersonCopy
	{
		RE::NiPointer<RE::NiNode> node;
		RE::NiAVObject*           root = nullptr;    // identity: the 1P root it hangs on
		RE::TESObjectARMO*        armor = nullptr;
	} g_fp;   // under g_mx

	RE::TESObjectARMO* WornBracerArmor(RE::PlayerCharacter* pc)
	{
		auto* worn = pc->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight);
		return worn && g_kw && worn->HasKeyword(g_kw) ? worn : nullptr;
	}

	RE::NiNode* LoadModel(const char* path)
	{
		RE::NiPointer<RE::NiNode> model;
		RE::BSModelDB::DBTraits::ArgsType args{};
		const std::string full = std::string("Meshes\\") + path;
		for (const char* p : { full.c_str(), path })
			if (RE::BSModelDB::Demand(p, model, args) == RE::BSResource::ErrorCode::kNone && model)
				return static_cast<RE::NiNode*>(model->Clone());
		return nullptr;
	}

	// the shared model, not a clone: skeletons carry controllers that cloning them mid-load crashed on (1st-person
	// skeleton.nif, NiFloatExtraDataController). Read only - never change or update it.
	RE::NiPointer<RE::NiNode> DemandModel(const char* path)
	{
		RE::NiPointer<RE::NiNode> model;
		RE::BSModelDB::DBTraits::ArgsType args{};
		const std::string full = std::string("Meshes\\") + path;
		for (const char* p : { full.c_str(), path })
			if (RE::BSModelDB::Demand(p, model, args) == RE::BSResource::ErrorCode::kNone && model)
				return model;
		return nullptr;
	}

	// a node's transform relative to an ancestor (its bind pose in an unanimated model)
	RE::NiTransform ModelOf(const RE::NiAVObject* a_node, const RE::NiAVObject* a_root)
	{
		RE::NiTransform t;
		for (auto* o = a_node; o && o != a_root; o = o->parent)
			t = o->local * t;
		return t;
	}

	void DropFirstPerson()
	{
		if (g_fp.node && g_fp.node->parent)
			g_fp.node->parent->DetachChild(g_fp.node.get());
		g_fp = {};
	}

	// rebind every skinned shape under a_node to the bones of the same names under a_skel. False if one is missing.
	bool Rebind(RE::NiAVObject* a_node, RE::NiNode* a_skel, int& a_shapes)
	{
		bool ok = true;
		if (auto* g = a_node->AsGeometry()) {
			auto* skin = g->GetGeometryRuntimeData().skinInstance.get();
			if (skin && skin->skinData) {
				// NiSkinData::bones (SE/AE offset 0x58; the cross-VR headers hide the member)
				const auto nb = *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<std::uintptr_t>(skin->skinData.get()) + 0x58);
				for (std::uint32_t i = 0; i < nb; ++i) {
					auto* old = skin->bones[i];
					auto* b = old ? a_skel->GetObjectByName(old->name) : nullptr;
					if (!b) {
						SKSE::log::warn("1P bracer: bone '{}' not in the 1st-person skeleton", old ? old->name.c_str() : "?");
						ok = false;
						continue;
					}
					skin->bones[i] = b;
					skin->boneWorldTransforms[i] = &b->world;
				}
				skin->rootParent = a_skel;
				++a_shapes;
			}
		}
		if (auto* n = a_node->AsNode())
			for (auto& c : n->GetChildren())
				if (c)
					ok = Rebind(c.get(), a_skel, a_shapes) && ok;
		return ok;
	}

	// a copy on the 1st-person skeleton that g_fp does not hold (it forgot one): nothing would ever cull its shapes, so
	// it would keep showing the bracer and both blades whatever is worn
	void DropLeftoverCopies(RE::NiNode* a_skel)
	{
		std::vector<RE::NiPointer<RE::NiAVObject>> old;
		for (auto& c : a_skel->GetChildren())
			if (c && c.get() != g_fp.node.get() && c->name == "HiddenBlade_1P")
				old.emplace_back(c);
		for (auto& o : old)
			a_skel->DetachChild(o.get());
		if (!old.empty())
			SKSE::log::warn("1P bracer: removed {} leftover copies from the 1st-person skeleton", old.size());
	}

	void UpdateFirstPerson(RE::PlayerCharacter* pc)
	{
		auto* armor = g_cfg.firstPerson ? WornBracerArmor(pc) : nullptr;
		auto* root = pc->Get3D(true);
		auto* skel = root ? root->AsNode() : nullptr;
		if (skel)
			DropLeftoverCopies(skel);
		if (!armor || !skel) {
			if (g_fp.node)
				DropFirstPerson();
			return;
		}
		if (g_fp.node && g_fp.root == root && g_fp.armor == armor && g_fp.node->parent == skel)
			return;
		DropFirstPerson();
		if (armor->armorAddons.empty() || !armor->armorAddons[0])
			return;
		auto* aa = armor->armorAddons[0];
		const char* path = aa->bipedModel1stPersons[1].GetModel();   // female 1st person (MOD5)
		if (!path || !*path)
			path = aa->bipedModels[1].GetModel();
		if (!path || !*path)
			return;
		auto* clone = LoadModel(path);
		if (!clone) {
			SKSE::log::warn("1P bracer: model {} not loaded", path);
			return;
		}
		int shapes = 0;
		const bool ok = Rebind(clone, skel, shapes);
		clone->name = "HiddenBlade_1P";
		skel->AttachChild(clone, true);
		RE::NiUpdateData ud{};
		clone->Update(ud);
		g_fp.node.reset(clone);
		g_fp.root = root;
		g_fp.armor = armor;
		SKSE::log::info("1P bracer: {} on the 1st-person skeleton, {} skinned shapes{}", path, shapes, ok ? "" : " (some bones missing)");
	}

	float MaxDiff(const RE::NiMatrix3& a, const RE::NiMatrix3& b)
	{
		float d = 0.f;
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				d = std::max(d, std::abs(a.entry[i][j] - b.entry[i][j]));
		return d;
	}

	// the arm / hand / finger bind data above is skeleton_female.nif's; a race can bring its own skeleton, so read the
	// one the player's race really loads (unanimated clone) and use that instead - logged when it differs
	std::string g_bindSkel;
	// 3rd-person finger bind translation / scale (logged against the idle's; the animations use the havok skeleton's
	// joint positions, about a unit off the nif's, and the hands are made for those - so they are not reset)
	RE::NiPoint3 g_fingerT[2][15];
	float        g_fingerS[2][15];
	bool         g_fingerBind = false;
	// 1st-person finger joint local translations: skeletonfirst.hkx rest, what the vanilla 1st-person clips use.
	// JellyFishFP's clips (made on another skeleton) sit up to ~1.6 off them: harmless in their fist, but the open hand
	// on those joints came out twisted - so opening the 1st-person hand also eases the joints back here
	constexpr float kFingerT1P[2][15][3] = {
		{
			{ -2.86039f, -0.92022f, 3.16705f },   // LF00
			{ 0.00000f, 0.00001f, 3.32360f },   // LF01
			{ 0.00000f, -0.00000f, 2.93198f },   // LF02
			{ -2.29484f, -0.07438f, 9.22490f },   // LF10
			{ -0.00000f, 0.00000f, 3.14567f },   // LF11
			{ 0.00000f, -0.00001f, 1.89273f },   // LF12
			{ 0.00500f, -0.17442f, 9.21171f },   // LF20
			{ -0.00001f, 0.00001f, 3.79663f },   // LF21
			{ 0.00001f, 0.00000f, 2.12944f },   // LF22
			{ 1.90196f, -0.71452f, 8.77592f },   // LF30
			{ -0.00001f, 0.00001f, 3.32941f },   // LF31
			{ 0.00000f, -0.00001f, 1.99226f },   // LF32
			{ 3.40424f, -1.56946f, 7.83950f },   // LF40
			{ 0.00000f, -0.00000f, 2.34326f },   // LF41
			{ 0.00000f, -0.00000f, 1.74582f },   // LF42
		},
		{
			{ 2.86039f, -0.92022f, 3.16704f },   // RF00
			{ 0.00000f, -0.00000f, 3.32360f },   // RF01
			{ 0.00000f, 0.00000f, 2.93198f },   // RF02
			{ 2.29483f, -0.07439f, 9.22488f },   // RF10
			{ 0.00001f, 0.00001f, 3.14568f },   // RF11
			{ 0.00000f, 0.00000f, 1.89273f },   // RF12
			{ -0.00499f, -0.17440f, 9.21169f },   // RF20
			{ 0.00000f, 0.00000f, 3.79664f },   // RF21
			{ -0.00001f, -0.00001f, 2.12944f },   // RF22
			{ -1.90195f, -0.71451f, 8.77591f },   // RF30
			{ 0.00000f, 0.00000f, 3.32941f },   // RF31
			{ 0.00000f, 0.00000f, 1.99226f },   // RF32
			{ -3.40423f, -1.56946f, 7.83949f },   // RF40
			{ -0.00001f, -0.00001f, 2.34326f },   // RF41
			{ 0.00001f, 0.00000f, 1.74581f },   // RF42
		},
	};
	bool g_bind1P = false;
	void LoadFirstPersonBind()
	{
		if (g_bind1P)
			return;
		g_bind1P = true;
		for (int s = 0; s < 2; ++s) {
			g_handBind1P[s] = g_handBind[s];
			for (int k = 0; k < 15; ++k)
				g_open1P[s][k] = g_open[s][k];
		}
		const char* path = "Actors\\Character\\_1stPerson\\skeleton.nif";
		auto skel = DemandModel(path);
		if (!skel) {
			SKSE::log::warn("bind: {} not loaded, 1st person uses the 3rd-person hand", path);
			return;
		}
		for (int s = 0; s < 2; ++s) {
			const std::string t(1, kTag[s]);
			if (auto* ha = Find(skel.get(), "NPC " + t + " Hand [" + t + "Hnd]"))
				g_handBind1P[s] = ha->local.rotate;
			int found = 0;
			for (int f = 0; f < 5; ++f)
				for (int j = 0; j < 3; ++j) {
					char buf[48];
					snprintf(buf, sizeof(buf), "NPC %c Finger%d%d [%cF%d%d]", kTag[s], f, j, kTag[s], f, j);
					if (auto* o = Find(skel.get(), buf)) {
						g_open1P[s][f * 3 + j] = j ? Slerp(o->local.rotate, RE::NiMatrix3{}, g_cfg.straighten) : o->local.rotate;
						++found;
					}
				}
			SKSE::log::info("bind: 1st-person {} hand + {} finger joints from {}", t, found, path);
		}
	}

	void LoadSkeletonBind(RE::PlayerCharacter* pc)
	{
		auto* race = pc->GetRace();
		auto* base = pc->GetActorBase();
		if (!race || !base)
			return;
		const auto sex = base->IsFemale() ? RE::SEXES::kFemale : RE::SEXES::kMale;
		const std::string path = race->skeletonModels[sex].model.c_str();
		if (path.empty() || path == g_bindSkel)
			return;
		g_bindSkel = path;
		auto skel = DemandModel(path.c_str());
		if (!skel) {
			SKSE::log::warn("bind: skeleton {} not loaded, keeping the built-in bind pose", path);
			return;
		}
		for (int s = 0; s < 2; ++s) {
			const std::string t(1, kTag[s]);
			auto* up = Find(skel.get(), "NPC " + t + " UpperArm [" + t + "Uar]");
			auto* fo = Find(skel.get(), "NPC " + t + " Forearm [" + t + "Lar]");
			auto* ha = Find(skel.get(), "NPC " + t + " Hand [" + t + "Hnd]");
			const std::string tw[4] = { "NPC " + t + " UpperarmTwist1 [" + t + "Ut1]", "NPC " + t + " UpperarmTwist2 [" + t + "Ut2]",
				"NPC " + t + " ForearmTwist1 [" + t + "Lt1]", "NPC " + t + " ForearmTwist2 [" + t + "Lt2]" };
			RE::NiAVObject* twn[4]{};
			bool ok = up && fo && ha;
			for (int k = 0; k < 4 && ok; ++k)
				ok = (twn[k] = Find(skel.get(), tw[k])) != nullptr;
			if (!ok) {
				SKSE::log::warn("bind: {} lacks the {} arm bones, keeping the built-in bind pose", path, t);
				continue;
			}
			ArmBind b;
			const auto mu = ModelOf(up, skel.get()), mf = ModelOf(fo, skel.get()), mh = ModelOf(ha, skel.get());
			if (auto* sp = Find(skel.get(), "NPC Spine2 [Spn2]")) {
				b.spine = ModelOf(sp, skel.get()).rotate;
				b.haveSpine = true;
			}
			b.upper = mu.rotate;
			b.fore = mf.rotate;
			b.upperDir = mf.translate - mu.translate;
			b.foreDir = mh.translate - mf.translate;
			float d = std::max({ MaxDiff(b.upper, g_armBind[s].upper), MaxDiff(b.fore, g_armBind[s].fore),
				MaxDiff(ha->local.rotate, g_handBind[s]) });
			for (int k = 0; k < 4; ++k) {
				b.twist[k] = twn[k]->local.rotate;
				d = std::max(d, MaxDiff(b.twist[k], g_armBind[s].twist[k]));
			}
			g_armBind[s] = b;
			g_handBind[s] = ha->local.rotate;
			float fd = 0.f;
			for (int f = 0; f < 5; ++f)
				for (int j = 0; j < 3; ++j) {
					char buf[48];
					snprintf(buf, sizeof(buf), "NPC %c Finger%d%d [%cF%d%d]", kTag[s], f, j, kTag[s], f, j);
					if (auto* o = Find(skel.get(), buf)) {
						const int k = f * 3 + j;
						const RE::NiMatrix3 open = j ? Slerp(o->local.rotate, RE::NiMatrix3{}, g_cfg.straighten) : o->local.rotate;
						fd = std::max(fd, MaxDiff(open, g_open[s][k]));
						g_open[s][k] = open;
						g_fingerT[s][k] = o->local.translate;
						g_fingerS[s][k] = o->local.scale;
						g_fingerBind = true;
					}
				}
			SKSE::log::info("bind: {} {} arm read from the race skeleton (differs from built-in by {:.3f}, fingers {:.3f}); "
							"ForearmTwist1 under '{}'",
				path, t, d, fd, twn[2]->parent ? twn[2]->parent->name.c_str() : "?");
		}
	}

	// ---- player nodes ----------------------------------------------------------------------------------------
	using NodeList = std::vector<RE::NiPointer<RE::NiAVObject>>;
	struct BracerParts
	{
		NodeList in[2], out[2], other[2];   // [side]; other: the bracer itself and the mechanism
	};
	NodeList g_staleParts;   // what RescanPlayer culled because the worn bracer does not have it (under g_mx)

	// every HiddenBlade_<part>_<L|R> under a_node: a second copy of a shape is culled like the first, never left showing
	void CollectParts(RE::NiAVObject* a_node, BracerParts& a_parts)
	{
		const std::string_view nm = a_node->name.c_str() ? a_node->name.c_str() : "";
		if (nm.size() > 14 && nm.starts_with("HiddenBlade_") && nm[nm.size() - 2] == '_' && (nm.back() == 'L' || nm.back() == 'R')) {
			const int s = nm.back() == 'L' ? kL : kR;
			auto&     list = nm.starts_with("HiddenBlade_BladeIn_") ? a_parts.in[s] : nm.starts_with("HiddenBlade_BladeOut_") ? a_parts.out[s] : a_parts.other[s];
			list.emplace_back(a_node);
		}
		if (auto* n = a_node->AsNode())
			for (auto& c : n->GetChildren())
				if (c)
					CollectParts(c.get(), a_parts);
	}

#include "blade_slide.inc"   // 11-11: the blade slides along the rail

	void RescanPlayer(RE::PlayerCharacter* pc)
	{
		UpdateFirstPerson(pc);
		LoadSkeletonBind(pc);
		LoadFirstPersonBind();
		PlayerNodes n;
		BracerParts parts[2];
		for (int r = 0; r < 2; ++r) {
			auto* root = pc->Get3D(r == 1);
			n.root[r] = root;
			if (!root)
				continue;
			CollectParts(root, parts[r]);
			for (std::size_t k = 0; k < std::size(kThrowBones); ++k)
				if (auto* o = Find(root, kThrowBones[k]))
					n.throwArm[r][k].reset(o);
			for (std::size_t k = 0; k < std::size(kFlickBones); ++k)
				if (auto* o = Find(root, kFlickBones[k]))
					n.flickArm[r][k].reset(o);
			if (r == 0) {
				if (auto* o = Find(root, "NPC Root [Root]"))
					n.npcRoot.reset(o);
				if (auto* o = Find(root, "NPC COM [COM ]"))
					n.bodyCom.reset(o);
				const char* spn[3] = { "NPC Spine [Spn0]", "NPC Spine1 [Spn1]", "NPC Spine2 [Spn2]" };
				for (int k = 0; k < 3; ++k)
					if (auto* o = Find(root, spn[k]))
						n.bodySpine[k].reset(o);
				const char* leg[2][3] = { { "NPC L Thigh [LThg]", "NPC L Calf [LClf]", "NPC L Foot [Lft ]" }, { "NPC R Thigh [RThg]", "NPC R Calf [RClf]", "NPC R Foot [Rft ]" } };
				for (int s2 = 0; s2 < 2; ++s2)
					for (int k = 0; k < 3; ++k)
						if (auto* o = Find(root, leg[s2][k]))
							n.bodyLeg[s2][k].reset(o);
			}
			if (auto* o = Find(root, "WEAPON"))
				n.throwWeapon[r].reset(o);
			for (int s = 0; s < 2; ++s) {
				for (int f = 0; f < 5; ++f)
					for (int j = 0; j < 3; ++j) {
						char buf[48];
						snprintf(buf, sizeof(buf), "NPC %c Finger%d%d [%cF%d%d]", kTag[s], f, j, kTag[s], f, j);
						if (auto* o = Find(root, buf))
							n.finger[r][s][f * 3 + j].reset(o);
					}
				if (auto* o = Find(root, std::string("NPC ") + kTag[s] + " Hand [" + kTag[s] + "Hnd]"))
					n.hand[r][s].reset(o);
				if (r == 1)
					if (auto* o = Find(root, std::string("NPC ") + kTag[s] + " Forearm [" + kTag[s] + "Lar]"))
						n.fore1P[s].reset(o);
				if (r == 1 && s == kL)
					for (std::size_t k = 0; k < std::size(kGuardBones); ++k)
						if (auto* o = Find(root, kGuardBones[k]))
							n.guard[k].reset(o);
				if (r == 0 && s == kL)
					for (std::size_t k = 0; k < kBlockBones; ++k)
						if (auto* o = Find(root, kGuardBones[k]))
							n.block3P[k].reset(o);
				if (r == 0) {
					if (auto* o = Find(root, "NPC Spine2 [Spn2]"))
						n.spine.reset(o);
						if (auto* o = Find(root, "NPC Spine1 [Spn1]"))
							n.gunSpine[0].reset(o);
						if (auto* o = Find(root, "NPC Spine2 [Spn2]"))
							n.gunSpine[1].reset(o);
						if (auto* o = Find(root, "NPC Head [Head]"))
							n.gunHead.reset(o);
						if (auto* o = Find(root, "NPC Neck [Neck]"))
							n.gunNeck.reset(o);
						if (auto* o = Find(root, "NPC COM [COM ]"))
							n.gunCom.reset(o);
					if (auto* o = Find(root, std::string("NPC ") + kTag[s] + " UpperArm [" + kTag[s] + "Uar]"))
						n.upper[s].reset(o);
					if (auto* o = Find(root, std::string("NPC ") + kTag[s] + " Forearm [" + kTag[s] + "Lar]"))
						n.fore[s].reset(o);
					const std::string tw[4] = { std::string("NPC ") + kTag[s] + " UpperarmTwist1 [" + kTag[s] + "Ut1]",
						std::string("NPC ") + kTag[s] + " UpperarmTwist2 [" + kTag[s] + "Ut2]",
						std::string("NPC ") + kTag[s] + " ForearmTwist1 [" + kTag[s] + "Lt1]",
						std::string("NPC ") + kTag[s] + " ForearmTwist2 [" + kTag[s] + "Lt2]" };
					for (int k = 0; k < 4; ++k)
						if (auto* o = Find(root, tw[k]))
							n.twist[s][k].reset(o);
				}
			}
		}
		// the worn bracer decides, not what happens to hang on the skeletons: a biped can keep an armor that came off, and
		// its blade must not count as a blade (nor show). The 1st-person copy is built from the worn armor, so it knows the
		// sides; without one the 3rd-person model is all there is.
		for (auto& o : g_staleParts)
			o->SetAppCulled(false);
		g_staleParts.clear();
		const bool worn = WornBracerArmor(pc) != nullptr;
		for (int s = 0; s < 2; ++s) {
			const bool has = worn && (!g_fp.node || !parts[1].out[s].empty());
			for (int r = 0; r < 2; ++r) {
				auto& p = parts[r];
				if (has) {
					auto& in = r == 1 ? n.in1P[s] : n.in[s];   // 1st person: hidden (pokes out of a fist)
					in.insert(in.end(), p.in[s].begin(), p.in[s].end());
					n.out[s].insert(n.out[s].end(), p.out[s].begin(), p.out[s].end());
					continue;
				}
				for (auto* list : { &p.in[s], &p.out[s], &p.other[s] })
					for (auto& o : *list)
						if (!o->GetAppCulled()) {
							o->SetAppCulled(true);
							g_staleParts.emplace_back(o);
						}
			}
		}
		const bool changed = n.out[0].size() != g_nodes.out[0].size() || n.out[1].size() != g_nodes.out[1].size();
		g_nodes = std::move(n);
		BladeSlide::Sync(g_nodes.out, g_nodes.in, g_nodes.in1P, g_cfg.bladeSlide);
		if (changed)
			SKSE::log::info("player blades: L {} R {} (L 3rd/1st on the skeletons {}/{}, R {}/{}, bracer worn {}, stale parts hidden {})", g_nodes.out[0].size(),
				g_nodes.out[1].size(), parts[0].out[0].size(), parts[1].out[0].size(), parts[0].out[1].size(), parts[1].out[1].size(), worn, g_staleParts.size());
	}

	void HideNpcBlades()
	{
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		for (auto& h : pl->highActorHandles) {
			auto a = h.get();
			if (!a || !a->Is3DLoaded() || BhInKill(a.get()))
				continue;
			auto* root = a->Get3D(false);
			for (int s = 0; s < 2; ++s)
				if (auto* o = Find(root, std::string("HiddenBlade_BladeOut_") + kTag[s]); o && !o->GetAppCulled())
					o->SetAppCulled(true);
		}
	}

	// ---- blade logic -----------------------------------------------------------------------------------------
	bool IsUnarmed(RE::TESForm* f)
	{
		if (!f)
			return true;
		auto* w = f->As<RE::TESObjectWEAP>();
		return w && w->IsHandToHandMelee();
	}

	bool RightHoldsWeapon(RE::PlayerCharacter* pc);

	bool HandEmpty(RE::PlayerCharacter* pc, int s)
	{
		auto* mine = pc->GetEquippedObject(s == kL);
		if (!IsUnarmed(mine))
			return false;
		if (s == kL) {   // a two-handed weapon / bow / staff in the right hand uses both hands
			if (auto* w = pc->GetEquippedObject(false); w && w->Is(RE::FormType::Weapon)) {
				auto* weap = w->As<RE::TESObjectWEAP>();
				if (weap->IsTwoHandedSword() || weap->IsTwoHandedAxe() || weap->IsBow() || weap->IsCrossbow() ||
					weap->IsStaff())
					return false;
			}
		}
		return true;
	}

	// a_want: the left blade is wanted (LT). Swords / axes / maces hold the guard all along; a dagger only while LT is
	// held (JellyFishFP DAGGER keeps its own left arm otherwise; adding to it made the arm jump between two poses)
	bool GuardWanted(RE::PlayerCharacter* pc, bool a_want, float& a_cap)
	{
		a_cap = 1.f;
		if (!g_cfg.guard1P || g_killActive || GunBusy() || g_throw.clip >= 0 || g_nodes.out[kL].empty() ||   // 11-11 not under the gun's / a throw's arms
			pc->AsActorState()->GetWeaponState() != RE::WEAPON_STATE::kDrawn)   // not while drawing / sheathing
			return false;
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (!cam || !cam->IsInFirstPerson() || pc->IsOnMount() || pc->AsActorState()->IsSprinting() ||
			(g_cfg.guardDropAttack && pc->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone) ||
			pc->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal || !HandEmpty(pc, kL))
			return false;
		auto* r = pc->GetEquippedObject(false);
		auto* w = r ? r->As<RE::TESObjectWEAP>() : nullptr;
		if (!w)
			return false;
		if (w->IsOneHandedDagger()) {
			if (g_cfg.guardDagger)
				return true;
			a_cap = g_cfg.guardDagger3;
			return a_want && a_cap > 0.f;
		}
		return w->IsOneHandedSword() || w->IsOneHandedAxe() || w->IsOneHandedMace();
	}

	bool Wanted(RE::PlayerCharacter* pc, int s)
	{
		auto& st = g_side[s];
		if (st.held && g_now - st.lastEvent > 0.5)   // lost the button-up (menu opened while held)
			st.held = false;
		if (!g_cfg.enable || g_nodes.out[s].empty())
			return false;
		if (g_kill.active && IsDualRip(g_kill.kit))   // 11-17 a both-blade riposte: the pressed hand's blade stays out, the other springs out with the thrust
			return !g_kill.retracted && !g_kill.weapon && (g_kill.side == s || g_kill.animT >= kDualRipPop[g_kill.kit - kKitDualRipJaw]);
		if (g_kill.active && (g_kill.side == s || g_dualVictim.load()))   // weapons sheathed or not: bed / seated kills always sheathe them; a double kill: both
			return !g_kill.retracted && !g_kill.weapon && (IsGroundDual(g_kill.kit) ? g_kill.animT >= DualPopAtOf(g_kill.kit) : (g_kill.kit >= 0 && g_kill.kit < kKitCount && KitOf(g_kill.kit).slot == 1 && !IsRunKit(g_kill.kit)) ? g_kill.animT >= kQuickPopAt : true);   // (11-21 the running shove: out from the start, its stab is at 0.2 s) the double kill's clip: both spring out with the thrust (two sounds)
		// 11-11 the flick: the throwing hand holds a knife - its blade in (LT still held after an LT kill would have it out); the gun branch: the left
		if (FlickHandBusy(s))
			return false;
		if (SlideCut::BladeOut(s))   // 12-07 (2.1.1) the slide cut: out from the press to the arm's way back
			return true;
		// LT / RT never draw weapons then, so they cannot need them drawn
		const bool bladeOnly = s == kL ? g_cfg.ltBladeOnly : g_cfg.rtBladeOnly;
		if ((!bladeOnly && !pc->AsActorState()->IsWeaponDrawn()) || !HandEmpty(pc, s))
			return false;
		if (s == kL && g_ltChord)   // LT + RB / RT: the hand is busy with something else
			return false;
		if (s == kL && st.held && g_cfg.chordGrace > 0.f && g_now - st.pressAt < g_cfg.chordGrace && g_now - st.released >= g_cfg.linger)
			return false;           // a chord may be coming: no blade yet
		return st.held || g_now - st.released < g_cfg.linger;
	}

	// ---- assassination ---------------------------------------------------------------------------------------
	std::atomic<const char*> g_killEndTag{ nullptr };   // the graph event that ended the kill (log only)

	class KillAnimSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
		{
			if (!e || !e->tag.c_str())
				return RE::BSEventNotifyControl::kContinue;
			const std::string_view tag = e->tag.c_str();
			if (tag == "SoundPlay.NPCKillStabIn" || tag == "HitFrame")
				g_killStab = true;
			else if (tag == "PairEnd" || tag == "KillMoveEnd" || tag == "pairedStop") {
				g_killEndTag = tag == "PairEnd" ? "PairEnd" : tag == "KillMoveEnd" ? "KillMoveEnd" : "pairedStop";
				g_killEnd = true;
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_killAnimSink;

	bool WearsBracer(RE::PlayerCharacter* pc)
	{
		auto* worn = pc->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight);
		return worn && g_kw && worn->HasKeyword(g_kw);
	}

	// under an active calm effect (Calm / Pacify)
	bool IsCalmed(RE::Actor* a)
	{
		auto* mt = a->AsMagicTarget();
		auto* list = mt ? mt->GetActiveEffectList() : nullptr;
		if (!list)
			return false;
		for (auto* e : *list) {
			auto* mgef = e ? e->GetBaseObject() : nullptr;
			if (mgef && mgef->GetArchetype() == RE::EffectArchetypes::ArchetypeID::kCalm &&
				!e->flags.any(RE::ActiveEffect::Flag::kInactive))
				return true;
		}
		return false;
	}

	// lasts, its surrender effect / the calm after it, the DBSurrenderYes faction (taken up); Surrender - Bounty Hunter: its captives.
	// (A surrender makes the NPC essential and keeps it in bleedout at 0 health: a kill only "knocked it out" and it stood up alive.)
	RE::SpellItem*    g_dbsMarker = nullptr;     // DB Surrender.esp 0x807 DBSurrenderMarker
	RE::EffectSetting* g_dbsCalm = nullptr;      // 0x801 SurrenderCalmEffect (DBSurrenderActive)
	RE::EffectSetting* g_dbsAfterCalm = nullptr; // 0x823 SurrenderAfterCalmEffect
	RE::TESFaction*   g_dbsYes = nullptr;        // 0x817 DBSurrenderYes
	RE::TESFaction*   g_sbhCaptive = nullptr;    // Surrender Bounty Hunter.esp 0x09 SBH_CaptiveFaction
	// 11-30 (a player: "exclude ghosts from assassinations, an option, off by default"): a ghost = the ActorTypeGhost keyword (Skyrim.esm
	// 0x0D205E, on the NPC or its race: vanilla's 88 ghosts - Halldir's bandits, the Sanctuary's sentries, the Soul Cairn's souls...) or
	// the engine's own IsGhost (the base's Is Ghost flag - some ghosts have only that - or a script's SetGhost). FormIDs and flags only:
	// the game's language plays no part
	bool IsGhostLike(RE::Actor* a)
	{
		if (!a)
			return false;
		if (a->IsGhost())
			return true;
		if (!g_kwGhost)
			return false;
		if (a->HasKeyword(g_kwGhost))
			return true;
		auto* race = a->GetRace();
		return race && race->HasKeyword(g_kwGhost);
	}
	// [Assassinate] bSkipGhosts: off every kill's target list (ground, air, double kill's second, riposte, chain / flick, recruits, storm)
	bool SkipGhost(RE::Actor* a) { return g_cfg.killSkipGhosts && IsGhostLike(a); }

	bool IsSurrendered(RE::Actor* a)
	{
		if (!a || a->IsDead())
			return false;
		if ((g_dbsMarker && a->HasSpell(g_dbsMarker)) || (g_dbsYes && a->IsInFaction(g_dbsYes)) || (g_sbhCaptive && a->IsInFaction(g_sbhCaptive)))
			return true;
		if (!g_dbsCalm && !g_dbsAfterCalm)
			return false;
		auto* mt = a->AsMagicTarget();
		auto* list = mt ? mt->GetActiveEffectList() : nullptr;
		if (!list)
			return false;
		for (auto* e : *list) {
			auto* mgef = e ? e->GetBaseObject() : nullptr;
			if (mgef && (mgef == g_dbsCalm || mgef == g_dbsAfterCalm) && !e->flags.any(RE::ActiveEffect::Flag::kInactive))
				return true;
		}
		return false;
	}

	// storm / the flick's chain / a double kill's second one off all of them; the assassination's own target only off the arrested
	// (Surrender - Bounty Hunter's captives). A DB Surrender kneeler was made essential by it (its base: SetEssential, health held at 0):
	// before the kill that is undone (Unsurrender) - unless the base was essential in the plugins already (g_essAtLoad) or an alias keeps it
	std::unordered_set<RE::FormID> g_essAtLoad;   // the NPCs essential at kDataLoaded (no save read yet: the plugins' own flags)
	bool IsArrested(RE::Actor* a)
	{
		return a && !a->IsDead() && g_sbhCaptive && a->IsInFaction(g_sbhCaptive);
	}
	bool DbsKneeling(RE::Actor* a)
	{
		return IsSurrendered(a) && !IsArrested(a);
	}
	bool AliasKeepsAlive(RE::Actor* a)
	{
		auto* x = a->extraList.GetByType<RE::ExtraAliasInstanceArray>();
		if (!x)
			return false;
		for (auto* d : x->aliases)
			if (d && d->alias && d->alias->flags.any(RE::BGSBaseAlias::FLAGS::kEssential, RE::BGSBaseAlias::FLAGS::kProtected))
				return true;
		return false;
	}
	void Unsurrender(RE::Actor* a)
	{
		if (!a || !a->IsEssential() || !DbsKneeling(a))
			return;
		std::vector<RE::TESActorBase*> bases{ a->GetActorBase() };
		bool                           wasEssential = false;
		const auto at = [](RE::TESActorBase* b) { return b && g_essAtLoad.contains(b->GetFormID()); };
		if (auto* lv = a->extraList.GetByType<RE::ExtraLeveledCreature>()) {
			bases.push_back(lv->originalBase);
			bases.push_back(lv->templateBase);
			wasEssential = at(lv->originalBase) || at(lv->templateBase);
		} else
			wasEssential = at(a->GetActorBase());
		if (wasEssential || AliasKeepsAlive(a)) {
			SKSE::log::info("surrender: {:08X} '{}' kneels, but is essential of its own ({}): knocked out as any essential one", a->GetFormID(), a->GetName(),
				wasEssential ? "its base" : "a quest's alias");
			return;
		}
		for (auto* b : bases)
			if (b && b->actorData.actorBaseFlags.all(RE::ACTOR_BASE_DATA::Flag::kEssential))
				b->actorData.actorBaseFlags.reset(RE::ACTOR_BASE_DATA::Flag::kEssential);
		a->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kEssential);
		SKSE::log::info("surrender: {:08X} '{}' kneels (DB Surrender made it essential): no longer, for the kill", a->GetFormID(), a->GetName());
	}

	// an enemy: hostile, or calmed (Calm / Pacify make an enemy non-hostile while they last - still a target)
	bool IsEnemy(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		return a->IsHostileToActor(pc) || IsCalmed(a);
	}

	// 11-20 fair game for one standing with the weapons sheathed (the stance that only takes enemies): an enemy - or one who wears the
	// ring that turns shots and spells aside (ward.inc; Ezio's third quest's Solvar). The quest had made him hostile for this alone, and
	// that was his undoing as a runner: the followers went for him, he stood in a fight / searching between every two steps, and
	// the quest's "stuck" hops took him down the whole road instead. Only the blade gets the ring's wearer, so the blade may always
	// try; he is hostile to nobody again
	namespace ward
	{
		bool Wears(RE::Actor* a);
	}
	// fair game too: the quests' neutral targets (a chase's runner above all) taken with the weapons sheathed, still neutral (no fight, no
	// followers on them; a witness's bounty as ever). Without that plugin no keyword: as before
	namespace recruitq
	{
		constexpr RE::FormID kContractKwID = 0x806;
		RE::BGSKeyword*      g_contractKw = nullptr;
		// 12-15 the assassination missives (HiddenBlade_Missives.esp): HBMS_Target 0x801 on its targets' NPC_ records - the same meaning
		RE::BGSKeyword*      g_missiveKw = nullptr;
		// 12-08 (item 4): HBRQ_RecruitAlly 0x825 on the recruits' NPC_ records (the 12, R12's Lara and her three children), before
		// they join and after: never a witness of the player's kills (FindWitness only - not a friend for anything else)
		constexpr RE::FormID kAllyKwID = 0x825;
		RE::BGSKeyword*      g_allyKw = nullptr;
		void Load()
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (dh && dh->LookupModByName("HiddenBlade_Recruit.esp"))
				g_contractKw = dh->LookupForm<RE::BGSKeyword>(kContractKwID, "HiddenBlade_Recruit.esp");
			SKSE::log::info("recruit quests: the contract target keyword {}", g_contractKw ? "found" : "not there (no HiddenBlade_Recruit.esp) - off");
			if (dh && dh->LookupModByName("HiddenBlade_Missives.esp"))
				g_missiveKw = dh->LookupForm<RE::BGSKeyword>(0x801, "HiddenBlade_Missives.esp");
			SKSE::log::info("missives: the target keyword {}", g_missiveKw ? "found" : "not there (no HiddenBlade_Missives.esp) - off");
			if (dh && dh->LookupModByName("HiddenBlade_Recruit.esp"))
				g_allyKw = dh->LookupForm<RE::BGSKeyword>(kAllyKwID, "HiddenBlade_Recruit.esp");
			SKSE::log::info("recruit quests: the recruits' keyword (no witness) {}", g_allyKw ? "found" : "not there - off");
		}
		bool Marked(RE::Actor* a) { return a && !a->IsDead() && ((g_contractKw && a->HasKeyword(g_contractKw)) || (g_missiveKw && a->HasKeyword(g_missiveKw))); }

		bool Ally(RE::Actor* a) { return g_allyKw && a && a->HasKeyword(g_allyKw); }
	}
	bool FairGame(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		return IsEnemy(a, pc) || (!a->IsPlayerTeammate() && (ward::Wears(a) || recruitq::Marked(a)));
	}

	// kill takes the nearest humanoid in reach - in a town that can be whoever walks between the two. While a marked target
	// (recruitq::Marked) is loaded within fSpareRange, only fair game counts: the target itself, enemies, the calmed
	bool BystandersSpared(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.spareBystanders || (!recruitq::g_contractKw && !recruitq::g_missiveKw))
			return false;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return false;
		const auto pp = pc->GetPosition();
		for (auto& h : pl->highActorHandles) {
			auto  ptr = h.get();
			auto* a = ptr.get();
			if (a && a != pc && a->Is3DLoaded() && recruitq::Marked(a) && a->GetPosition().GetDistance(pp) <= g_cfg.spareRange)
				return true;
		}
		return false;
	}

	// 11-20 (a player's report: "a follower near me gets killed by mistake"). The kill's own target search left followers out by the
	// teammate flag, and nothing else asked: a follower's stray swing touching the player inside the parry window was parried and got
	// the riposte's window and marker (LT / RT then killed it); a knife or a shot that met one with no weapon drawn was the "caught
	// unarmed" one-hit kill; a blade swing that grazed one while sneaking was the sneak attack's one-hit kill. One test for all of them -
	// on the player's side: the teammate flag, CurrentFollowerFaction (a follower framework's own follower without the flag), a summon /
	// raised thrall the player commands, a Brotherhood recruit
	RE::TESFaction* g_followerFaction = nullptr;   // Skyrim.esm 0x5C84E CurrentFollowerFaction (rank -1 = not following: IsInFaction is false)
	bool IsFriend(RE::Actor* a)
	{
		if (!a)
			return false;
		if (a->IsPlayerTeammate() || BhIsRecruit(a))   // 11-20 fix: this line had become IsFriend(a) itself (endless recursion)
			return true;
		if (g_followerFaction && a->IsInFaction(g_followerFaction))
			return true;
		if (a->IsCommandedActor()) {
			auto c = a->GetCommandingActor();
			return c && c.get() == RE::PlayerCharacter::GetSingleton();
		}
		return false;
	}

	// in furniture but on its feet (leaning on a wall, at a standing work place): the hips too high for a seat. Lean markers are
	// furniture, and furniture was off limits for the paired kills
	bool LeansInFurniture(RE::Actor* a)
	{
		if (!g_cfg.kitLeaning || a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kIsSitting)
			return false;
		auto* root = a->Get3D(false);
		auto* pelvis = root ? root->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
		return pelvis && pelvis->world.translate.z - root->world.translate.z > 55.f;
	}

	// out of its furniture, at once (as the climb fix does for the player)
	void LeaveFurniture(RE::Actor* a)
	{
		a->StopInteractingQuick(true);
		a->NotifyAnimationGraph("IdleForceDefaultState");
		a->AsActorState()->actorState1.sitSleepState = RE::SIT_SLEEP_STATE::kNormal;
		if (auto* proc = a->GetActorRuntimeData().currentProcess)
			proc->ClearFurniture();
	}

	// 0 = not a creature with a paired kill of ours, 1 = on the draugr graph (draugr, skeletons), 2 = falmer
	// 11-25: bCreatures gates the draugr graph only, bFalmer the falmer
	int CreatureKind(RE::Actor* a)
	{
		if ((!g_cfg.kitCreatures && !g_cfg.kitFalmer) || (g_kwNPC && a->HasKeyword(g_kwNPC)))
			return 0;
		auto* race = a->GetRace();
		auto* base = a->GetActorBase();
		if (!race || !base)
			return 0;
		const char* c = race->behaviorGraphProjectNames[base->GetSex() == RE::SEX::kFemale ? 1 : 0].c_str();
		if (!c)
			return 0;
		std::string n = c;
		std::transform(n.begin(), n.end(), n.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
		if (n.find("draugr") != std::string::npos)
			return g_cfg.kitCreatures && g_creatureIdle[0] ? 1 : 0;
		if (n.find("falmer") != std::string::npos)
			return g_cfg.kitFalmer && g_creatureIdle[1] ? 2 : 0;
		return 0;
	}

	// falmer behaviour graph (not gated by bKitCreatures or the creature clips, as CreatureKind is)
	bool HumanoidPrey(RE::Actor* a)
	{
		if (!a)
			return false;
		if (!g_kwNPC || a->HasKeyword(g_kwNPC))
			return true;
		auto* race = a->GetRace();
		auto* base = a->GetActorBase();
		if (!race || !base)
			return false;
		const char* c = race->behaviorGraphProjectNames[base->GetSex() == RE::SEX::kFemale ? 1 : 0].c_str();
		if (!c)
			return false;
		std::string n = c;
		std::transform(n.begin(), n.end(), n.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
		return n.find("draugr") != std::string::npos || n.find("falmer") != std::string::npos;
	}

	// a_hostileOnly: standing with weapons sheathed - an LT there is also the casual blade flick, so only enemies count.
	// a_why (for the log): the nearest NPC within reach that was turned down, and why
	// where a bed kill puts the player for this sleeper: the variant (bed / bedroll from the pelvis height, front / back
	// from the side of the bed the player is on), the spot and heading, the sleeper's chest
	struct BedPlan
	{
		int          variant = 0;
		RE::NiPoint3 pos, chest;
		float        heading = 0.f;
	};

	// knocked out where they stood by a sleep needle (or JJSC's Slumber, which does the same): down, paralysed, unconscious. No furniture and a ragdoll: the bedroll clips, placed by the body
	bool NeedleAsleep(RE::Actor* a)
	{
		return a->AsActorState()->IsUnconscious() && a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kParalysis) > 0.f;
	}

	// player's own clip: the victim plays no half of a pair), and a ragdoll once dead
	bool GettingUp(RE::Actor* a)
	{
		return a->AsActorState()->GetKnockState() == RE::KNOCK_STATE_ENUM::kGetUp;
	}
	// on the floor outside any furniture (the needle's sleeper, one knocked down, a ragdoll): placed by its bones (PlanGroundKill)
	bool Floored(RE::Actor* a)
	{
		return NeedleAsleep(a) || a->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || a->IsInRagdollState();
	}
	// 12-08 b knocked down (any knock state, or a ragdoll) - from the push to the end of its get-up. No paired killmove takes such a body
	// (the engine turns the pair down - a 12-08 log: nine tries on one lying in knock state 5)
	bool KnockedDown(RE::Actor* a)
	{
		return a->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || a->IsInRagdollState();
	}

	// the clips' frame by the bones, the root says nothing in a ragdoll. In that frame the sleeper's head is toward -Y (bedgeo.py: pelvis y -3, spine2 -25, head -44),
	// so Y is spine2 -> pelvis; the player kneels on whichever side they come from. Which way up the body lies is not looked at: chest or back, the blade goes in by the spine
	// 12-07 (2.1.1) a_pin: the ground pin's spot (kPinRows, per blade hand a_s): on its back / on its face by the chest's side of Spine2
	// (its local Y up or down; the clip's: +0.92 on its back, -0.81 on its face)
	bool PlanGroundKill(RE::PlayerCharacter* pc, RE::Actor* a, BedPlan& out, int a_pin = kGroundNone, int a_s = kR)
	{
		auto* root = a->Get3D(false);
		auto* spine = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		auto* pelvis = root ? root->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
		if (!spine || !pelvis)
			return false;
		const auto S = spine->world.translate;
		const auto pp = pc->GetPosition();
		RE::NiPoint3 Y{ pelvis->world.translate.x - S.x, pelvis->world.translate.y - S.y, 0.f };
		if (Y.Length() < 3.f) {   // doubled up, the spine upright: any way across the player's line to it
			RE::NiPoint3 to{ S.x - pp.x, S.y - pp.y, 0.f };
			if (to.Length() < 1.f)
				return false;
			Y = { to.y, -to.x, 0.f };
		}
		Y.Unitize();
		const RE::NiPoint3 X{ Y.y, -Y.x, 0.f };
		if (a_pin) {
			const bool prone = spine->world.rotate.entry[2][1] < 0.f;
			const bool side = a_pin == kGroundSide;   // 12-07 r4: kneeling by its chest on the blade's side
			out.variant = (side ? kBedSide : kBedPin) + (prone ? 1 : 0);
			const auto& r = (side ? kSideRows : kPinRows)[prone ? 1 : 0][a_s == kL ? 0 : 1];
			out.pos = RE::NiPoint3{ S.x, S.y, 0.f } + X * r.x + Y * r.y;
			const float ground = pelvis->world.translate.z - r.pelvis;
			out.pos.z = std::abs(pp.z - ground) < 30.f ? ground : pp.z;
			const RE::NiPoint3 f = X * r.fx + Y * r.fy;
			out.heading = std::atan2(f.x, f.y);
			out.chest = S;
			return true;
		}
		const bool back = (pp - S).Dot(X) > 0.f;
		out.variant = 2 + (back ? 1 : 0);
		const auto& c = kBedClips[out.variant];
		out.pos = RE::NiPoint3{ S.x, S.y, 0.f } + X * c.x + Y * c.y;
		const float ground = pelvis->world.translate.z - 18.6f;   // the clip's pelvis stands this high
		out.pos.z = std::abs(pp.z - ground) < 30.f ? ground : pp.z;
		const RE::NiPoint3 f = back ? X * -1.f : X;
		out.heading = std::atan2(f.x, f.y);
		out.chest = S;
		return true;
	}

	// 12-07 (2.1.1) lying on the floor, not getting up (a ragdoll / knocked down and still), not the needle's: bLyingKill takes it as the
	// needle's sleeper (it is not moved). Not one still flying (an explosion / the knock-down's lead-in)
	bool LyingStill(RE::Actor* a)
	{
		using K = RE::KNOCK_STATE_ENUM;
		const auto ks = a->AsActorState()->GetKnockState();
		// 12-08 b kQueued is lying too: the knock-down landed, its get-up waits (a 12-08 log: 2 s after the slide cut, knock 5 and a ragdoll -
		// it was taken for a standing kill then)
		if (a->IsDead() || NeedleAsleep(a) || ks == K::kGetUp || ks == K::kExplode || ks == K::kExplodeLeadIn || ks == K::kOutLeadIn)
			return false;
		return ks != K::kNormal || a->IsInRagdollState();
	}
	// 12-07 (2.1.1) a ground kill for this one, and which (kGroundNone / kGroundRide / kGroundSide)? Getting up: bGetUpPin; the needle's
	// sleeper: iNeedleStyle; lying still: iLyingStyle (1: iGroundPinStyle picks, 2: the side stab). Never in a bed / bedroll (furniture), nor
	// without the markers (no side markers: the ride). iGroundPinStyle 0: the side stab when the player is by its chest (more across the body
	// than along it) on the side the blade hand a_s's clip kneels on (kSideRows' x), else the ride
	bool SideStabFits(RE::Actor* a, int a_s)
	{
		auto* root = a->Get3D(false);
		auto* spine = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		auto* pelvis = root ? root->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!spine || !pelvis || !pc)
			return false;
		const auto S = spine->world.translate;
		RE::NiPoint3 Y{ pelvis->world.translate.x - S.x, pelvis->world.translate.y - S.y, 0.f };
		if (Y.Length() < 3.f)
			return false;
		Y.Unitize();
		const RE::NiPoint3 X{ Y.y, -Y.x, 0.f };
		const auto pp = pc->GetPosition();
		const RE::NiPoint3 to{ pp.x - S.x, pp.y - S.y, 0.f };
		const float across = to.Dot(X), along = to.Dot(Y);
		return std::abs(across) >= std::abs(along) && across * kSideRows[0][a_s == kL ? 0 : 1].x > 0.f;
	}
	int GroundStyle(RE::Actor* a, int a_s)
	{
		if (!g_pinSpell[kL] || !g_pinSpell[kR] || !g_bedIdle[kBedPin] || !g_bedIdle[kBedPin + 1])
			return kGroundNone;
		if (a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal || !Floored(a))
			return kGroundNone;
		const int want = GettingUp(a) ? (g_cfg.getUpPin ? 1 : 0) : NeedleAsleep(a) ? g_cfg.needleStyle : g_cfg.lyingStyle;
		if (want <= 0)
			return kGroundNone;
		const bool sides = g_sideSpell[kL] && g_sideSpell[kR] && g_bedIdle[kBedSide] && g_bedIdle[kBedSide + 1];
		if (!sides)
			return kGroundRide;
		if (want >= 2)
			return kGroundSide;
		switch (g_cfg.groundPinStyle) {
		case 1:
			return kGroundRide;
		case 2:
			return kGroundSide;
		case 3:
			{
				static std::mt19937 rng{ std::random_device{}() };
				return std::uniform_int_distribution<int>(0, 1)(rng) ? kGroundSide : kGroundRide;
			}
		default:
			return SideStabFits(a, a_s) ? kGroundSide : kGroundRide;
		}
	}

	bool PlanBedKill(RE::PlayerCharacter* pc, RE::Actor* a, BedPlan& out, int a_pin = kGroundNone, int a_s = kR)
	{
		if (Floored(a))   // 11-19: any body on the floor, not only the needle's
			return PlanGroundKill(pc, a, out, a_pin, a_s);
		auto* root = a->Get3D(false);
		auto* spine = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		auto* pelvis = root ? root->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
		if (!spine || !pelvis)
			return false;
		const auto& rw = root->world;
		RE::NiPoint3 X{ rw.rotate.entry[0][0], rw.rotate.entry[1][0], 0.f }, Y{ rw.rotate.entry[0][1], rw.rotate.entry[1][1], 0.f };
		if (X.Length() < 1e-3f || Y.Length() < 1e-3f)
			return false;
		X.Unitize();
		Y.Unitize();
		const RE::NiPoint3 V = rw.translate;
		const RE::NiPoint3 S = spine->world.translate - V;
		const float sx = S.Dot(X), sy = S.Dot(Y);
		const bool back = (pc->GetPosition() - V).Dot(X) > sx;
		const bool roll = pelvis->world.translate.z - V.z < 35.f;
		out.variant = (roll ? 2 : 0) + (back ? 1 : 0);
		const auto& c = kBedClips[out.variant];
		out.pos = V + X * (sx + c.x) + Y * (sy + c.y);
		const float pz = pc->GetPositionZ();
		out.pos.z = std::abs(pz - V.z) < 30.f ? V.z : pz;
		const RE::NiPoint3 f = back ? X * -1.f : X;
		out.heading = std::atan2(f.x, f.y);
		out.chest = spine->world.translate;
		return true;
	}

	// where a seated kill puts the player for this one and blade hand s: behind the chair, turned toward the blade
	// side; false when it does not sit on a chair (floor sitting, leaning, a crafting station: by its pelvis height)
	bool PlanSitKill(RE::PlayerCharacter* pc, RE::Actor* a, int s, BedPlan& out)
	{
		auto* root = a->Get3D(false);
		auto* neck = root ? root->GetObjectByName("NPC Neck [Neck]") : nullptr;
		auto* pelvis = root ? root->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
		if (!neck || !pelvis)
			return false;
		const auto& rw = root->world;
		const float seat = pelvis->world.translate.z - rw.translate.z;
		if (seat < 25.f || seat > 55.f)
			return false;
		RE::NiPoint3 X{ rw.rotate.entry[0][0], rw.rotate.entry[1][0], 0.f }, Y{ rw.rotate.entry[0][1], rw.rotate.entry[1][1], 0.f };
		if (X.Length() < 1e-3f || Y.Length() < 1e-3f)
			return false;
		X.Unitize();
		Y.Unitize();
		const RE::NiPoint3 V = rw.translate;
		const RE::NiPoint3 N = neck->world.translate - V;
		const auto& c = kSitClips[s];
		out.variant = s;
		out.pos = V + X * (N.Dot(X) + c.x) + Y * (N.Dot(Y) + c.y);
		const float pz = pc->GetPositionZ();
		out.pos.z = std::abs(pz - V.z) < 30.f ? V.z : pz;
		const float yr = c.yaw * 0.0174532925f;
		const RE::NiPoint3 f = X * -std::sin(yr) + Y * std::cos(yr);
		out.heading = std::atan2(f.x, f.y);
		out.chest = neck->world.translate;
		return true;
	}

	// when each actor near was last seen not hunting the player (main thread, every 0.1 s). FindKillTarget may run on the input thread.
	// No record = never seen otherwise (already after the player when it came near, or since a load): no grace
	std::mutex                               g_huntMx;
	std::unordered_map<RE::FormID, double>   g_notHunting;
	double                                   g_huntScanAt = 0.;
	std::atomic<bool>                        g_huntLoaded{ false };
	// "lost sight" in a fight (bSneakLostSight), under g_huntMx: since when its detection of the player has read <= 0 on every scan without a break, and whether on
	// the last scan the player was out of its view (behind it, past +-100 degrees) or hidden from it (no line of sight). 11-06: one reading said nothing - in a fight
	// it flickers between -1 and seeing, with the enemy facing the player and swinging (kills went through mid-fight, front ones, attack state 1 and 12)
	struct LostSight
	{
		double since = 0.;
		bool   hidden = false;
	};
	std::unordered_map<RE::FormID, LostSight> g_lostSight;

	bool FightsPlayer(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		return a->IsInCombat() && !IsCalmed(a) && a->GetActorRuntimeData().currentCombatTarget.get().get() == pc;
	}

	// fighting the player but really lost them: no detection for fCombatLostSightTime on end, not swinging, and the player behind it or out of its sight
	bool LostSightOf(RE::Actor* a, std::string* a_why = nullptr)
	{
		if (!g_cfg.sneakLostSight || g_cfg.combatLostTime <= 0.f) {
			if (a_why)
				*a_why = "losing sight in a fight is off (bSneakLostSight / fCombatLostSightTime 0)";
			return false;
		}
		double since = -1.;
		bool   hidden = false;
		{
			std::scoped_lock lk(g_huntMx);
			if (auto it = g_lostSight.find(a->GetFormID()); it != g_lostSight.end()) {
				since = it->second.since;
				hidden = it->second.hidden;
			}
		}
		const float  lost = since < 0. ? 0.f : static_cast<float>(g_now - since);
		const bool   swinging = a->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
		const bool   ok = since >= 0. && lost >= g_cfg.combatLostTime && !swinging && hidden;
		if (a_why)
			*a_why = fmt::format("{} - no detection for {:.1f} s of {:.1f}, attacking {}, player behind it / out of its sight {}", ok ? "lost sight of the player" : "still on the player",
				lost, g_cfg.combatLostTime, swinging, hidden);
		return ok;
	}

	// hunting the player: in combat with the player as its target, not calmed (a calmed one keeps both for a while after the spell lands
	// although it no longer fights), and it has not really lost them (LostSightOf)
	bool HuntsPlayer(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		return g_cfg.killNotTargeting && FightsPlayer(a, pc) && !LostSightOf(a);
	}

	float DetectedGraceLeft(RE::Actor* a)
	{
		if (g_cfg.detectedGrace <= 0.f)
			return 0.f;
		std::scoped_lock lk(g_huntMx);
		const auto it = g_notHunting.find(a->GetFormID());
		return it == g_notHunting.end() ? 0.f : std::max(0.f, g_cfg.detectedGrace - static_cast<float>(g_now - it->second));
	}

	// why this target is allowed, as far as the player fighting it goes (the log)
	std::string HuntReason(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		if (!a->IsInCombat() || a->GetActorRuntimeData().currentCombatTarget.get().get() != pc)
			return "not fighting the player";
		if (IsCalmed(a))
			return "calmed";
		std::string why;
		const bool  lost = LostSightOf(a, &why);
		if (!g_cfg.killNotTargeting)
			return fmt::format("fighting the player, bSkipIfFightingPlayer off (level {}; {})", a->RequestDetectionLevel(pc), why);
		if (lost)
			return fmt::format("fighting the player, level {}: {}", a->RequestDetectionLevel(pc), why);
		return fmt::format("fighting the player, level {}: {}, grace left {:.2f} s", a->RequestDetectionLevel(pc), why, DetectedGraceLeft(a));
	}

	bool PlayerRunning(RE::PlayerCharacter* pc);   // below, with the kill sets

	// a_floorOnly (11-19): only someone getting up (the player is not sneaking and kills need it: that one still counts)
	RE::Actor* FindKillTarget(RE::PlayerCharacter* pc, int* a_type = nullptr, bool a_hostileOnly = false,
		std::string* a_why = nullptr, RE::Actor* a_skip = nullptr, bool a_floorOnly = false)   // a_skip: the double kill's first one
	{
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		const auto pp = pc->GetPosition();
		const float pz = pc->GetAngleZ();
		const RE::NiPoint3 pf{ std::sin(pz), std::cos(pz), 0.f };
		const float cone = std::cos(g_cfg.killCone * 0.0174532925f);
		const float behind = std::cos(g_cfg.killBehind * 0.0174532925f);
		const float facing = std::cos(g_cfg.frontFacing * 0.0174532925f);
		RE::Actor* best = nullptr;
		int bestType = kBack;
		const bool spare = !a_hostileOnly && BystandersSpared(pc);   // 12-15
		const bool beds = g_cfg.bedKill && g_killSpell[kL] && g_killSpell[kR] && g_bedIdle[0];
		const bool seats = g_cfg.sitKill && g_sitSpell[kL] && g_sitSpell[kR] && g_bedIdle[0];
		// second, and the running kills put the victim 104-140 ahead anyway: fSprintReach
		const float sprintReach = g_cfg.kitEnable && g_cfg.kitRun && PlayerRunning(pc) ? g_cfg.killSprintReach : 0.f;
		float bestD = std::max({ g_cfg.killRange, g_cfg.killChaseReach, sprintReach, beds ? g_cfg.bedRange : 0.f, seats ? g_cfg.sitRange : 0.f });
		const bool anyLured = [] {   // the smoke counts even with the whistle (bLure) off
			std::scoped_lock lk(g_mx);
			return (g_cfg.lure && std::any_of(g_lured.begin(), g_lured.end(), [](const Lured& l) { return g_now <= l.until; })) || g_now <= g_smoke.until;
		}();
		const float look = std::max({ g_cfg.killRange * 1.5f, g_cfg.killChaseReach + 20.f, sprintReach + 20.f, beds ? g_cfg.bedRange + 120.f : 0.f, seats ? g_cfg.sitRange + 90.f : 0.f,
			anyLured ? g_cfg.lureReach + 60.f : 0.f });
		float whyD = look;
		const auto no = [&](RE::Actor* a, float dist, const char* why) {
			if (a_why && dist < whyD) {
				whyD = dist;
				*a_why = fmt::format("{:08X} '{}' at {:.0f}: {}", a->GetFormID(), a->GetName(), dist, why);
			}
		};
		for (auto& h : pl->highActorHandles) {
			auto ptr = h.get();
			auto* a = ptr.get();
			if (!a || a == pc || a == a_skip || a->IsDead() || !a->Is3DLoaded())
				continue;
			const auto ap = a->GetPosition();
			RE::NiPoint3 d{ ap.x - pp.x, ap.y - pp.y, 0.f };
			const float dist = d.Length();
			if (dist < 1.f || dist > look)
				continue;
			if (a->IsInKillMove() || a->IsOnMount()) {
				no(a, dist, "in a killmove / mounted");
				continue;
			}
			if (BhIsRecruit(a)) {
				no(a, dist, "a Brotherhood recruit");
				continue;
			}
			const int creature = CreatureKind(a);
			if (g_kwNPC && !a->HasKeyword(g_kwNPC) && !creature) {
				no(a, dist, "not ActorTypeNPC, no kill set for its race");
				continue;
			}
			if ((a_hostileOnly || spare) && !FairGame(a, pc)) {
				no(a, dist, spare ? "a contract target is near - bystanders are left alone (bSpareBystanders)" : "standing + sheathed and not an enemy");
				continue;
			}
			if (g_cfg.killSkipFollowers && IsFriend(a)) {   // 11-20: the player's summons / thralls and flagless followers too
				no(a, dist, "follower / on the player's side");
				continue;
			}
			if (SkipGhost(a)) {   // 11-30
				no(a, dist, "a ghost (bSkipGhosts)");
				continue;
			}
			if (g_cfg.essential == 0 && a->IsEssential() && !DbsKneeling(a)) {
				no(a, dist, "essential (iEssential=0)");
				continue;
			}
			if (IsArrested(a)) {   // 11-21: one kneeling in a surrender is a target (Unsurrender), one arrested is not
				no(a, dist, "arrested (a captive)");
				continue;
			}
			// 11-19 getting up from a knock-down: as the needle's sleeper (the spot by its body), whatever it sees, fighting or not
			const bool rising = g_cfg.getUpKill && beds && !creature && GettingUp(a);
			// 12-07 (2.1.1) lying still on the floor (a ragdoll, not getting up): as the needle's sleeper, not moved; not sneaking too, as one getting up
			const bool lying = g_cfg.lyingKill && g_cfg.getUpKill && beds && !creature && !rising && LyingStill(a);
			if (a_floorOnly && !rising && !lying)
				continue;
			// 12-08 b knocked down and no ground kill for it (still flying from the push, or ground kills off): no target - a standing
			// killmove on a body on the floor is turned down by the engine, and its tries (the graph reset, moved about) left it lying for good
			if (!rising && !lying && !NeedleAsleep(a) && KnockedDown(a)) {
				no(a, dist, "knocked down (still falling, or no ground kill)");
				continue;
			}
			if (beds && !creature && (a->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kIsSleeping || NeedleAsleep(a) || rising || lying)) {
				// asleep: the bed kill - reach and facing measured to the bedside spot / the sleeper's chest
				BedPlan plan;
				if (!PlanBedKill(pc, a, plan, GroundStyle(a, kR), kR)) {
					no(a, dist, "asleep, no skeleton");
					continue;
				}
				float gap = RE::NiPoint3{ plan.pos.x - pp.x, plan.pos.y - pp.y, 0.f }.Length();
				if (plan.variant >= kBedPin)   // 12-07 (2.1.1) the pin's spot is past its hips: from any side, by the chest (as far as the bedroll's spot is from it)
					gap = std::min(gap, std::max(0.f, RE::NiPoint3{ plan.chest.x - pp.x, plan.chest.y - pp.y, 0.f }.Length() - 57.f));
				if (gap > g_cfg.bedRange || gap > bestD) {
					no(a, gap, "asleep, too far from the bedside spot");
					continue;
				}
				RE::NiPoint3 dc{ plan.chest.x - pp.x, plan.chest.y - pp.y, 0.f };
				if (dc.Length() > 1.f && pf.Dot(dc * (1.f / dc.Length())) < std::cos(80.f * 0.0174532925f)) {
					no(a, gap, "asleep, not facing it");
					continue;
				}
				best = a;
				bestD = gap;
				bestType = kBed;
				continue;
			}
			const bool leaning = !creature && LeansInFurniture(a);
			if (seats && !creature && !leaning && a->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kIsSitting) {
				// seated: from behind the chair - reach measured to the spot behind it, the player must be behind it
				BedPlan plan;
				if (!PlanSitKill(pc, a, kR, plan)) {
					no(a, dist, "sitting, but not on a chair");
					continue;
				}
				const float gap = RE::NiPoint3{ plan.pos.x - pp.x, plan.pos.y - pp.y, 0.f }.Length();
				if (gap > g_cfg.sitRange || gap > bestD) {
					no(a, gap, "sitting, too far from the spot behind the chair");
					continue;
				}
				auto* root = a->Get3D(false);
				RE::NiPoint3 fw{ root->world.rotate.entry[0][1], root->world.rotate.entry[1][1], 0.f };
				RE::NiPoint3 tp{ pp.x - plan.chest.x, pp.y - plan.chest.y, 0.f };
				if (fw.Length() < 1e-3f || tp.Length() < 1.f ||
					fw.Dot(tp) / (fw.Length() * tp.Length()) > -std::cos(g_cfg.sitBehind * 0.0174532925f)) {
					no(a, gap, "sitting, the player is not behind it");
					continue;
				}
				if (g_cfg.killUndetected && a->RequestDetectionLevel(pc) > 0) {
					no(a, gap, "sitting, detects the player (bRequireUndetected)");
					continue;
				}
				best = a;
				bestD = gap;
				bestType = kSit;
				continue;
			}
			if (!leaning && a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal) {
				no(a, dist, "sitting / sleeping / using furniture");
				continue;
			}
			if (anyLured && IsLured(a)) {
				// came to look after the whistle: from further off, more to the side (round the corner), whatever it
				// sees - only not while it swings at the player
				if (dist > g_cfg.lureReach || dist > bestD) {
					no(a, dist, "lured, out of reach (fReach)");
					continue;
				}
				if (std::abs(ap.z - pp.z) > 100.f) {
					no(a, dist, "lured, height difference over 100");
					continue;
				}
				if (a->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone) {
					no(a, dist, "lured, attacking");
					continue;
				}
				d = d * (1.f / dist);
				if (pf.Dot(d) < std::cos(g_cfg.lureCone * 0.0174532925f)) {
					no(a, dist, "lured, not in front of the player (fCone)");
					continue;
				}
				const float az = a->GetAngleZ();
				const RE::NiPoint3 af{ std::sin(az), std::cos(az), 0.f };
				best = a;
				bestD = dist;
				bestType = af.Dot(d) >= behind || !g_cfg.front || !g_frontIdle ? kBack : kFront;
				continue;
			}
			// of the plain reach again by the time the key is down - for that one the reach is fChaseReach
			float reach = g_cfg.killRange;
			if (dist > reach && dist <= g_cfg.killChaseReach) {
				const auto& st1 = a->AsActorState()->actorState1;
				const float az0 = a->GetAngleZ();
				if (st1.movingForward && (st1.running || st1.sprinting) && (std::sin(az0) * d.x + std::cos(az0) * d.y) / dist >= behind)
					reach = g_cfg.killChaseReach;
			}
			if (sprintReach > reach)
				reach = sprintReach;   // 11-25
			if (dist > reach || dist > bestD) {
				no(a, dist, "out of reach");
				continue;
			}
			if (std::abs(ap.z - pp.z) > 60.f) {
				no(a, dist, "height difference over 60");
				continue;
			}
			d = d * (1.f / dist);
			if (pf.Dot(d) < cone) {   // not in front of the player
				no(a, dist, "not in front of the player");
				continue;
			}
			const float az = a->GetAngleZ();
			const RE::NiPoint3 af{ std::sin(az), std::cos(az), 0.f };
			int type = kBack;
			if (af.Dot(d) < behind) {   // it does not face away from the player: a front kill if it faces the player
				// leaning on a wall its back is out of reach: from anywhere in front or from the side
				const bool canFront = g_cfg.front && g_frontIdle;
				if (canFront && (leaning || -af.Dot(d) >= facing))
					type = kFront;
				else if (g_cfg.sideKill && !leaning && (canFront || af.Dot(pf) >= 0.f))
					// to the player or facing them, whichever is the shorter turn (without front kills: only one more away than toward).
					// Against the player's facing, as the turn is made (the pair plays along it) - not against the line between the two
					type = canFront && af.Dot(pf) < 0.f ? kFront : kBack;
				else {
					no(a, dist, "side-on: neither facing away nor facing the player");
					continue;
				}
			}
			// Its back really to the player (not a side-on one turned for the kill) and in a fight: neither of the two refusals below
			const bool backInFight = g_cfg.killCombatBack && type == kBack && af.Dot(d) >= behind && a->IsInCombat();
			if (!backInFight && g_cfg.killUndetected && a->RequestDetectionLevel(pc) > 0) {
				no(a, dist, "detects the player (bRequireUndetected)");
				continue;
			}
			// noticed is fine, hunting you is not - but for a moment after it has just noticed (fDetectedGrace)
			if (!backInFight && HuntsPlayer(a, pc) && DetectedGraceLeft(a) <= 0.f) {
				no(a, dist, a_why ? fmt::format("hunting the player (bSkipIfFightingPlayer), grace over or never not hunting: {}", HuntReason(a, pc)).c_str() : "");
				continue;
			}
			best = a;
			bestD = dist;
			bestType = type;
		}
		if (a_type)
			*a_type = bestType;
		return best;
	}

	// the victim has to be brought out of what it is doing before the killmove: mid-swing (iVictimReset) or held coughing in the smoke
	constexpr double kPrepWait = 0.15;   // then this long for its graph to take it (a swing: until it is out of it, up to kPrepMax)
	constexpr double kPrepMax = 0.4;
	constexpr double kLeadRetryWait = 0.2;   // 12-06: a ground kill refused on the player's half (lead NO) waits this long, then asks once more
	// the victim's graph forced back to its default state a moment before the killmove (iVictimReset: 0 never, 1 mid-attack, 2 always - the default from 11-06,
	// Nurelion's, 9.17 s) turned every killmove down until it ran out, and StopCurrentIdle did not end it.
	// Never: a riposte (the parry's recoil is what holds it, the killmove takes it out of that by itself), a creature (its own graph), the double kill's B
	// (not passed here: placed, it waits for A's KillMoveStart and a reset would cancel its stagger)
	bool ResetsVictim(RE::Actor* t, bool a_riposte, int a_kit)
	{
		if (a_riposte || IsCreatureKit(a_kit) || CreatureKind(t))
			return false;
		if (SmokeHeld(t))
			return true;
		const bool swinging = t->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
		return g_cfg.victimReset == 2 || (g_cfg.victimReset == 1 && swinging);
	}

	bool VictimNeedsPrep(RE::Actor* t, bool a_riposte, int a_kit)
	{
		return ResetsVictim(t, a_riposte, a_kit) || SmokeHeld(t);
	}

	// main thread, a moment before StartKill (never in its frame: 11-06, a reset sent in the frame of PlayIdle ended the victim's half of the pair 0.2 s in).
	// Null = nothing to do. Only the victim itself: the double kill's B is never touched here
	const char* PrepVictim(RE::Actor* t, bool a_riposte, int a_kit)
	{
		const bool swinging = t->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
		const bool reset = ResetsVictim(t, a_riposte, a_kit);
		const bool smoke = SmokeHeld(t);
		if (!reset && !smoke)
			return nullptr;
		if (smoke) {
			FreeChokedFor(t);   // its hold off now: the wait is spent out of it
			if (auto* vp = t->GetActorRuntimeData().currentProcess)
				vp->StopCurrentIdle(t, true);   // the cough
			// a calm left from an old ESP's cloud (it calmed every 0.2 s: every killmove in the cloud refused, 11-06): off now, the wait lets the dispel go through -
			// sent in the frame of the killmove it was still on (the dispel list is worked after the update)
			DispelArchetype(t, RE::EffectArchetypes::ArchetypeID::kCalm);
		}
		if (reset) {
			MarkVictimTouched(t);
			t->NotifyAnimationGraph("IdleForceDefaultState");
		}
		return smoke ? (reset ? "graph reset, out of its cough" : "cough stopped (no reset: riposte)") : swinging ? "graph reset, out of its swing" : "graph reset";
	}

#include "kill_probe.inc"   // 11-11: which of the engine's checks turns a killmove down

	// 11-21 R3 (Ezio's fourth quest: Laura, a follower, steps in on an enemy near the player's victim): a kill of the player's has started -
	// its killmove taken. ModEvent HB_PlayerKill: strArg "assassinate" (back / front / air / corner / bed / seat / cover / double),
	// "riposte" (a parry's), "chain" (one chained after a riposte); numArg the victims (2: a double kill); sender the (first) victim.
	// Once a kill. Main thread
	// tags, space separated: its type (back / front / bed / sit / air / airback), then riposte or chain (as HB_PlayerKill's kind), double,
	// corner (armed in cover), lured (came to the whistle), smoke (the victim or the player in the smoke bomb's cloud). HB_PlayerKill as it was
	void PlayerKillEvent(RE::Actor* a_victim, int a_type, bool a_riposte, bool a_chain, bool a_whistled = false, bool a_smoked = false, bool a_cover = false)
	{
		// the air kill's pending is marked riposte (its retries): an assassination all the same
		const char* kind = a_chain ? "chain" : (a_riposte && !IsAir(a_type)) ? "riposte" : "assassinate";
		auto*       b = g_dualVictim.load();
		const float n = b && b != a_victim ? 2.f : 1.f;
		SKSE::ModCallbackEvent ev{ "HB_PlayerKill", kind, n, a_victim };
		if (auto* src = SKSE::GetModCallbackEventSource())
			src->SendEvent(&ev);
		SKSE::log::info("assassinate: HB_PlayerKill sent ({}, {:.0f} victim{}, {:08X})", kind, n, n > 1.f ? "s" : "", a_victim ? a_victim->GetFormID() : 0u);
		static constexpr const char* kTypeTag[] = { "back", "front", "bed", "sit", "air", "airback" };
		std::string tags = a_type >= 0 && a_type < 6 ? kTypeTag[a_type] : "back";
		if (a_chain)
			tags += " chain";
		else if (a_riposte && !IsAir(a_type))
			tags += " riposte";
		if (n > 1.f)
			tags += " double";
		if (a_cover)
			tags += " corner";
		if (a_whistled)
			tags += " lured";
		if (a_smoked || InSmoke(a_victim, RE::PlayerCharacter::GetSingleton()))
			tags += " smoke";
		SKSE::ModCallbackEvent tev{ "HB_PlayerKillTag", tags.c_str(), n, a_victim };
		if (auto* src = SKSE::GetModCallbackEventSource())
			src->SendEvent(&tev);
		SKSE::log::info("assassinate: HB_PlayerKillTag sent ('{}')", tags);
	}

	// 11-11: the victim's graph in a turn-to-walk state (NPC_Turns_Behavior: NPC_TurnToWalkLeft90_State / ...Right90...): taken there, its half of the pair
	// waited for the turn (2.36 s once, every other turn state +0.2 s). Main thread
	constexpr double kTurnMax = 0.6;
	bool TurningToWalk(RE::Actor* a)
	{
		return a && KillProbe::States(a).find("NPC_TurnToWalk") != std::string::npos;
	}

	// LT/RT pressed: start an assassination if everything lines up. True = the press is used up.
	bool StartKill(RE::PlayerCharacter* pc, RE::Actor* target, int s, int type, bool a_riposte = false, int a_kit = kKitNone,
		RE::TESIdleForm* a_idle = nullptr, int a_pin = kGroundNone);
	float ClipLength(const KillState& k);

	// 12-08 b someone we left on the floor (cut down by the slide, a kill that came to nothing on a body lying there) whose knock-down
	// stopped moving on: knocked again after fStuckDownTime (the knock-down starts over and ends in a get-up), its 3D reloaded after as
	// long again (bStuckDownReload; disable, enable a moment later), then given up on (the console's fix in the log). Not one needled
	// asleep, bleeding out, unconscious, paralysed, in a killmove or held / killed by us right now. Main thread
	struct DownWatch
	{
		RE::ActorHandle who;
		std::uint32_t   id = 0;
		double          since = 0., changedAt = 0., stepAt = 0.;
		int             knock = -1;
		bool            rag = false;
		int             step = 0;   // 0 watching, 1 knocked again, 2 disabled (enable due), 3 enabled
		const char*     why = "";
	};
	std::vector<DownWatch> g_downWatch;   // main thread

	void DownWatchAdd(RE::Actor* a, const char* a_why)
	{
		if (!a || a->IsDead() || g_cfg.stuckDownTime <= 0.f)
			return;
		for (auto& w : g_downWatch)
			if (w.id == a->GetFormID()) {
				w.since = w.changedAt = g_now;
				w.step = 0;
				return;
			}
		g_downWatch.push_back({ a->GetHandle(), a->GetFormID(), g_now, g_now, 0., -1, false, 0, a_why });
	}

	void UpdateDownWatch()
	{
		if (g_downWatch.empty())
			return;
		for (auto it = g_downWatch.begin(); it != g_downWatch.end();) {
			auto  ap = it->who.get();
			auto* a = ap.get();
			if (it->step == 2) {   // disabled: enabled again a moment later (the 3D loads anew) - 12-09 e as soon as its 3D is gone
				if (g_now - it->stepAt >= 0.5 || (a && !a->Is3DLoaded() && g_now - it->stepAt >= 0.03)) {
					it->step = 3;
					it->stepAt = it->changedAt = g_now;
					auto h = it->who;
					SKSE::GetTaskInterface()->AddTask([h]() {
						if (auto p = h.get())
							p->Enable(false);
					});
					SKSE::log::info("stuck down: {:08X} enabled again (its 3D reloaded)", it->id);
				}
				++it;
				continue;
			}
			if (!a || a->IsDead() || (!a->Is3DLoaded() && it->step != 3) || g_now - it->since > 90.) {
				it = g_downWatch.erase(it);
				continue;
			}
			if (!a->Is3DLoaded()) {   // step 3: its 3D on the way
				++it;
				continue;
			}
			const int  ks = static_cast<int>(a->AsActorState()->GetKnockState());
			const bool rag = a->IsInRagdollState();
			if (ks == 0 && !rag) {
				if (it->step > 0)
					SKSE::log::info("stuck down: {:08X} on its feet again ({})", it->id, it->step == 1 ? "after the knock" : "after its 3D was reloaded");
				it = g_downWatch.erase(it);
				continue;
			}
			const bool legit = NeedleAsleep(a) || a->AsActorState()->IsBleedingOut() || a->AsActorState()->IsUnconscious() ||
			                   a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kParalysis) > 0.f || a->IsInKillMove() || HoldIndex(a) >= 0 ||
			                   a == g_killVictim.load();
			if (legit || ks != it->knock || rag != it->rag) {
				it->knock = ks;
				it->rag = rag;
				it->changedAt = g_now;
				++it;
				continue;
			}
			if (g_now - it->changedAt < g_cfg.stuckDownTime) {
				++it;
				continue;
			}
			if (it->step == 0) {
				auto from = a->GetPosition();
				if (auto* r3 = a->Get3D(false))
					if (auto* spine = r3->GetObjectByName("NPC Spine2 [Spn2]"))
						from = spine->world.translate;
				from.z += 60.f;
				if (auto* proc = a->GetActorRuntimeData().currentProcess)
					proc->KnockExplosion(a, from, 0.3f);
				SKSE::log::info("stuck down: {:08X} '{}' on the floor {:.0f} s unchanged (knock state {}, ragdoll {}; {}) - knocked again so it gets up", it->id,
					a->GetName(), g_now - it->changedAt, ks, rag, it->why);
				it->step = 1;
				it->changedAt = it->stepAt = g_now;
				it->knock = -1;
			} else if (it->step == 1 && g_cfg.stuckReload) {
				SKSE::log::info("stuck down: {:08X} '{}' still down {:.0f} s after the knock (knock state {}, ragdoll {}) - its 3D reloaded (disable / enable)", it->id,
					a->GetName(), g_now - it->stepAt, ks, rag);
				it->step = 2;
				it->stepAt = g_now;
				auto h = it->who;
				SKSE::GetTaskInterface()->AddTask([h]() {
					if (auto p = h.get())
						p->Disable();
				});
			} else {
				SKSE::log::warn("stuck down: {:08X} '{}' still down (knock state {}, ragdoll {}) - given up; console: click it, disable, then enable "
				                "(or: player.pushactoraway {:08X} 1)", it->id, a->GetName(), ks, rag, it->id);
				it = g_downWatch.erase(it);
				continue;
			}
			++it;
		}
	}

	// time (g_fall: the next kill took it over) and over at 4 s; the 12-09 log has the engine set a corpse's knock-down going again after
	// it was called off (twice on one), and after 4 s nobody called it off: its get-up played on the corpse. Now every corpse of a floor
	// kill / the slide / a kill cut short is watched [Assassinate] fDeadWatchTime s, any number at once: its knock state back to normal,
	// out of its ragdoll sent back in (every 0.25 s, 8 times at most), its changes in the log (12 at most). And the get-up itself: the
	// graph's GetUp* events to any dead character are dropped (DeadGetUp, CharacterNotifyGraph) - no corpse plays a get-up, whoever killed
	// it. bDeadStayDown 0: neither. Main thread (the list)
	struct CorpseWatch
	{
		RE::ActorHandle who;
		std::uint32_t   id = 0;
		double          since = 0., lastRag = -1.;
		int             knock = -1, getUpsOff = 0, reRag = 0, said = 0;
		bool            rag = true;
		const char*     why = "";
		// 12-09 c upright corpse: since when, its ragdoll events sent, the 3D reload (0 none, 1 disabled, 2 enabled again)
		double          upSince = -1., lastKick = -1., reloadAt = -1.;
		int             kicks = 0, reload = 0, leftLanding = 0;
		bool            upSaid = false;
		bool            seenDead = false;   // 12-09 d dead once: alive again (a reanimation, a resurrect) - let go that frame
		bool            rising = false;     // 12-09 d killed in its get-up (the engine's knock state 6 when the kill took it)
	};
	// 12-09 d the floor kill's victim was getting up (knock state kGetUp) when the kill took it / before the stab - FloorKeep. Main thread
	std::uint32_t g_floorRisingId = 0;
	std::vector<CorpseWatch> g_corpses;   // main thread
	std::atomic<int>         g_getUpDrops{ 0 };
	// 12-09 e (QA) the ids watched, for DeadGetUp (any thread): a get-up dropped for ours alone, not for every dead character
	std::mutex                 g_corpseIdsMx;
	std::vector<std::uint32_t> g_corpseIds;
	void CorpseIdsSync()   // main thread, after g_corpses changed
	{
		std::scoped_lock lk(g_corpseIdsMx);
		g_corpseIds.clear();
		for (auto& w : g_corpses)
			g_corpseIds.push_back(w.id);
	}
	bool CorpseWatched(std::uint32_t a_id)
	{
		std::scoped_lock lk(g_corpseIdsMx);
		return std::find(g_corpseIds.begin(), g_corpseIds.end(), a_id) != g_corpseIds.end();
	}
	double g_floorRisingAt = -1.;   // 12-09 e (QA) valid 15 s at most: a kill cut short leaves no stale mark
	bool FloorRising(RE::Actor* a)
	{
		return a && a->GetFormID() == g_floorRisingId && g_now - g_floorRisingAt < 15.;
	}
	bool CorpseRising(std::uint32_t a_id)   // main thread: the corpse watch's mark (UpdateFall's 4 s and the watch, one answer)
	{
		for (auto& w : g_corpses)
			if (w.id == a_id)
				return w.rising;
		return false;
	}

	// every one killed getting up was "ragdoll true knock 0" and yet stood). Killed in its get-up: its knock-down (FloorKeep's) still
	// queued (state 5 / 1) - the get-up is not cut short by it - and the corpse watch called it off: the knock-down never came, the corpse
	// stayed where the get-up clip left it. The vanilla clip was still low by then; Super Fast Get Up's two clips (mt_getupfromback /
	// front, no events, no OAR) have it on its feet. IsInRagdollState() is true all the while (the get-up's driven ragdoll), so the
	// watch never sent it back into one. Now the corpse's pose is looked at: its head this far above its lower foot (x its scale) is a
	// corpse on its feet
	constexpr float kUprightRise = 60.f;
	float CorpseRise(RE::Actor* a)
	{
		auto* r3 = a ? a->Get3D(false) : nullptr;
		if (!r3)
			return -1.f;
		auto* head = r3->GetObjectByName("NPC Head [Head]");
		auto* lf = r3->GetObjectByName("NPC L Foot [Lft ]");
		auto* rf = r3->GetObjectByName("NPC R Foot [Rft ]");
		if (!head || (!lf && !rf))
			return -1.f;
		float foot = 1e9f;
		if (lf)
			foot = std::min(foot, lf->world.translate.z);
		if (rf)
			foot = std::min(foot, rf->world.translate.z);
		return head->world.translate.z - foot;
	}
	bool CorpseUpright(RE::Actor* a, float* a_rise = nullptr)
	{
		const float r = CorpseRise(a);
		if (a_rise)
			*a_rise = r;
		const float sc = a ? std::max(a->GetScale(), 0.3f) : 1.f;
		return r > kUprightRise * sc;
	}
	// 12-09 e (QA) a corpse by its life state: dead or dying. A reanimated one (Dead Thrall, Reanimate: kReanimate) is not ours to keep down
	bool CorpseNow(RE::Actor* a)
	{
		if (!a)
			return false;
		const auto ls = a->AsActorState()->GetLifeState();
		return ls == RE::ACTOR_LIFE_STATE::kDead || ls == RE::ACTOR_LIFE_STATE::kDying;
	}
	// a corpse another system has: a killmove, furniture
	const char* CorpseTaken(RE::Actor* a)
	{
		if (a->IsInKillMove())
			return "in a killmove";
		if (a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			return "in furniture";
		return nullptr;
	}
	// a knock-down on its way (not yet on the floor): left to land on an upright corpse
	bool KnockLanding(int ks)
	{
		using K = RE::KNOCK_STATE_ENUM;
		return ks == static_cast<int>(K::kExplode) || ks == static_cast<int>(K::kExplodeLeadIn) || ks == static_cast<int>(K::kOutLeadIn) ||
		       ks == static_cast<int>(K::kQueued) || ks == static_cast<int>(K::kWaitForTaskQueue);
	}

	void CorpseWatchAdd(RE::Actor* a, const char* a_why, bool a_rising = false)
	{
		if (!a || !g_cfg.deadStayDown)
			return;
		for (auto& w : g_corpses)
			if (w.id == a->GetFormID()) {
				w.since = g_now;
				return;
			}
		CorpseWatch w;
		w.who = a->GetHandle();
		w.id = a->GetFormID();
		w.since = g_now;
		w.knock = static_cast<int>(a->AsActorState()->GetKnockState());
		w.rag = a->IsInRagdollState();
		w.why = a_why;
		w.rising = a_rising || w.knock == static_cast<int>(RE::KNOCK_STATE_ENUM::kGetUp);   // 12-09 d / e: the caller's word or the engine's state
		w.seenDead = CorpseNow(a);
		g_corpses.push_back(w);
		CorpseIdsSync();   // 12-09 e
		SKSE::log::info("corpse watch: {:08X} '{}' kept down {:.0f} s ({}) - knock {} ragdoll {} dead {}{}", w.id, a->GetName(), g_cfg.deadWatchTime, a_why, w.knock,
			w.rag, a->IsDead(), w.rising ? " - killed in its get-up: its knock-down left to land" : "");
	}

	void UpdateCorpses()
	{
		if (g_corpses.empty())
			return;
		struct Sync
		{
			std::size_t n;
			~Sync()
			{
				if (g_corpses.size() != n)
					CorpseIdsSync();
			}
		} sync{ g_corpses.size() };   // 12-09 e
		for (auto it = g_corpses.begin(); it != g_corpses.end();) {
			auto  ap = it->who.get();
			auto* a = ap.get();
			const double since = g_now - it->since;
			if (it->reload == 1) {   // 12-09 c disabled: enabled again a moment later (the corpse's 3D anew, as a ragdoll) - 12-09 e as soon as its 3D is gone
				if (g_now - it->reloadAt >= 0.5 || (a && !a->Is3DLoaded() && g_now - it->reloadAt >= 0.03)) {
					it->reload = 2;
					it->reloadAt = g_now;
					auto h = it->who;
					SKSE::GetTaskInterface()->AddTask([h]() {
						if (auto p = h.get())
							p->Enable(false);
					});
					SKSE::log::info("corpse watch: {:08X} enabled again (its 3D reloaded; dead {})", it->id, a ? a->IsDead() : false);
				}
				++it;
				continue;
			}
			if (it->reload == 2 && a && !a->Is3DLoaded() && g_now - it->reloadAt < 3.0) {   // its 3D on the way
				++it;
				continue;
			}
			if (!a || !a->Is3DLoaded() || since > g_cfg.deadWatchTime) {
				if (a)
					SKSE::log::info("corpse watch: {:08X} let go {:.1f} s on - ragdoll {} knock {} dead {} head {:.0f} up (knock-down called off {} time(s), back into the ragdoll {} time(s), upright ragdoll event(s) {}, reload {}) [{}]",
						it->id, since, a->IsInRagdollState(), static_cast<int>(a->AsActorState()->GetKnockState()), a->IsDead(), CorpseRise(a), it->getUpsOff, it->reRag,
						it->kicks, it->reload, it->why);
				it = g_corpses.erase(it);
				continue;
			}
			if (!CorpseNow(a)) {   // the kill has not landed yet (a moment), or it did not (essential): not ours to keep down after 1.5 s
				if (it->seenDead) {   // 12-09 d alive again (reanimated, resurrected): nothing more of ours on it, from this frame on
					SKSE::log::info("corpse watch: {:08X} alive again {:.2f} s on (life state {}, IsDead {}) - let go at once, nothing more done to it (reload {}) [{}]",
						it->id, since, static_cast<int>(a->AsActorState()->GetLifeState()), a->IsDead(), it->reload, it->why);
					it = g_corpses.erase(it);
					continue;
				}
				if (since > 1.5) {
					SKSE::log::info("corpse watch: {:08X} not dead 1.5 s on - let go [{}]", it->id, it->why);
					it = g_corpses.erase(it);
					continue;
				}
				++it;
				continue;
			}
			if (!it->seenDead && a->AsActorState()->GetLifeState() != RE::ACTOR_LIFE_STATE::kDead)
				SKSE::log::info("corpse watch: {:08X} dead with life state {} (IsDead {})", it->id, static_cast<int>(a->AsActorState()->GetLifeState()), a->IsDead());
			it->seenDead = true;
			if (const char* other = CorpseTaken(a)) {   // 12-09 e (QA) another system has the corpse: let go
				SKSE::log::info("corpse watch: {:08X} {:.2f} s on - {}: let go [{}]", it->id, since, other, it->why);
				it = g_corpses.erase(it);
				continue;
			}
			auto&      st1 = a->AsActorState()->actorState1;
			const int  ks = static_cast<int>(st1.knockState);
			const bool rag = a->IsInRagdollState();
			if ((ks != it->knock || rag != it->rag) && it->said < 12) {
				++it->said;
				SKSE::log::info("corpse watch: {:08X} {:.2f} s on - knock {} -> {}, ragdoll {} -> {}", it->id, since, it->knock, ks, it->rag, rag);
			}
			it->rag = rag;
			it->knock = ks;
			// (the engine's knock state, not its pose) is handled apart: its knock-down on its way is left to land and its graph sent the
			// ragdoll events while it is; the pose is looked at once, for the last resort alone (the 3D reload: never on a corpse that fell)
			if (it->rising && (KnockLanding(ks) || since < 0.3)) {
				if (it->upSince < 0.)
					it->upSince = g_now;
				if (KnockLanding(ks))
					++it->leftLanding;   // not called off: it is what puts it down
				else if (ks != 0) {
					st1.knockState = RE::KNOCK_STATE_ENUM::kNormal;
					++it->getUpsOff;
					it->knock = 0;
				}
				if (it->kicks < 4 && g_now - it->lastKick >= 0.3) {   // its graph into the ragdoll (the flag lies in a get-up)
					++it->kicks;
					it->lastKick = g_now;
					g_guardPassOwn = true;
					const bool r1 = a->NotifyAnimationGraph("Ragdoll");
					const bool r2 = a->NotifyAnimationGraph("RagdollInstant");
					g_guardPassOwn = false;
					SKSE::log::info("corpse watch: {:08X} killed in its get-up, knock {} {:.2f} s on - ragdoll event sent: Ragdoll {} RagdollInstant {}", it->id, ks, since, r1, r2);
				}
				if (since < 1.2 || !KnockLanding(ks)) {
					++it;
					continue;
				}
			}
			if (it->rising && it->reload == 0 && since >= 1.2 && since < 3.0 && g_cfg.stuckReload) {   // the last resort, once
				float rise = -1.f;
				if (CorpseUpright(a, &rise)) {
					it->reload = 1;
					it->reloadAt = g_now;
					auto h = it->who;
					SKSE::GetTaskInterface()->AddTask([h]() {
						if (auto p = h.get(); p && CorpseNow(p.get()))   // dead still when it runs: never one alive again (nor reanimated)
							p->Disable();
					});
					SKSE::log::info("corpse watch: {:08X} '{}' killed in its get-up and on its feet {:.1f} s on (knock {}, head {:.0f} above its foot) - its 3D reloaded "
					                "(disable / enable)", it->id, a->GetName(), since, ks, rise);
					++it;
					continue;
				}
				it->reload = -1;   // looked at once: down
			}
			if (it->upSince >= 0.) {
				SKSE::log::info("corpse watch: {:08X} its knock-down over {:.2f} s on (knock {}, left to land {} frame(s), ragdoll event(s) {}, reload {}) - head {:.0f} above its foot",
					it->id, since, ks, it->leftLanding, it->kicks, it->reload, CorpseRise(a));
				it->upSince = -1.;
			}
			if (ks != 0) {
				st1.knockState = RE::KNOCK_STATE_ENUM::kNormal;
				++it->getUpsOff;
				it->knock = 0;
			}
			if (!rag && since < 2.0 && it->reRag < 8 && g_now - it->lastRag >= 0.25) {   // 12-09 e (QA) the first 2 s alone
				++it->reRag;
				it->lastRag = g_now;
				g_guardPassOwn = true;
				const bool r = a->NotifyAnimationGraph("RagdollInstant") || a->NotifyAnimationGraph("Ragdoll");
				g_guardPassOwn = false;
				SKSE::log::info("corpse watch: {:08X} dead but out of its ragdoll {:.2f} s on - sent back into it: {}", it->id, since, r);
			}
			++it;
		}
	}

	// 12-09 e (QA: a save in the gap between the disable and the enable wrote the actor disabled, and the load clears both lists - gone
	// for good; a menu open stops the updates, the gap with them). Before a save: every one of ours still disabled enabled at once
	void DisabledPreSave()
	{
		for (auto& w : g_downWatch)
			if (w.step == 2) {
				w.step = 3;
				w.stepAt = w.changedAt = g_now;
				if (auto p = w.who.get()) {
					p->Enable(false);
					SKSE::log::info("stuck down: {:08X} enabled again before the save", w.id);
				}
			}
		for (auto& w : g_corpses)
			if (w.reload == 1) {
				w.reload = 2;
				w.reloadAt = g_now;
				if (auto p = w.who.get()) {
					p->Enable(false);
					SKSE::log::info("corpse watch: {:08X} enabled again before the save", w.id);
				}
			}
	}

	// any thread: a get-up to a dead character is dropped (the 12-09 user's "stood up, still dead")
	bool DeadGetUp(RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
	{
		if (!g_cfg.deadStayDown)
			return false;
		const char* e = a_event.c_str();
		if (!e || _strnicmp(e, "getup", 5) != 0)
			return false;
		auto* a = static_cast<RE::Actor*>(a_this);
		if (!a || !CorpseNow(a) || !CorpseWatched(a->GetFormID()))   // 12-09 e (QA) dead by its life state, and one of ours
			return false;
		const int n = ++g_getUpDrops;
		if (n <= 30)
			SKSE::log::info("corpse: '{}' to dead {:08X} '{}' dropped - a corpse gets up no more ({} so far)", e, a->GetFormID(), a->GetName(), n);
		return true;
	}

	// its knock-down is over - seen down (a knock state or a ragdoll), then its knock state back to normal: the get-up done. Never seen down
	// within 1 s (fKnockForce 0, it kept its feet): let go then; kCutDownMax at most - it is no witness (FindWitness), its noise is unheard
	// (MuteNoise, any thread: identity only) and, unless it was in a fight before the cut (it knew of the player), it is calmed (the smoke's
	// HB_SmokeCalm) and kept out of combat. Up again: the calm off (not if the smoke holds it), as ever from then on
	struct CutDown
	{
		RE::Actor*      id = nullptr;   // identity only
		RE::ActorHandle who;
		double          since = 0., stopAt = 0.;
		bool            seenDown = false;
		bool            calmed = false;
	};
	std::vector<CutDown> g_cutDown;   // under g_cutDownMx (MuteNoise reads it from any thread)
	std::mutex           g_cutDownMx;
	constexpr double     kCutDownMax = 15.0;

	bool CutDownNow(const RE::TESObjectREFR* a)
	{
		if (!a)
			return false;
		std::scoped_lock lk(g_cutDownMx);
		return std::any_of(g_cutDown.begin(), g_cutDown.end(), [a](const CutDown& c) { return static_cast<const RE::TESObjectREFR*>(c.id) == a; });
	}

	// main thread (slide_cut.inc, the cut, alive). a_fighting: in a fight before the cut
	void CutDownAdd(RE::Actor* a, bool a_fighting)
	{
		if (!g_cfg.cutDownUnseen || !a || a->IsDead())
			return;
		const bool calm = !a_fighting;
		if (calm) {
			ChokeCalm(a, true);
			a->StopCombat();
		}
		{
			std::scoped_lock lk(g_cutDownMx);
			std::erase_if(g_cutDown, [a](const CutDown& c) { return c.id == a; });
			g_cutDown.push_back({ a, a->GetHandle(), g_now, g_now + 0.25, false, calm });
		}
		SKSE::log::info("slide cut: {:08X} '{}' down - finds nobody until it is up ({})", a->GetFormID(), a->GetName(),
			calm ? "calmed, kept out of combat" : "in a fight already: no witness, unheard");
		DownWatchAdd(a, "cut down by the slide");   // 12-08 b
	}

	// every frame (main thread)
	void UpdateCutDown()
	{
		std::vector<RE::ActorPtr> stop, uncalm;
		{
			std::scoped_lock lk(g_cutDownMx);
			if (g_cutDown.empty())
				return;
			for (auto it = g_cutDown.begin(); it != g_cutDown.end();) {
				auto        ap = it->who.get();
				auto*       a = ap.get();
				const char* off = nullptr;
				if (!a || !a->Is3DLoaded())
					off = "gone";
				else if (a->IsDead())
					off = "dead";
				else {
					const bool down = a->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || a->IsInRagdollState();
					if (down)
						it->seenDown = true;
					else if (it->seenDown)
						off = "up again (get-up done)";
					else if (g_now - it->since > 1.0)
						off = "never went down";
					if (!off && g_now - it->since > kCutDownMax)
						off = "down too long";
				}
				if (off) {
					SKSE::log::info("slide cut: {:08X} as ever again - {} after {:.1f} s", it->id ? it->id->GetFormID() : 0u, off, g_now - it->since);
					if (a && it->calmed && !a->IsDead())
						uncalm.push_back(ap);
					it = g_cutDown.erase(it);
					continue;
				}
				if (it->calmed && g_now >= it->stopAt) {
					it->stopAt = g_now + 0.25;
					if (a->IsInCombat())
						stop.push_back(ap);
				}
				++it;
			}
		}
		for (auto& a : stop)
			a->StopCombat();
		for (auto& a : uncalm)
			if (!SmokeHeld(a.get()))
				ChokeCalm(a.get(), false);
	}

	// someone who saw it: alive, near, not an enemy or a follower, and detecting the player right now
	RE::Actor* FindWitness(RE::PlayerCharacter* pc, RE::Actor* victim)
	{
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		const auto pp = pc->GetPosition();
		for (auto& h : pl->highActorHandles) {
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a == victim || a->IsDead() || !a->Is3DLoaded() || IsFriend(a) || recruitq::Ally(a))   // 12-08 the recruits
				continue;
			// other one (B is still alive when A's crime is told; A in its killmove or knocked out when B's is), anyone in a killmove, held
			// for a kill, its AI off for one, or down in bleedout / out cold
			if (a == g_dualVictim.load() || a == g_killVictim.load() || a->IsInKillMove() || HoldIndex(a) >= 0 || !a->IsAIEnabled() ||
				a->AsActorState()->IsBleedingOut() || a->AsActorState()->IsUnconscious() || CutDownNow(a))   // 12-08 the slide cut's, down
				continue;
			if (a->GetPosition().GetDistance(pp) > 3000.f || IsEnemy(a, pc))
				continue;
			if (a->RequestDetectionLevel(pc) > 0)
				return a;
		}
		return nullptr;
	}

	int GameSettingInt(const char* name, int def)
	{
		auto* gs = RE::GameSettingCollection::GetSingleton();
		auto* s = gs ? gs->GetSetting(name) : nullptr;
		return s ? s->GetInteger() : def;
	}

	// faction since goldBefore is taken off again - the violent part first, then the rest (ModCrimeGoldValue clamps at 0). Returns what came off
	int SmokeRefund(RE::PlayerCharacter* pc, RE::TESFaction* f, std::uint32_t goldBefore)
	{
		if (!pc || !f)
			return 0;
		const std::uint32_t now = pc->GetCrimeGoldValue(f);
		if (now <= goldBefore)
			return 0;
		const int over = static_cast<int>(now - goldBefore);
		const int violent = std::min(over, static_cast<int>(pc->GetViolentCrimeGoldValue(f)));
		if (violent > 0)
			pc->ModCrimeGoldValue(f, true, -violent);
		if (over - violent > 0)
			pc->ModCrimeGoldValue(f, false, -(over - violent));
		return static_cast<int>(now) - static_cast<int>(pc->GetCrimeGoldValue(f));
	}
	struct SmokeRefundLater
	{
		RE::TESFaction* faction = nullptr;
		std::uint32_t   goldBefore = 0;
		double          at = 0.;
	};
	std::vector<SmokeRefundLater> g_smokeRefunds;   // main thread (ReportCrime's callers, UpdateSmokeRefunds)
	constexpr double kSmokeRefundAgain = 2.0;        // the game's own bounty may come a little after the death: looked at once more then

	void UpdateSmokeRefunds(RE::PlayerCharacter* pc)
	{
		if (g_smokeRefunds.empty())
			return;
		for (auto it = g_smokeRefunds.begin(); it != g_smokeRefunds.end();) {
			if (g_now < it->at) {
				++it;
				continue;
			}
			if (const int n = SmokeRefund(pc, it->faction, it->goldBefore); n > 0)
				SKSE::log::info("crime: nobody saw it - refunded +{} more, {:.0f} s on", n, kSmokeRefundAgain);
			it = g_smokeRefunds.erase(it);
		}
	}

	// a witnessed murder (or assault, for a knockout / a stab that did not kill) of a non-enemy: the victim's crime
	// faction puts the vanilla bounty on the player - unless the game already counted the crime itself.
	// 12-08 a_smoked (KillState::smoked, bSmokeHidesKill): nobody saw it - no witness looked for, the game's own bounty refunded
	void ReportCrime(RE::PlayerCharacter* pc, RE::Actor* victim, RE::TESFaction* faction, std::uint32_t goldBefore, bool murder, bool a_smoked = false)
	{
		if (a_smoked) {
			SKSE::log::info("crime: in the smoke - nobody saw it (refunded +{})", SmokeRefund(pc, faction, goldBefore));
			g_smokeRefunds.push_back({ faction, goldBefore, g_now + kSmokeRefundAgain });
			return;
		}
		auto* w = FindWitness(pc, victim);
		if (!w) {
			SKSE::log::info("crime: nobody saw it");
			return;
		}
		const int gold = murder ? GameSettingInt("iCrimeGoldMurder", 1000) : GameSettingInt("iCrimeGoldAttack", 40);
		const std::uint32_t now = pc->GetCrimeGoldValue(faction);
		const int added = static_cast<int>(now) - static_cast<int>(goldBefore);
		if (added >= gold) {
			SKSE::log::info("crime: already counted by the game (+{})", added);
			return;
		}
		pc->ModCrimeGoldValue(faction, true, gold - std::max(added, 0));
		SKSE::log::info("crime: {} seen by {:08X} '{}' - {} +{} bounty", murder ? "murder" : "assault", w->GetFormID(),
			w->GetName(), faction->GetName(), gold - std::max(added, 0));
		RE::SendHUDMessage::ShowHUDMessage(fmt::format(fmt::runtime(HbTr("bounty", "{} witnessed by {}: {} bounty +{}")), murder ? HbTr("murder", "Murder") : HbTr("assault", "Assault"), w->GetName(), faction->GetName(),
			gold - std::max(added, 0)).c_str());
	}

	// what a sneak stab with the blade does: (blade damage + One-Handed x mult) x the sneak multiplier, perks
	// included (Backstab / Assassin's Blade read it as a dagger: Iron Dagger stands in for the hidden blade)
	float SneakStabDamage(RE::PlayerCharacter* pc, RE::Actor* target)
	{
		const float skill = pc->AsActorValueOwner()->GetActorValue(RE::ActorValue::kOneHanded);
		float mult = g_cfg.sneakMult;
		if (auto* dagger = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x01397E))   // IronDagger
			RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSneakAttackMult, pc, dagger, target, &mult);
		return (g_cfg.bladeDamage + skill * g_cfg.skillMult) * mult;
	}

	// bOneHitKill = 0 and the stab does not kill: a punch-stab (when the hands are up), the damage and a stagger
	void NonLethalStab(RE::PlayerCharacter* pc, RE::Actor* target, int s, float dmg)
	{
		RE::TESFaction* crime = nullptr;
		std::uint32_t before = 0;
		bool smoked = false;   // 12-08 bSmokeHidesKill
		if (g_cfg.witnessBounty && !IsEnemy(target, pc) && (crime = target->GetCrimeFaction()) != nullptr) {
			before = pc->GetCrimeGoldValue(crime);
			smoked = g_cfg.smokeHidesKill && InSmoke(target, pc);
		}
		if (pc->AsActorState()->IsWeaponDrawn())
			pc->NotifyAnimationGraph(s == kL ? "attackStartLeftHand" : "attackStart");
		target->DoDamage(dmg, pc, true);
		target->SetGraphVariableFloat("staggerMagnitude", 0.75f);
		target->NotifyAnimationGraph("staggerStart");
		auto pos = target->GetPosition();
		pos.z += 90.f;
		Play(g_sndStab, nullptr, &pos);
		SKSE::log::info("assassinate {:08X} '{}': not lethal ({:.0f} of {:.0f} health) - stab + stagger",
			target->GetFormID(), target->GetName(), dmg, target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) + dmg);
		if (crime)
			ReportCrime(pc, target, crime, before, false, smoked);
	}

	// standing, weapons sheathed (bStandingNeedsDrawnWeapon): assassinate enemies only
	bool CasualStance(RE::PlayerCharacter* pc)
	{
		return g_cfg.killStandingDrawn && !pc->IsSneaking() && !pc->AsActorState()->IsWeaponDrawn();
	}

	bool ICHeadAvailable();   // below, with the Improved Camera head view

	// the kill sets: at random among what bPlain / bDouble / ... leave on, facing as a_type says, not the same twice running.
	// kKitNone = the plain stab
	// stamina one - and with room and ground ahead; a plain run's kill is one of the others, the tackle too"): sprinting only
	bool PlayerRunning(RE::PlayerCharacter* pc)
	{
		const auto& st = pc->AsActorState()->actorState1;
		return st.movingForward && st.sprinting && !pc->IsSneaking();
	}

	int PickKit(RE::PlayerCharacter* pc, int a_type, bool a_dualRip = false, bool a_allowRun = true)   // a_dualRip: a riposte with both blades free (TryRiposte)
	{
		if (!g_cfg.kitEnable || (a_type != kBack && a_type != kFront))
			return kKitNone;
		// the sets have no first-person clips: they play from the head
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (cam && cam->IsInFirstPerson() && !(g_cfg.icHeadView && ICHeadAvailable()))
			return kKitNone;
		static std::mt19937 rng{ std::random_device{}() };
		static int last = kKitNone - 1;
		const bool away = a_type == kBack;
		std::vector<int> pool;
		std::uniform_real_distribution<float> uni(0.f, 1.f);
		// (11-22 sprinting only; FitToWall gives the usual pool's pick when the way ahead has no room or no ground)
		// (a_allowRun false: a creature's pick - it has no running kills; an older ESP without their markers: the usual pool)
		if (a_allowRun && g_cfg.kitRun && !a_dualRip && PlayerRunning(pc)) {
			const int sh = away ? kKitRunShoveBack : kKitRunShoveFront, ca = away ? kKitRunCarryBack : kKitRunCarryFront;
			for (const int k : { sh, ca })
				if (g_kitSpell[k][0] && g_kitSpell[k][1])   // 11-22 the shove is in the backstab's slot now (no ShortA idle needed)
					pool.push_back(k);
			if (!pool.empty() && g_cfg.kitTackle)
				pool.push_back(away ? kKitTackleBack : kKitTackleFront);
			if (!pool.empty()) {
				int kit = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng)];
				if (kit == last && pool.size() > 1)
					kit = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng)];
				last = kit;
				SKSE::log::info("kill sets: running - {} of {} (shove / carry / tackle)", KitOf(kit).name, pool.size());
				return kit;
			}
		}
		if (g_cfg.kitTurn && uni(rng) < g_cfg.kitTurnChance) {
			if (g_cfg.kitPlain)
				pool.push_back(away ? kKitTurnStdAway : kKitTurnStdFace);
			if (g_cfg.kitDouble)
				pool.push_back(away ? kKitTurnDoubleAway : kKitTurnDoubleFace);
			if (g_cfg.kitThroat)
				pool.push_back(away ? kKitTurnThroatAway : kKitTurnThroatFace);
		}
		if (pool.empty()) {
			if (g_cfg.kitPlain)
				pool.push_back(kKitNone);
			if (g_cfg.kitDouble)
				pool.push_back(away ? kKitDoubleBack : kKitDoubleFront);
			if (g_cfg.kitThroat)
				pool.push_back(away ? kKitThroatBack : kKitThroatFront);
			if (g_cfg.kitTackle)
				pool.push_back(away ? kKitTackleBack : kKitTackleFront);
			if (g_cfg.kitQuick && g_shortAIdle)
				pool.push_back(away ? kKitQuickThroatBack : kKitQuickThroatFront);
		}
		// 11-17 (user) both blades free on a riposte from the front: the two both-blade sets join whatever was drawn
		if (a_dualRip && !away)
			for (int k = kKitDualRipJaw; k <= kKitDualRipChest; ++k)
				if (g_kitSpell[k][0] && g_kitSpell[k][1])   // an older ESP without their markers: not offered
					pool.push_back(k);
		if (pool.empty())
			return kKitNone;
		int kit = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng)];
		if (kit == last && pool.size() > 1)
			kit = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng)];   // one more go
		last = kit;
		return kit;
	}

	// the OAR marker that swaps in this kill's hidden-blade clip
	RE::SpellItem* MarkerSpell(int type, int s, int kit = kKitNone, int a_pin = kGroundNone)
	{
		if (type == kBed && a_pin == kGroundSide && g_sideSpell[s])
			return g_sideSpell[s];   // 12-07 (2.1.1) the side stab's own (OAR Kit_side_*)
		if (type == kBed && a_pin && g_pinSpell[s])
			return g_pinSpell[s];   // 12-07 (2.1.1) the ground pin's own (OAR Kit_pin_*)
		if (kit == kKitDualFront)
			return g_dualSpellF;
		if (kit == kKitDual)
			return g_dualSpell;   // one clip, not mirrored: the left blade's always
		if (kit == kKitDualPush || kit == kKitDualPushFront)
			return g_dualPushSpell[kit == kKitDualPushFront ? 1 : 0];
		if (kit == kKitAirDual)
			return g_airDualSpell;
		if (IsCreatureSet(kit)) {   // 11-18 the plain stab's creature sets: the old creature kill's markers, front / back (their folders have them)
			const int set = CSetSet(kit);
			if (set >= kCreatureSetAir)   // 11-19 the air kill's: its own markers (LeftAir / RightAir, ...Back have the creature files too)
				return set == kCreatureSetAir ? g_airSpell[s] : g_airBackSpell[s];
			return set >= kCreatureSetPlain ? g_creatureSpell[set - kCreatureSetPlain][s] : g_kitSpell[set][s];
		}
		if (IsCreatureKit(kit))
			return g_creatureSpell[(kit - kKitCreature) & 1][s];
		if (kit >= 0)
			return g_kitSpell[kit][s];
		return type == kAirBack ? g_airBackSpell[s] : type == kAir ? g_airSpell[s] : type == kSit ? g_sitSpell[s] : g_killSpell[s];
	}

	// 11-18 a draugr / falmer: one of the sets made for it, drawn as PickKit draws them for a person; else its own plain kill
	int CreaturePick(RE::PlayerCharacter* pc, int a_type, int a_kind, int s)
	{
		const int plain = kKitCreature + (a_kind - 1) * 2 + (a_type == kBack ? 1 : 0);
		if (!g_creatureSetIdle[a_kind - 1])
			return plain;
		// 11-18 every set has its creature version now (the plain stab drawn = its own, the quick throat too); one that was not made is
		// drawn again. The old creature kill only where PickKit gives no set at all: sets off, first person without the head view
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (!g_cfg.creatureSets || !g_cfg.kitEnable || !g_cfg.leftMirror || (a_type != kBack && a_type != kFront) || (cam && cam->IsInFirstPerson() && !(g_cfg.icHeadView && ICHeadAvailable())))
			return plain;
		auto made = [&](int set) {
			if (set < 0 || set >= kCreatureSetAir || kCreatureSetClips[a_kind - 1][set].length <= 0.f)   // 11-19 the air sets: the leap's only
				return false;
			return set >= kCreatureSetPlain ? g_creatureSpell[set - kCreatureSetPlain][s] != nullptr : g_kitSpell[set][s] != nullptr;
		};
		for (int t = 0; t < 12; ++t) {
			int set = PickKit(pc, a_type, false, false);   // 11-21 no running kills on creatures (their set numbers mean other clips there)
			if (set == kKitNone)
				set = kCreatureSetPlain + (a_type == kBack ? 1 : 0);
			if (made(set))
				return kKitCSet + (a_kind - 1) * kCreatureSetCount + set;
		}
		SKSE::log::info("creature pick: no set came up in 12 draws - its own plain kill");
		return plain;
	}

	// 11-19 the air kill on a draugr / falmer: its creature set landing in front of it (kAir) / behind it (kAirBack) - the human air
	// clip re-made on it, in its own paired slot. kKitNone: a person, or none for it (not made, the sets off, first person without IC's
	// head view - as CreaturePick)
	int CreatureAirKit(RE::Actor* a, int a_type)
	{
		const int kind = CreatureKind(a);
		if (!kind || !g_creatureSetIdle[kind - 1] || !g_cfg.creatureSets || !g_cfg.kitEnable)
			return kKitNone;
		if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->IsInFirstPerson() && !(g_cfg.icHeadView && ICHeadAvailable()))
			return kKitNone;
		const int set = kCreatureSetAir + (a_type == kAirBack ? 1 : 0);
		if (kCreatureSetClips[kind - 1][set].length <= 0.f)
			return kKitNone;
		return kKitCSet + (kind - 1) * kCreatureSetCount + set;
	}

	// every kill marker off an actor: before a new one goes on, and off the player when the kill ends
	void DropMarkers(RE::Actor* a)
	{
		const auto isMarker = [](RE::MagicItem* m) {
			if (!m)
				return false;
			if (m == g_dualSpell || m == g_dualSpellF || m == g_dualBSpell[0] || m == g_dualBSpell[1] || m == g_airDualSpell || m == g_airDualBSpell)
				return true;
			if (m == g_dualPushSpell[0] || m == g_dualPushSpell[1] || m == g_dualPushBSpell[0] || m == g_dualPushBSpell[1])
				return true;
			for (auto* f : g_flickAnimSpell)
				if (m == f)
					return true;
			for (int h = 0; h < 2; ++h) {
				if (m == g_killSpell[h] || m == g_sitSpell[h] || m == g_airSpell[h] || m == g_airBackSpell[h] ||
					m == g_creatureSpell[0][h] || m == g_creatureSpell[1][h])
					return true;
				for (int i = 0; i < kKitCount; ++i)
					if (m == g_kitSpell[i][h])
						return true;
			}
			return false;
		};
		auto* mt = a ? a->AsMagicTarget() : nullptr;
		auto* list = mt ? mt->GetActiveEffectList() : nullptr;
		if (!list)
			return;
		std::vector<RE::ActiveEffect*> hit;
		for (auto* e : *list)
			if (e && isMarker(e->spell))
				hit.push_back(e);
		for (auto* e : hit)
			e->Dispel(true);
	}

#include "disguise.inc"   // 11-19: in Assassin's Creed robes enemies do not attack on sight
#include "sleep_pick.inc"   // 12-15: the needle's sleeper can be pickpocketed
#include "talk_probe.inc"   // 11-19 c: why an actor will not talk (a probe, the log only)
#include "ai_restore.inc"   // 11-12: a victim the kill did not take / one the smoke let go: its AI back in step

	bool DualPick(RE::PlayerCharacter* pc, RE::Actor*& a_target, int a_type, int& a_kit, int& a_side);   // dual_kill.inc
	void AirDualBegin(RE::PlayerCharacter* pc, RE::Actor* a_victim);   // air_dual.inc
	RE::Actor* AirDualFindB(RE::PlayerCharacter* pc, RE::Actor* a);
	void DualDrop();
	void DualBegin(RE::PlayerCharacter* pc, RE::Actor* a_victim);

	bool TryAssassinate(RE::PlayerCharacter* pc, int s)
	{
		if (!g_cfg.enable || !g_cfg.kill || !g_killIdle || g_killActive)
			return false;
		if (pc->IsOnMount() || pc->IsInKillMove() || !WearsBracer(pc))
			return false;
		if (SlideCut::Ask(pc, s))   // 12-07 (2.1.1) sliding: the slide cut's press (nothing else while sliding)
			return true;
		const bool sneakOk = pc->IsSneaking() || !g_cfg.killNeedSneak;   // 11-19 not sneaking: only someone getting up
		if (!sneakOk && !g_cfg.getUpKill)
			return false;
		{
			std::scoped_lock lk(g_mx);
			if (g_nodes.out[s].empty())
				return false;
		}
		if (!HandEmpty(pc, s))
			return false;
		int type = kBack;
		std::string why;
		auto* target = FindKillTarget(pc, &type, CasualStance(pc), &why, nullptr, !sneakOk);
		if (!target) {
			if (!why.empty())
				HB_DEBUG("assassinate: no target - nearest {}", why);
			return false;
		}
		// 12-05 (a 2.0.2 log: RT again 0.12 s after a hit, the player still in that swing - the engine turned the pair down three times on the
		// player's half and the victim was pulled about for 0.74 s for nothing): no kill armed while the player is mid-attack, the press is the
		// game's (a punch / swing). Its follow-through and the window for the next one are let through (a kill was taken there)
		if (const auto atk = pc->AsActorState()->GetAttackState(); atk == RE::ATTACK_STATE_ENUM::kDraw || atk == RE::ATTACK_STATE_ENUM::kSwing ||
			atk == RE::ATTACK_STATE_ENUM::kHit || atk == RE::ATTACK_STATE_ENUM::kBash) {
			SKSE::log::info("assassinate {:08X} '{}': not armed - the player is mid-attack (attack state {}), the press is the game's", target->GetFormID(),
				target->GetName(), static_cast<int>(atk));
			return false;
		}
		HB_DEBUG("assassinate: {:08X} allowed: {}", target->GetFormID(), HuntReason(target, pc));
		const bool bed = FurnitureKill(type);   // asleep or seated: no killmove, the victim stays in its furniture
		// 11-19 it was getting up: down again first (UpdateKill). 12-08 b any body on the floor (knocked down, a ragdoll - not the needle's,
		// not in furniture): kept down until the stab, a ragdoll when dead, its get-up called off for the corpse (UpdateFall)
		const bool rising = type == kBed && g_cfg.getUpKill && GettingUp(target);
		const bool floor = rising || (type == kBed && g_cfg.getUpKill && !NeedleAsleep(target) && target->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kNormal &&
		                              KnockedDown(target));
		const int  pin = type == kBed ? GroundStyle(target, s) : kGroundNone;       // 12-07 (2.1.1) the ground kill and its style (decided here, kept to the start)
		float bedDmg = 0.f;
		if (!g_cfg.oneHitKill && !target->IsEssential()) {
			const float dmg = SneakStabDamage(pc, target);
			if (bed && dmg < target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth))
				bedDmg = dmg;   // the bed stab plays and hurts (and wakes) it
			else if (dmg < target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth)) {
				// this hook may run off the main thread: the stab happens in a task
				auto th = target->GetHandle();
				SKSE::GetTaskInterface()->AddTask([th, s, dmg]() {
					auto tp = th.get();
					auto* pl = RE::PlayerCharacter::GetSingleton();
					if (tp && pl && !tp->IsDead())
						NonLethalStab(pl, tp.get(), s, dmg);
				});
				return true;
			}
		}
		KillSneakMark(pc);   // 11-18 sneaking again after it (11-18 review: after the non-lethal stab, which is no kill)
		// the kill set (a creature only has its own). A set whose marker is missing (an old ESP) falls back to the plain stab
		int kit = kKitNone;
		// 11-12 from cover (the cover clip playing, or out of it up to fCoverGrace): the plain front / back stab only - no set, no double kill
		const bool cover = !bed && (type == kFront || type == kBack) && !CreatureKind(target) && Cover::Recent();
		if (const int kind = CreatureKind(target))
			kit = CreaturePick(pc, type, kind, s);
		else if (!bed && g_cfg.leftMirror && !cover) {
			kit = PickKit(pc, type);
			if (kit >= 0 && !MarkerSpell(type, s, kit))
				kit = kKitNone;
		}
		// a second one for the other blade (the double kill's prototype): the left one of the two becomes the target, the left blade's
		// plain backstab (s -> kL whichever key), the right one B
		const bool dual = !bed && !cover && !IsCreatureKit(kit) && !IsCreatureSet(kit) && !IsRunKit(kit) && DualPick(pc, target, type, kit, s);   // 11-21 running: its own kills
		const bool left = (g_cfg.leftMirror || bed) && MarkerSpell(type, s, kit, pin);   // marker for the hidden-blade clip of this side
		const bool lured = IsLured(target);
		const bool whistled = lured && Whistled(target);
		const bool smoked = InSmoke(target, pc);
		const bool leaning = !bed && !IsCreatureKit(kit) && !IsCreatureSet(kit) && LeansInFurniture(target);
		const bool draw = !bed && g_cfg.drawBeforeKill && !pc->AsActorState()->IsWeaponDrawn();
		const bool sheathe = bed && pc->AsActorState()->IsWeaponDrawn();
		const bool prep = !bed && VictimNeedsPrep(target, false, kit);   // the victim out of what it does first, a moment before the killmove (main thread)
		if (left || draw || sheathe || dual || prep || floor) {   // the double kill starts B on the main thread too, with A's killmove
			// drawing and the marker happen on the main thread (UpdateKill); this hook may run on another one
			{
				std::scoped_lock lk(g_mx);
				g_pending = {};
				g_pending.armed = true;
				g_pending.left = left;
				g_pending.draw = draw;
				g_pending.sheathe = sheathe;
				g_pending.bedDmg = bedDmg;
				g_pending.floor = floor;
				g_pending.rising = rising;   // 12-08 b
				g_pending.pin = pin;
				g_pending.target = target->GetHandle();
				g_pending.side = s;
				g_pending.type = type;
				g_pending.kit = kit;
				g_pending.leaning = leaning;
				g_pending.at = g_pending.since = g_now;
				g_pending.lured = lured;
				g_pending.whistled = whistled;
				g_pending.smoked = smoked;
				g_pending.cover = cover;
				g_pending.coverAt = pc->GetPosition();
				if (lured)
					g_unlure = target->GetHandle();
			}
			g_killActive = true;      // the press is ours from here; StartKill follows from UpdateKill
			if (cover)
				SKSE::log::info("assassinate {:08X}: from cover ({:.2f} s since the cover clip) - the plain stab", target->GetFormID(), g_now - Cover::seen.load());
			SKSE::log::info("assassinate {:08X} '{}': armed ({}{}{})", target->GetFormID(), target->GetName(),
				s == kL ? "left blade" : "right blade", rising ? ", getting up" : floor ? ", on the floor" : type == kBed ? ", asleep" : type == kSit ? ", seated" : "", draw ? ", drawing weapons first" :
				sheathe ? ", sheathing weapons first" : prep ? ", the victim out of what it does first" : "");
			return true;
		}
		const bool started = StartKill(pc, target, s, type, false, kit);
		if (!started && g_magicPutAway.exchange(false))   // put down for it: up again
			pc->DrawWeaponMagicHands(true);
		if (started)
			PlayerKillEvent(target, type, false, false, whistled, smoked, cover);
		return started;
	}

	// gore mods (Maximum Carnage: a script on an SPID ability that listens for KillMoveStart and then blows the head off
	// an unarmed killer's victim, slits its throat, ...): dispel their effects on the victim before the killmove starts
	void StripGore(RE::Actor* target)
	{
		if (!g_cfg.noGore || g_cfg.noGorePlugins.empty())
			return;
		auto th = target->GetHandle();
		SKSE::GetTaskInterface()->AddTask([th]() {
			auto tp = th.get();
			auto* mt = tp ? tp->AsMagicTarget() : nullptr;
			auto* list = mt ? mt->GetActiveEffectList() : nullptr;
			if (!list)
				return;
			const auto fromGore = [](RE::TESForm* f) {
				auto* file = f ? f->GetFile(0) : nullptr;
				if (!file)
					return false;
				for (auto& n : g_cfg.noGorePlugins)
					if (_stricmp(file->fileName, n.c_str()) == 0)
						return true;
				return false;
			};
			std::vector<RE::ActiveEffect*> hit;
			for (auto* e : *list)
				if (e && (fromGore(e->GetBaseObject()) || fromGore(e->spell)))
					hit.push_back(e);
			for (auto* e : hit)
				e->Dispel(true);
			if (!hit.empty())
				SKSE::log::info("assassinate: {} gore effect(s) dispelled on {:08X}", hit.size(), tp->GetFormID());
		});
	}

	// ---- troubleshooting (bDebugLog): what both are doing when a kill starts, what their graphs say in its first half second
	constexpr double kTraceWindow = 0.5;
	double g_traceStart = 0.;

	class GraphTraceSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
	{
	public:
		explicit GraphTraceSink(const char* a_who) : who(a_who) {}
		const char* who;
		RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
		{
			if (e && e->tag.c_str() && g_now - g_traceStart <= kTraceWindow)
				SKSE::log::info("  graph {} +{:.3f} s: {}", who, g_now - g_traceStart, e->tag.c_str());
			return RE::BSEventNotifyControl::kContinue;
		}
	};
	GraphTraceSink g_tracePlayer{ "player" }, g_traceVictim{ "victim" };
	bool           g_traceOn = false;
	RE::ActorHandle g_traceTarget;

	void TraceStart(RE::PlayerCharacter* pc, RE::Actor* a_victim)
	{
		if (!g_cfg.debugLog || g_traceOn)
			return;
		g_traceOn = true;
		g_traceStart = g_now;
		pc->AddAnimationGraphEventSink(&g_tracePlayer);
		if (a_victim) {
			g_traceTarget = a_victim->GetHandle();
			a_victim->AddAnimationGraphEventSink(&g_traceVictim);
		}
	}

	void TraceStop(RE::PlayerCharacter* pc)
	{
		if (!g_traceOn)
			return;
		g_traceOn = false;
		pc->RemoveAnimationGraphEventSink(&g_tracePlayer);
		if (auto t = g_traceTarget.get())
			t->RemoveAnimationGraphEventSink(&g_traceVictim);
		g_traceTarget.reset();
	}

	// ---- collision during kills (11-07). What was looked at first: AIProcess::SetupSpecialIdle (38290) and five levels of what it calls (1927 functions, an
	// over-count) never reach hkpWorld::CastRay / LinearCast or Actor::HasLineOfSight - a refusal is the graph not taking the event, no physics asked. Tried anyway,
	// kNoCharacterCollisions + kNotPushable); refused again, the references' own collision off too (SetCollision false; back on the moment a try is taken).
	// The ground is never touched (a character moves by sweeps against it: no collision there and it falls through).
	// And for the whole kill (bKillNoCharCollision): the player, the victim and the double kill's B neither bump into characters nor get shoved by them (B was pushed
	// 119 off and pulled back 19 times in half a second) - each back as it was when the kill ends / is cut / a game loads, a victim's own the moment it dies.
	// Precision is not affected: its hits are its weapon bodies against the target's ragdoll, not the character controller; nor its pre-hit callback (parry / block)
	struct KillCol
	{
		RE::ActorHandle who;
		bool            charOff = false, refOff = false;   // ours on it now
		bool            hadNoChar = false, hadNotPush = false, hadOff = false;   // as they were: left so
	};
	std::vector<KillCol> g_kcol;   // under g_colMx
	double               g_refOffAt = -1.;
	std::mutex           g_colMx;
	struct
	{
		int tries[3] = {}, taken[3] = {};   // collision on / characters off / all off
	} g_colStat;   // this session's tries, for the log

	KillCol& ColEntry(RE::Actor* a)   // under g_colMx
	{
		for (auto& c : g_kcol)
			if (c.who.get().get() == a)
				return c;
		KillCol c;
		c.who = a->GetHandle();
		g_kcol.push_back(c);
		return g_kcol.back();
	}

	void ColCharOff(RE::Actor* a)
	{
		if (!a || a->IsDead())
			return;
		std::scoped_lock lk(g_colMx);
		auto* cc = a->GetCharController();
		if (!cc)
			return;
		auto& c = ColEntry(a);
		if (c.charOff)
			return;
		c.hadNoChar = cc->flags.any(RE::CHARACTER_FLAGS::kNoCharacterCollisions);
		c.hadNotPush = cc->flags.any(RE::CHARACTER_FLAGS::kNotPushable);
		cc->flags.set(RE::CHARACTER_FLAGS::kNoCharacterCollisions, RE::CHARACTER_FLAGS::kNotPushable);
		c.charOff = true;
	}

	void ColRefOff(RE::Actor* a)
	{
		if (!a || a->IsDead())
			return;
		std::scoped_lock lk(g_colMx);
		auto& c = ColEntry(a);
		if (c.refOff)
			return;
		c.hadOff = !a->HasCollision();
		a->SetCollision(false);
		c.refOff = true;
		g_refOffAt = g_now;
	}

	// under g_colMx
	void ColBack(KillCol& c, RE::Actor* a, bool a_char, bool a_ref)
	{
		if (a_ref && c.refOff) {
			if (!c.hadOff)
				a->SetCollision(true);
			c.refOff = false;
		}
		if (a_char && c.charOff) {
			if (auto* cc = a->GetCharController()) {
				if (!c.hadNoChar)
					cc->flags.reset(RE::CHARACTER_FLAGS::kNoCharacterCollisions);
				if (!c.hadNotPush)
					cc->flags.reset(RE::CHARACTER_FLAGS::kNotPushable);
			}
			c.charOff = false;
		}
	}

	// a_who null: everyone. a_char / a_ref: which of the two comes back
	void ColRestore(RE::Actor* a_who, bool a_char, bool a_ref, const char* a_why)
	{
		std::scoped_lock lk(g_colMx);
		std::string who;
		for (auto& c : g_kcol) {
			auto ap = c.who.get();
			if (!ap || (a_who && ap.get() != a_who) || !((a_char && c.charOff) || (a_ref && c.refOff)))
				continue;
			ColBack(c, ap.get(), a_char, a_ref);
			who += fmt::format(" {:08X}", ap->GetFormID());
		}
		std::erase_if(g_kcol, [](const KillCol& c) { return (!c.charOff && !c.refOff) || !c.who.get(); });
		if (!who.empty())
			SKSE::log::info("assassinate: {} back ({}) for{}", a_char && a_ref ? "collision" : a_ref ? "own collision" : "character collision", a_why, who);
	}

	int ColTier()   // what the next try goes with: 0 collision on, 1 characters off, 2 all off
	{
		std::scoped_lock lk(g_colMx);
		int t = 0;
		for (auto& c : g_kcol)
			t = std::max(t, c.refOff ? 2 : c.charOff ? 1 : 0);
		return t;
	}

	bool ColAny()
	{
		std::scoped_lock lk(g_colMx);
		return !g_kcol.empty();
	}

	// every kill, debug log or not: did the victim's side of the pair start (KillMoveStart), and when did its first end come (PairEnd / pairedStop / KillMoveEnd).
	// 11-06: the three kills that reset the victim in the frame of PlayIdle had that end 0.18-0.20 s in and no KillMoveStart (it walked off doing what it did);
	// the seven without the reset got KillMoveStart at 0.18-0.24 s and the end at the clip's end
	class VictimWatch : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
	{
	public:
		std::atomic<double> start{ -1. };
		std::atomic<bool>   began{ false }, ended{ false };
		RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
		{
			const double s = start.load();
			if (!e || !e->tag.c_str() || s < 0.)
				return RE::BSEventNotifyControl::kContinue;
			const std::string_view tag = e->tag.c_str();
			const double t = g_now - s;
			if (tag == "KillMoveStart" && !began.exchange(true))
				SKSE::log::info("assassinate: victim's KillMoveStart at +{:.2f} s", t);
			else if ((tag == "PairEnd" || tag == "pairedStop" || tag == "KillMoveEnd") && !ended.exchange(true))
				SKSE::log::info("assassinate: victim's first {} at +{:.2f} s{}", tag, t,
					!began.load() && t < 0.6 ? " - DROPPED OUT of the pair before it began (its own animation goes on)" : "");
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_victimWatch;
	RE::ActorHandle g_victimWatchOn;   // under g_vwMx (StartKill may run on the input thread)
	std::mutex      g_vwMx;

	void VictimWatchStop()
	{
		std::scoped_lock lk(g_vwMx);
		g_victimWatch.start = -1.;
		if (auto a = g_victimWatchOn.get())
			a->RemoveAnimationGraphEventSink(&g_victimWatch);
		g_victimWatchOn.reset();
	}

	void VictimWatchStart(RE::Actor* a_victim)
	{
		VictimWatchStop();
		if (!a_victim)
			return;
		std::scoped_lock lk(g_vwMx);
		g_victimWatch.began = false;
		g_victimWatch.ended = false;
		g_victimWatch.start = g_now;
		a_victim->AddAnimationGraphEventSink(&g_victimWatch);
		g_victimWatchOn = a_victim->GetHandle();
	}

	void VictimWatchTick()   // main thread: off 5 s after the kill began
	{
		const double s = g_victimWatch.start.load();
		if (s >= 0. && g_now - s > 5.)
			VictimWatchStop();
	}

	void LogKillState(const char* a_when, RE::PlayerCharacter* pc, RE::Actor* a_victim)
	{
		if (!g_cfg.debugLog)
			return;
		const auto synced = [](RE::Actor* a) {
			bool b = false;
			a->GetGraphVariableBool("bIsSynced", b);
			return b;
		};
		if (a_victim) {
			auto* as = a_victim->AsActorState();
			auto* pkg = a_victim->GetCurrentPackage();
			SKSE::log::info("  {} - victim {:08X}: attack {} knock {} stagger {} weapon {} sit {} combat {} moving {} package {:08X} synced {} in killmove {} ragdoll {} dead {}",
				a_when, a_victim->GetFormID(), static_cast<int>(as->GetAttackState()), static_cast<int>(as->GetKnockState()), as->IsStaggered(),
				static_cast<int>(as->GetWeaponState()), static_cast<int>(as->GetSitSleepState()), a_victim->IsInCombat(), a_victim->IsMoving(),
				pkg ? pkg->GetFormID() : 0, synced(a_victim), a_victim->IsInKillMove(), a_victim->IsInRagdollState(), a_victim->IsDead());
		}
		auto* ps = pc->AsActorState();
		SKSE::log::info("  {} - player: sneaking {} attack {} weapon {} synced {} in killmove {} midair {} combat {} moving {}",
			a_when, pc->IsSneaking(), static_cast<int>(ps->GetAttackState()), static_cast<int>(ps->GetWeaponState()), synced(pc), pc->IsInKillMove(),
			pc->IsInMidair(), pc->IsInCombat(), pc->IsMoving());
	}

	// ---- a kill cut short: down first, then dead. A dead actor can no longer be knocked down (AIProcess::KnockExplosion checks
	// IsDead and leaves), and one killed on its feet out of a paired state stays standing
	struct FallingVictim
	{
		bool            active = false;
		bool            killed = false;
		RE::ActorHandle target;
		double          t0 = 0., lastPush = -1., killedAt = 0.;
		int             pushes = 0;
		RE::TESFaction* crime = nullptr;
		std::uint32_t   goldBefore = 0;
		bool            smoked = false;   // 12-08 the kill's (KillState::smoked)
		int             getUpsOff = 0;    // 12-08 b killed: its knock-down's state cleared this many times (no get-up for a corpse)
		int             reRag = 0;        // 12-08 b killed: sent back into the ragdoll this many times
		bool            said1 = false;
	} g_fall;
	constexpr double kFallWait = 0.3;      // no longer than this on its feet: whatever happened, it dies
	constexpr float  kFallForce = 1.5f;

	void UpdateHuntScan(RE::PlayerCharacter* pc)
	{
		if (g_huntLoaded.exchange(false))   // the first moments after a load say nothing about who noticed the player when
			g_huntScanAt = g_now + 1.5;
		const bool lostOn = g_cfg.sneakLostSight && g_cfg.combatLostTime > 0.f;
		if (g_now < g_huntScanAt || (g_cfg.detectedGrace <= 0.f && !lostOn))
			return;
		g_huntScanAt = g_now + 0.1;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		const auto pp = pc->GetPosition();
		const float viewCos = std::cos(100.f * 0.0174532925f);
		// first who has lost the player, scan by scan (HuntsPlayer below reads it)
		std::vector<std::pair<RE::FormID, bool>> blind;   // fighting the player, detection <= 0 now: hidden from it?
		for (auto& h : pl->highActorHandles) {
			auto ptr = h.get();
			auto* a = ptr.get();
			if (!lostOn || !a || a == pc || a->IsDead() || !a->Is3DLoaded() || a->GetPosition().GetDistance(pp) > 1500.f || !FightsPlayer(a, pc) ||
				a->RequestDetectionLevel(pc) > 0)
				continue;
			const auto  ap = a->GetPosition();
			RE::NiPoint3 d{ pp.x - ap.x, pp.y - ap.y, 0.f };
			const float  dl = d.Length();
			const float  az = a->GetAngleZ();
			const bool   behind = dl > 1.f && (d.x * std::sin(az) + d.y * std::cos(az)) / dl < viewCos;
			bool         unused = false;
			blind.emplace_back(a->GetFormID(), behind || !a->HasLineOfSight(pc, unused));
		}
		{
			std::scoped_lock lk(g_huntMx);
			std::unordered_map<RE::FormID, LostSight> next;
			for (auto& [id, hidden] : blind) {
				auto it = g_lostSight.find(id);
				next[id] = { it != g_lostSight.end() ? it->second.since : g_now, hidden };   // a scan that saw it break starts it over
			}
			g_lostSight.swap(next);
		}
		std::vector<RE::FormID> free;
		for (auto& h : pl->highActorHandles) {
			auto ptr = h.get();
			auto* a = ptr.get();
			if (g_cfg.detectedGrace <= 0.f || !a || a == pc || a->IsDead() || !a->Is3DLoaded() || a->GetPosition().GetDistance(pp) > 1500.f)
				continue;
			if (!HuntsPlayer(a, pc))
				free.push_back(a->GetFormID());
		}
		std::scoped_lock lk(g_huntMx);
		for (const auto id : free)
			g_notHunting[id] = g_now;
		const double keep = g_cfg.detectedGrace + 1.;     // older than the grace says nothing: forgotten, the table stays small
		for (auto it = g_notHunting.begin(); it != g_notHunting.end();)
			it = g_now - it->second > keep ? g_notHunting.erase(it) : std::next(it);
	}

	void UpdateFall(RE::PlayerCharacter* pc)
	{
		if (g_traceOn && g_now - g_traceStart > kTraceWindow)
			TraceStop(pc);
		{
			bool running = g_airBusy;
			if (!running) {
				std::scoped_lock lk(g_mx);
				running = g_kill.active;
			}
			if (running) {
				if (g_now > g_untouchUntil.load())
					g_untouchStart = g_now;
				g_untouchUntil = g_now + kUntouchTail;
			}
		}
		if (!g_fall.active)
			return;
		auto tp = g_fall.target.get();
		auto* t = tp.get();
		if (!t) {
			g_fall.active = false;
			return;
		}
		if (g_fall.killed) {
			const double since = g_now - g_fall.killedAt;
			// middle of a knock-down, the knock-down went on to its get-up - the corpse got up first. A corpse's knock-down is over: its state
			// back to normal every frame for 4 s (it stays the ragdoll it is), and one out of the ragdoll is sent back into it
			if (g_cfg.deadStayDown && CorpseNow(t) && since < 4.0) {   // 12-09 e its life state
				auto& st1 = t->AsActorState()->actorState1;
				if (st1.knockState != RE::KNOCK_STATE_ENUM::kNormal && !(KnockLanding(static_cast<int>(st1.knockState)) && CorpseRising(t->GetFormID()))) {   // 12-09 d / e
					const int was = static_cast<int>(st1.knockState);
					st1.knockState = RE::KNOCK_STATE_ENUM::kNormal;
					if (g_fall.getUpsOff++ == 0)
						SKSE::log::info("assassinate {:08X}: dead on the floor - its knock-down (state {}) called off, no get-up for the corpse ({:.2f} s on)",
							t->GetFormID(), was, since);
				}
				if (!t->IsInRagdollState() && g_fall.reRag < 3 && g_now - g_fall.lastPush >= 0.2) {
					++g_fall.reRag;
					g_fall.lastPush = g_now;
					g_guardPassOwn = true;
					const bool r = t->NotifyAnimationGraph("RagdollInstant") || t->NotifyAnimationGraph("Ragdoll");
					g_guardPassOwn = false;
					SKSE::log::info("assassinate {:08X}: dead but out of its ragdoll {:.2f} s on - sent back into it: {}", t->GetFormID(), since, r);
				}
			}
			if (!g_fall.said1 && since >= 1.0) {
				g_fall.said1 = true;
				SKSE::log::info("assassinate {:08X}: 1 s after it died: ragdoll {} knock {} dead {} (get-up called off {} time(s), back into the ragdoll {})", t->GetFormID(),
					t->IsInRagdollState(), static_cast<int>(t->AsActorState()->GetKnockState()), t->IsDead(), g_fall.getUpsOff, g_fall.reRag);
			}
			if (since >= (g_cfg.deadStayDown ? 4.0 : 1.0))
				g_fall.active = false;
			return;
		}
		const auto knock = t->AsActorState()->GetKnockState();
		const bool down = knock != RE::KNOCK_STATE_ENUM::kNormal || t->IsInRagdollState();
		if (!down && !t->IsDead() && g_now - g_fall.t0 < kFallWait && g_now - g_fall.lastPush >= 0.05) {
			if (auto* proc = t->GetActorRuntimeData().currentProcess) {
				const auto from = pc->GetPosition();
				proc->KnockExplosion(t, from, kFallForce);
				g_fall.lastPush = g_now;
				++g_fall.pushes;
			}
			return;
		}
		if (!down && !t->IsDead() && g_now - g_fall.t0 < kFallWait)
			return;
		SureKill(t, pc);
		SKSE::log::info("assassinate: killed {:08X} {:.2f} s after the cut, {} push(es), down {} (knock {} ragdoll {}), dead {}", t->GetFormID(), g_now - g_fall.t0,
			g_fall.pushes, down, static_cast<int>(knock), t->IsInRagdollState(), t->IsDead());
		if (g_fall.crime)
			ReportCrime(pc, t, g_fall.crime, g_fall.goldBefore, true, g_fall.smoked);
		g_fall.killed = true;
		g_fall.killedAt = g_now;
		CorpseWatchAdd(t, "a kill cut short, killed down");   // 12-09
	}

	bool StartKill(RE::PlayerCharacter* pc, RE::Actor* target, int s, int type, bool a_riposte, int a_kit, RE::TESIdleForm* a_idle, int a_pin)
	{
		auto* idle = IsAir(type) ? g_killIdle : type == kFront ? g_frontIdle : g_killIdle;   // kAir: OAR LeftAir / RightAir swap its clip
		if (a_kit >= 0)   // the sets are all in the backstab's slot; a creature's graph knows its own kills only
			idle = IsCreatureSet(a_kit) ? g_creatureSetIdle[CSetKind(a_kit)] : IsCreatureKit(a_kit) ? g_creatureIdle[(a_kit - kKitCreature) / 2] : (KitOf(a_kit).slot == 1 && g_shortAIdle) ? g_shortAIdle : g_killIdle;
		if (a_idle)
			idle = a_idle;   // a weapon riposte: that weapon's own vanilla killmove
		BedPlan plan;
		if (type == kBed) {
			if (!PlanBedKill(pc, target, plan, a_pin, s) || !(idle = g_bedIdle[plan.variant]))
				return false;
		} else if (type == kSit) {
			if (!PlanSitKill(pc, target, s, plan) || !(idle = g_bedIdle[0]))
				return false;
		}
		auto* proc = pc->GetActorRuntimeData().currentProcess;
		if (!proc)
			return false;
		pc->AddAnimationGraphEventSink(&g_killAnimSink);
		g_killStab = false;
		g_killEnd = false;
		auto spell = [&](bool left) {
			auto* o = pc->GetEquippedObject(left);
			return o && (o->Is(RE::FormType::Spell) || o->Is(RE::FormType::Scroll));
		};
		if (!FurnitureKill(type) && FreeChokedFor(target)) {   // held in the smoke: let go, the killmove moves it
			// 11-06: every try on a smoked one was turned down until the cloud was gone. The hazard's calm is renewed every 0.2 s: off again right
			// before the killmove (its cough idle was stopped by PrepVictim a moment ago, not in this frame)
			DispelArchetype(target, RE::EffectArchetypes::ArchetypeID::kCalm);
		}
		if (!FurnitureKill(type)) {
			// a victim busy casting / mid-swing turned the paired idle down on its side (the player played it alone, the
			// victim froze - "stuck, a leg twisted, not dead"): out of it first
			target->InterruptCast(false);
			// the graph reset of a swinging victim (iVictimReset) is PrepVictim's now, a moment before this: sent in the frame of PlayIdle it took
			// effect once the pair had begun and ended the victim's half of it (11-06, every one of three)
			HB_DEBUG("  start - victim attack state {} (iVictimReset {}, riposte {})", static_cast<int>(target->AsActorState()->GetAttackState()), g_cfg.victimReset, a_riposte);
			// the player's spell hands up: the killmove played but never killed (the Thalmor spy, twice, both with a spell
			// drawn - every kill with the hands down worked). Down, as for a sheathed kill; raised again at the end
			if (pc->AsActorState()->IsWeaponDrawn() && (spell(false) || spell(true))) {
				pc->InterruptCast(false);
				pc->NotifyAnimationGraph("IdleForceDefaultState");
				pc->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kSheathed;
				g_magicPutAway = true;
				SKSE::log::info("assassinate: spell hands put down for the killmove");
			}
		}
		TraceStop(pc);
		TraceStart(pc, FurnitureKill(type) ? nullptr : target);
		LogKillState("start", pc, target);
		HB_DEBUG("  start - why allowed: {}", HuntReason(target, pc));
		VictimWatchStart(FurnitureKill(type) ? nullptr : target);
		if (!FurnitureKill(type) && g_cfg.killNoCharCollide) {
			ColCharOff(pc);
			ColCharOff(target);
		}
		// 11-11 corner return (bCornerReturn): flat against a wall / in a corner, where the player stood before the pairing pulls it 60-80 toward the
		// victim (the engine anchors the victim). After the stab both are moved back there (UpdateKill)
		// 11-12: only a kill armed in cover (g_coverKill, set by the pending kill): back to where the player stood when it was armed
		const bool         corner = g_coverKill && g_cfg.cornerReturn && (type == kFront || type == kBack) && !a_riposte && !a_idle && a_kit < 0;
		const RE::NiPoint3 cornerAt = g_coverAt;
		if (corner)
			SKSE::log::info("assassinate: from cover - the plain {} stab, back to the cover spot after it ({:.0f} from here now)", type == kFront ? "front" : "back",
				std::hypot(cornerAt.x - pc->GetPosition().x, cornerAt.y - pc->GetPosition().y));
		const int  tier = FurnitureKill(type) ? 0 : ColTier();
		KillProbe::trail.clear();
		KillProbe::groundSet = false;
		KillProbe::on = !FurnitureKill(type);
		const bool taken = proc->PlayIdle(pc, idle, FurnitureKill(type) ? nullptr : target);
		KillProbe::on = false;
		if (!FurnitureKill(type))
		{
			std::string ground;
			if (!FurnitureKill(type) && KillProbe::groundSet) {   // the spot the clip puts the victim on: the ground there, for the support check
				const auto& g = KillProbe::groundAsked;
				const float gz = KillProbe::GroundZ(pc, g);
				const auto vp = target->GetPosition(), ppos = pc->GetPosition();
				ground = fmt::format(" || clip spot z {:.1f}, ground there {}, player z {:.1f}, victim at ({:.0f} {:.0f} {:.1f}) {:.0f} from the spot", g.z,
					std::isnan(gz) ? std::string("NONE within 200") : fmt::format("{:.1f} ({:+.1f})", gz, gz - g.z), ppos.z, vp.x, vp.y, vp.z,
					std::hypot(vp.x - g.x, vp.y - g.y));
			}
			if (!FurnitureKill(type))
				SKSE::log::info("assassinate {:08X}: engine {}{}{}", target->GetFormID(), taken ? "TAKEN" : "REFUSED",
					KillProbe::trail.empty() ? std::string(" | (no step reached: turned down before the action)") : KillProbe::trail, ground);
		}
		if (!FurnitureKill(type)) {
			auto& st = g_colStat;
			++st.tries[tier];
			if (taken)
				++st.taken[tier];
			constexpr const char* kTier[3] = { "on", "CHARACTERS OFF", "ALL OFF" };
			SKSE::log::info("assassinate: try with collision {} {} - this session: on {}/{}, characters off {}/{}, all off {}/{} taken", kTier[tier], taken ? "TAKEN" : "refused",
				st.taken[0], st.tries[0], st.taken[1], st.tries[1], st.taken[2], st.tries[2]);
		}
		if (taken) {
			ColRestore(nullptr, false, true, "the killmove was taken");   // the references' own collision: never past the start
			if (g_cfg.killNoCharCollide) {   // characters: off for the whole kill
				ColCharOff(pc);
				ColCharOff(target);
			} else {
				ColRestore(nullptr, true, false, "the killmove was taken");
			}
		}
		if (!taken) {
			VictimWatchStop();
			TraceStop(pc);
			pc->RemoveAnimationGraphEventSink(&g_killAnimSink);
			const auto tp = target->GetPosition(), pp = pc->GetPosition();
			SKSE::log::info("assassinate {:08X} '{}': PlayIdle refused (height {:+.1f}, {:.0f} away, knock {} attack {} ragdoll {} calmed {} lured/smoke {})",
				target->GetFormID(), target->GetName(), tp.z - pp.z, std::hypot(tp.x - pp.x, tp.y - pp.y),
				static_cast<int>(target->AsActorState()->GetKnockState()), static_cast<int>(target->AsActorState()->GetAttackState()),
				target->IsInRagdollState(), IsCalmed(target), IsLured(target));
			{
				auto synced = [](RE::Actor* a) {
					bool b = false;
					a->GetGraphVariableBool("bIsSynced", b);
					return b;
				};
				auto* pkg = target->GetCurrentPackage();
				SKSE::log::info("  victim: weapon state {} moving {} combat {} package {:08X} synced {} | player: sneaking {} weapon state {} synced {} midair {}",
					static_cast<int>(target->AsActorState()->GetWeaponState()), target->IsMoving(), target->IsInCombat(),
					pkg ? pkg->GetFormID() : 0, synced(target), pc->IsSneaking(), static_cast<int>(pc->AsActorState()->GetWeaponState()),
					synced(pc), pc->IsInMidair());
				// 11-06: refused in the smoke, taken once it is gone, and nothing above told the two apart - all of it now, for both
				const auto gv = [](RE::Actor* a) {
					std::string s;
					for (const char* n : { "bAnimationDriven", "bIsSynced", "IsAttacking", "IsStaggering", "IsRecoiling", "IsBlocking", "IsCastingRight", "IsCastingLeft", "bInJumpState",
							 "bHeadTrackSpine", "IsInFurniture", "bIsDialogueExpressive", "IsNPC", "bAllowRotation", "bMotionDriven", "IsSneaking", "bVoiceReady" }) {
						bool b = false;
						if (a->GetGraphVariableBool(n, b))
							s += fmt::format(" {}={}", n, b ? 1 : 0);
					}
					int iv = 0;
					for (const char* n : { "iState", "iSyncIdleLocomotion", "iCombatStance", "iWantBlock", "iRightHandType", "iLeftHandType", "iGetUpType", "iIsInSneak" })
						if (a->GetGraphVariableInt(n, iv))
							s += fmt::format(" {}={}", n, iv);
					return s;
				};
				const auto fx = [](RE::Actor* a) {
					std::string s;
					auto* mt = a->AsMagicTarget();
					if (auto* list = mt ? mt->GetActiveEffectList() : nullptr)
						for (auto* e : *list) {
							auto* m = e ? e->GetBaseObject() : nullptr;
							if (!m)
								continue;
							s += fmt::format(" [{:08X} arch {} {}{}{:.1f}s]", m->GetFormID(), static_cast<int>(m->GetArchetype()),
								e->flags.any(RE::ActiveEffect::Flag::kInactive) ? "inactive " : "", e->flags.any(RE::ActiveEffect::Flag::kDispelled) ? "dispelled " : "",
								e->duration - e->elapsedSeconds);
						}
					return s.empty() ? std::string(" none") : s;
				};
				const auto bits = [](RE::Actor* a) {
					const auto& rd = a->GetActorRuntimeData();
					auto* proc = rd.currentProcess;
					return fmt::format("boolBits {:08X} boolFlags {:08X} life {} sitsleep {} knock {} flystate {} process {} high {} kill-move {} essential {} ghost {}",
						rd.boolBits.underlying(), rd.boolFlags.underlying(), static_cast<int>(a->AsActorState()->GetLifeState()),
						static_cast<int>(a->AsActorState()->GetSitSleepState()), static_cast<int>(a->AsActorState()->GetKnockState()),
						static_cast<int>(a->AsActorState()->GetFlyState()), proc != nullptr, proc && proc->high != nullptr, a->IsInKillMove(), a->IsEssential(), a->IsGhost());
				};
				RE::NiPoint3 cloud;
				double       left = -1.;
				{
					std::scoped_lock lk(g_mx);
					cloud = g_smoke.pos;
					left = g_smoke.until - g_now;
				}
				SKSE::log::info("  victim state: {} | smoke {:.1f} s left, victim {:.0f} / player {:.0f} from its middle", bits(target), left, tp.GetDistance(cloud), pp.GetDistance(cloud));
				// the engine's own objects of the smoke (the hazard 0x90C and the explosions 0x90A/0x90B live 10 s like our cloud): still here?
				{
					std::string objs;
					if (auto* tes = RE::TES::GetSingleton())
						tes->ForEachReferenceInRange(target, 1500.f, [&](RE::TESObjectREFR* r) {
							auto* base = r ? r->GetBaseObject() : nullptr;
							if (base && (base->Is(RE::FormType::Hazard) || base->Is(RE::FormType::Explosion)))
								objs += fmt::format(" [{} {:08X} ref {:08X} {:.0f} away{}]", base->Is(RE::FormType::Hazard) ? "hazard" : "explosion", base->GetFormID(), r->GetFormID(),
									r->GetPosition().GetDistance(tp), r->Get3D() ? "" : " no3D");
							return RE::BSContainer::ForEachResult::kContinue;
						});
					SKSE::log::info("  hazards / explosions near the victim:{}", objs.empty() ? std::string(" none") : objs);
				}
				SKSE::log::info("  victim graph:{}", gv(target));
				SKSE::log::info("  victim effects:{}", fx(target));
				SKSE::log::info("  player state: {}", bits(pc));
				SKSE::log::info("  player graph:{}", gv(pc));
				SKSE::log::info("  player effects:{}", fx(pc));
			}
			return false;
		}
		Unsurrender(target);   // 11-21 a DB Surrender kneeler: its surrender's essential flag off - it dies (knockout below reads it)
		const bool smokedNow = g_cfg.smokeHidesKill && g_cfg.witnessBounty && !IsEnemy(target, pc) && InSmoke(target, pc);   // 12-08 (InSmoke takes g_mx)
		{
			std::scoped_lock lk(g_mx);
			g_kill = { true, target->GetHandle(), s, g_now, false, 0. };
			const bool putAway = g_magicPutAway.exchange(false);
			g_kill.sheathed = !putAway && !pc->AsActorState()->IsWeaponDrawn();
			g_kill.magic = putAway || (!g_kill.sheathed && (spell(false) || spell(true)));
			g_kill.knockout = target->IsEssential();
			if (g_cfg.witnessBounty && !IsEnemy(target, pc))
				if ((g_kill.crime = target->GetCrimeFaction()) != nullptr) {
					g_kill.goldBefore = pc->GetCrimeGoldValue(g_kill.crime);
					g_kill.smoked = smokedNow;   // 12-08
				}
			g_kill.type = type;
			g_kill.kit = a_kit;
			g_kill.riposte = a_riposte;
			g_kill.corner = corner;
			g_kill.cornerAt = cornerAt;
			if (FurnitureKill(type)) {
				g_kill.bed = plan.variant;
				g_kill.moveFrom = pc->GetPosition();
				g_kill.moveTo = plan.pos;
				g_kill.moveTime = g_cfg.bedMove;
				if (plan.variant >= kBedPin)   // 12-07 (2.1.1) the ground kills' spots (the ride's by its legs): a longer way from the far side
					g_kill.moveTime = std::clamp((plan.pos - pc->GetPosition()).Length() / 700.f, g_cfg.bedMove, std::max(g_cfg.bedMove, 0.4f));
				g_kill.headFrom = pc->GetAngleZ();
				g_kill.headTo = plan.heading;
			}
		}
		g_killVictim = FurnitureKill(type) ? nullptr : target;   // a sleeper / sitter keeps its own pace
		g_muteVictim = target;   // 11-18 its noise unheard (a sleeper's too: the others sleep on)
		g_muteVictimUntil = -1.;   // while g_killActive; the end sets +3 s (a kill turned down and given up: nothing after it)
		if (g_cfg.protectKill) {
			g_guardVictim = FurnitureKill(type) ? nullptr : target;
			g_guardStart = g_now;
			{
				std::scoped_lock lk(g_mx);
				g_guardUntil = g_now + ClipLength(g_kill) + 2.;
			}
			g_guardOn = true;
		}
		g_killSpeed = 1.f;
		g_killActive = true;
		// ground layer); the air kill's goes off at its leap
		if (g_cfg.killSting && !IsAir(type)) {
			auto pp = pc->GetPosition();
			pp.z += 100.f;
			const int sBG = Play(g_sndKillBG, nullptr, &pp);
			SKSE::log::info("assassinate: sting at the start - {} (0 = played)", sBG);
		}
		FlickOnKillStart();
		StripGore(target);
		if (!FurnitureKill(type) && (a_kit < 0 || IsGroundDual(a_kit)))
			DualBegin(pc, target);   // the double kill: B, if one was picked with this target
		if (a_kit == kKitAirDual)
			AirDualBegin(pc, target);   // the high double kill: B's pose from this frame
		if (type == kBed)
			SKSE::log::info("assassinate {:08X} '{}' asleep{} with the {} blade ({}): spot {:.0f} away", target->GetFormID(),
				target->GetName(), NeedleAsleep(target) ? " on the ground" : "", kTag[s], kBedClips[plan.variant].name, (plan.pos - pc->GetPosition()).Length());
		else if (type == kSit)
			SKSE::log::info("assassinate {:08X} '{}' seated with the {} blade: spot {:.0f} away", target->GetFormID(),
				target->GetName(), kTag[s], (plan.pos - pc->GetPosition()).Length());
		else if (a_riposte && s == kR && !HandEmpty(pc, kR))
			SKSE::log::info("assassinate {:08X} '{}' with the right-hand weapon ({}, idle {:08X} '{}')", target->GetFormID(), target->GetName(),
				type == kFront ? "front" : "back", idle->GetFormID(), idle->animEventName.c_str());
		else
			SKSE::log::info("assassinate {:08X} '{}' with the {} blade ({}{}{})", target->GetFormID(), target->GetName(), kTag[s],
				type == kFront ? "front" : "back", a_kit >= 0 ? ", set: " : "", a_kit >= 0 ? KitOf(a_kit).name : "");
		return true;
	}

	// a weapon riposte: the killmove the game itself picks for the weapon in hand. Skyrim.esm keeps the killmoves as an idle tree:
	// KillMoveFrontSideRoot 0x024CD4 / KillMoveBackSideRoot 0x0E8458 (the angle, the killmove global, the attack - the riposte has
	// decided those, skipped) -> KillMoveShortRoot (target ActorTypeNPC) -> per weapon (KillMoveShortBlade: GetEquippedItemType 1/2,
	// KillMoveShortAxeMace: 3/4, dual wield, 2H...) -> the clips, each with a GetRandomPercent share (7, 8.3, 9, 12.5 .. 50, the last
	// unconditional: a fair pick when siblings are tried in their ANAM order, the first that holds taken). Done the same here, each
	// node by the game's own TESIdleForm::CheckConditions(player, target); a group that holds but none of whose children do: on to
	// its next sibling. Null: nothing held (the caller keeps the plain ShortB / BackStab)
	RE::TESIdleForm* PickIdleIn(RE::TESIdleForm* node, RE::PlayerCharacter* pc, RE::Actor* target, int depth, std::string& path)
	{
		if (!node || !node->childIdles || depth > 8)
			return nullptr;
		std::vector<RE::TESIdleForm*> kids;
		for (std::uint32_t i = 0; i < node->childIdles->size(); ++i)
			if (auto* f = (*node->childIdles)[i])
				if (auto* idle = f->As<RE::TESIdleForm>())
					kids.push_back(idle);
		const auto isKid = [&](RE::TESIdleForm* p) { return std::find(kids.begin(), kids.end(), p) != kids.end(); };
		std::vector<RE::TESIdleForm*> order;
		RE::TESIdleForm* cur = nullptr;
		for (auto* k : kids)
			if (!k->prevIdle || !isKid(k->prevIdle)) {
				cur = k;
				break;
			}
		while (cur && order.size() < kids.size() && std::find(order.begin(), order.end(), cur) == order.end()) {
			order.push_back(cur);
			RE::TESIdleForm* next = nullptr;
			for (auto* k : kids)
				if (k->prevIdle == cur)
					next = k;
			cur = next;
		}
		for (auto* k : kids)   // not on the chain (should not happen): after it
			if (std::find(order.begin(), order.end(), k) == order.end())
				order.push_back(k);
		for (auto* k : order) {
			if (!k->CheckConditions(pc, target, false))
				continue;
			const char* ev = k->animEventName.c_str();
			if (ev && *ev) {
				path += fmt::format(" > {:08X} {}", k->GetFormID(), ev);
				return k;
			}
			const auto mark = path.size();
			path += fmt::format(" > {:08X}", k->GetFormID());
			if (auto* leaf = PickIdleIn(k, pc, target, depth + 1, path))
				return leaf;
			path.resize(mark);
		}
		return nullptr;
	}

	RE::TESIdleForm* WeaponKillIdle(RE::PlayerCharacter* pc, RE::Actor* target, int type)
	{
		constexpr RE::FormID kFrontSideRoot = 0x024CD4, kBackSideRoot = 0x0E8458;   // Skyrim.esm
		auto* root = RE::TESForm::LookupByID<RE::TESIdleForm>(type == kBack ? kBackSideRoot : kFrontSideRoot);
		std::string path;
		auto* idle = PickIdleIn(root, pc, target, 0, path);
		auto* w = pc->GetEquippedObject(false);
		SKSE::log::info("riposte: the game's own killmove for '{}' ({}): {}", w ? w->GetName() : "?", type == kBack ? "back" : "front",
			idle ? path : std::string(root ? "none held - the plain one" : "no root idle - the plain one"));
		return idle;
	}

	constexpr float kOwnIdleLength = 30.f;   // a weapon's own vanilla killmove: no time of ours, its graph's HitFrame / end events (or fTimeout) count
	float StabTime(const KillState& k)
	{
		if (k.ownIdle)
			return kOwnIdleLength;
		if (k.kit >= 0)
			return KitOf(k.kit).stab;
		return k.type == kAirBack ? kAirBackStabAt : IsAir(k.type) ? kAirStabAt : k.type == kSit ? kSitCut : k.type == kBed ? kBedClips[k.bed].stab : k.type == kFront ? kFrontStabAt : g_cfg.stabAt;
	}
	float ClipRetract(const KillState& k)   // when the clip draws the blade out of the body
	{
		if (k.ownIdle)
			return kOwnIdleLength;
		if (k.kit >= 0)
			return KitOf(k.kit).retract;
		return IsAir(k.type) ? kAirRetractAt : k.type == kSit ? kSitRetract : k.type == kBed ? kBedClips[k.bed].retract : k.type == kFront ? kFrontRetractAt : g_cfg.retractAt;
	}
	float ClipLength(const KillState& k)
	{
		if (k.ownIdle)
			return kOwnIdleLength;
		if (k.kit >= 0)
			return KitOf(k.kit).length;
		return IsAir(k.type) ? kAirLength : k.type == kSit ? kSitLength : k.type == kBed ? kBedClips[k.bed].length : k.type == kFront ? kFrontLength : g_cfg.animLength;
	}

	// while, then it is put away (fRetractBeforeEnd before the clip's end; < 0: at the clip's draw-out as before). Not the push double kill:
	// its retract is the moment the two slide off the blades (dual_push_clip.inc, the other session's), nor a weapon's own killmove
	float RetractTime(const KillState& k)
	{
		const float drawn = ClipRetract(k);
		if (g_cfg.retractBeforeEnd < 0.f || k.ownIdle || k.kit == kKitDualPush || k.kit == kKitDualPushFront || RunRelease(k.kit) > 0.f)   // 11-22 c in as it is drawn out
			return drawn;
		return std::max(drawn, ClipLength(k) - g_cfg.retractBeforeEnd);
	}

	constexpr double kQuickStoodAt = 1.1;      // the quick sets: the player stands still from 1.07 s ...
	constexpr float  kQuickTailSpeed = 3.f;    // ... so the slot's last 0.7 s go by in about 0.25
	constexpr float  kFlickQuickTail = 1.3f;   // ... 11-11 unless a knife is flicked at its end: room for the arm (0.56 s)
	float WarpSpeed(double t, const KillState& k)
	{
		const int type = k.type;
		if (IsRunKit(k.kit))   // 11-21 the running kills: once the player stands (build_run.py 'stood') the rest of the slot quicker
			return t >= kRunInfo[k.kit - kKitRunShoveFront].stood ? (k.flickSlow ? kFlickQuickTail : kQuickTailSpeed) : 1.f;
		if (k.kit >= 0 && KitOf(k.kit).slot == 1)
			return t >= kQuickStoodAt ? (k.flickSlow ? kFlickQuickTail : kQuickTailSpeed) : 1.f;   // a quick set: back in the stance at 1.07 s, the rest of the slot (to 1.83) quicker
		if (k.kit >= 0 || k.ownIdle)
			return 1.f;   // their timing is baked in / a weapon's own killmove plays as the game has it
		if (IsAir(type))
			return t >= kAirStoodAt ? kAirTailSpeed : 1.f;   // standing: the rest quicker (the controls back sooner)
		if (type == kSit)
			return kSitSpeed;
		if (type == kBed)
			return t >= kBedClips[k.bed].fastStart && t < kBedClips[k.bed].fastEnd ? g_cfg.bedFastSpeed : 1.f;
		if (type == kFront)
			return 1.f;
		if (t >= g_cfg.windupStart && t < g_cfg.windupEnd)
			return g_cfg.windupSpeed;
		if (t >= g_cfg.holdStart && t < g_cfg.holdEnd)
			return g_cfg.holdSpeed;
		return 1.f;
	}

	PairPin PinOf(int type, int s, int kit)
	{
		if (IsGroundDual(kit))
			return KitOf(kit).pin;   // as built: A on the left (facing away / the player), never mirrored
		if (kit == kKitAirDual)
			return kAirDualClip.pin;
		if (kit >= 0) {
			PairPin p = KitOf(kit).pin;
			if (s == kL)
				p.x = -p.x;   // the left clips are the mirror
			return p;
		}
		const float sx = s == kL ? 1.f : -1.f;   // the left clips are the mirror
		switch (type) {
		case kFront:
			return { 8.4f * sx, 77.4f, 69.4f, 1.0f, 1.33f, 0.f, 3.14159265f };
		case kAir:
			return { -2.f * sx, -0.2f, -0.2f, 0.f, 0.f, -0.8f, 3.14159265f };
		case kAirBack:
			return { -2.f * sx, -0.2f, -0.2f, 0.f, 0.f, -0.8f, 0.f };
		default:   // kBack
			return { 0.5f * sx, 43.3f, 43.3f, 0.f, 0.f, 0.f, 0.f };
		}
	}
	constexpr double kPinEase = 0.15;   // s: drawn onto the spot ...
	constexpr float  kPinDrift = 12.f;  // ... after that only put back when this far off (the engine places it itself)

	float DualRay(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_dir, float a_dist);   // dual_kill.inc
	// the ground under (x, y) near a_z (people passed through), a_z when none within reach
	float RunGroundZ(RE::PlayerCharacter* pc, float x, float y, float a_z)
	{
		const float d = DualRay(pc, RE::NiPoint3{ x, y, a_z + 60.f }, RE::NiPoint3{ 0.f, 0.f, -1.f }, 140.f);
		return d < 0.f ? a_z : a_z + 60.f - d;
	}

	// 11-22 a running kill's reference going with its clip (RunEndApply)
	struct RunEnd
	{
		int          phase = 0;   // 1 the clip plays: the reference goes with it; 2 the kill is over: it stays, the pose still taken back
		RE::NiPoint3 base{};      // the reference where the kill began
		RE::NiPoint3 camW{};      // 11-22 b how far the clip carries the body now (world): the third-person camera goes on by it (RunCamApply)
		bool         camLogged = false;
		float        len = 0.f;   // where the clip ends up carrying the body (kRunEnd, scaled): a bound on what is read off it
		double       t0 = 0.;
		int          calm = 0;    // frames with nothing left to take back
		float        maxComp = 0.f;
		double       fadeAt = -1.;
	} g_runEnd;

	// the victim of our killmove where the clip has it, whatever it was doing (turning, walking) when it started: the
	// engine's own pairing let a turning victim be stabbed two steps off
	void PinVictim(RE::PlayerCharacter* pc, RE::Actor* v, KillState& k)
	{
		auto pin = PinOf(k.type, k.side, k.kit);   // 11-21 c a running kill's too: one spot off the player as it is (its move is in the clip)
		if (!k.pinStarted) {
			std::scoped_lock lk(g_mx);
			g_kill.pinStarted = true;
			g_kill.pinFrom = k.pinFrom = v->GetPosition();
			g_kill.pinFromYaw = k.pinFromYaw = v->GetAngleZ();
			const auto pp = pc->GetPosition();
			SKSE::log::info("assassinate {:08X} '{}': pinned to its paired spot ({:.0f} off when it started)", v->GetFormID(),
				v->GetName(), std::hypot(k.pinFrom.x - pp.x, k.pinFrom.y - pp.y) - std::hypot(pin.x, pin.y0));
		}
		const float h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		float y = pin.y0;
		if (pin.t1 > pin.t0 && !IsRunKit(k.kit)) {   // 11-22 a running kill's '2_' is taken back by the reference's move (below)
			float u = std::clamp(static_cast<float>((k.animT - pin.t0) / (pin.t1 - pin.t0)), 0.f, 1.f);
			y = pin.y0 + (pin.y1 - pin.y0) * u * u * (3.f - 2.f * u);
		}
		auto want = pc->GetPosition() + right * pin.x + fwd * y;
		want.z += pin.z;
		float yaw = h + pin.yaw;
		const double age = g_now - k.start;
		if (age < kPinEase) {   // drawn in, not snapped
			float u = static_cast<float>(age / kPinEase);
			u = u * u * (3.f - 2.f * u);
			want = k.pinFrom + (want - k.pinFrom) * u;
			float d = yaw - k.pinFromYaw;
			while (d > 3.14159265f) d -= 6.2831853f;
			while (d < -3.14159265f) d += 6.2831853f;
			yaw = k.pinFromYaw + d * u;
			v->SetPosition(want, true);
			FaceYaw(v, yaw);
			return;
		}
		// in place: the engine carries it with the clip (its own placement may differ a little - other proportions,
		// scale): written every frame the two fought and the victim shook on the spot. Only if it really drifted
		const auto at = v->GetPosition();
		// spot - just past kPinDrift, so it was put back every frame. Where the engine holds it is learned once (0.3 s, settled) and
		// taken as the spot; till then only a far-off victim is put back
		constexpr float kLearnMax = 30.f;   // more than this is a real drift ("two steps off"), not the engine's placement
		{
			const float ex = at.x - want.x, ey = at.y - want.y;
			const float dx = ex * right.x + ey * right.y, dy = ex * fwd.x + ey * fwd.y;
			if (!k.pinAdjSet) {
				if (age < 0.3 && !k.cornerMoving) {
					if (std::hypot(dx, dy) > kLearnMax) {
						v->SetPosition(want, true);
						std::scoped_lock lk(g_mx);
						g_kill.putBacks = ++k.putBacks;
					}
					return;
				}
				const bool take = !k.cornerMoving && std::hypot(dx, dy) <= kLearnMax;
				{
					std::scoped_lock lk(g_mx);
					g_kill.pinAdjSet = k.pinAdjSet = true;
					g_kill.pinAdjX = k.pinAdjX = take ? dx : 0.f;
					g_kill.pinAdjY = k.pinAdjY = take ? dy : 0.f;
				}
				SKSE::log::info("assassinate {:08X} '{}': held {:.0f} off the measured spot (x {:+.0f} y {:+.0f}) at {:.2f} s - {}", v->GetFormID(), v->GetName(),
					std::hypot(dx, dy), dx, dy, age, take ? "taken as its spot" : k.cornerMoving ? "the corner return: the measured spot" : "too far: put back");
			}
		}
		want += right * k.pinAdjX + fwd * k.pinAdjY;
		const float off = std::hypot(at.x - want.x, at.y - want.y);
		if (off > kPinDrift || (k.cornerMoving && off > 0.5f)) {   // the corner return moves the player: the victim with it every frame
			v->SetPosition(want, true);
			if (off <= kPinDrift)
				return;
			{
				std::scoped_lock lk(g_mx);
				g_kill.putBacks = ++k.putBacks;
			}
			static double lastLog = -1e9;
			if (g_now - lastLog > 1.0) {
				lastLog = g_now;
				SKSE::log::info("assassinate {:08X} '{}': drifted {:.0f} off its paired spot - put back", v->GetFormID(), v->GetName(), off);
			}
		}
	}

#include "dual_kill.inc"
#include "pose_play.inc"
#include "dual_pose.inc"   // the double kill's B tables (after pose_play.inc: PoseTable)
#include "air_dual.inc"

	// every frame (OnFrame, main thread): the double kill's B kept off characters while its kill runs (it was shoved 119 away); a victim that has died
	// gets its own collision back (before it goes limp the next frames). The double-kill files are not touched: their state is only read here
	void ColKillTick()
	{
		if (!g_killActive || !ColAny() && !g_cfg.killNoCharCollide)
			return;
		RE::ActorHandle victim;
		{
			std::scoped_lock lk(g_mx);
			if (g_kill.active)
				victim = g_kill.target;
		}
		if (auto v = victim.get(); v && v->IsDead())
			ColRestore(v.get(), true, true, "it died");
		for (const RE::ActorHandle& h : { g_dual.active ? g_dual.b : RE::ActorHandle{}, g_ad.started ? g_ad.b : RE::ActorHandle{} })
			if (auto b = h.get()) {
				if (b->IsDead())
					ColRestore(b.get(), true, true, "B died");
				else if (g_cfg.killNoCharCollide)
					ColCharOff(b.get());
			}
	}

	// the fall counted from here (no fall damage from the height the air kill came down)
	void ResetFall(RE::PlayerCharacter* pc, float z)
	{
		if (auto* cc = pc->GetCharController()) {
			cc->fallStartHeight = z;
			cc->fallTime = 0.f;
		}
	}

	// third-person camera follows the reference, not the clip's Camera3rd. 11-22 b (the fourth test: the reference moved with the clip every
	// frame and '2_' taken back by it - the victim's half never began, 3 of 3; with the reference still and '2_' fixed it began 6 of 6): the
	// reference stays while the clip plays and only the camera goes on with it (RunCamApply, by how far the clip carries the body - its
	// Camera3rd's xy, read after the graph in RunEndApply). At the end the reference goes once onto the body and from that frame the pose is
	// taken back (COM, Camera3rd, the look node) till the stance has it: no bone jumps in the world (SMP's cloth), the camera neither
	void RunEndMove(RE::PlayerCharacter* pc, int kit, int side)
	{
		auto& E = g_runEnd;
		if (E.phase != 1)
			return;
		const float        h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		RE::NiPoint3       w = E.camW;
		if (std::hypot(w.x, w.y) < 1.f) {   // nothing read off the clip (no camera node): where it ends
			const auto& e = kRunEnd[kit - kKitRunShoveFront];
			auto*       r3 = pc->Get3D(false);
			const float sc = r3 && r3->world.scale > 0.f ? r3->world.scale : 1.f;
			w = (right * (side == kL ? -e[0] : e[0]) + fwd * e[1]) * sc;
		}
		const auto from = pc->GetPosition();
		auto       to = from + RE::NiPoint3{ w.x, w.y, 0.f };
		to.z = RunGroundZ(pc, to.x, to.y, from.z);
		pc->SetPosition(to, true);
		ResetFall(pc, to.z);
		E.phase = 2;
		E.t0 = g_now;
		E.calm = 0;
		E.fadeAt = -1.;
		E.camW = {};
		SKSE::log::info("assassinate: running kill over - the player's reference onto its body, {:.0f} on (x {:+.0f} y {:+.0f}, ground {:+.1f}); the pose taken back from now",
			std::hypot(w.x, w.y), w.x * right.x + w.y * right.y, w.x * fwd.x + w.y * fwd.y, to.z - from.z);
	}

	// ThirdPersonState::Update (ThirdPersonUpdate, after the animation): the camera on by how far the clip carries the body
	void RunCamApply(RE::TESCameraState* a_state)
	{
		auto& E = g_runEnd;
		if (E.phase != 1 || std::hypot(E.camW.x, E.camW.y) < 0.05f)
			return;
		auto* pcam = RE::PlayerCamera::GetSingleton();
		if (!pcam || pcam->currentState.get() != a_state || a_state->id != RE::CameraState::kThirdPerson)
			return;
		auto*      tps = static_cast<RE::ThirdPersonState*>(a_state);
		const auto was = tps->translation;
		tps->translation += E.camW;
		auto* root = pcam->cameraRoot.get();
		float apart = -1.f;
		if (root) {   // the root already put there by the state's update: there too, and its camera under it
			apart = root->local.translate.GetDistance(was);
			if (apart < 5.f) {
				root->local.translate = tps->translation;
				RE::NiUpdateData ud{};
				root->Update(ud);
			}
		}
		if (!E.camLogged) {
			E.camLogged = true;
			SKSE::log::info("assassinate: running kill - the camera goes on with the clip ({:.0f} now; the state's spot and the camera root {:.1f} apart{})",
				std::hypot(E.camW.x, E.camW.y), apart, apart >= 0.f && apart < 5.f ? ", both moved" : ", the state's spot only");
		}
	}

	void RunEndApply(RE::PlayerCharacter* pc)   // PlayerUpdateAnimation, after the graph
	{
		auto& E = g_runEnd;
		if (!E.phase)
			return;
		auto*        r3 = pc->Get3D(false);
		auto*        com = r3 ? r3->GetObjectByName("NPC COM [COM ]") : nullptr;
		auto*        cam = r3 ? r3->GetObjectByName("Camera3rd [Cam3]") : nullptr;
		auto*        look = r3 ? r3->GetObjectByName("x_NPC LookNode [Look]") : nullptr;
		const double el = g_now - E.t0;
		if (!com || !com->parent || !cam || !cam->parent || el > (E.phase == 1 ? 8.0 : 3.0)) {
			SKSE::log::info("assassinate: running kill - pose let go ({}, phase {}, took back {:.0f} at most)", !com || !cam ? "no skeleton" : "timeout", E.phase, E.maxComp);
			E = {};
			return;
		}
		// how far the clip carries the body now, in the world
		const auto&  cp = cam->parent->world;
		RE::NiPoint3 w = (cp.rotate * RE::NiPoint3{ cam->local.translate.x, cam->local.translate.y, 0.f }) * (cp.scale > 0.f ? cp.scale : 1.f);
		w.z = 0.f;
		float       c = std::hypot(w.x, w.y);
		const float cmax = E.len * 1.25f + 10.f;
		if (c > cmax) {
			w = w * (cmax / c);
			c = cmax;
		}
		if (E.phase == 2) {
			// a stance whose camera node sits a little ahead would be taken back for good: once the clip is surely gone (0.6 s) and only a
			// little is left, let go of it over 0.3 s
			if (el > 0.6 && c < 0.25f * E.len) {
				if (E.fadeAt < 0.)
					E.fadeAt = g_now;
				const float u = std::clamp(static_cast<float>(1. - (g_now - E.fadeAt) / 0.3), 0.f, 1.f);
				w = w * u;
				c *= u;
				if (u <= 0.f)
					c = 0.f, E.calm = 4;
			}
			if (c < 0.5f) {
				if (++E.calm >= 5) {
					SKSE::log::info("assassinate: running kill's end - the pose back on the reference after {:.2f} s (took back {:.0f} at most)", el, E.maxComp);
					E = {};
				}
				return;
			}
			E.calm = 0;
		} else {   // 11-22 b the clip plays: the reference stays, the camera goes on by it (RunCamApply)
			E.camW = w;
			return;
		}
		E.maxComp = std::max(E.maxComp, c);
		const auto under = [](RE::NiAVObject* n, RE::NiAVObject* anc) {
			for (auto* o = n ? n->parent : nullptr; o; o = o->parent)
				if (o == anc)
					return true;
			return false;
		};
		const auto take = [&](RE::NiAVObject* n) {
			const auto& pw = n->parent->world;
			n->local.translate -= (pw.rotate.Transpose() * w) * (1.f / (pw.scale > 0.f ? pw.scale : 1.f));
		};
		take(com);
		if (!under(cam, com))
			take(cam);
		if (look && look->parent && look != cam && !under(look, com) && !under(look, cam))
			take(look);
	}

	// one go twice - hang point -> the reference spot as the killmove starts, the clip's end spot after it (SetPosition). FSMP's cloth
	// is left behind. Faster HDT-SMP's DynamicHDT.ResetPhysics(player, full) right then, and once more 0.15 s later (the clip's pose in
	// by then). Nothing happens without FSMP (the call fails in the VM's log)
	double g_airSmpAgain = -1.;
	void PlayerSmpReset(const char* a_why)
	{
		auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
		RE::Actor* a = RE::PlayerCharacter::GetSingleton();
		if (!vm || !a)
			return;
		if (!g_cfg.smpAirReset) {   // 11-19 a report: 1.1.0 (without this call) played the air kill, 1.1.1 went down as it started
			SKSE::log::info("air kill: no SMP reset on the player ({}) - [Smp] bAirReset=0", a_why);
			return;
		}
		std::unique_ptr<RE::BSScript::IFunctionArguments> args{ RE::MakeFunctionArguments(std::move(a), true) };
		RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb;
		const bool sent = vm->DispatchStaticCall("DynamicHDT", "ResetPhysics", args.get(), cb);
		SKSE::log::info("air kill: SMP reset on the player ({}){}", a_why, sent ? "" : " - the call was not taken (no Faster HDT-SMP with DynamicHDT.ResetPhysics)");
	}
	namespace capeh { void SkirtGuard(RE::PlayerCharacter* pc); }   // 11-26 cape_helper.inc (included further down)
	void AirSmpReset(const char* a_why)
	{
		PlayerSmpReset(a_why);
		g_airSmpAgain = g_now + 0.15;
	}

	// reference spot R (~150) as the killmove is asked for. The clip's first frame has the COM back up there, but (1) the 3rd-person camera
	// hangs off the reference (Camera3rd [Cam3] sits on the 3D root, not on the animated body) - it dropped the whole height in one frame,
	// and (2) the graph blends into the clip from the pose it had, whose body stands on R - the first frames dipped toward the ground.
	// For the clip's drop (build_air.py: COM from DROP 150 above, DROP (1 - u)^2 over frames 0-6 = 0.2 s) both are held on it, after the
	// graph wrote the bones (PlayerUpdateAnimation): the camera node lifted by the height left to fall, the COM lifted where the graph has it
	// lower than the drop wants (never pushed down); then the lift let go over 0.12 s
	constexpr float kAirDropTime = 0.2f, kAirDropH = 150.f, kAirLandFade = 0.12f;
	struct AirLand
	{
		bool  valid = false, on = false;
		float t = 0.f;
		float dz = 0.f;     // Q.z - R.z (world)
		float h0 = 0.f;     // the COM above R at the hang point (world)
		float camZ0 = 0.f;  // Camera3rd's own local z
		float lastCorr = 0.f;
		int   frames = 0;
		float maxCorr = 0.f;
		RE::NiPointer<RE::NiAVObject> cam;
	} g_airLand;

	AirLand AirLandMeasure(RE::PlayerCharacter* pc, const RE::NiPoint3& a_R)   // before the move onto R
	{
		AirLand L;
		auto* r3 = pc->Get3D(false);
		auto* com = r3 ? r3->GetObjectByName("NPC COM [COM ]") : nullptr;
		if (!com)
			return L;
		L.dz = pc->GetPositionZ() - a_R.z;
		L.h0 = com->world.translate.z - a_R.z;
		if (auto* cam = r3->GetObjectByName("Camera3rd [Cam3]")) {
			L.cam.reset(cam);
			L.camZ0 = cam->local.translate.z;
		}
		L.valid = L.dz > 30.f && std::isfinite(L.h0);
		return L;
	}

	void AirLandStart(const AirLand& a_prep)
	{
		if (g_airLand.on && g_airLand.cam)   // one still going: its camera back first
			g_airLand.cam->local.translate.z = g_airLand.camZ0;
		g_airLand = a_prep;
		g_airLand.on = true;
		SKSE::log::info("air land: holding the camera and body over the drop onto the reference spot ({:.0f} down, COM {:.0f} above it, camera {})",
			a_prep.dz, a_prep.h0, a_prep.cam ? "found" : "NOT found");
	}

	void AirLandApply(RE::PlayerCharacter* pc, float a_dt)   // PlayerUpdateAnimation, after the graph
	{
		auto& L = g_airLand;
		if (!L.on)
			return;
		L.t += a_dt;
		++L.frames;
		auto* r3 = pc->Get3D(false);
		auto* root = r3 ? r3->GetObjectByName("NPC Root [Root]") : nullptr;
		auto* com = r3 ? r3->GetObjectByName("NPC COM [COM ]") : nullptr;
		if (L.t >= kAirDropTime + kAirLandFade || !g_killActive || !root || !com) {
			if (L.cam)
				L.cam->local.translate.z = L.camZ0;
			SKSE::log::info("air land: let go at {:.3f} s after {} frame(s), the body lifted {:.1f} at most", L.t, L.frames, L.maxCorr);
			L = {};
			return;
		}
		const float s = r3->world.scale > 0.f ? r3->world.scale : 1.f;
		// Root's frame relative to the 3D root (its rotation only turns about z): the COM's height above the actor's spot
		RE::NiTransform toRoot;   // identity
		for (auto* o = static_cast<RE::NiAVObject*>(root); o && o != r3; o = o->parent)
			toRoot = o->local * toRoot;
		const float h = (toRoot * com->local).translate.z * s;
		float camOff = 0.f, corr = 0.f;
		if (L.t < kAirDropTime) {
			const float u = L.t / kAirDropTime, fall = (1.f - u) * (1.f - u);
			camOff = L.dz * fall;
			const float want = L.h0 - kAirDropH * s * (1.f - fall);
			corr = std::max(0.f, want - h);
			L.lastCorr = corr;
		} else {
			corr = L.lastCorr * std::max(0.f, 1.f - (L.t - kAirDropTime) / kAirLandFade);
		}
		if (corr > 0.05f) {
			const float sc = toRoot.scale > 0.f ? toRoot.scale : 1.f;
			com->local.translate += toRoot.rotate.Transpose() * RE::NiPoint3{ 0.f, 0.f, corr / (s * sc) };
		}
		if (L.cam)
			L.cam->local.translate.z = L.camZ0 + camOff / s;
		L.maxCorr = std::max(L.maxCorr, corr);
		HB_DEBUG("air land: +{:.3f} s COM {:.1f} above R (graph), lifted {:.1f}, camera +{:.1f}", L.t, h, corr, camOff);
	}

	bool ICViewWaiting();   // below, with the Improved Camera head view
	bool WallWithin(RE::PlayerCharacter* pc, const RE::NiPoint3& a_dir, float a_dist);   // below, with the whistle
	float WallDistance(RE::PlayerCharacter* pc, const RE::NiPoint3& a_dir, float a_dist);

	constexpr double kStepTime = 0.12;   // s the player takes to step back from a wall before the kill
	constexpr float  kWallMargin = 6.f;

	// 11-19 the get-up kill's victim: down again as the kill is armed, and again whenever it starts to rise before the blade is in (the
	// weapons may have to be sheathed first, the player slides to its side). A light knock from above its chest: it drops where it is.
	// A knock its graph does not take while getting up: the ragdoll event too, a moment later. Main thread
	constexpr float  kFloorForce = 0.5f;
	constexpr double kFloorAgain = 0.15;
	double g_floorKnockAt = -1.;
	void FloorKeep(RE::PlayerCharacter* pc, RE::Actor* t, bool a_first)
	{
		if (!t || t->IsDead())
			return;
		const bool rising = GettingUp(t);
		if (!a_first && (!rising || g_now - g_floorKnockAt < kFloorAgain))
			return;
		if (a_first && !rising) {   // 12-08 b lying (not getting up): left as it lies - knocked down again only if it starts to get up
			g_floorRisingId = 0;   // 12-09 d
			g_floorKnockAt = g_now - kFloorAgain;
			SKSE::log::info("assassinate {:08X} '{}': lying on the floor (knock state {}, ragdoll {}) - kept down if it starts to get up", t->GetFormID(),
				t->GetName(), static_cast<int>(t->AsActorState()->GetKnockState()), t->IsInRagdollState());
			(void)pc;
			return;
		}
		g_floorRisingId = t->GetFormID();   // 12-09 d getting up (knock state kGetUp): its corpse's knock-down is left to land
		g_floorRisingAt = g_now;
		const bool again = !a_first && rising && !t->IsInRagdollState();
		auto from = t->GetPosition();
		if (auto* r3 = t->Get3D(false))
			if (auto* spine = r3->GetObjectByName("NPC Spine2 [Spn2]"))
				from = spine->world.translate;
		from.z += 60.f;
		if (auto* proc = t->GetActorRuntimeData().currentProcess)
			proc->KnockExplosion(t, from, kFloorForce);
		bool rag = false;
		if (again) {   // knocked a moment ago and still getting up: its graph into the ragdoll
			g_guardPassOwn = true;
			rag = t->NotifyAnimationGraph("Ragdoll");
			g_guardPassOwn = false;
		}
		g_floorKnockAt = g_now;
		SKSE::log::info("assassinate {:08X} '{}': {} - knocked down again{} (knock state {}, ragdoll {})", t->GetFormID(), t->GetName(),
			a_first ? "getting up" : "rising before the stab", again ? fmt::format(", ragdoll event taken {}", rag) : std::string(),
			static_cast<int>(t->AsActorState()->GetKnockState()), t->IsInRagdollState());
		(void)pc;
	}
	// into it. UpdateFall writes what it is a second later
	void FloorDied(RE::PlayerCharacter* pc, RE::Actor* t)
	{
		if (!t || !t->IsDead())
			return;
		const bool up = FloorRising(t) || t->AsActorState()->GetKnockState() == RE::KNOCK_STATE_ENUM::kGetUp;   // 12-09 d killed in its get-up
		g_floorRisingId = 0;   // 12-09 e (QA) spent
		bool       rag = t->IsInRagdollState() && !up;
		const bool was = rag;
		if (!rag) {
			g_guardPassOwn = true;
			rag = t->NotifyAnimationGraph("RagdollInstant") || t->NotifyAnimationGraph("Ragdoll");
			g_guardPassOwn = false;
		}
		if (up)
			SKSE::log::info("assassinate {:08X}: killed in its get-up (knock {}, ragdoll flag {}, head {:.0f} above its foot) - ragdoll event taken {}; its knock-down left to land",
				t->GetFormID(), static_cast<int>(t->AsActorState()->GetKnockState()), t->IsInRagdollState(), CorpseRise(t), rag);
		g_fall = {};
		g_fall.active = true;
		g_fall.killed = true;
		g_fall.target = t->GetHandle();
		g_fall.killedAt = g_now;
		CorpseWatchAdd(t, "dead on the floor", up);   // 12-09 / 12-09 e its rising mark from here
		SKSE::log::info("assassinate {:08X} '{}': dead on the floor - {}", t->GetFormID(), t->GetName(),
			was ? "a ragdoll already" : rag ? "sent into the ragdoll" : "NOT in a ragdoll, and its graph took no ragdoll event");
		(void)pc;
	}

	// this kill: as the clip's pairing has it (one of ours), else its back to the player / facing them
	constexpr float  kSideTurnMin = 0.61f;    // 35 degrees off: turned before the killmove (less: the pairing takes it as before)
	constexpr double kSideTurnTime = 0.18;
	float VictimKillYaw(RE::PlayerCharacter* pc, const PendingKill& pend)
	{
		const float h = pc->GetAngleZ();
		if (pend.left && !pend.weapon)
			return h + PinOf(pend.type, pend.side, pend.kit).yaw;
		return pend.type == kFront ? h + 3.14159265f : h;
	}
	// only a target that is side-on - what FindKillTarget turned down before 11-19 (neither its back to the player within fBehind nor
	// facing them within fFrontFacing, along the line between the two). Every other kill is paired as it always was: no hold, no wait.
	// Not a lured one (taken from any side before), not a chained kill (its own window), not the double kill (it places its two)
	bool VictimTurns(RE::PlayerCharacter* pc, RE::Actor* t, const PendingKill& pend)
	{
		if (!g_cfg.sideKill || (pend.type != kBack && pend.type != kFront) || pend.riposte || pend.leaning || pend.weapon || pend.lured || pend.chain ||
			IsGroundDual(pend.kit))
			return false;
		const auto pp = pc->GetPosition(), tp = t->GetPosition();
		RE::NiPoint3 d{ tp.x - pp.x, tp.y - pp.y, 0.f };
		const float dist = d.Length();
		if (dist < 1.f)
			return false;
		d = d * (1.f / dist);
		const float az = t->GetAngleZ(), along = std::sin(az) * d.x + std::cos(az) * d.y;   // 1 = its back to the player, -1 = facing them
		return along < std::cos(g_cfg.killBehind * 0.0174532925f) && -along < std::cos(g_cfg.frontFacing * 0.0174532925f);
	}
	// put on the clip's spot before the killmove (below). Every other one was paired where it stood: the engine dragged the player to it and
	// turned them (58 deg in the log of a riposte, 40-50 units), while PinVictim drew the victim onto the spot off the player - the two after
	// each other through the first frames, and neither where the clip has them. Now every ground kill with one of our clips fits its victim
	// first: onto the spot off the player, facing as the clip has it, over a moment (kFitMin..kSideTurnTime, by how far off it is), then
	// exactly there once more and held two frames (the pairing reads what was drawn last), then the killmove - which finds the two where it
	// wants them. Not: a weapon's own killmove (no spot known), a leaning one, a kill from cover / stepping back from a wall (the player
	// moves), the double kill (places its two), a creature, a lured / smoke-held one, a chained kill
	constexpr double kFitMin = 0.06;
	bool VictimFits(RE::Actor* t, const PendingKill& pend)
	{
		return g_cfg.placeVictim && (pend.type == kBack || pend.type == kFront) && pend.left && !pend.weapon && !pend.leaning && !pend.cover && !pend.step &&
		       !pend.lured && !pend.chain && !IsGroundDual(pend.kit) && !IsCreatureKit(pend.kit) && !CreatureKind(t) && !SmokeHeld(t) &&
		       !IsRunKit(pend.kit);   // 11-21 a running kill: no waiting - its clip begins with the victim where it stands (its spot comes in, run_kit.inc)
	}
	// where the clip has the victim, off the player as they stand now. False = not from here (too far, another level)
	bool VictimFitSpot(RE::PlayerCharacter* pc, RE::Actor* t, const PendingKill& pend, RE::NiPoint3& a_spot, float& a_gap)
	{
		const auto  pin = PinOf(pend.type, pend.side, pend.kit);
		const float h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		const auto  tp = t->GetPosition();
		// never closer than the two bodies fit side by side (as VictimTurnStart)
		const float reach = std::hypot(pin.x, pin.y0), k = reach > 1.f && reach < 42.f ? 42.f / reach : 1.f;
		a_spot = pc->GetPosition() + (right * pin.x + fwd * pin.y0) * k;
		a_spot.z = tp.z;
		a_gap = std::hypot(a_spot.x - tp.x, a_spot.y - tp.y);
		return a_gap < 170.f && std::abs(pc->GetPositionZ() - tp.z) < 40.f;
	}
	// the marker is on (main thread): 0 = it stands and faces right already
	double VictimFitStart(RE::PlayerCharacter* pc, RE::Actor* t, const PendingKill& pend)
	{
		const float  want = VictimKillYaw(pc, pend), d = HoldWrap(want - t->GetAngleZ());
		RE::NiPoint3 spot;
		float        gap = 0.f;
		const bool   place = VictimFitSpot(pc, t, pend, spot, gap);
		if (std::abs(d) < 0.09f && (!place || gap < 6.f))
			return 0.;
		const double dur = std::clamp<double>(std::max<double>(std::abs(d) * (kSideTurnTime / 1.5), place ? gap / 500. : 0.), kFitMin, kSideTurnTime);
		HoldOn(t, kHoldTurn, false);
		HoldTurn(t, want, dur, place ? &spot : nullptr);
		SKSE::log::info("assassinate {:08X} '{}': fitted to the player - turned {:.0f} deg{} over {:.2f} s (the player stays)", t->GetFormID(), t->GetName(),
			d * 57.2957795f, place ? fmt::format(", drawn {:.0f} onto the clip's spot", gap) : std::string(", where it stands"), dur);
		return dur;
	}

	// the marker is on (main thread): held where it stands and turned over kSideTurnTime; 0 = it faces near enough
	double VictimTurnStart(RE::PlayerCharacter* pc, RE::Actor* t, const PendingKill& pend)
	{
		const float want = VictimKillYaw(pc, pend), d = HoldWrap(want - t->GetAngleZ());
		if (std::abs(d) < kSideTurnMin)
			return 0.;
		HoldOn(t, kHoldTurn, false);
		// victim and drags the player to it - so the victim goes where the clip has it, off the player, while it turns. One of our clips
		// (the spot is known), on about the player's level, not from far off
		RE::NiPoint3 spot;
		bool         place = false;
		float        gap = 0.f;
		if (pend.left && !pend.weapon) {
			const auto  pin = PinOf(pend.type, pend.side, pend.kit);
			const float h = pc->GetAngleZ();
			const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
			const auto  tp = t->GetPosition();
			// never closer than the two bodies fit side by side: nothing has their collision off yet, one drawn into the player would push them
			const float reach = std::hypot(pin.x, pin.y0), k = reach > 1.f && reach < 42.f ? 42.f / reach : 1.f;
			spot = pc->GetPosition() + (right * pin.x + fwd * pin.y0) * k;
			gap = std::hypot(spot.x - tp.x, spot.y - tp.y);
			place = gap < 160.f && std::abs(pc->GetPositionZ() - tp.z) < 40.f;
		}
		HoldTurn(t, want, kSideTurnTime, place ? &spot : nullptr);
		SKSE::log::info("assassinate {:08X} '{}': side-on - turned {:.0f} deg over {:.2f} s to {}{} (the player stays)", t->GetFormID(), t->GetName(), d * 57.2957795f,
			kSideTurnTime, pend.type == kFront ? "face the player" : "have its back to the player",
			place ? fmt::format(", drawn {:.0f} onto the pairing's spot", gap) : std::string(", where it stands"));
		return kSideTurnTime;
	}

	// main thread, the moment the kill is decided: is there room for this clip before the wall ahead? The clip plays along the
	// player's facing. The tackle needs its room (the victim must not go down into a wall); the others may step the player
	// back; what still does not fit becomes the double stab, then the plain one, whichever needs less. A body or ragdoll inside
	// a wall gets thrown about. The victim is never pushed into the wall: it stands where the clip's pairing says, off the player
	// leaves its body (kRunEnd, + 40): ground under it every 35 or less, no step up or down more than 35 from the last (a drop, a ledge, a
	// table in the way all fail). The reference is put on the ground under the clip every frame (RunEndApply), nothing would stop a fall
	bool RunGround(RE::PlayerCharacter* pc, int kit, int side)
	{
		const auto&  e = kRunEnd[kit - kKitRunShoveFront];
		const float  ex = side == kL ? -e[0] : e[0], ey = e[1];
		const float  el = std::hypot(ex, ey);
		auto*        r3 = pc->Get3D(false);
		const float  s = r3 && r3->world.scale > 0.f ? r3->world.scale : 1.f;
		const float  h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		const RE::NiPoint3 dir = el > 1.f ? (right * (ex / el) + fwd * (ey / el)) : fwd;
		const float  len = (el + 40.f) * s;
		const int    n = std::max(2, static_cast<int>(std::ceil(len / 35.f)));
		const auto   p0 = pc->GetPosition();
		float        prev = p0.z;
		for (int i = 1; i <= n; ++i) {
			const float d = len * i / n;
			const auto  p = p0 + dir * d;
			const float hit = DualRay(pc, RE::NiPoint3{ p.x, p.y, prev + 60.f }, RE::NiPoint3{ 0.f, 0.f, -1.f }, 140.f);
			const float gz = hit < 0.f ? -1e9f : prev + 60.f - hit;
			if (hit < 0.f || std::abs(gz - prev) > 35.f) {
				SKSE::log::info("assassinate: running kill {} - no way on {:.0f} ahead ({}): not played", KitOf(kit).name, d,
					hit < 0.f ? std::string("no ground within 80 below") : fmt::format("the ground {:+.0f} from the last", gz - prev));
				return false;
			}
			prev = gz;
		}
		return true;
	}

	void FitToWall(RE::PlayerCharacter* pc, PendingKill& pend)
	{
		if (!g_cfg.kitWallFit || FurnitureKill(pend.type) || IsAir(pend.type) || pend.weapon || (pend.riposte && pend.kit < 0))   // a riposte's set fits too
			return;
		const float h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f };
		// 11-21 a running kill moves the player on (run_kit.inc 'room': bodies and the move): clear ahead chest and knee high, else the carry
		// becomes the shove, the shove the tackle (whose own check follows). The move is a SetPosition: nothing would stop it at a wall
		if (IsRunKit(pend.kit)) {
			const auto clear = [&](int kit) {
				const float need = kRunInfo[kit - kKitRunShoveFront].room + kWallMargin;
				auto from = pc->GetPosition();
				from.z += 30.f;
				return WallDistance(pc, fwd, need) < 0.f && DualRay(pc, from, fwd, need) < 0.f && RunGround(pc, kit, pend.side);
			};
			const int was = pend.kit;
			const bool away = pend.kit == kKitRunShoveBack || pend.kit == kKitRunCarryBack;
			if ((pend.kit == kKitRunCarryFront || pend.kit == kKitRunCarryBack) && !clear(pend.kit))
				pend.kit = away ? kKitRunShoveBack : kKitRunShoveFront;
			if (IsRunKit(pend.kit) && !clear(pend.kit))
				pend.kit = PickKit(pc, pend.type, false, false);   // 11-22 one of the usual kills (the tackle among them; its own room check below)
			SKSE::log::info("assassinate: running kill {} -> {}", KitOf(was).name, pend.kit >= 0 ? KitOf(pend.kit).name : "plain");
			if (IsRunKit(pend.kit))
				return;
		}
		const float wall = WallDistance(pc, fwd, 280.f);
		if (wall < 0.f)
			return;
		const auto reachOf = [&](int kit) { return kit >= 0 ? KitOf(kit).reach : kPlainReach[pend.type == kFront ? 1 : 0]; };
		const float back = WallDistance(pc, fwd * -1.f, 110.f);
		const float room = std::clamp(back < 0.f ? 70.f : back - 25.f, 0.f, 70.f);
		// 11-18 a creature's tackle too (its set index is the person's): into a wall it becomes that creature's double stab
		const int  cset = IsCreatureSet(pend.kit) ? CSetSet(pend.kit) : -1;
		const bool tackle = pend.kit == kKitTackleBack || pend.kit == kKitTackleFront || cset == kKitTackleBack || cset == kKitTackleFront;
		const int was = pend.kit;
		if (tackle && reachOf(pend.kit) + kWallMargin > wall)
			pend.kit = cset >= 0 ? pend.kit - cset + (cset == kKitTackleBack ? kKitDoubleBack : kKitDoubleFront)
			                     : pend.kit == kKitTackleBack ? kKitDoubleBack : kKitDoubleFront;
		if (!IsCreatureKit(pend.kit) && !IsCreatureSet(pend.kit) && !IsGroundDual(pend.kit)) {   // the double kill keeps its clip (B is placed for it): only steps back
			const int doubled = pend.type == kFront ? kKitDoubleFront : kKitDoubleBack;
			if (pend.kit >= 0 && reachOf(pend.kit) + kWallMargin > wall + room && reachOf(doubled) < reachOf(pend.kit))
				pend.kit = doubled;
			if (pend.kit >= 0 && reachOf(pend.kit) + kWallMargin > wall + room && kPlainReach[pend.type == kFront ? 1 : 0] <= reachOf(pend.kit))
				pend.kit = kKitNone;
		}
		const float need = reachOf(pend.kit) + kWallMargin - wall;
		const float b = std::clamp(need, 0.f, room);
		if (b > 1.f) {
			pend.step = true;
			pend.stepFrom = pc->GetPosition();
			pend.stepTo = pend.stepFrom - fwd * b;
		}
		SKSE::log::info("assassinate: wall {:.0f} ahead, {} behind: set {} -> {} (needs {:.0f}), steps back {:.0f}", wall, back < 0.f ? std::string("clear") : fmt::format("{:.0f}", back),
			was >= 0 ? KitOf(was).name : "plain", pend.kit >= 0 ? KitOf(pend.kit).name : "plain", reachOf(pend.kit), b > 1.f ? b : 0.f);
	}

	void UpdateKill(RE::PlayerCharacter* pc, float delta)
	{
		if (g_airSmpAgain > 0. && g_now >= g_airSmpAgain) {   // 11-18 the air kill's second SMP reset
			g_airSmpAgain = -1.;
			PlayerSmpReset("again 0.15 s later");
		}
		if (!g_killActive)
			return;
		const bool icWait = ICViewWaiting();   // first person: the camera onto the head first (the kill then plays in third)
		PendingKill pend;
		bool chainWait = false;
		if (FlickAnimArmed()) {   // 11-12 a kill asked for during the flick's clip: the clip let go first, the killmove 0.08 s later (3. go)
			bool armed = false;
			{
				std::scoped_lock lk(g_mx);
				armed = g_pending.armed;
			}
			if (armed)
				FlickAnimStop(pc, "a kill is asked for");
		}
		{
			std::scoped_lock lk(g_mx);
			pend = g_pending;
			// 11-11 a chained kill pressed the moment the window opened: the last kill's end may be drawing the weapons again (kitStuck / a spell)
			// - the press counts, the killmove waits for the stance, up to 0.4 s (a killmove from the draw was turned down / played oddly)
			if (pend.armed && pend.chain && !pend.draw && !pend.sheathe && !g_flickRedraw) {   // (11-12 not when the flick's clip keeps them sheathed)
				const auto ws = pc->AsActorState()->GetWeaponState();
				chainWait = ws != RE::WEAPON_STATE::kDrawn && g_now - pend.since < 0.4;
				if (chainWait && !pend.chainWaitLogged) {
					g_pending.chainWaitLogged = true;
					SKSE::log::info("chain: the kill waits for the weapons drawn again (state {})", static_cast<int>(ws));
				}
			}
			if (pend.armed && pend.draw && !pend.drawing) {          // 1. draw the weapons
				g_pending.drawing = true;
				g_pending.at = g_now;
			} else if (pend.armed && pend.draw) {                    //    ... until drawn (or give up after 2 s)
				const auto ws = pc->AsActorState()->GetWeaponState();
				if (ws == RE::WEAPON_STATE::kDrawn || g_now - pend.at > 2.0) {
					g_pending.draw = false;
					g_pending.at = g_now;
				}
			} else if (pend.armed && pend.sheathe && !pend.sheathing) {   // 1b. bed kill: sheathe the weapons
				g_pending.sheathing = true;
				g_pending.at = g_now;
			} else if (pend.armed && pend.sheathe) {
				if (pc->AsActorState()->GetWeaponState() == RE::WEAPON_STATE::kSheathed || g_now - pend.at > 2.0) {
					g_pending.sheathe = false;
					g_pending.at = g_now;
				}
			} else if (pend.armed && pend.left && !pend.marked) {    // 2. put the OAR marker on both actors
				g_pending.marked = true;
				g_pending.at = g_now;
			} else if (pend.armed && (!pend.left || g_now - pend.at >= std::max<double>({ g_cfg.leftDelay, pend.step ? kStepTime : 0., pend.wait })) && !icWait && !chainWait && !PairExitPending() &&   // 11-30 not before the last end's pairedStop is settled
			           g_now - g_flickAnimStopAt.load() >= 0.08) {   // 3. go (11-12: not in the frame the flick's clip was stopped)
				g_pending = {};
			}
		}
		if (pend.armed) {
			auto tp = pend.target.get();
			auto* target = tp.get();
			if (pend.floor && target && !target->IsDead()) {   // 11-19 it was getting up: down again now, and whenever it starts to rise
				FloorKeep(pc, target, !pend.floored);
				if (!pend.floored) {
					std::scoped_lock lk(g_mx);
					if (g_pending.armed)
						g_pending.floored = true;
					pend.floored = true;
				}
			}
			if (pend.draw) {
				if (!pend.drawing) {
					pc->DrawWeaponMagicHands(true);
					SKSE::log::info("assassinate: drawing weapons before the kill");
				}
				if (!target || target->IsDead()) {
					std::scoped_lock lk(g_mx);
					g_pending = {};
					g_killActive = false;
				}
				return;
			}
			if (pend.sheathe) {
				if (!pend.sheathing) {
					pc->DrawWeaponMagicHands(false);
					SKSE::log::info("assassinate: sheathing weapons before the bed kill");
				}
				if (!target || target->IsDead()) {
					std::scoped_lock lk(g_mx);
					g_pending = {};
					g_killActive = false;
				}
				return;
			}
			if (pend.left && !pend.marked) {
				// both actors load the paired clip themselves, so both need the marker OAR looks for
				if (target)   // its kill marker goes on now (and a leaning one leaves its wall): looked at again if no kill comes
					MarkVictimTouched(target, pend.leaning);
				if (target && pend.leaning) {
					LeaveFurniture(target);
					SKSE::log::info("assassinate {:08X} '{}': out of its furniture (leaning)", target->GetFormID(), target->GetName());
				}
				if (target) {   // the rays need the main thread: decided here, not when the key was pressed
					DualFitRoom(pc, pend.kit);   // the push double kill: room ahead for the two to go down, else the throat one
					FitToWall(pc, pend);
					std::scoped_lock lk(g_mx);
					g_pending.kit = pend.kit;
					g_pending.step = pend.step;
					g_pending.stepFrom = pend.stepFrom;
					g_pending.stepTo = pend.stepTo;
				}
				if (target && !target->IsDead()) {
					// 11-19 side-on: turned while the marker goes on, the killmove waits for it. 11-20 every other kill of ours: fitted the same way
					const bool fits = VictimFits(target, pend);
					double     turn = !IsRunKit(pend.kit) && VictimTurns(pc, target, pend) ? VictimTurnStart(pc, target, pend) : 0.;
					if (turn <= 0. && fits)
						turn = VictimFitStart(pc, target, pend);
					if (turn > 0.) {
						std::scoped_lock lk(g_mx);
						g_pending.wait = turn;
						g_pending.fit = fits;
					}
				}
				if (target)
					for (RE::Actor* a : { static_cast<RE::Actor*>(pc), target }) {
						DropMarkers(a);
						if (auto* caster = a->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
							caster->CastSpellImmediate(MarkerSpell(pend.type, pend.side, pend.kit, pend.pin), true, a, 1.f, false, 0.f, a);
					}
				return;
			}
			if (pend.step) {   // back from the wall, before anything pairs up
				float u = std::clamp(static_cast<float>((g_now - pend.at) / kStepTime), 0.f, 1.f);
				pc->SetPosition(pend.stepFrom + (pend.stepTo - pend.stepFrom) * (u * u * (3.f - 2.f * u)), true);
				if (u < 1.f)
					return;
				pend.step = false;   // a retry below does not walk it again
			}
			if (pend.left && g_now - pend.at < std::max<double>(g_cfg.leftDelay, pend.wait))
				return;
			if (icWait || chainWait)
				return;
			// the victim out of its swing / its cough, then a moment for its graph to take that before the pair starts. Before DualFaceA / the air spot /
			// the weapon pick, so those run once, in the frame of StartKill, as before
			if (target && !target->IsDead() && !FurnitureKill(pend.type)) {
				bool wait = false;
				if (!pend.prepped) {
					if (const char* what = PrepVictim(target, pend.riposte, pend.kit)) {
						SKSE::log::info("assassinate {:08X} '{}': {} - the killmove waits for its graph", target->GetFormID(), target->GetName(), what);
						pend.prepped = true;
						pend.prepAt = g_now;
						wait = true;
					}
				} else {
					const double w = g_now - pend.prepAt;
					const bool   busy = target->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
					wait = w < kPrepWait || (busy && w < kPrepMax);
					// 11-11: its AI had it turning to walk off again after the reset (NPC_Turns_Behavior NPC_TurnToWalkLeft90): the graph took the pair
					// but played the turn out first, its half 2.36 s late - it stood through the stab. Out of the turn again, a moment, up to kTurnMax
					if (!wait && TurningToWalk(target) && (pend.turnSince < 0. || g_now - pend.turnSince < kTurnMax)) {
						if (pend.turnSince < 0.)
							pend.turnSince = g_now;
						MarkVictimTouched(target);
						target->NotifyAnimationGraph("IdleForceDefaultState");
						pend.prepAt = g_now;
						wait = true;
						SKSE::log::info("assassinate {:08X} '{}': turning to walk off ({:.2f} s so far) - out of the turn, the killmove waits", target->GetFormID(),
							target->GetName(), g_now - pend.turnSince);
					} else if (!wait && pend.turnSince >= 0.) {
						SKSE::log::info("assassinate {:08X} '{}': {} after {:.2f} s", target->GetFormID(), target->GetName(),
							TurningToWalk(target) ? "still turning - goes anyway" : "out of the turn", g_now - pend.turnSince);
					}
				}
				if (wait) {
					std::scoped_lock lk(g_mx);
					g_pending = pend;
					g_pending.armed = true;
					return;
				}
			}
			if (pend.riposte && pc->IsBlocking())   // LT still held on the game's own block: a killmove does not start from it
				pc->NotifyAnimationGraph("blockStop");
			AirLand airPrep;   // 11-18 measured before the move, held once the killmove is taken (AirLandApply)
			if (IsAir(pend.type)) {   // off the hang point onto the reference spot - the clip's first frame puts the body back up there
				AirHoldKeep();   // 11-18 on its spot for the pair, then let go: the pair may have to move it
				AirHoldOff("the killmove is asked for");
				pc->SetHeading(pend.airHeading);
				if (pend.retries == 0) {
					airPrep = AirLandMeasure(pc, pend.airR);
					pc->SetPosition(pend.airR, true);
					ResetFall(pc, pend.airR.z);
					AirSmpReset("moved onto the reference spot");   // 11-18
					pc->NotifyAnimationGraph("IdleForceDefaultState");   // out of the jump / fall state: a killmove does not start from it
				} else {
					// 11-19 a retry: the move, the SMP reset and the graph reset are done (the first try, the refusal) - not every try again.
					// Back onto the spot only if something pushed the player off it, the graph reset only if it is in the jump state again
					const auto pp = pc->GetPosition();
					const float off = std::hypot(pp.x - pend.airR.x, pp.y - pend.airR.y), offZ = pp.z - pend.airR.z;
					const bool  back = off > 8.f || std::abs(offZ) > 8.f;
					if (back)
						pc->SetPosition(pend.airR, true);
					ResetFall(pc, back ? pend.airR.z : pp.z);
					bool jump = false;
					pc->GetGraphVariableBool("bInJumpState", jump);
					if (jump)
						pc->NotifyAnimationGraph("IdleForceDefaultState");
					SKSE::log::info("air kill: try {} from the ground spot ({:.0f} off it, z {:+.0f}{}; midair {}, bInJumpState {}{})", pend.retries + 1, off, offZ,
						back ? " - put back" : "", pc->IsInMidair(), jump, jump ? " - graph reset again" : "");
				}
			}
			// 11-19 held ones (turned for it, put on their spot between tries) on their spot and facing, then let go: the pair moves them.
			// Before the double kill places its two (the player may have moved since the last try)
			// One moved or turned in the frame of the killmove was paired where it had stood, and the player was dragged and turned to
			// that: the double kill's two (put on their spots here), a side-on one with no marker to wait for. So they are placed first,
			// held there two frames, and only then is the killmove asked for. A kill that moves nobody goes at once, as before
			if (!IsAir(pend.type) && !FurnitureKill(pend.type) && target && !target->IsDead()) {
				if (!pend.placed) {
					pend.placed = true;
					HoldTick();
					g_dualFaceMoved = false;
					DualFaceA(pc, target);   // the double kill: both onto the clip's spots / an A facing any way turned away
					bool moved = g_dualFaceMoved;
					if (VictimTurns(pc, target, pend)) {   // still side-on (no marker to wait for, or it never turned)
						const float want = VictimKillYaw(pc, pend), off = HoldWrap(want - target->GetAngleZ());
						if (std::abs(off) >= kSideTurnMin) {
							FaceYaw(target, want);
							moved = true;
							SKSE::log::info("assassinate {:08X} '{}': side-on - turned {:.0f} deg at once (the player stays)", target->GetFormID(), target->GetName(),
								off * 57.2957795f);
						}
					}
					// 11-20 one fitted to the player: exactly onto the spot as the player stands now (they may have stepped on since), facing as
					// the clip has it - and the two frames
					if (pend.fit && VictimFits(target, pend)) {
						RE::NiPoint3 spot;
						float        gap = 0.f;
						const bool   place = VictimFitSpot(pc, target, pend, spot, gap) && gap < 60.f;
						if (place && gap > 0.5f)
							target->SetPosition(spot, true);
						FaceYaw(target, VictimKillYaw(pc, pend));
						moved = true;
						SKSE::log::info("assassinate {:08X} '{}': on the clip's spot{} before the killmove", target->GetFormID(), target->GetName(),
							place ? fmt::format(" ({:.0f} off it after the fit)", gap) : std::string(" - not moved, only turned"));
					}
					if (moved) {
						HoldOffKind(kHoldTurn, "placed for the killmove");
						HoldOn(target, kHoldRetry, false);   // kept right where it was put
						if (IsGroundDual(pend.kit))
							DualHoldB();
						pend.placeFrames = 2;
						SKSE::log::info("assassinate {:08X} '{}': placed for the pairing - the killmove in two frames", target->GetFormID(), target->GetName());
					}
				}
				if (pend.placeFrames > 0) {
					--pend.placeFrames;
					HoldTick();
					std::scoped_lock lk(g_mx);
					g_pending = pend;
					g_pending.armed = true;
					return;
				}
			}
			HoldTick();
			HoldOffKind(kHoldTurn, "the killmove is asked for");
			HoldOffKind(kHoldRetry, "the killmove is asked for");
			if (pend.weapon && target && !target->IsDead()) {
				if (!pend.weaponPicked) {   // the weapon's own killmove, picked once
					pend.weaponPicked = true;
					pend.weaponIdle = WeaponKillIdle(pc, target, pend.type);
				} else if (pend.weaponIdle && g_now - pend.since >= 0.3) {   // turned down for a while: the plain one for the rest of the window
					SKSE::log::info("riposte: {:08X} refused for 0.3 s - the plain killmove instead", pend.weaponIdle->GetFormID());
					pend.weaponIdle = nullptr;
				}
			}
			pend.wait = 0.;      // the wait for the turn is spent: a retry does not wait for it again
			pend.placed = false; // 11-19 b a retry places its victims again (the player may have moved), two frames before it asks
			g_coverKill = pend.cover;   // 11-12: armed in cover - StartKill keeps the spot for the move back
			g_coverAt = pend.coverAt;
			KillProbe::leadRefused = false;   // 12-05: set by this StartKill's PlayIdle if refused on the player's half (the retry below)
			const bool started = target && !target->IsDead() &&
			                     StartKill(pc, target, pend.side, pend.type, pend.riposte, pend.kit, pend.weapon ? pend.weaponIdle : nullptr, pend.pin);
			g_coverKill = false;
			if (pend.leadWait == 1) {   // 12-06: the try after the wait on a lead NO - what came of it (the lead NO's causes are not known yet)
				SKSE::log::info("assassinate {:08X} '{}': the try after waiting on a lead NO - {}", target ? target->GetFormID() : 0u, target ? target->GetName() : "",
					started ? "taken" : (!target || target->IsDead()) ? "the victim is gone" : KillProbe::leadRefused ? "lead NO again" : "turned down elsewhere");
				pend.leadWait = 2;
			}
			if (started && airPrep.valid)
				AirLandStart(airPrep);
			if (!started && IsAir(pend.type) && target && !target->IsDead() && g_now - pend.since < 0.6) {
				// refused: stay on the ground spot (physics lands, the graph leaves the fall) and try again.
				// 11-19 (a report: the game went down right after this line, before the next try): both graphs may have taken their half of the
				// pair's event while the pair itself did not start (the probe's trail: "TAKEN ... clip alignment (lead) NO") and were left in it
				// until the next try. Both out of it at once, as a ground kill's retry does for its victim; the victim held on its spot again
				// (let go as the next try asks); the next try once the graphs have taken the reset (kPrepWait), not 0.06 s later
				bool jump = false;
				pc->GetGraphVariableBool("bInJumpState", jump);
				pc->NotifyAnimationGraph("IdleForceDefaultState");
				if (pend.kit == kKitAirDual) {   // the high double kill places its two itself: its A out of the half-started pair only
					MarkVictimTouched(target);
					target->NotifyAnimationGraph("IdleForceDefaultState");
				} else
					AirHoldOn(target);   // its graph reset, movement and attacks blocked, kept on its spot (UpdateAir)
				SKSE::log::info("air kill: killmove refused (midair {}, bInJumpState {}) - both graphs reset, try {} from the ground in {:.2f} s", pc->IsInMidair(), jump,
					pend.retries + 2, kPrepWait);
				std::scoped_lock lk(g_mx);
				g_pending = pend;
				g_pending.armed = true;
				g_pending.retries = pend.retries + 1;
				g_pending.at = g_now;
				g_pending.prepped = true;
				g_pending.prepAt = g_now;   // the prep wait (kPrepWait) before the next try
				return;
			}
			// 12-05: refused on the player's half (clip alignment (lead) NO): a retry moves the victim, which cannot change that - a 2.0.2 log, three
			// tries in 0.74 s, the victim only pulled about. Not a riposte's: a later try of one may ask for another killmove.
			// 12-06 (one retry kept after all): the first one waits kLeadRetryWait and asks once more - the victim held where it stands, not moved,
			// not levelled, its graph not reset, collision as it was (a paired clip request still queued, a load not done yet, may be over by
			// then; the mid-attack one is not armed at all since 12-05). Lead NO again: dropped, as 12-05. Not a bed / seated kill (never retried)
			const bool leadNo = !started && KillProbe::leadRefused && !pend.riposte && !IsAir(pend.type) && target && !target->IsDead();
			if (leadNo && pend.leadWait == 0 && !FurnitureKill(pend.type)) {
				SKSE::log::info("assassinate {:08X} '{}': refused on the player's half of the pair (clip alignment (lead) NO) - waiting {:.2f} s, then one more try (the victim not moved, its graph not reset)",
					target->GetFormID(), target->GetName(), kLeadRetryWait);
				HoldOn(target, kHoldRetry, false);   // kept where it stands until the next try asks (let go then, as every try)
				HoldSpot(target, target->GetPosition(), target->GetAngleZ());
				if (IsGroundDual(pend.kit))
					DualHoldB();
				MarkVictimTouched(target, false);   // held: looked at again if no kill comes
				std::scoped_lock lk(g_mx);
				g_pending = pend;
				g_pending.armed = true;
				g_pending.leadWait = 1;
				g_pending.placed = true;   // not placed again: the next try asks from where the two stand
				g_pending.prepped = true;
				g_pending.prepAt = g_now + (kLeadRetryWait - kPrepWait);   // the prep wait (kPrepWait after prepAt) ends kLeadRetryWait from now
				g_pending.retries = pend.retries + 1;
				g_pending.at = g_now;
				return;
			}
			if (leadNo)
				SKSE::log::info("assassinate {:08X} '{}': refused on the player's half of the pair (clip alignment (lead) NO){} - no more retries, moving the victim cannot change it",
					target->GetFormID(), target->GetName(), pend.leadWait ? " again after the wait" : "");
			const bool retry = !leadNo && (pend.retries < g_cfg.levelRetries || (pend.riposte && g_now - pend.since < 0.6) ||
			                   (pend.lured && g_now - pend.since < 1.2) || (pend.leaning && g_now - pend.since < 1.0));
			if (!started && target && !target->IsDead() && !FurnitureKill(pend.type) && !IsAir(pend.type) && retry) {
				// the engine turns a paired killmove down when the two stand on different levels (a step, a slope): put the
				// victim level with the player - the killmove carries it into the player's frame anyway - and try again
				// once that position is in (the next frames)
				auto tp = target->GetPosition();
				const auto pp = pc->GetPosition();
				const float dz = tp.z - pp.z;
				bool move = std::abs(dz) >= g_cfg.levelMin;
				if (move)
					tp.z -= dz;
				if (pend.left && !pend.weapon) {
					// one of our clips: put it right where the clip has it, facing as it does - a female bandit 107 off
					// was refused three times over, the pull below only starts past fRange
					const auto pin = PinOf(pend.type, pend.side, pend.kit);
					const float h = pc->GetAngleZ();
					const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
					tp = pp + right * pin.x + fwd * pin.y0;
					tp.z = pp.z + pin.z;
					FaceYaw(target, h + pin.yaw);
					move = true;
				} else if (const float gap = std::hypot(tp.x - pp.x, tp.y - pp.y); gap > g_cfg.killRange) {
					// from further off than a standing kill reaches (a lured one): bring it to arm's length too
					const float k = 70.f / gap;
					tp.x = pp.x + (tp.x - pp.x) * k;
					tp.y = pp.y + (tp.y - pp.y) * k;
					move = true;
				}
				// already there (the last retry put it there): not set again - ten moves in a row read as the picture stuttering (11-06)
				if (move && target->GetPosition().GetDistance(tp) < 4.f)
					move = false;
				if (move)
					target->SetPosition(tp, true);
				// 11-19 until the next try it stays there (it walked on between tries and was put back each time). Not a riposte's: it is recoiling
				if (!pend.riposte) {
					HoldOn(target, kHoldRetry, false);
					HoldSpot(target, move ? tp : target->GetPosition(), target->GetAngleZ());
					if (IsGroundDual(pend.kit))
						DualHoldB();
				}
				if (g_cfg.noCollideRetry) {   // refused: next without colliding with characters; refused again, with no collision at all
					const int tier = ColTier();
					if (tier == 0) {
						ColCharOff(pc);
						ColCharOff(target);
						SKSE::log::info("assassinate {:08X} '{}': character collision off for the next try (player, victim)", target->GetFormID(), target->GetName());
					} else if (tier == 1 && g_cfg.retryAllOff) {   // 11-11: off by default - the engine's last check is the victim's ground support at its
						// clip spot, cast with its controller's collision: with SetCollision(false) it found none (all off: 2 of 18 taken, characters off 13 of 21)
						ColRefOff(pc);
						ColRefOff(target);
						SKSE::log::info("assassinate {:08X} '{}': all collision off for the next try (player, victim; the ground still holds them)", target->GetFormID(), target->GetName());
					}
				}
				// whatever it is in still turns the pair down: its graph back to the default state, and the next try a moment later, not in this frame
				const bool reset = ResetsVictim(target, pend.riposte, pend.kit);
				MarkVictimTouched(target, reset);   // moved / turned / collision off at least: looked at again if no kill comes
				if (reset)
					target->NotifyAnimationGraph("IdleForceDefaultState");
				SKSE::log::info("assassinate {:08X} '{}': retry {}{}{}", target->GetFormID(), target->GetName(), pend.retries + 1,
					move ? fmt::format(" after moving it (height {:+.1f}) onto its spot next to the player", -dz) : std::string(), reset ? ", graph reset again" : "");
				std::scoped_lock lk(g_mx);
				g_pending = pend;
				g_pending.armed = true;
				if (reset) {
					g_pending.prepped = true;
					g_pending.prepAt = g_now;   // the prep wait (kPrepWait) before the next try
				}
				g_pending.retries = pend.retries + 1;
				g_pending.at = g_now;
				return;
			}
			bool stabbed = false;   // 11-22 QA: dropped, and the blade finished it where it stood (a kill all the same)
			if (!started) {
				g_killActive = false;
				DualDrop();
				SKSE::log::info("assassinate: pending kill dropped");
				ColRestore(nullptr, true, true, "the kill was dropped");
				if ((IsCreatureKit(pend.kit) || IsCreatureSet(pend.kit) || pend.leaning) && target && !target->IsDead()) {
					// the creature's graph would not have the paired kill (or it would not leave its wall): the blade finishes it where it stands
					auto pos = target->GetPosition();
					pos.z += 90.f;
					Play(g_sndStab, nullptr, &pos);
					SureKill(target, pc);   // the difficulty halves the player's damage: health + 1 left it alive (11-06, the sleep needle's bed kill)
					SKSE::log::info("assassinate {:08X} '{}': its graph refused the paired kill - stabbed outright, dead {}", target->GetFormID(), target->GetName(), target->IsDead());
					stabbed = true;
				}
				if (g_magicPutAway.exchange(false))   // put down for it: up again
					pc->DrawWeaponMagicHands(true);
			} else {
				std::scoped_lock lk(g_mx);
				g_kill.sheatheAfter = pend.drawing;
				g_kill.redraw = pend.sheathing;
				g_kill.bedDmg = pend.bedDmg;
				g_kill.floor = pend.floor;
				g_kill.rising = pend.rising;   // 12-08 b
				g_kill.weapon = pend.weapon;
				g_kill.ownIdle = pend.weapon && pend.weaponIdle;
				g_kill.chain = pend.chain;
				g_kill.pin = pend.left && !pend.weapon;   // the paired spot is one of our clips' (PinOf)
				g_holdGraphStab = pend.left && !pend.weapon && !IsCreatureKit(pend.kit);   // a creature's own slot fits its clip
				g_holdGameStabIn = !pend.weapon && !g_cfg.gameStab;                          // 11-25 the blade's stab sound alone
				g_holdSlotSounds = IsCreatureSet(pend.kit);
				if (IsAir(pend.type))
					g_kill.airEnd = pend.airR + RE::NiPoint3{ std::sin(pend.airHeading), std::cos(pend.airHeading), 0.f } * kAirEndFwd;
			}
			if (started || stabbed)   // 11-22 QA: a dropped kill (the target gone, the killmove refused to the end) is no kill - it was told all the same
				PlayerKillEvent(target, pend.type, pend.riposte, pend.chain, pend.whistled, pend.smoked, pend.cover);
			return;
		}
		KillState k;
		int ripStabs[3] = {}, ripCount = 0;   // 11-17 a both-blade riposte's later blade-ins this frame (kDualRipSounds index)
		bool stab = false;
		bool stab2 = false;
		bool drawOut = false;
		{
			std::scoped_lock lk(g_mx);
			if (!g_kill.active) {   // nothing playing: the air kill's drop - or a stale flag (cleared, as the timeout did)
				g_holdGraphStab = false;
				g_holdGameStabIn = false;
				g_guardOn = false;
				if (!g_airBusy)
					g_killActive = false;
				return;
			}
			g_kill.animT += delta * g_killSpeed.load();
			g_killSpeed = WarpSpeed(g_kill.animT, g_kill);
			const bool byTime = g_kill.animT >= StabTime(g_kill);
			if (g_kill.animT >= RetractTime(g_kill)) {
				drawOut = !g_kill.retracted;
				g_kill.retracted = true;   // Wanted() lets go of the blade: it slides in with the blade-in sound
			}
			// a set's graph events come from the slot's own timing, not the clip's: only its clock counts
			if (((!FurnitureKill(g_kill.type) && g_kill.kit < 0 && g_killStab.exchange(false)) || byTime) && !g_kill.stabbed)
				g_kill.stabbed = stab = true;
			if (g_kill.kit >= 0 && !IsDualRip(g_kill.kit) && KitOf(g_kill.kit).stab2 > 0.f && g_kill.animT >= KitOf(g_kill.kit).stab2 && !g_kill.stabbed2)
				g_kill.stabbed2 = stab2 = true;
			// 11-17 a both-blade riposte: its later blade-ins on its own time table (the first is the stab above)
			if (IsDualRip(g_kill.kit) && g_kill.stabbed) {
				const auto& snd = kDualRipSounds[g_kill.kit - kKitDualRipJaw];
				while (g_kill.ripNext < 4 && snd[g_kill.ripNext] > 0.f && g_kill.animT >= snd[g_kill.ripNext])
					ripStabs[ripCount++] = g_kill.ripNext++;
			}
			if (FurnitureKill(g_kill.type) && stab)
				g_kill.killed = true;
			k = g_kill;
			if (FurnitureKill(k.type) && !k.placed && g_now - k.start >= k.moveTime)
				g_kill.placed = true;
		}
		auto tp = k.target.get();
		auto* target = tp.get();
		if (g_cfg.logKillPos && target) {
			// 11-11 corner-drag test (AMR animmotion in a paired clip): does the player's own position move during the kill,
			// and does the victim go with it. Player: moved from where it was when the kill started, along its start facing
			// (fwd + = ahead, back = negative). Victim: where it is in the player's start frame. Every 0.1 s of the clip
			static double s_start = -1., s_next = 0.;
			static RE::NiPoint3 s_p0{};
			static float s_h0 = 0.f;
			if (s_start != k.start) {
				s_start = k.start;
				s_next = 0.;
				s_p0 = pc->GetPosition();
				s_h0 = pc->GetAngleZ();
			}
			if (k.animT >= s_next) {
				s_next = k.animT + 0.1;
				const RE::NiPoint3 f{ std::sin(s_h0), std::cos(s_h0), 0.f }, r{ std::cos(s_h0), -std::sin(s_h0), 0.f };
				const auto dp = pc->GetPosition() - s_p0;
				const auto dv = target->GetPosition() - s_p0;
				SKSE::log::info("killpos t {:.2f}: player fwd {:+.1f} right {:+.1f} up {:+.1f} turned {:+.0f} | victim fwd {:+.1f} right {:+.1f} up {:+.1f} | dead {} ragdoll {} in killmove {}",
					k.animT, dp.Dot(f), dp.Dot(r), dp.z, (pc->GetAngleZ() - s_h0) * 57.2958f, dv.Dot(f), dv.Dot(r), dv.z,
					target->IsDead(), target->IsInRagdollState(), target->IsInKillMove());
			}
		}
		if (k.floor && !k.killed && target && !target->IsDead())
			FloorKeep(pc, target, false);   // 11-19 the get-up kill: it stays down until the blade is in
		if (FurnitureKill(k.type) && !k.placed) {
			// slide onto the bedside spot / the spot behind the chair over the first moments of the lean (the feed clip starts standing)
			float u = k.moveTime > 0.f ? static_cast<float>((g_now - k.start) / k.moveTime) : 1.f;
			u = std::clamp(u, 0.f, 1.f);
			u = u * u * (3.f - 2.f * u);
			pc->SetPosition(k.moveFrom + (k.moveTo - k.moveFrom) * u, true);
			float dh = k.headTo - k.headFrom;
			while (dh > 3.14159265f)
				dh -= 6.2831853f;
			while (dh < -3.14159265f)
				dh += 6.2831853f;
			pc->SetHeading(k.headFrom + dh * u);
		}
		if (stab && FurnitureKill(k.type) && target && !target->IsDead()) {
			// the blade goes into a sleeper / across a sitter's throat: it dies (or, bOneHitKill = 0 and too tough, is
			// hurt and wakes / gets up) right there
			// the difficulty's multiplier on the player's damage). A kill now kills (SureKill); a knockout gets the same damage (bleedout); the non-lethal stab its own
			const float dmg = k.bedDmg > 0.f ? k.bedDmg : target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f;
			if (k.bedDmg > 0.f || k.knockout)
				target->DoDamage(dmg, pc, true);
			else
				SureKill(target, pc);
			SKSE::log::info("assassinate: {} {:08X} {} ({:.0f} damage), dead {}", k.bedDmg > 0.f ? "stabbed" :
				k.knockout ? "knocked out" : "killed", target->GetFormID(), k.floor ? (k.rising ? "on the floor (it was getting up)" : "on the floor (lying)") : k.type == kSit ? "in its seat" : "in its sleep", dmg, target->IsDead());
			if (k.floor)
				FloorDied(pc, target);   // 11-19 a ragdoll for sure
		}
		if (stab) {
			int sStab = -1, sFlesh = -1, sBG = -1, sLayer = -1;   // Play's result (0 = played), -1 = not asked
			if (target && !k.weapon) {   // a weapon's killmove brings its own hit sound
				// 11-17 a both-blade riposte: from the hand that goes in first (both at once: one more blade-in from the left)
				const int h0 = IsDualRip(k.kit) ? kDualRipHand[k.kit - kKitDualRipJaw][0] : k.side;
				const auto pos = BladeSoundPos(pc, target, h0 == 2 ? kR : h0);
				sStab = Play(g_sndStab, nullptr, &pos);
				if (g_holdGraphStab && g_cfg.gameStab)     // ours and the game's own stab, as the plain kill always had them (11-25: bGameStab, off by default)
					sFlesh = PlayNamed("NPCKillStabIn", pos);
				if (h0 == 2) {
					const auto pos2 = BladeSoundPos(pc, target, kL);
					Play(g_sndStab, nullptr, &pos2);
				}
			}
			// the ground-kill layer on the blade going in, at the player (the one hearing it); the sting went off at the kill's
			// start (11-17), the air kill's own layer at the leap
			if (g_cfg.killSting && !IsAir(k.type)) {
				auto pp = pc->GetPosition();
				pp.z += 100.f;
				sLayer = Play(g_sndKillGround, nullptr, &pp, g_cfg.killLayerVol);
			}
			SKSE::log::info("assassinate: stab at {:.2f} s - sounds (0 = played): stab {} flesh {} sting {} ground layer {}", k.animT, sStab, sFlesh, sBG, sLayer);
		}
		// 11-11: the blade is in and the victim's half never began (no KillMoveStart: it took the pair but is still in what it did - a turn held it
		// 2.36 s, it stood through the stab and only fell at the end). Down and dead now: off its pin, out of the killmove flag, knocked down (UpdateFall)
		// 11-21 b a running kill's stab (0.17-0.2 s of its clip) comes before the pair's KillMoveStart: looked at from 0.6 s of its clip instead
		bool runLate = false;
		if (IsRunKit(k.kit) && !k.runBeganChecked && k.animT >= 0.6) {
			runLate = true;
			std::scoped_lock lk(g_mx);
			g_kill.runBeganChecked = k.runBeganChecked = true;
		}
		if (IsRunKit(k.kit) && !k.runBeganLogged && g_victimWatch.began.load()) {
			SKSE::log::info("assassinate: running kill - the victim's KillMoveStart by clip time {:.2f} s", k.animT);
			std::scoped_lock lk(g_mx);
			g_kill.runBeganLogged = k.runBeganLogged = true;
		}
		if ((IsRunKit(k.kit) ? runLate : stab) && !FurnitureKill(k.type) && !IsAir(k.type) && !k.weapon && !k.knockout && target && !target->IsDead() && !target->IsEssential() &&
			!g_victimWatch.began.load() && !g_fall.active) {
			{
				std::scoped_lock lk(g_mx);
				g_kill.pin = k.pin = false;
			}
			target->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			target->NotifyAnimationGraph("IdleForceDefaultState");
			g_fall = {};
			g_fall.active = true;
			g_fall.target = target->GetHandle();
			g_fall.t0 = g_now;
			SKSE::log::info("assassinate {:08X} '{}': stabbed at {:.2f} s but its half never began - knocked down and killed now", target->GetFormID(),
				target->GetName(), k.animT);
		}
		if (stab2 && target) {   // the second stab of the double: a stab sound of its own, the sting only goes with the first
			const auto pos = BladeSoundPos(pc, target, k.side);
			const int s2 = Play(g_sndStab, nullptr, &pos);
			const int f2 = g_holdGraphStab && g_cfg.gameStab ? PlayNamed("NPCKillStabIn", pos) : -1;
			SKSE::log::info("assassinate: second stab at {:.2f} s - sounds (0 = played): stab {} flesh {}", k.animT, s2, f2);
		}
		for (int i = 0; i < ripCount && target; ++i) {   // 11-17 a both-blade riposte's later blade-ins, each from its own hand
			const int h = kDualRipHand[k.kit - kKitDualRipJaw][ripStabs[i]];
			const auto pos = BladeSoundPos(pc, target, h == 0 ? kL : kR);
			const int sN = Play(g_sndStab, nullptr, &pos);
			const int fN = g_holdGraphStab && g_cfg.gameStab ? PlayNamed("NPCKillStabIn", pos) : -1;
			SKSE::log::info("assassinate: both-blade stab {} ({} hand) at {:.2f} s - sounds (0 = played): stab {} flesh {}", ripStabs[i] + 1,
				h == 0 ? "left" : h == 1 ? "right" : "both", k.animT, sN, fN);
		}
		if (drawOut && target && g_holdGraphStab) {   // the blade comes out: the sound the graph would have played at its own time
			const int so = PlayNamed("NPCKillStabOut", BladeSoundPos(pc, target, k.side));
			if (IsDualRip(k.kit))   // both blades come out
				PlayNamed("NPCKillStabOut", BladeSoundPos(pc, target, k.side == kL ? kR : kL));
			SKSE::log::info("assassinate: blade drawn out at {:.2f} s - sound {}", k.animT, so);
		}
		// the victim never went into the killmove (its graph refused it): the player would play on alone with the victim
		// frozen until the end - cut it short, the blade finishes it
		if (!FurnitureKill(k.type) && !k.checked && k.animT >= 0.3) {
			{
				std::scoped_lock lk(g_mx);
				g_kill.checked = k.checked = true;
			}
			if (target && !target->IsDead() && !target->IsInKillMove()) {
				SKSE::log::info("assassinate {:08X} '{}': it did not take the killmove (player in it: {}) - stabbed outright",
					target->GetFormID(), target->GetName(), pc->IsInKillMove());
				LogKillState("did not take it", pc, target);
				g_guardOn = false;      // the DLL ends it: its own resets go through
				pc->NotifyAnimationGraph("IdleForceDefaultState");
				auto pos = target->GetPosition();
				pos.z += 90.f;
				if (!k.stabbed)
					Play(g_sndStab, nullptr, &pos);
				g_killEnd = true;   // the end below kills it (knocks an essential one out) and tidies up
			}
		}
		// 11-11 corner return (bCornerReturn): the player back to where it stood in the corner, the victim with it (PinVictim every frame while it
		// moves), over fCornerReturnTime from fCornerReturnDelay after the stab - done before the clip lets the victim go
		k.cornerMoving = false;
		if (k.corner && k.cornerStage < 3 && !FurnitureKill(k.type) && !g_killEnd) {
			const double t0 = StabTime(k) + g_cfg.cornerDelay;
			const double t1 = std::min<double>(t0 + g_cfg.cornerTime, ClipLength(k) - 0.3);
			if (k.cornerStage == 0 && k.animT >= t0) {
				const auto  p = pc->GetPosition();
				const float d = std::hypot(p.x - k.cornerAt.x, p.y - k.cornerAt.y);
				std::scoped_lock lk(g_mx);
				g_kill.cornerFrom = k.cornerFrom = p;
				g_kill.cornerStage = k.cornerStage = (d < 5.f || t1 <= t0) ? 3 : 1;
				SKSE::log::info("assassinate: corner return - pulled {:.0f} from the corner, {}", d,
					k.cornerStage == 1 ? fmt::format("back over {:.2f} s", t1 - t0) : std::string("stays"));
			}
			if (k.cornerStage == 1) {
				float u = std::clamp(static_cast<float>((k.animT - t0) / (t1 - t0)), 0.f, 1.f);
				u = u * u * (3.f - 2.f * u);
				pc->SetPosition(k.cornerFrom + (k.cornerAt - k.cornerFrom) * u, true);
				k.cornerMoving = true;
				if (u >= 1.f) {
					std::scoped_lock lk(g_mx);
					g_kill.cornerStage = k.cornerStage = 2;
				}
			} else if (k.cornerStage == 2 && k.animT >= t1 + 0.2) {   // a moment on: did the pairing leave it there
				const auto p = pc->GetPosition();
				SKSE::log::info("assassinate: corner return done - the player {:.0f} from the corner, the victim {:.0f} from the player", std::hypot(p.x - k.cornerAt.x, p.y - k.cornerAt.y),
					target ? target->GetPosition().GetDistance(p) : -1.f);
				std::scoped_lock lk(g_mx);
				g_kill.cornerStage = k.cornerStage = 3;
			}
		}
		// moves keep catching"): its move is in the clip now - nothing moves the player while it plays (SetPosition every frame fought the
		// pairing and hitched), the victim is held on one spot off the player as it is (PinVictim, as every set). At the end the player's
		// reference goes once onto where the clip left its body (RunEndApply, with the pose taken back the same frame). The shove / the
		// dive and the body on the ground get their sounds (Skyrim.esm's own killmove ones), where its body is
		if (IsRunKit(k.kit) && !g_killEnd) {
			if (!k.runInit) {
				std::scoped_lock lk(g_mx);
				g_kill.runInit = k.runInit = true;
				g_kill.runFrom = k.runFrom = pc->GetPosition();
				g_kill.runHeading = k.runHeading = pc->GetAngleZ();
				auto*       r3 = pc->Get3D(false);
				const auto& e = kRunEnd[k.kit - kKitRunShoveFront];
				g_runEnd = {};
				g_runEnd.phase = 1;
				g_runEnd.base = k.runFrom;
				g_runEnd.len = std::hypot(e[0], e[1]) * (r3 && r3->world.scale > 0.f ? r3->world.scale : 1.f);
				g_runEnd.t0 = g_now;
				SKSE::log::info("assassinate: running kill {} ({} blade) - its clip carries the body {:.0f} on, the camera with it", KitOf(k.kit).name, k.side == kL ? "left" : "right",
					kRunInfo[k.kit - kKitRunShoveFront].ahead);
			}
			const auto& ri = kRunInfo[k.kit - kKitRunShoveFront];
			int snd = 0;
			if (ri.push > 0.f && k.animT >= ri.push && !(k.runSounds & 1))
				snd |= 1;
			if (ri.slam > 0.f && k.animT >= ri.slam && !(k.runSounds & 2))
				snd |= 2;
			if (snd) {
				{
					std::scoped_lock lk(g_mx);
					g_kill.runSounds = k.runSounds |= snd;
				}
				auto pos = target ? target->GetPosition() : pc->GetPosition();
				if (auto* v3 = target ? target->Get3D(false) : nullptr)
					if (auto* com = v3->GetObjectByName("NPC COM [COM ]"))
						pos = com->world.translate;   // its body (the clip carries it off its spot)
				if ((snd & 1) && g_sndVanShove) {
					auto p1 = pos;
					p1.z += 30.f;
					Play(g_sndVanShove, nullptr, &p1);
				}
				if ((snd & 2) && g_sndVanBodyfall)
					Play(g_sndVanBodyfall, nullptr, &pos);
			}
		}
		// hold the victim on its paired spot until just before the clip lets it drop dead
		if (k.pin && !FurnitureKill(k.type) && target && !target->IsDead() && k.animT < ClipLength(k) - 0.2 && !g_killEnd)
			PinVictim(pc, target, k);
		DualUpdate(pc, k);   // the double kill's B: on its spot, killed just before its own KillActor
		const bool end = g_killEnd.exchange(false) || k.animT >= ClipLength(k) + (IsCreatureKit(k.kit) ? 0.35 : k.kit >= 0 ? 0.05 : 0.3) ||
		                 (RunRelease(k.kit) > 0.f && k.animT >= RunRelease(k.kit));   // 11-22 c the controls back while running
		if (!end && g_now - k.start < g_cfg.killTimeout)
			return;
		bool cutShort = false;
		bool falling = false;
		if (k.pin && k.pinStarted)
			SKSE::log::info("assassinate: the victim was put back {} time(s) in the kill", k.putBacks);
		TraceStop(pc);
		g_guardOn = false;              // the DLL ends it: its own resets below go through
		if (FurnitureKill(k.type) && k.killed) {
			// done at the stab
		} else if (target && !target->IsDead()) {
			const char* tag = g_killEndTag.exchange(nullptr);
			if (end && !k.stabbed && !FurnitureKill(k.type)) {
				cutShort = true;
				// cut short before the stab (the bandit chief, a riposte mid-recoil: pairedStop 0.14 s in) - the blade
				// still finishes it
				SKSE::log::info("assassinate {:08X} '{}': the killmove was cut short at {:.2f} s ({}) - stabbed outright",
					target->GetFormID(), target->GetName(), k.animT, tag ? tag : "?");
				LogKillState("cut short", pc, target);
				auto pos = target->GetPosition();
				pos.z += 90.f;
				Play(g_sndStab, nullptr, &pos);
			}
			// still flagged in the killmove the damage is ignored, and its AI stays out of the fight (it only followed
			// the player about, never attacked): out of it first
			if (target->IsInKillMove()) {
				target->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
				// 11-18 a creature lying where the set left it: not stood up first, knocked down from there (UpdateFall)
				const bool asItLies = IsCreatureSet(k.kit) || IsCreatureKit(k.kit) || RunRelease(k.kit) > 0.f;   // 11-22 c the shoved one is down
				if (!asItLies)
					target->NotifyAnimationGraph("IdleForceDefaultState");
				SKSE::log::info("assassinate {:08X}: still flagged in the killmove - let out of it{}", target->GetFormID(), asItLies ? " (as it lies)" : "");
			}
			// spun round by a turn set its body faces the other way than its reference: the bleedout would snap back
			if (k.knockout && k.kit >= kKitTurnStdAway && k.kit <= kKitTurnThroatFace)
				FaceYaw(target, target->GetAngleZ() + 3.14159265f);
			// 11-12: an essential one knocked out gets up again from a killmove's graph: looked at once it is up (UpdateAiTouched waits out the bleedout)
			if (k.knockout)
				MarkVictimTouched(target, true, IsEnemy(target, pc) ? 1 : 0);
			if (!k.knockout && !target->IsEssential() && !FurnitureKill(k.type) && RunRelease(k.kit) <= 0.f) {   // 11-22 c the shoved one: killed as it lies
				// it would die standing: over from the next frame on (out of the paired state by then), the kill follows (UpdateFall)
				g_fall = {};
				g_fall.active = true;
				g_fall.target = target->GetHandle();
				g_fall.t0 = g_now;
				g_fall.crime = k.crime;
				g_fall.goldBefore = k.goldBefore;
				g_fall.smoked = k.smoked;   // 12-08
				falling = true;
				SKSE::log::info("assassinate: {:08X} alive at {}: knocked down first, then killed", target->GetFormID(), end ? "pair end" : "timeout");
			} else {
				// an essential target cannot die: the damage drops it into bleedout (knocked out) instead
				if (k.knockout)
					target->DoDamage(target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, pc, true);
				else if (RunRelease(k.kit) > 0.f)
					StaggerVictimDie(pc, target);
					                                // kill left its graph to go from the pair to its standing idle, dead
				else
					SureKill(target, pc);
				SKSE::log::info("assassinate: {} {:08X} at {}{}", k.knockout ? "knocked out" : "killed", target->GetFormID(),
					end ? "pair end" : "timeout", RunRelease(k.kit) > 0.f ? " (into the ragdoll)" : "");
			}
		} else {
			SKSE::log::info("assassinate: target already dead at {}", end ? "pair end" : "timeout");
		}
		if (target && k.crime && !falling)
			ReportCrime(pc, target, k.crime, k.goldBefore, !k.knockout, k.smoked);
		// the victim out of the killmove too (the player is, below): a set's clip ends before the slot's own KillMoveEnd, and a corpse left
		// flagged died again some seconds after a resurrect (the engine finishing that killmove) - once, then it was fine
		if (target && target->IsInKillMove()) {
			target->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			SKSE::log::info("assassinate {:08X}: out of the killmove (dead {})", target->GetFormID(), target->IsDead());
		}
		DualEnd(pc);
		AirDualEnd(pc);
		pc->RemoveAnimationGraphEventSink(&g_killAnimSink);
		if (IsRunKit(k.kit))
			RunEndMove(pc, k.kit, k.side);   // 11-22 b the reference once onto the body, the pose taken back till the stance has it (RunEndApply)
		if (IsAir(k.type)) {
			pc->SetPosition(k.airEnd, true);   // the clip ends with the body standing 68 ahead of the reference
			ResetFall(pc, k.airEnd.z);
			AirSmpReset("moved onto the clip's end spot");   // 11-18
		}
		DropMarkers(pc);
		g_holdGraphStab = false;
		g_holdGameStabIn = false;
		bool kitStuck = false;
		bool redraw = false;   // 11-12 cut short: the weapons drawn again (now or after the flick's clip)
		bool synced = false;   // 11-30 the player's graph still in the pair (scheme A below)
		pc->GetGraphVariableBool("bIsSynced", synced);
		if (k.kit >= 0) {
			// a set's clip is shorter than the slot's end triggers: nothing took the player out of the paired state yet
			kitStuck = synced || pc->IsInKillMove();
			pc->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			SKSE::log::info("assassinate: set {} ended at {:.2f} s, player still paired: {}", KitOf(k.kit).name, k.animT, kitStuck);
		}
		if (FurnitureKill(k.type)) {
			if (k.redraw)
				pc->DrawWeaponMagicHands(true);   // the bed clip ends standing unarmed: back to how the player stood
		} else if (k.sheatheAfter)
			pc->DrawWeaponMagicHands(false);   // back to how the player stood before the kill
		else if (k.sheathed) {
			// the killmove ends in a weapon-drawn stance the actor is not in: put the graph back to its default
			// (sheathed) state, otherwise the player is stuck in a 1H stance and cannot draw
			pc->NotifyAnimationGraph("IdleForceDefaultState");
			g_endGraphReset = true;   // 11-19 standing now, whatever iIsInSneak says
			SKSE::log::info("assassinate: weapons were sheathed - graph reset to its default state");
		} else if (k.magic) {
			// the 1H killmove leaves the hands in a fist stance that cannot cast; reset the graph, mark the hands
			// sheathed to match it and raise the spells again (a short ready-magic animation)
			pc->NotifyAnimationGraph("IdleForceDefaultState");
			g_endGraphReset = true;   // 11-19
			pc->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kSheathed;
			pc->DrawWeaponMagicHands(true);
			SKSE::log::info("assassinate: a spell was drawn - graph reset and the spell hands raised again");
		}
		if (FurnitureKill(k.type) || k.sheatheAfter || k.sheathed || k.magic) {
		} else if ((cutShort || kitStuck) && synced) {
			// 11-30 scheme A (1hm_behavior.hkx): a set shorter than the slot never reaches the slot's own pairedStop
			// (3.164 s): the graph stays in 1HM_Behavior's KillMoveState, whose way out is pairedStop / NPCpairedStop -> 1HM_Ready_State - the
			// weapon kept in hand - and the state's PairEnd_OnDeactivateMod sends PairEnd as the slot's own end does. The graph reset below used
			// to put a drawn weapon away and draw it again (a player: "a parry with a weapon in the right hand puts it away"). Sent now;
			// PairExitUpdate looks a few frames on: out of the pair = done, still in it (0.15 s) = that reset and the draw again
			pc->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			g_pairExitSeen = false;
			g_pairExitWatch = true;
			g_guardPassOwn = true;
			const bool took = pc->NotifyAnimationGraph("pairedStop");
			g_guardPassOwn = false;
			g_pairExit = { true, g_now, 0, took, cutShort ? "cut short" : "set ended" };
			SKSE::log::info("assassinate: {} in the pair - pairedStop sent to leave it as the slot's end does (taken {}, weapons {}), checked in a moment",
				g_pairExit.why, took, pc->AsActorState()->IsWeaponDrawn() ? "drawn" : "sheathed");
		} else if (cutShort || kitStuck) {
			// cut short the player's graph is left between the killmove and its stance (it walked on the spot): reset,
			// and the weapons drawn again as they were
			pc->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			pc->NotifyAnimationGraph("IdleForceDefaultState");
			g_endGraphReset = true;   // 11-19
			const bool drawn = pc->AsActorState()->IsWeaponDrawn();
			if (drawn) {
				pc->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kSheathed;
				redraw = true;   // below, after the flick is decided
			}
			SKSE::log::info("assassinate: cut short - the player's graph reset{}", drawn ? ", weapons drawn again" : "");
		}
		const bool flicked = FlickKillEnd(pc);
		// 11-12 the flick's clip (the player's stagger) was turned down every time after a cut-short kill: the graph was drawing the weapons. With
		// a clip coming they are drawn once it is over (FlickAnimStop); a chained kill kept sheathed meanwhile draws them at its own end, here
		if (redraw || g_flickRedraw) {
			if (FlickAnimArmed()) {
				g_flickRedraw = true;
				SKSE::log::info("assassinate: the weapons drawn again after the flick's clip");
			} else {
				g_flickRedraw = false;
				pc->DrawWeaponMagicHands(true);
			}
		}
		ChainArm(k, target, flicked);
		{
			std::scoped_lock lk(g_mx);
			g_kill = {};
		}
		g_killActive = false;
		g_killVictim = nullptr;
		g_killSpeed = 1.f;
		g_muteVictimUntil = g_now + 3.;   // 11-18 the body still coming down (or knocked down and killed, UpdateFall)
		Disguise::KillEnded();   // 11-19 an enemy that sees the player now makes it a fight
		if (const int q = g_quietHits.exchange(0); q > 0)   // 11-19
			SKSE::log::info("unseen: {} blow(s) of the kill's own never landed as a hit on the victim (no combat, no call for help)", q);
		if (const int n = g_mutedCount.exchange(0); n > 0)
			SKSE::log::info("noise: {} noise event(s) of the player / the victim not heard during the kill", n);
	}

	// ---- lure: the whistle -----------------------------------------------------------------------------------------
	// something solid within a_dist of the player's chest (80 up, as Cover Animation casts) along a_dir: the havok world on
	// the line-of-sight layer, the player's own capsule left out by its system group
	bool WallWithin(RE::PlayerCharacter* pc, const RE::NiPoint3& a_dir, float a_dist)
	{
		auto* cell = pc->GetParentCell();
		auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world)
			return false;
		const float sc = RE::bhkWorld::GetWorldScale();
		auto from = pc->GetPosition();
		from.z += 80.f;
		const auto to = from + a_dir * a_dist;
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(from.x * sc, from.y * sc, from.z * sc, 0.f);
		pick.rayInput.to = RE::hkVector4(to.x * sc, to.y * sc, to.z * sc, 0.f);
		RE::CFilter own{};
		pc->GetCollisionFilterInfo(own);
		pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
		world->PickObject(pick);
		return pick.rayOutput.HasHit();
	}

	// how far the first solid thing is along a_dir from the player's chest, -1 = nothing within a_dist (as WallWithin)
	float WallDistance(RE::PlayerCharacter* pc, const RE::NiPoint3& a_dir, float a_dist)
	{
		// 11-11: people are passed through (DualRay) - from the chest the ray hit the victim standing in front: "wall 80 ahead", the tackle
		// (needs 132) was nearly always turned into the double stab on open ground and the other sets stepped the player back for nothing
		auto from = pc->GetPosition();
		from.z += 80.f;
		return DualRay(pc, from, a_dir, a_dist);
	}

	// where a whistle makes sense: sneaking, or flat against a wall / round a corner (a wall on any side)
	bool WhistleCover(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.whistleCover || pc->IsSneaking())
			return true;
		const float h = pc->GetAngleZ();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		for (const auto& d : { right, right * -1.f, fwd * -1.f, fwd })
			if (WallWithin(pc, d, g_cfg.whistleWall))
				return true;
		return false;
	}

	void LureAt(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at, float a_range, int a_max, bool a_whistle);   // 11-21
	void Whistle()
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* proc = pc ? pc->GetActorRuntimeData().currentProcess : nullptr;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!g_cfg.enable || !g_cfg.lure || !proc || !pl || g_killActive || pc->IsDead()) {
			SKSE::log::info("whistle: not now (disabled / mid-kill / dead)");
			return;
		}
		if (!WhistleCover(pc)) {
			SKSE::log::info("whistle: not sneaking and no wall within {:.0f} - no whistle", g_cfg.whistleWall);
			return;
		}
		{
			std::scoped_lock lk(g_mx);
			if (g_now - g_whistleAt < g_cfg.whistleCooldown) {
				SKSE::log::info("whistle: cooldown ({:.1f} s since the last)", g_now - g_whistleAt);
				return;
			}
			g_whistleAt = g_now;
		}
		// from the player's head (follows it), like the parry sounds from the hand
		auto* root = pc->Get3D(false);
		auto* headNode = root ? root->GetObjectByName("NPC Head [Head]") : nullptr;
		auto at = pc->GetPosition();
		at.z += 120.f;
		const int played = headNode ? Play(g_sndWhistle, headNode) : Play(g_sndWhistle, nullptr, &at);
		SKSE::log::info("whistle: sound {}", played == 0 ? "played" : played == 1 ? "off / HB_Whistle missing" : played == 2 ? "no audio manager" :
			played == 3 ? "no sound handle for HB_Whistle" : "Play() refused");
		LureAt(pc, pc->GetPosition(), g_cfg.lureRange, g_cfg.lureListeners, true);
	}

	// 11-21 the whistle's lure from any point (the throwing star landing): a noise there, who hears it is lured (opened to the blade) for
	// fLureTime and the nearest a_max walk to the spot. a_whistle: the whistle's own line on screen
	void LureAt(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at, float a_range, int a_max, bool a_whistle)
	{
		auto* proc = pc ? pc->GetActorRuntimeData().currentProcess : nullptr;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!proc || !pl || !g_cfg.enable)
			return;
		const char* tag = a_whistle ? "whistle" : "star";
		proc->SetActorsDetectionEvent(pc, a_at, g_cfg.lureLoudness, pc);   // Papyrus CreateDetectionEvent
		std::vector<Lured> got;
		std::vector<std::string> names;   // for the on-screen line
		std::vector<std::pair<float, RE::Actor*>> closest;
		const auto pp = a_at;
		for (auto& h : pl->highActorHandles) {
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || !a->Is3DLoaded() || a->IsPlayerTeammate() || (g_kwNPC && !a->HasKeyword(g_kwNPC)))
				continue;
			if (!a_whistle && (a->IsInCombat() || IsFriend(a)))   // the star: only one not yet fighting is drawn
				continue;
			const float dist = a->GetPosition().GetDistance(pp);
			if (dist > a_range)
				continue;
			const auto life = a->AsActorState()->GetLifeState();
			if (a->IsDead() || life != RE::ACTOR_LIFE_STATE::kAlive) {
				SKSE::log::info("{}: {:08X} '{}' at {:.0f} skipped (life state {})", tag, a->GetFormID(), a->GetName(), dist,
					static_cast<int>(life));
				continue;
			}
			got.push_back({ a->GetHandle(), g_now + g_cfg.lureTime });
			names.emplace_back(a->GetName());
			closest.emplace_back(dist, a);
			SKSE::log::info("{}: {:08X} '{}' at {:.0f}{}{}", tag, a->GetFormID(), a->GetName(), dist,
				a->IsInCombat() ? " (in combat)" : "", IsEnemy(a, pc) ? " (enemy)" : "");
		}
		SKSE::log::info("{}: loudness {}, {} lured for {} s{}", tag, g_cfg.lureLoudness, got.size(), g_cfg.lureTime,
			got.empty() ? fmt::format(" - nobody alive within {:.0f}", a_range) : std::string());
		if (a_whistle && (g_cfg.lureNotify || g_cfg.debugNotify)) {
			std::string line;
			if (names.empty())
				line = HbTr("whistle_nobody", "Whistle: nobody nearby");
			else {
				for (std::size_t i = 0; i < names.size() && i < 3; ++i)
					line += (i ? HbTr("list_sep", ", ") : "") + names[i];
				line = fmt::format(fmt::runtime(HbTr("whistle_heard", "Whistle heard by {0}{1}")), line, names.size() > 3 ? fmt::format(fmt::runtime(HbTr("whistle_more", " and {0} more")), names.size() - 3, names.size()) : std::string());
			}
			RE::SendHUDMessage::ShowHUDMessage(line.c_str());   // asked for: bNotify, or the debug switch
		}
		// the nearest walk to where the player stands now (the package's travel target is the spot alias)
		std::sort(closest.begin(), closest.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
		if (closest.size() > static_cast<std::size_t>(a_max))
			closest.resize(a_max);
		if (!closest.empty() && g_lureQuest && g_xmarker) {
			auto spot = g_lureRun.spot.get();
			if (!spot || spot->IsDeleted()) {
				spot = pc->PlaceObjectAtMe(g_xmarker, true);
				g_lureRun.spot = spot ? spot->GetHandle() : RE::ObjectRefHandle{};
			} else
				spot->MoveTo(pc);
			if (spot && !a_whistle)
				spot->SetPosition(a_at);   // 11-21 where the star landed
			if (spot) {
				g_lureRun.listeners.clear();
				for (auto& [d, a] : closest)
					g_lureRun.listeners.push_back(a->GetHandle());
				g_lureRun.fill = true;
				g_lureRun.at = g_now;
			}
		}
		std::scoped_lock lk(g_mx);
		std::erase_if(g_lured, [](const Lured& l) { return g_now > l.until; });
		for (auto& n : got) {
			auto it = std::find_if(g_lured.begin(), g_lured.end(), [&](const Lured& l) { return l.who == n.who; });
			if (it != g_lured.end())
				it->until = n.until;
			else
				g_lured.push_back(n);
		}
		g_markNow = true;
	}

	// ---- riposte: kill the attacker just parried ---------------------------------------------------------------
	bool RightHoldsWeapon(RE::PlayerCharacter* pc);

	// a spell / scroll / staff in the right hand: RT does no riposte (LT's left blade still does - StartKill puts the spell hands down
	// for the killmove and raises them after, as for any kill)
	bool RightHoldsMagic(RE::PlayerCharacter* pc)
	{
		auto* r = pc->GetEquippedObject(false);
		if (!r)
			return false;
		if (r->Is(RE::FormType::Spell) || r->Is(RE::FormType::Scroll))
			return true;
		auto* w = r->As<RE::TESObjectWEAP>();
		return w && w->IsStaff();
	}

	// the attacker inside its riposte window, if it can still be killed
	RE::Actor* RiposteTarget(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.enable || !g_cfg.kill || !g_cfg.riposte || g_killActive)
			return nullptr;
		RE::ActorHandle h;
		{
			std::scoped_lock lk(g_mx);
			if (g_now < g_riposte.from || g_now > g_riposte.until)
				return nullptr;
			h = g_riposte.target;
		}
		auto ap = h.get();
		auto* a = ap.get();
		if (!a || a->IsDead() || !a->Is3DLoaded() || a->IsInKillMove() || a->IsOnMount() ||
			a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			return nullptr;
		if (g_kwNPC && !a->HasKeyword(g_kwNPC) && !CreatureKind(a))   // the killmoves are humanoid paired clips (11-18: draugr / falmer have ours)
			return nullptr;
		if ((g_cfg.essential == 0 && a->IsEssential() && !DbsKneeling(a)) || IsArrested(a))   // 11-21
			return nullptr;
		if (IsFriend(a))   // 11-20 never one on the player's side, whatever opened the window
			return nullptr;
		if (a->GetPosition().GetDistance(pc->GetPosition()) > std::max(g_cfg.killRange * 2.f, 250.f))
			return nullptr;
		return a;
	}

	// LT / RT pressed: a riposte if a window is open and that hand can do it. True = the press is used up.
	//   LT: the left blade (worn, left hand empty) - the left hidden-blade killmove
	//   RT: the right blade (worn, right hand empty) - the right hidden-blade killmove; or a one-handed weapon in the
	//       right hand - the same vanilla killmove with that weapon (no OAR marker, the blade stays in)
	bool TryRiposte(RE::PlayerCharacter* pc, int s)
	{
		if (!g_killIdle || pc->IsOnMount() || pc->IsInKillMove() || !WearsBracer(pc))
			return false;
		auto* target = RiposteTarget(pc);
		if (!target)
			return false;
		bool bladeOut, leftOut, chain;
		{
			std::scoped_lock lk(g_mx);
			bladeOut = !g_nodes.out[s].empty();
			leftOut = !g_nodes.out[kL].empty();
			chain = g_riposte.chain;
		}
		// 11-11 a chain window: whichever key, the kill goes - what the pressed hand cannot do, the left blade does
		const bool leftOK = leftOut && HandEmpty(pc, kL);
		const auto toLeft = [&](const char* why) {
			SKSE::log::info("chain: {} - the left blade instead", why);
			s = kL;
			bladeOut = true;
		};
		const auto ws = pc->AsActorState()->GetWeaponState();
		const bool drawnish = pc->AsActorState()->IsWeaponDrawn() ||
		                      (chain && (ws == RE::WEAPON_STATE::kWantToDraw || ws == RE::WEAPON_STATE::kDrawing));   // the last kill's end draws again
		bool weapon = false;
		if (s == kL) {
			if (!bladeOut || !HandEmpty(pc, kL))
				return false;
		} else if (RightHoldsMagic(pc)) {
			if (!(chain && leftOK)) {
				SKSE::log::info("riposte: RT with a spell / scroll / staff in the right hand - none (LT's left blade does it)");
				return false;
			}
			toLeft("RT with a spell / scroll / staff");
		} else if (bladeOut && HandEmpty(pc, kR)) {
			// the right blade
		} else if (RightHoldsWeapon(pc) && drawnish) {
			auto* w = pc->GetEquippedObject(false)->As<RE::TESObjectWEAP>();
			if (!(w->IsOneHandedSword() || w->IsOneHandedDagger() || w->IsOneHandedAxe() || w->IsOneHandedMace())) {
				if (!(chain && leftOK))
					return false;
				toLeft("RT with a weapon that has no riposte");
			} else
				weapon = true;
		} else if (chain && leftOK) {
			toLeft("RT with nothing for it");
		} else
			return false;
		// 11-18 a draugr / falmer: no weapon killmove of ours for it - the blade's
		if (weapon && CreatureKind(target)) {
			if (!leftOK)
				return false;
			weapon = false;
			toLeft("a creature");
		}
		// front or back by how it stands to the player (it just swung at them: mostly the front kill)
		const auto pp = pc->GetPosition(), ap = target->GetPosition();
		RE::NiPoint3 d{ ap.x - pp.x, ap.y - pp.y, 0.f };
		int type = kFront;
		if (d.Length() > 1.f) {
			d = d * (1.f / d.Length());
			const float az = target->GetAngleZ();
			const RE::NiPoint3 af{ std::sin(az), std::cos(az), 0.f };
			if (af.Dot(d) >= std::cos(g_cfg.killBehind * 0.0174532925f))
				type = kBack;
		}
		if (type == kFront && (!g_cfg.front || !g_frontIdle))
			type = kBack;
		// 11-11 a chained one may stand with its back turned: an axe / mace has no killmove from behind (Skyrim.esm's tree) - the left blade's
		if (chain && weapon && type == kBack) {
			auto* w = pc->GetEquippedObject(false)->As<RE::TESObjectWEAP>();
			if (w && (w->IsOneHandedAxe() || w->IsOneHandedMace())) {
				if (leftOK) {
					weapon = false;
					toLeft("an axe / mace from behind");
				} else
					type = kFront;
			}
		}
		// a blade's riposte: the kill sets too (double stab, throat, tackle, the turns), at random as a sneak kill has them
		int kit = kKitNone;
		if (const int ckind = !weapon ? CreatureKind(target) : 0)   // 11-18 a draugr / falmer: its own sets, else its own kill
			kit = CreaturePick(pc, type, ckind, s);
		else if (!weapon && g_cfg.leftMirror) {
			// 11-17 both bracers on, both hands empty: the both-blade sets may come up too (LT or RT alike)
			bool both;
			{
				std::scoped_lock lk(g_mx);
				both = !g_nodes.out[kL].empty() && !g_nodes.out[kR].empty() && !FlickHandBusy(kL) && !FlickHandBusy(kR);
			}
			both = both && HandEmpty(pc, kL) && HandEmpty(pc, kR);
			kit = PickKit(pc, type, both);
			if (kit >= 0 && !MarkerSpell(type, s, kit))
				kit = kKitNone;
			if (IsDualRip(kit))
				SKSE::log::info("riposte: both blades - set {}", KitOf(kit).name);
		}
		{
			std::scoped_lock lk(g_mx);
			g_riposte = {};
			g_pending = {};
			g_pending.armed = true;
			g_pending.kit = kit;
			g_pending.left = !weapon && g_cfg.leftMirror && MarkerSpell(type, s, kit);
			g_pending.weapon = weapon;
			g_pending.riposte = true;
			g_pending.chain = chain;
			g_pending.target = target->GetHandle();
			g_pending.side = s;
			g_pending.type = type;
			g_pending.at = g_pending.since = g_now;
		}
		KillSneakMark(pc);   // 11-18 sneaking again after it
		g_killActive = true;   // StartKill follows from UpdateKill (main thread)
		SKSE::log::info("{} {:08X} '{}': {} ({}{}{})", chain ? "chain" : "riposte", target->GetFormID(), target->GetName(),
			weapon ? "right-hand weapon" : s == kL ? "left blade" : "right blade", type == kFront ? "front" : "back",
			kit >= 0 ? ", set: " : "", kit >= 0 ? KitOf(kit).name : "");
		return true;
	}

	// ---- air assassination -----------------------------------------------------------------------------------
	// on a ledge, someone below within reach: who LT / RT would leap onto right now. a_sight: only one the player can see
	// (a raycast - the main thread only; the press checks it once the leap is picked up there)
	RE::Actor* AirTarget(RE::PlayerCharacter* pc, bool a_sight = false)
	{
		// from the wall (the player faces the wall on it); the kill ends the rappel (Grapple's Interrupted: "a kill"), the leap from where it hangs
		RE::NiPoint3 rapOut;
		const bool   rap = Grapple::RappelAirFrom(rapOut) || Chute::AirFrom(rapOut);   // 11-26 or under the open parachute (its way)
		// the fall from a rope) - the leap starts where the player is, as the rappel's and the parachute's
		if (!g_cfg.enable || !g_cfg.kill || !g_cfg.airKill || !g_killIdle || g_killActive || pc->IsOnMount())
			return nullptr;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		const auto pp = pc->GetPosition();
		const float pz = pc->GetAngleZ();
		const RE::NiPoint3 pf = rap ? rapOut : RE::NiPoint3{ std::sin(pz), std::cos(pz), 0.f };
		const float cone = std::cos(g_cfg.airCone * 0.0174532925f);
		const bool hostileOnly = CasualStance(pc) || BystandersSpared(pc);   // 12-15
		RE::Actor* best = nullptr;
		float bestD = 1e9f;
		for (auto& h : pl->highActorHandles) {
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || a->IsInKillMove() || a->IsOnMount() || a->IsInMidair())
				continue;
			const bool creature = CreatureAirKit(a, kAir) != kKitNone && CreatureAirKit(a, kAirBack) != kKitNone;   // 11-19 draugr / falmer too
			if ((g_kwNPC && !a->HasKeyword(g_kwNPC) && !creature) || (g_cfg.killSkipFollowers && IsFriend(a)) || BhIsRecruit(a) || SkipGhost(a) ||   // 11-30 SkipGhost
				(g_cfg.essential == 0 && a->IsEssential() && !DbsKneeling(a)) || IsArrested(a) || (hostileOnly && !FairGame(a, pc)) ||   // 11-21
				a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
				continue;
			const auto p = a->GetPosition();
			const float dz = pp.z - p.z;
			if (dz < g_cfg.airMinHeight)
				continue;
			RE::NiPoint3 d{ p.x - pp.x, p.y - pp.y, 0.f };
			const float dist = d.Length();
			if (dist > std::min(g_cfg.airRange, g_cfg.airRangeBase + g_cfg.airRangePerHeight * dz) || dist > bestD)   // 11-30 (was min(400, 120 + 0.8 dz))
				continue;
			if (dist > 30.f && pf.Dot(d * (1.f / dist)) < cone)
				continue;
			bool unused = false;
			if (a_sight && !pc->HasLineOfSight(a, unused))   // not through a floor / wall
				continue;
			best = a;
			bestD = dist;
		}
		return best;
	}

	// the drop: steered onto the hang point, hung there until the killmove takes over (main thread)
	struct AirRun
	{
		int             state = 0;    // 0 idle, 1 steering, 2 hanging (the pending kill puts the markers on, then starts it)
		RE::ActorHandle target;
		int             side = 0;
		int             type = kAir;   // kAirBack: leapt from behind it
		int             kit = kKitNone;   // kKitAirDual: the high double kill (air_dual.inc)
		RE::NiPoint3    from, R, Q;
		float           heading = 0.f, heading0 = 0.f;
		float           arc = 30.f;    // how far the leap rises over the straight line
		double          t0 = 0., dur = 0.3;
	} g_airRun;

	// 11-24 a player's report (1.2.2: "the drive to the ground then stab isn't playing, the takedown still works"): its log had the victim
	// "put back (no kill came of it)" 0.35 s into every leap - no pending kill yet while the player is in the air, so UpdateAiTouched let it
	// go: RestoreAI took its OAR marker off (cast at the leap, never again), and only the player's half of the pair was the air clip
	bool AirLeapVictim(RE::ActorHandle a_who) { return g_airRun.state != 0 && g_airRun.target == a_who; }
	struct AirAsk
	{
		RE::ActorHandle target;
		int             side = 0;
		RE::ActorHandle second;   // the high double kill's other one (air_dual.inc), if there is one
	} g_airAsk;   // under g_mx
	std::atomic<bool> g_airNew{ false };

	// LT / RT in the air (any thread): true = the press is used up
	bool TryAirKill(RE::PlayerCharacter* pc, int s)
	{
		if (!WearsBracer(pc) || !HandEmpty(pc, s))
			return false;
		{
			std::scoped_lock lk(g_mx);
			if (g_nodes.out[s].empty())
				return false;
		}
		if (FindKillTarget(pc, nullptr, CasualStance(pc)))   // someone to stab right here: the ground kill has it
			return false;
		auto* t = AirTarget(pc);
		if (!t)
			return false;
		auto* t2 = AirDualFindB(pc, t);   // two below close together: both, whichever key
		{
			std::scoped_lock lk(g_mx);
			g_airAsk = { t->GetHandle(), s, t2 ? t2->GetHandle() : RE::ActorHandle{} };
		}
		KillSneakMark(pc);   // 11-18 sneaking on the ledge: sneaking again after the kill (the leap is a jump)
		g_killActive = true;
		g_airNew = true;
		SKSE::log::info("air kill {:08X} '{}' with the {} blade: {:.0f} below, {:.0f} out", t->GetFormID(), t->GetName(), kTag[s],
			pc->GetPositionZ() - t->GetPositionZ(), std::hypot(t->GetPositionX() - pc->GetPositionX(), t->GetPositionY() - pc->GetPositionY()));
		return true;
	}

	// 11-30 scheme A (the kill's end): out of the pair after the end's pairedStop? PairEnd from the graph (KillMoveState's
	// PairEnd_OnDeactivateMod, as at the slot's own end) or bIsSynced off two frames on = out: the weapons stay as they are. Still in it after
	// 0.15 s: the graph reset and the weapons drawn again, as before. A new kill started meanwhile: dropped (its own pair has the graph). Main thread
	void PairExitUpdate(RE::PlayerCharacter* pc)
	{
		auto& e = g_pairExit;
		if (!e.active)
			return;
		++e.frames;
		const double dt = g_now - e.at;
		bool started = false;
		{
			std::scoped_lock lk(g_mx);
			started = g_kill.active;
		}
		if (started) {
			e.active = false;
			g_pairExitWatch = false;
			SKSE::log::info("assassinate: a new kill started {:.2f} s after the pairedStop - its check dropped", dt);
			return;
		}
		bool synced = false;
		pc->GetGraphVariableBool("bIsSynced", synced);
		const bool seen = g_pairExitSeen.load();
		if (seen || (!synced && e.frames >= 2)) {
			e.active = false;
			g_pairExitWatch = false;
			SKSE::log::info("assassinate: out of the pair {:.2f} s after the pairedStop ({}; {} frames, PairEnd {}, bIsSynced {}) - no graph reset, weapons {}", dt,
				e.why, e.frames, seen, synced, pc->AsActorState()->IsWeaponDrawn() ? "still drawn" : "sheathed");
			return;
		}
		if (dt < 0.15)
			return;
		e.active = false;
		g_pairExitWatch = false;
		pc->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
		g_guardPassOwn = true;
		pc->NotifyAnimationGraph("IdleForceDefaultState");
		g_guardPassOwn = false;
		g_endGraphReset = true;
		const bool drawn = pc->AsActorState()->IsWeaponDrawn();
		if (drawn) {
			pc->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kSheathed;
			if (FlickAnimArmed())
				g_flickRedraw = true;   // drawn once the flick's clip is over (FlickAnimStop)
			else {
				g_flickRedraw = false;
				pc->DrawWeaponMagicHands(true);
			}
		}
		SKSE::log::info("assassinate: still in the pair {:.2f} s after the pairedStop ({}; taken {}, {} frames, bIsSynced {}) - the graph reset as before{}", dt,
			e.why, e.took, e.frames, synced, drawn ? ", weapons drawn again" : "");
	}

	// 11-18 the kill and sneaking (g_killSneak): the flag kept on while the killmove plays, sneaking again after it (a moment after the end's
	// graph resets). Main thread, every frame
	void UpdateSneakKeep(RE::PlayerCharacter* pc)
	{
		auto* as = pc->AsActorState();
		if (g_killActive) {
			g_endGraphReset = false;   // 11-19 a new kill: an older end's reset is spent (set again by this one's end)
			if (g_killSneak && !g_airBusy && !as->actorState1.sneaking) {   // the leap / the hang is a jump, no sneak
				bool playing;
				{
					std::scoped_lock lk(g_mx);
					playing = g_kill.active && !FurnitureKill(g_kill.type);   // a bed / seat kill is the player's own idle: sneaking again after it only
				}
				if (playing) {
					as->actorState1.sneaking = 1;
					if (!g_sneakKeptLogged) {
						g_sneakKeptLogged = true;
						SKSE::log::info("sneak: the killmove took the sneak flag off - kept on");
					}
				}
			}
			return;
		}
		if (PairExitPending())
			return;   // 11-30 the end's pairedStop not settled yet: a reset may still come (sneaking again after it)
		// the kill is over (or was given up). Not in the moment between the press setting g_killSneak (input thread) and g_killActive
		if (g_killSneak && g_now - g_killSneakAt.load() > 0.3 && g_killSneak.exchange(false)) {
			g_sneakAgainAt = g_now + 0.05;
			g_sneakAirUntil = g_now + 3.0;
			g_sneakKeptLogged = false;
		}
		if (g_sneakAgainAt < 0. || g_now < g_sneakAgainAt)
			return;
		// (the kill's hide stays on while g_sneakAgainAt is pending), at most 3 s
		if (pc->IsInMidair() && !pc->IsDead() && !pc->IsOnMount() && !as->IsSwimming() && g_now < g_sneakAirUntil) {
			g_sneakAgainAt = g_now + 0.05;
			return;
		}
		g_sneakAgainAt = -1.;
		if (pc->IsDead() || pc->IsOnMount() || pc->IsInMidair() || as->IsSwimming()) {
			SKSE::log::info("sneak: not sneaking again after the kill (dead / mounted / in the air / swimming)");
			return;
		}
		std::int32_t inSneak = 0;
		pc->GetGraphVariableInt("iIsInSneak", inSneak);
		const bool flag = as->actorState1.sneaking;
		const bool reset = std::exchange(g_endGraphReset, false);   // 11-19 the end stood the graph up: iIsInSneak says nothing then
		if (flag && inSneak && !reset) {
			HB_DEBUG("sneak: still sneaking after the kill");
			return;
		}
		as->actorState1.sneaking = 1;
		pc->NotifyAnimationGraph("SneakStart");
		SKSE::log::info("sneak: sneaking again after the kill (the flag was {}, the graph {})", flag ? "on" : "off",
			reset ? "reset to standing by the kill's end" : inSneak ? "in sneak" : "standing");
	}

	// roll). The detection check (36758) reads the player's Invisibility (> 0: the sight term 0, no refraction - that is the effect's own) and
	// MovementNoiseMult (x the movement noise): +1 / -1 as temporary modifiers while a kill plays - from the air kill's leap, not a riposte /
	// chain (those are fights) - off once the player is sneaking again after it (UpdateSneakKeep). Never in a save: off before it is written,
	// on again next frame. Main thread
	bool g_killHidden = false;
	void KillHideSet(RE::PlayerCharacter* pc, bool a_on, const char* a_why)
	{
		if (a_on == g_killHidden)
			return;
		auto* av = pc->AsActorValueOwner();
		const float s = a_on ? 1.f : -1.f;
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, s);
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -s);
		g_killHidden = a_on;
		g_mutePlayer = a_on;   // 11-18 its noise too (NoiseSite)
		SKSE::log::info("unseen: the player {} ({})", a_on ? "unseen and unheard for the kill" : "seen and heard again", a_why);
	}

	void UpdateKillHide(RE::PlayerCharacter* pc)
	{
		bool want = false;
		if (g_cfg.killUnseen && g_killActive) {
			bool active, fight, air, armed;
			{
				std::scoped_lock lk(g_mx);
				active = g_kill.active;
				air = IsAir(g_kill.type);
				fight = (g_kill.riposte && !air) || g_kill.chain || g_kill.rising;   // 12-08 b only the get-up kill (a lying one: unseen as before)   // the air kill's pending is marked riposte (its retries); 11-19 the get-up kill
				// turned / drawn onto the clip's spot, the weapons drawn, the marker: 0.2 - 0.5 s) the player stood at its back in plain view.
				// Unseen from the arming now - not for a riposte / chain / get-up kill, those are fights
				armed = !active && g_pending.armed && !g_pending.riposte && !g_pending.chain && !g_pending.rising;
			}
			want = (active && !fight) || armed || g_airBusy;
		}
		// over: off once sneaking again (or not sneaking - then right away). 11-18 review: only while no kill runs - a riposte pressed in
		// the moment before sneaking again is a fight, seen at once
		if (!want && g_killHidden && !g_killActive && (g_killSneak || g_sneakAgainAt >= 0.))
			return;
		KillHideSet(pc, want, want ? "a kill plays" : "the kill is over");
	}

	void UpdateAir(RE::PlayerCharacter* pc)
	{
		auto& r = g_airRun;
		struct Busy
		{
			~Busy() { g_airBusy = g_airRun.state != 0; }
		} busy;
		const auto drop = [&](const char* why) {
			AirHoldOff("the air kill was dropped");
			SKSE::log::info("air kill: dropped ({})", why);
			ResetFall(pc, pc->GetPositionZ());
			r.state = 0;
			g_killActive = false;
		};
		if (g_airNew.exchange(false)) {
			AirAsk ask;
			{
				std::scoped_lock lk(g_mx);
				ask = g_airAsk;
			}
			auto tp = ask.target.get();
			if (!tp || tp->IsDead()) {
				drop("the target is gone");
				return;
			}
			const auto V = tp->GetPosition(), P = pc->GetPosition();
			r = {};
			r.target = ask.target;
			r.side = ask.side;
			r.from = P;
			// the killmove pairs on the victim's own spot (the clips have the two references on one another), so it keeps
			// its place and facing: from in front of it the player faces it and it falls back, face up (kAir); from behind
			// the player faces the way it does and it is pushed forward onto its face (kAirBack). The spot also holds an
			// actor for sure (one short of the victim toward the ledge was often inside its foot)
			const float va = tp->GetAngleZ();
			const bool behind = std::sin(va) * (P.x - V.x) + std::cos(va) * (P.y - V.y) < 0.f;
			r.type = behind && g_airBackSpell[r.side] ? kAirBack : kAir;
			r.heading = r.type == kAirBack ? va : va + 3.14159265f;
			// front): the leap goes straight at it from where the player stands, facing the way it leaps (right above it: the player's own
			// facing), and the VICTIM is turned while the player is in the air - its back to the leap if that is the smaller turn, else
			// facing it. The pairing still happens on the victim's own spot: it is not moved
			float victimYaw = va;
			bool  victimTurns = false;
			if (g_cfg.airVictimTurns) {
				const float gapXY = std::hypot(V.x - P.x, V.y - P.y);
				const float lead = gapXY > 30.f ? std::atan2(V.x - P.x, V.y - P.y) : pc->GetAngleZ();
				r.type = std::cos(va - lead) >= 0.f && g_airBackSpell[r.side] ? kAirBack : kAir;
				r.heading = lead;
				victimYaw = r.type == kAirBack ? lead : lead + 3.14159265f;
				victimTurns = true;
			}
			const RE::NiPoint3 dir{ std::sin(r.heading), std::cos(r.heading), 0.f };
			r.R = V;
			r.Q = r.R + dir * kAirStartFwd;
			r.Q.z = V.z + kAirStartUp;
			r.heading0 = pc->GetAngleZ();
			bool seen = false;
			if (!pc->HasLineOfSight(tp.get(), seen)) {
				drop("not in sight");
				return;
			}
			// the high double kill: both below, A the left one; the player lands from behind between them
			r.kit = kKitNone;
			if (auto t2 = ask.second.get(); t2 && !t2->IsDead() && g_airDualSpell) {
				RE::ActorHandle aH;
				if (AirDualArm(pc, tp.get(), t2.get(), r.R, r.heading, aH)) {
					r.kit = kKitAirDual;
					r.type = kAirBack;
					r.side = kL;
					r.target = aH;
					const RE::NiPoint3 hd{ std::sin(r.heading), std::cos(r.heading), 0.f };
					r.Q = r.R + hd * kAirStartFwd;
					r.Q.z = r.R.z + kAirStartUp;
				}
			}
			if (r.kit != kKitAirDual && CreatureKind(tp.get())) {   // 11-19 a draugr / falmer: the air kill re-made on it, its own slot
				r.kit = CreatureAirKit(tp.get(), r.type);
				if (r.kit == kKitNone) {
					drop("no air kill for this creature now");
					return;
				}
				SKSE::log::info("air kill: on a creature - set {}", KitOf(r.kit).name);
			}
			if (r.kit != kKitAirDual)   // 11-18 held still from now on (the high double kill slides both onto their spots itself)
				AirHoldOn(tp.get());
			r.t0 = g_now;
			r.dur = std::clamp(static_cast<double>((r.Q - P).Length()) / 650., 0.3, static_cast<double>(g_cfg.airLeapMax));   // 11-30 fMaxLeapTime (was 0.8)
			if (r.kit != kKitAirDual && victimTurns)
				if (const float turn = HoldWrap(victimYaw - va); std::abs(turn) > 0.05f) {
					HoldTurn(tp.get(), victimYaw, std::min(0.3, r.dur * 0.8));
					SKSE::log::info("air kill: the victim is turned {:.0f} deg while the player is in the air ({}) - the player keeps the line of the leap",
						turn * 57.2957795f, r.type == kAirBack ? "its back to the leap" : "to face the leap");
				}
			r.arc = std::max(30.f, 0.15f * (r.Q - P).Length());
			r.state = 1;
			pc->NotifyAnimationGraph("JumpStandingStart");   // the leap off the ledge
			// the OAR markers go on now, so the killmove can start the frame the leap arrives (they last 4 s; waiting on
			// the hang point for them was a visible stop in mid-air)
			auto ap = r.target.get();   // the double kill's A may be the other one
			if (auto* spell = MarkerSpell(r.type, r.side, r.kit); spell && ap)
				for (RE::Actor* a : { static_cast<RE::Actor*>(pc), ap.get() })
					if (auto* caster = a->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
						(DropMarkers(a), caster->CastSpellImmediate(spell, true, a, 1.f, false, 0.f, a));
			// the rush of air starts with the leap (its loudest part is 0.6-0.9 s in, the blade goes in 0.5-1 s after the
			// leap) and comes along from the player's head - it leaves the ledge
			int sAir = -1;
			if (g_cfg.killSting) {
				auto* root = pc->Get3D(false);
				auto* headNode = root ? root->GetObjectByName("NPC Head [Head]") : nullptr;
				auto at = P;
				at.z += 120.f;
				sAir = headNode ? Play(g_sndKillAir, headNode) : Play(g_sndKillAir, nullptr, &at);
				Play(g_sndKillBG, nullptr, &at);   // 11-17 the sting from the start (the leap), as every kill now
			}
			SKSE::log::info("air kill: leaping {:.0f} onto the hang point over {:.2f} s ({}), sound {} (0 = played)", (r.Q - P).Length(), r.dur,
				r.type == kAirBack ? "from behind: face down" : "from the front: face up", sAir);
		}
		if (r.state == 0)
			return;
		auto tp = r.target.get();
		if (!tp || tp->IsDead()) {
			drop("the target is gone");
			{
				std::scoped_lock lk(g_mx);
				if (IsAir(g_pending.type))
					g_pending = {};
			}
			return;
		}
		if (r.state == 1) {
			const float u = static_cast<float>(std::clamp((g_now - r.t0) / r.dur, 0., 1.));
			const float e = u * u * (3.f - 2.f * u);
			auto pos = r.from + (r.Q - r.from) * e;
			// height: straight + the arc, not eased - it comes into the hang point still falling, as the clip goes on
			pos.z = r.from.z + (r.Q.z - r.from.z) * u + r.arc * 4.f * u * (1.f - u);
			pc->SetPosition(pos, true);
			float dh = r.heading - r.heading0;
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			pc->SetHeading(r.heading0 + dh * e);
			ResetFall(pc, pos.z);
			AirHoldKeep();
			if (r.kit == kKitAirDual)
				AirDualSlide(e);   // both onto their spots while the player is in the air
			if (u >= 1.f) {
				// on the hang point: the pending kill puts the markers on both and starts the killmove (UpdateKill)
				std::scoped_lock lk(g_mx);
				g_pending = {};
				g_pending.armed = true;
				g_pending.left = MarkerSpell(r.type, r.side, r.kit) != nullptr;
				g_pending.kit = r.kit;
				g_pending.riposte = true;   // keeps retrying a little longer (see the kAir retry)
				g_pending.target = r.target;
				g_pending.side = r.side;
				g_pending.type = r.type;
				g_pending.at = g_pending.since = g_now;
				g_pending.marked = true;                                 // cast at the leap
				g_pending.at = g_now - g_cfg.leftDelay - 0.001;          // go now (UpdateKill runs right after)
				g_pending.airR = r.R;
				g_pending.airQ = r.Q;
				g_pending.airHeading = r.heading;
				r.state = 2;
			}
			return;
		}
		// hanging until the killmove starts (or the pending kill gives up)
		bool waiting, tried;
		{
			std::scoped_lock lk(g_mx);
			waiting = g_pending.armed && IsAir(g_pending.type);
			tried = g_pending.retries > 0;
		}
		if (!waiting || g_kill.active) {
			AirHoldOff(g_kill.active ? "the killmove started" : "the pending kill is over");
			r.state = 0;
			return;
		}
		if (tried) {   // refused once: it waits on the ground spot now
			ResetFall(pc, pc->GetPositionZ());
			AirHoldKeep();   // 11-19 the victim held again for the retry (AirHoldOn at the refusal)
			return;
		}
		pc->SetPosition(r.Q, true);
		pc->SetHeading(r.heading);
		ResetFall(pc, r.Q.z);
		AirHoldKeep();
	}

	// ---- assassination marker ------------------------------------------------------------------------------
	struct Marker
	{
		RE::NiPointer<RE::NiNode> node;
		RE::ActorHandle           target;
		float                     acc = 1e9f;
	} g_mark, g_mark2;   // main thread only. g_mark2: the double kill's B (dual_kill.inc), its own node name

	void DropMarker(Marker& mk)
	{
		if (mk.node && mk.node->parent)
			mk.node->parent->DetachChild(mk.node.get());
		mk.node.reset();
		mk.target = {};
	}

	void DropMarker()
	{
		DropMarker(g_mark);
		DropMarker(g_mark2);
	}

	// the target LT/RT would hit right now (same checks as TryAssassinate minus the button), hostile only
	// a_second: the double kill's B with it (an enemy the player can see), else null
	RE::Actor* MarkableTarget(RE::PlayerCharacter* pc, RE::Actor** a_second = nullptr)
	{
		if (a_second)
			*a_second = nullptr;
		if (!g_cfg.enable || !g_cfg.kill || !g_cfg.marker || g_killActive)
			return nullptr;
		if (pc->IsOnMount() || pc->IsInKillMove() || !WearsBracer(pc))
			return nullptr;
		if (pc->IsInMidair()) {   // 11-26 g in the air: the air kill's target only (from any fall now, the parachute's, the rappel's)
			auto* air = AirTarget(pc, true);
			return air && FairGame(air, pc) ? air : nullptr;
		}
		if (auto* r = RiposteTarget(pc))   // just parried: LT / RT kills it now
			return r;
		const bool sneakOk = pc->IsSneaking() || !g_cfg.killNeedSneak;   // 11-19 not sneaking: only someone getting up
		if (!sneakOk && !g_cfg.getUpKill)
			return nullptr;
		bool outL, outR;
		{
			std::scoped_lock lk(g_mx);
			outL = !g_nodes.out[kL].empty();
			outR = !g_nodes.out[kR].empty();
		}
		if (!(outL && HandEmpty(pc, kL)) && !(outR && HandEmpty(pc, kR)))   // neither LT nor RT could start a kill
			return nullptr;
		int type = kBack;
		auto* a = FindKillTarget(pc, &type, CasualStance(pc), nullptr, nullptr, !sneakOk);
		if (!a && !sneakOk)
			return nullptr;
		if (!a) {   // nobody to stab here: someone below the ledge to leap onto?
			auto* air = AirTarget(pc, true);
			if (air && FairGame(air, pc) && a_second)   // the high double kill's other one too
				if (auto* b = AirDualFindB(pc, air); b && IsEnemy(b, pc)) {
					bool unused2 = false;
					if (pc->HasLineOfSight(b, unused2))
						*a_second = b;
				}
			return air && FairGame(air, pc) ? air : nullptr;
		}
		if (!FairGame(a, pc))
			return nullptr;
		// the marker draws on top of everything (the target's own arms never hide it): only for one the player can see
		bool unused = false;
		if (!pc->HasLineOfSight(a, unused) && !IsLured(a))
			return nullptr;
		if (a_second)
			if (auto* b = DualFindB(pc, a, type); b && IsEnemy(b, pc)) {
				bool unused2 = false;
				if (pc->HasLineOfSight(b, unused2) || IsLured(b))
					*a_second = b;
			}
		return a;
	}

	// the marker onto this one (null: off), left as it is when it already is there
	void SetMarker(Marker& mk, RE::Actor* want, const char* a_name)
	{
		auto cur = mk.target.get();
		if (want == cur.get())
			return;
		DropMarker(mk);
		auto* root = want ? want->Get3D(false) : nullptr;
		auto* rootNode = root ? root->AsNode() : nullptr;
		if (!rootNode)
			return;
		// one left behind (lost track of across a load) would sit frozen on the body
		while (auto* old = rootNode->GetObjectByName(a_name))
			if (old->parent)
				old->parent->DetachChild(old);
			else
				break;
		if (auto* m = LoadModel("HiddenBlade\\target_mark.nif")) {
			m->name = a_name;
			rootNode->AttachChild(m, true);
			mk.node.reset(m);
			mk.target = want->GetHandle();
		}
	}

	void PoseMarker(Marker& mk);

	void UpdateMarker(RE::PlayerCharacter* pc, float delta)
	{
		g_mark.acc += delta;
		{
			std::scoped_lock lk(g_mx);
			if (!g_riposte.shown && g_now >= g_riposte.from && g_now <= g_riposte.until) {
				g_riposte.shown = true;
				g_markNow = true;
			}
		}
		if (g_markNow.exchange(false))
			g_mark.acc = 1e9f;
		if (g_mark.acc >= g_cfg.markerRescan) {
			g_mark.acc = 0.f;
			RE::Actor* second = nullptr;
			auto* want = MarkableTarget(pc, &second);
			SetMarker(g_mark, want, "HiddenBlade_Marker");
			SetMarker(g_mark2, second, "HiddenBlade_Marker2");
		}
		PoseMarker(g_mark);
		PoseMarker(g_mark2);
	}

	// facing the camera in front of its chest, every frame
	void PoseMarker(Marker& mk)
	{
		if (!mk.node)
			return;
		auto tp = mk.target.get();
		auto* target = tp.get();
		auto* parent = mk.node->parent;
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (!target || target->IsDead() || !target->Is3DLoaded() || !parent || !cam || !cam->cameraRoot) {
			DropMarker(mk);
			return;
		}
		auto* root = target->Get3D(false);
		auto* chest = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		if (!chest && root)
			chest = root->GetObjectByName("NPC Spine2");   // falmer: no [tags]
		RE::NiPoint3 c = chest ? chest->world.translate : target->GetPosition() + RE::NiPoint3{ 0.f, 0.f, 100.f };
		const RE::NiPoint3 eye = cam->cameraRoot->world.translate;
		RE::NiPoint3 toCam = eye - c;
		const float dist = toCam.Length();
		if (dist < 1.f)
			return;
		toCam = toCam * (1.f / dist);
		const RE::NiPoint3 pos = c + toCam * g_cfg.markerForward;
		// quad normal is local -Y: local +Y points away from the camera, local Z stays as close to world up as it can
		RE::NiPoint3 y = toCam * -1.f;
		RE::NiPoint3 z{ 0.f, 0.f, 1.f };
		z = z - y * y.Dot(z);
		if (z.SqrLength() < 1e-6f)
			z = { 0.f, 1.f, 0.f };
		z.Unitize();
		RE::NiPoint3 x = y.Cross(z);
		RE::NiMatrix3 w;
		w.entry[0][0] = x.x; w.entry[1][0] = x.y; w.entry[2][0] = x.z;
		w.entry[0][1] = y.x; w.entry[1][1] = y.y; w.entry[2][1] = y.z;
		w.entry[0][2] = z.x; w.entry[1][2] = z.y; w.entry[2][2] = z.z;
		const auto& pw = parent->world;
		const float ps = pw.scale > 1e-4f ? pw.scale : 1.f;
		auto& n = mk.node;
		n->local.rotate = pw.rotate.Transpose() * w;
		n->local.translate = (pw.rotate.Transpose() * (pos - pw.translate)) * (1.f / ps);
		n->local.scale = g_cfg.markerSize / 10.f / ps;
		if (auto* glow = n->GetObjectByName("HiddenBlade_TargetGlow"))   // the halo breathes a little
			glow->local.scale = 1.f + 0.12f * std::sin(static_cast<float>(g_now) * 3.5f);
		RE::NiUpdateData ud{};
		n->Update(ud);
	}

	// what PoseFingers left on the 1st-person hand this frame (under g_mx): the animation jobs run on worker threads and
	// the 1st-person skeleton is sometimes written again after our pose (the JellyFishFP fist with its offset joints
	// came back: twisted fingers) - the camera update (main thread, after the animation) puts it back
	struct HandSnap
	{
		bool          valid = false;
		RE::NiMatrix3 hand;
		RE::NiMatrix3 rot[15];
		RE::NiPoint3  pos[15];
	} g_snap1P[2];

	// the whistle key read straight off the keyboard state (Win32), beside the game's input events: a key sent by a pad
	// mapper may skip DirectInput or come and go within one frame (bit 0 = pressed since the last call)
	void PollWhistleKey()
	{
		static bool   down = false;
		static double at = 0.;
		if (!g_cfg.lure || g_cfg.whistleKey <= 0)   // 11-21 unbound
			return;
		const int vk = static_cast<int>(MapVirtualKeyW(static_cast<unsigned int>(g_cfg.whistleKey), 1));   // MAPVK_VSC_TO_VK
		if (!vk)
			return;
		const short st = GetAsyncKeyState(vk);
		const bool now = (st & 0x8000) != 0;
		const bool blip = !now && !down && (st & 1);   // down and up again between two frames
		if (now == down && !blip)
			return;
		DWORD pid = 0;
		if (auto* w = GetForegroundWindow())
			GetWindowThreadProcessId(w, &pid);
		auto* ui = RE::UI::GetSingleton();
		const bool usable = pid == GetCurrentProcessId() && ui && !ui->GameIsPaused() && !ui->IsMenuOpen(RE::Console::MENU_NAME);
		if (now) {
			down = true;
			at = g_now;
			HB_DEBUG("whistle key down (polled){}", usable ? "" : " - game not in front / paused / console");
			return;
		}
		const double held = blip ? 0. : g_now - at;
		down = false;
		HB_DEBUG("whistle key up (polled) after {:.2f} s{}{}", held, blip ? " (pressed and let go within a frame)" : "",
			usable ? "" : " - game not in front / paused / console");
		if (usable && held < g_cfg.whistleTap)
			g_whistleReq = true;   // the input event may ask too: Whistle's cooldown keeps it to one
	}

	// HB_LureQuest: stop -> start -> fill the aliases -> stop after fTime (main thread)
	void UpdateLure()
	{
		auto* q = g_lureQuest;
		if (!q)
			return;
		auto& r = g_lureRun;
		const auto held = [&] {   // the actors in aliases 1-8 right now
			std::vector<RE::NiPointer<RE::TESObjectREFR>> v;
			for (std::uint32_t i = 1; i <= 8; ++i)
				if (auto ref = q->GetAliasedRef(i).get(); ref && ref->Is(RE::FormType::ActorCharacter))
					v.push_back(ref);
			return v;
		};
		const auto reevaluate = [](const std::vector<RE::NiPointer<RE::TESObjectREFR>>& v) {
			for (auto& ref : v)
				if (auto* a = ref->As<RE::Actor>())
					a->EvaluatePackage(true, false);
		};
		const auto letGo = [&](const char* why) {
			auto spot = r.spot.get();
			if (!spot)
				spot = q->GetAliasedRef(0).get();
			auto was = held();
			if (spot)
				for (std::uint32_t i = 1; i <= 8; ++i)
					q->ForceRefIntoAlias(i, spot.get());
			reevaluate(was);
			if (!was.empty())
				SKSE::log::info("lure: {} back to their own AI ({})", was.size(), why);
			r.active = false;
		};
		RE::ActorHandle unlure;
		{
			std::scoped_lock lk(g_mx);
			unlure = std::exchange(g_unlure, RE::ActorHandle{});
			if (auto a = unlure.get())
				for (auto& l : g_lured)
					if (l.who.get().get() == a.get())
						l.until = g_now;   // no longer lured (its reach no longer applies)
		}
		if (auto a = unlure.get()) {
			// the lure package walked it to the spot and on: a paired idle was turned down on that side (refused nine
			// times over a lured one facing the player, the first try once it had turned away) - its own AI again
			auto spot = r.spot.get();
			if (!spot)
				spot = q->GetAliasedRef(0).get();
			for (std::uint32_t i = 1; i <= 8 && spot; ++i)
				if (q->GetAliasedRef(i).get().get() == a.get()) {
					q->ForceRefIntoAlias(i, spot.get());
					a->EvaluatePackage(true, false);
					SKSE::log::info("lure: {:08X} '{}' let go for the kill", a->GetFormID(), a->GetName());
				}
		}
		if (g_lureLoaded.exchange(false) && q->IsEnabled()) {
			r = {};
			r.spot = q->GetAliasedRef(0);
			letGo("a game was loaded");
		}
		if (r.fill) {
			if (!q->IsEnabled())
				q->Start();
			if (!q->IsEnabled() || q->IsStarting()) {
				if (g_now - r.at > 2.0) {
					SKSE::log::warn("lure: HB_LureQuest would not start");
					r.fill = false;
				}
				return;
			}
			r.fill = false;
			auto spot = r.spot.get();
			if (!spot)
				return;
			auto was = held();
			q->ForceRefIntoAlias(0, spot.get());
			std::uint32_t n = 1;
			for (auto& h : r.listeners)
				if (auto a = h.get(); a && !a->IsDead() && n <= 8) {
					q->ForceRefIntoAlias(n++, a.get());
					a->EvaluatePackage(true, false);
					SKSE::log::info("lure: {:08X} '{}' walks to the spot ({:.0f} away){}", a->GetFormID(), a->GetName(),
						a->GetPosition().GetDistance(spot->GetPosition()),
						q->GetAliasedRef(n - 1).get().get() == a.get() ? "" : " - NOT in the alias");
				}
			for (; n <= 8; ++n)
				q->ForceRefIntoAlias(n, spot.get());
			std::erase_if(was, [&](const RE::NiPointer<RE::TESObjectREFR>& ref) {
				return std::any_of(r.listeners.begin(), r.listeners.end(), [&](const RE::ActorHandle& h) { return h.get().get() == ref.get(); });
			});
			reevaluate(was);   // last whistle's listeners not called again
			r.active = true;
			r.at = g_now + g_cfg.lureTime;
			return;
		}
		if (r.active && g_now > r.at)
			letGo("fTime over");
	}

	// kill: the player is carried by SetPosition (IsMoving stays 0), not in combat, no weapon out - the air kill landed
	RE::TESGlobal* g_helloBlock = nullptr;
	bool           g_helloHeld = false;
	double         g_helloUntil = -1e9;
	constexpr double kHelloTail = 1.0;   // s after the kill: still on the victim, hello lines come right then

	void HoldHelloBlock(bool a_on)
	{
		if (!g_helloBlock || a_on == g_helloHeld)
			return;
		if (a_on) {
			if (g_helloBlock->value >= 1.f)   // one of theirs is on: it already holds it
				return;
			g_helloBlock->value += 1.f;
		} else
			g_helloBlock->value = (std::max)(0.f, g_helloBlock->value - 1.f);
		g_helloHeld = a_on;
	}

	// ---- Improved Camera first person: the kill seen from the head ---------------------------------------------------
	// IC 2126 in first person keeps the camera where the 1st-person skeleton has it and hangs the body under it: through a
	// third person through IC's own call (it then stays there), the kill plays as in third person; at the end back to
	constexpr std::uint32_t  kICStamp = 0x6AB838F7;
	using ICHeadBegin_t = float (*)(const char*, float, bool);
	using ICHeadEnd_t = void (*)(const char*);
	ICHeadBegin_t g_icBegin = nullptr;
	ICHeadEnd_t   g_icEnd = nullptr;
	struct ICView
	{
		int    state = 0;        // 0 off, 1 asked for the head view (IC Patch), 2 up
		double at = 0.;
		double wait = 0.;
		double joinedAt = 0.;
		bool   wasBusy = false;
	} g_icView;

	void FindIC()
	{
		if (auto* dll = GetModuleHandleA("ICPOVUnlock.dll")) {
			g_icBegin = reinterpret_cast<ICHeadBegin_t>(GetProcAddress(dll, "ICHead_BeginEx"));
			g_icEnd = reinterpret_cast<ICHeadEnd_t>(GetProcAddress(dll, "ICHead_End"));
		}
		SKSE::log::info("IC Patch head view: first-person kills {}", g_icBegin && g_icEnd ? "seen from the head" : "left as they are");
	}

	bool ICHeadAvailable()
	{
		return g_icBegin != nullptr;
	}

	bool ICViewWaiting()
	{
		if (g_icView.state != 1 && g_icView.state != 2)
			return false;
		auto* cam = RE::PlayerCamera::GetSingleton();
		return (g_icView.state == 1 || (cam && cam->IsInFirstPerson())) && g_now - g_icView.joinedAt < 0.3;
	}

	void UpdateICView(RE::PlayerCharacter* pc)
	{
		auto& v = g_icView;
		const bool busy = g_killActive || g_airBusy || g_airRun.state != 0 || g_flickCamOn;
		auto* cam = RE::PlayerCamera::GetSingleton();
		switch (v.state) {
		case 0:
			if (busy && !v.wasBusy && g_cfg.icHeadView && g_icBegin && cam && cam->IsInFirstPerson()) {
				const float wait = g_icBegin("HiddenBlade", 0.05f, false);
				if (wait >= 0.0f) {
					v.state = 1;
					v.at = v.joinedAt = g_now;
					v.wait = wait;
				}
			}
			break;
		case 1:
			if (!busy) {
				g_icEnd("HiddenBlade");
				v.state = 0;
			} else if (g_now - v.at >= v.wait) {
				v.state = 2;
				v.at = g_now;
			}
			break;
		case 2:
			if (!busy) {
				g_icEnd("HiddenBlade");
				v.state = 0;
			}
			break;
		}
		v.wasBusy = busy;
	}

	// why the arm cannot throw right now (the press is still taken: no jump out of a swing), nullptr = it can
	const char* ThrowBusy(RE::PlayerCharacter* pc)
	{
		auto* as = pc->AsActorState();
		const auto ws = as->GetWeaponState();
		if (g_killActive || g_airBusy || g_airRun.state != 0 || pc->IsInKillMove())
			return "a kill is playing";
		if (g_throw.clip >= 0)
			return "still throwing";
		if (GunBusy())
			return "the gun is up";
		if (ws != RE::WEAPON_STATE::kDrawn && ws != RE::WEAPON_STATE::kSheathed)
			return "drawing / sheathing";
		if (Attacking(pc))
			return "attacking";
		if (pc->WhoIsCasting() != 0)
			return "casting";
		if (as->IsStaggered() || as->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal)
			return "staggered / knocked";
		return nullptr;
	}

	// True Directional Movement's interface (RequestPluginAPI; slots checked by disassembly on the 2.2.7 Patch in use):
	// 2 bool GetTargetLockState(), 3 ActorHandle GetCurrentTarget() (returned through a pointer)
	RE::Actor* TdmLockedTarget()
	{
		static void* api = []() -> void* {
			auto* mod = GetModuleHandleA("TrueDirectionalMovement.dll");
			auto  req = mod ? reinterpret_cast<void* (*)(std::uint8_t)>(GetProcAddress(mod, "RequestPluginAPI")) : nullptr;
			void* r = req ? req(0) : nullptr;
			SKSE::log::info("throw: True Directional Movement API {}", r ? "found" : "not found");
			return r;
		}();
		if (!api)
			return nullptr;
		auto** vt = *reinterpret_cast<void***>(api);
		if (!reinterpret_cast<bool (*)(void*)>(vt[2])(api))
			return nullptr;
		RE::ActorHandle h;
		reinterpret_cast<RE::ActorHandle* (*)(void*, RE::ActorHandle*)>(vt[3])(api, &h);
		auto a = h.get();
		return a.get();
	}

	RE::NiPoint3 ChestOf(RE::Actor* a)
	{
		if (auto* root = a->Get3D())
			if (auto* n = root->GetObjectByName("NPC Spine2 [Spn2]"))
				return n->world.translate;
		auto p = a->GetPosition();
		p.z += a->GetHeight() * 0.7f;
		return p;
	}

	bool RayHit(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::NiPoint3& a_hit, bool* a_actor);

	// where it flies: the locked target's chest; else whoever is nearest the crosshair (within 12 degrees, 1800 units, in sight); else straight down the crosshair
	RE::NiPoint3 ThrowAim(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, RE::Actor*& a_target, const char*& a_how)
	{
		a_target = TdmLockedTarget();
		a_how = "TDM lock";
		if (a_target && !a_target->IsDead())
			return ChestOf(a_target);
		a_target = nullptr;
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		RE::NiPoint3 eye = a_from, fwd{ 0.f, 1.f, 0.f };
		if (root) {
			eye = root->world.translate;
			fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
		}
		float best = std::cos(12.f * 3.14159265f / 180.f);
		if (auto* pl = RE::ProcessLists::GetSingleton()) {
			for (auto& h : pl->highActorHandles) {
				auto ap = h.get();
				auto* a = ap.get();
				if (!a || a == pc || a->IsDead() || !a->Is3DLoaded())
					continue;
				auto to = ChestOf(a) - eye;
				const float dist = to.Length();
				if (dist < 1.f || dist > 1800.f)
					continue;
				const float c = to.Dot(fwd) / dist;
				bool los = false;
				if (c > best && pc->HasLineOfSight(a, los)) {
					best = c;
					a_target = a;
				}
			}
		}
		a_how = "crosshair";
		if (a_target)
			return ChestOf(a_target);
		// from the camera - from the hand (lower, more so crouched) that line passes under what the crosshair is on, nearer than 3000.
		// Now the point the crosshair really rests on (a ray from the camera), when it is ahead of the hand
		a_how = "no target";
		RE::NiPoint3 hit;
		if (RayHit(pc, eye, eye + fwd * 6000.f, hit, nullptr) && (hit - a_from).Dot(fwd) > 60.f) {
			a_how = "the crosshair's surface";
			return hit;
		}
		return eye + fwd * 6000.f;
	}

	float g_flyHitIn = -1.f;          // seconds until the knife's last stretch sounds, -1 = none (main thread)
	RE::NiPoint3 g_flyHitAt;

	// out of the hand, at the release frame. Main thread, not under g_mx.
	// A stuck arrow does not stop at the wall: where it ends up depends on the frame, so a blade could sink in out of sight. Each knife and needle is followed until it stops,
	// then put back by a ray along its flight: the tip this deep in the surface. On actors the game hangs it on a bone, those are left alone.
	constexpr float kThrowTipBack = 12.f;    // the *_proj.nif tips sit this far behind the origin (STUCK in bl_throw_nif.py)
	constexpr float kThrowTipDepth = 3.f;
	struct FlyingBlade
	{
		RE::ProjectileHandle h;
		int                  item = 0;
		RE::NiPoint3         dir, prev, last, want;
		double               born = 0., placedAt = 0.;
		bool                 moved = false, placed = false;
		int                  putBack = 0;
	};
	std::vector<FlyingBlade> g_flying;   // main thread

	void MoveStuck(RE::Projectile* p, const RE::NiPoint3& a_to)
	{
		const auto by = a_to - p->GetPosition();
		p->data.location = a_to;
		if (auto* root = p->Get3D()) {
			root->local.translate += by;
			RE::NiUpdateData ud{};
			root->Update(ud);
		}
	}

	void UpdateFlying(RE::PlayerCharacter* pc, float delta)
	{
		if (g_flying.empty() || delta <= 0.f)
			return;
		for (auto it = g_flying.begin(); it != g_flying.end();) {
			auto  pp = it->h.get();
			auto* p = pp.get();
			if (!p || g_now - it->born > 10.) {
				it = g_flying.erase(it);
				continue;
			}
			const auto now = p->GetPosition();
			if (it->placed) {
				if (now.GetDistance(it->want) > 1.f) {   // the game put it back
					MoveStuck(p, it->want);
					++it->putBack;
				}
				if (g_now - it->placedAt > 1.) {
					SKSE::log::info("throw stick: item {} stayed, moved back by the game {} times", it->item, it->putBack);
					it = g_flying.erase(it);
				} else {
					++it;
				}
				continue;
			}
			if (now.GetDistance(it->last) > 1.f) {   // in flight (the last of these steps is the one into the wall, so the ray starts a step before it)
				it->prev = it->last;
				it->last = now;
				it->moved = true;
				++it;
				continue;
			}
			if (!it->moved && g_now - it->born < 0.15) {   // not on its way yet
				++it;
				continue;
			}
			auto* cell = pc->GetParentCell();
			auto* world = cell ? cell->GetbhkWorld() : nullptr;
			const char* what = "no physics world";
			if (world) {
				const float sc = RE::bhkWorld::GetWorldScale();
				const auto  from = it->prev - it->dir * 5.f;
				const auto  to = now + it->dir * 40.f;
				RE::bhkPickData pick;
				pick.rayInput.from = RE::hkVector4(from.x * sc, from.y * sc, from.z * sc, 0.f);
				pick.rayInput.to = RE::hkVector4(to.x * sc, to.y * sc, to.z * sc, 0.f);
				RE::CFilter own{};
				pc->GetCollisionFilterInfo(own);
				pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
				world->PickObject(pick);
				what = "no surface on the ray";
				if (pick.rayOutput.HasHit()) {
					auto* ref = RE::TESHavokUtilities::FindCollidableRef(*pick.rayOutput.rootCollidable);
					if (ref && ref->As<RE::Actor>()) {
						what = "on an actor";
					} else {
						const auto hit = from + (to - from) * pick.rayOutput.hitFraction;
						it->want = hit + it->dir * (kThrowTipBack + kThrowTipDepth);
						const auto  off = now - it->want;
						const float along = off.x * it->dir.x + off.y * it->dir.y + off.z * it->dir.z;   // + = the game had it this much too deep
						SKSE::log::info("throw stick: item {} stopped at ({:.1f} {:.1f} {:.1f}), surface ({:.1f} {:.1f} {:.1f}) on {:08X}, {:+.1f} along the flight, {:.1f} aside, last step {:.1f}", it->item, now.x, now.y, now.z, hit.x, hit.y, hit.z,
							ref ? ref->GetFormID() : 0, along, std::sqrt(std::max(0.f, off.x * off.x + off.y * off.y + off.z * off.z - along * along)), it->last.GetDistance(it->prev));
						MoveStuck(p, it->want);
						it->placed = true;
						it->placedAt = g_now;
						++it;
						continue;
					}
				}
			}
			SKSE::log::info("throw stick: item {} stopped at ({:.1f} {:.1f} {:.1f}), left where it is: {}", it->item, now.x, now.y, now.z, what);
			it = g_flying.erase(it);
		}
	}

	// ---- trails, the aiming ring, the aimed smoke bomb (all main thread) ---------------------------------------------------------
	constexpr const char* kTrailNif[5] = { "HiddenBlade\\throw\\trail_knife.nif", "HiddenBlade\\throw\\trail_smoke.nif",
		"HiddenBlade\\throw\\trail_sleep.nif", "HiddenBlade\\throw\\trail_frenzy.nif", "HiddenBlade\\throw\\trail_shuriken.nif" };
	// where the trail starts on the flying model, along its -Y: the back end (bl_throw_nif.py: knife_proj -29.33..-12 (11-22 KNIFE_LEN 17.33: was -38..-12),
	// needle_proj -27.75..-12, the ball centred, 5.25 wide)
	constexpr float kTrailAt[5] = { -27.5f, -2.5f, -26.f, -26.f, -21.f };   // 11-21 the star: shuriken_proj -22.5..-12
	constexpr float kAimSeg = 54.f;        // aim_seg.nif's length (bl_fx_nif.py SEG)
	constexpr float kLobGravity = 980.f;   // the aimed bomb's arc is ours, not the engine's: a known gravity, so it lands where the ring is

	RE::NiMatrix3 Axes(const RE::NiPoint3& x, const RE::NiPoint3& y, const RE::NiPoint3& z)
	{
		RE::NiMatrix3 w;
		w.entry[0][0] = x.x; w.entry[1][0] = x.y; w.entry[2][0] = x.z;
		w.entry[0][1] = y.x; w.entry[1][1] = y.y; w.entry[2][1] = y.z;
		w.entry[0][2] = z.x; w.entry[1][2] = z.y; w.entry[2][2] = z.z;
		return w;
	}

	// an attached object's local transform for a world one
	void PlaceWorld(RE::NiAVObject* o, const RE::NiPoint3& a_pos, const RE::NiMatrix3& a_rot, float a_scale)
	{
		auto* parent = o->parent;
		if (!parent)
			return;
		const auto& pw = parent->world;
		const float ps = pw.scale > 1e-4f ? pw.scale : 1.f;
		const auto  rt = pw.rotate.Transpose();
		o->local.rotate = rt * a_rot;
		o->local.translate = (rt * (a_pos - pw.translate)) / ps;
		o->local.scale = a_scale / ps;
	}

	// the player's 3rd-person root is what the kill marker's way (on an actor's root) proves drawn, and Improved Camera draws that body in 1st person too
	RE::NiNode* WorldParent(RE::PlayerCharacter* pc)
	{
		if (auto* r = pc->Get3D(false); r && r->AsNode())
			return r->AsNode();
		auto* cell = pc->GetParentCell();
		auto* ld = cell ? cell->GetRuntimeData().loadedData : nullptr;
		return ld ? ld->cell3D.get() : nullptr;
	}

	// a ray as the line of sight sees the world, the player left out
	bool RayHit(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::NiPoint3& a_hit, bool* a_actor = nullptr)
	{
		auto* cell = pc->GetParentCell();
		auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world)
			return false;
		const float sc = RE::bhkWorld::GetWorldScale();
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(a_from.x * sc, a_from.y * sc, a_from.z * sc, 0.f);
		pick.rayInput.to = RE::hkVector4(a_to.x * sc, a_to.y * sc, a_to.z * sc, 0.f);
		RE::CFilter own{};
		pc->GetCollisionFilterInfo(own);
		pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
		world->PickObject(pick);
		if (!pick.rayOutput.HasHit())
			return false;
		a_hit = a_from + (a_to - a_from) * pick.rayOutput.hitFraction;
		if (a_actor) {
			auto* ref = pick.rayOutput.rootCollidable ? RE::TESHavokUtilities::FindCollidableRef(*pick.rayOutput.rootCollidable) : nullptr;
			*a_actor = ref && ref->As<RE::Actor>();
		}
		return true;
	}

	// a streak behind a knife or needle in flight, hung on the projectile's own model once it is clear of the hand, taken off when it stops
	// streak held: a blade in a body is that model moved onto a bone (the projectile itself gone, so nothing took the streak off), and a spell's missile changes its
	// model after launch (the streak stayed on the first one). Now the model it hangs on is held too (taking it off is always safe), a new model gets it moved over,
	// and it shrinks away the moment the flight stops (slowed to under a third of its speed: a wall, a body, the ground) or the projectile is gone
	constexpr float kTrailFade = 0.12f;
	struct Trail
	{
		RE::ProjectileHandle          h;
		int                           item = 0;
		RE::NiPointer<RE::NiAVObject> node;
		RE::NiPointer<RE::NiNode>     host;          // what it hangs on: held, so it cannot go away under it
		RE::NiPoint3                  from, last;
		double                        born = 0.;
		float                         top = 0.f;     // the fastest it went, units a second
		float                         fade = -1.f;   // seconds into the shrink, -1 = flying
		int                           rehung = 0;
		RE::NiPointer<RE::NiNode>     root;          // the projectile's model root whose parts are turned onto the flight (held)
		std::vector<std::pair<RE::NiPointer<RE::NiAVObject>, RE::NiTransform>> parts;   // its parts as the nif has them
		bool                          axisLogged = false;
	};
	std::vector<Trail> g_trails;

	void DropTrail(Trail& t)
	{
		if (t.node && t.host && t.node->parent == t.host.get())
			t.host->DetachChild(t.node.get());
		t.node.reset();
		t.host.reset();
	}

	void HangTrail(Trail& t, RE::NiNode* a_on)
	{
		if (t.node && t.host && t.node->parent == t.host.get())
			t.host->DetachChild(t.node.get());
		if (!t.node)
			t.node.reset(LoadModel(kTrailNif[t.item]));
		if (!t.node)
			return;
		t.node->local.translate = { 0.f, kTrailAt[t.item], 0.f };
		t.node->local.rotate = RE::NiMatrix3{};
		t.node->local.scale = 1.f;
		a_on->AttachChild(t.node.get(), true);
		t.host.reset(a_on);
		RE::NiUpdateData ud{};
		t.node->Update(ud);
	}

	void UpdateTrails(float delta)
	{
		if (delta <= 0.f)
			return;
		for (auto it = g_trails.begin(); it != g_trails.end();) {
			auto& t = *it;
			if (t.fade >= 0.f) {   // stopped: shrinking into the blade, then off
				t.fade += delta;
				if (t.fade >= kTrailFade || !t.node || !t.host || t.node->parent != t.host.get()) {
					DropTrail(t);
					it = g_trails.erase(it);
					continue;
				}
				t.node->local.scale = 1.f - t.fade / kTrailFade;
				RE::NiUpdateData ud{};
				t.node->Update(ud);
				++it;
				continue;
			}
			auto  pp = t.h.get();
			auto* p = pp.get();
			const auto stop = [&](const char* why) {
				SKSE::log::info("throw: item {} trail off after {:.2f} s ({}, top speed {:.0f}, moved to a new model {} times)", t.item, g_now - t.born, why, t.top, t.rehung);
				if (t.node && t.host && t.node->parent == t.host.get())
					t.fade = 0.f;
				else
					t.fade = kTrailFade;   // never hung, or not on its model any more: just gone
			};
			if (!p) {
				stop("projectile gone");
				++it;
				continue;
			}
			if (g_now - t.born > 6.) {
				stop("6 s");
				++it;
				continue;
			}
			const auto  now = p->GetPosition();
			const auto  step = now - t.last;
			const float speed = step.Length() / delta;
			t.last = now;
			if ((t.node || t.root) && t.top > 600.f && speed < t.top * 0.33f) {
				stop(fmt::format("slowed to {:.0f}", speed).c_str());
				++it;
				continue;
			}
			t.top = std::max(t.top, speed);
			auto* root = p->Get3D();
			auto* node = root ? root->AsNode() : nullptr;
			if (g_cfg.throwTrails && node && node != t.host.get() && (t.node || now.GetDistance(t.from) > 30.f)) {
				const bool first = !t.node;
				HangTrail(t, node);
				if (!t.node) {
					SKSE::log::warn("throw: {} not loaded, no trail", kTrailNif[t.item]);
					it = g_trails.erase(it);
					continue;
				}
				if (first)
					SKSE::log::info("throw: item {} trail on '{}' after {:.2f} s", t.item, node->name.c_str(), g_now - t.born);
				else
					++t.rehung;
			}
			// that way. Now laid along where it really goes, every frame: its +Y on the step it just made, its start that far back along it
			if (t.node && t.host && t.node->parent == t.host.get() && step.Length() > 0.5f) {
				auto y = step / step.Length();
				RE::NiPoint3 z{ 0.f, 0.f, 1.f };
				z = z - y * y.Dot(z);
				if (z.SqrLength() < 1e-6f)
					z = { 1.f, 0.f, 0.f };
				z.Unitize();
				const auto rt = t.host->world.rotate.Transpose();
				t.node->local.rotate = rt * Axes(y.Cross(z), y, z);
				t.node->local.translate = rt * (y * kTrailAt[t.item]);
				RE::NiUpdateData ud{};
				t.node->Update(ud);
			}
			// the same way every frame of the flight (the point, the nif's +Y, onto the step it made; up stays up); they stay as they were last when it stops
			if (node && node != t.root.get()) {
				t.root.reset(node);
				t.parts.clear();
				for (auto& ch : node->GetChildren())
					if (ch && ch.get() != t.node.get())
						t.parts.emplace_back(ch, ch->local);
			}
			if (t.root && step.Length() > 0.5f && !t.parts.empty()) {
				auto y = step / step.Length();
				RE::NiPoint3 z{ 0.f, 0.f, 1.f };
				z = z - y * y.Dot(z);
				if (z.SqrLength() < 1e-6f)
					z = { 1.f, 0.f, 0.f };
				z.Unitize();
				const auto rt = t.root->world.rotate.Transpose();
				const auto rw = Axes(y.Cross(z), y, z);
				if (!t.axisLogged) {
					t.axisLogged = true;
					const auto ld = rt * y;
					SKSE::log::info("throw: item {} flies along its node's ({:.2f} {:.2f} {:.2f}) - its {} part(s) turned onto it", t.item, ld.x, ld.y, ld.z, t.parts.size());
				}
				RE::NiUpdateData ud{};
				for (auto& [part, orig] : t.parts)
					if (part && part->parent == t.root.get()) {
						part->local.rotate = rt * rw * orig.rotate;
						part->local.translate = rt * (rw * orig.translate);
						part->Update(ud);
					}
			}
			++it;
		}
	}

	// the aimed bomb: a ball (with its trail) under the cell's node, flown by us along a parabola, a ray each frame; where the ray meets something it bursts
	struct LobBall
	{
		RE::NiPointer<RE::NiNode> node;
		RE::NiPoint3              pos, vel;
		double                    born = 0.;
	};
	std::vector<LobBall> g_lobs;

	void SmokeBurstAt(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at);

	void PoseLob(LobBall& b)
	{
		if (!b.node || !b.node->parent)
			return;
		auto        y = b.vel;
		const float l = y.Length();
		if (l < 1e-3f)
			return;
		y = y / l;
		RE::NiPoint3 z{ 0.f, 0.f, 1.f };
		z = z - y * y.Dot(z);
		if (z.SqrLength() < 1e-6f)
			z = { 1.f, 0.f, 0.f };
		z.Unitize();
		PlaceWorld(b.node.get(), b.pos, Axes(y.Cross(z), y, z), 1.f);
		RE::NiUpdateData ud{};
		b.node->Update(ud);
	}

	void LaunchLob(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to)
	{
		const auto  d = a_to - a_from;
		const float horiz = std::sqrt(d.x * d.x + d.y * d.y);
		float T = std::clamp(0.45f + horiz / 1600.f, 0.45f, 1.5f);   // flight time: a short lob near, a high one far
		// down a slope the arc went out flat and met the ground beside the player (11-06: aimed 1394 away and 1100 below, burst after 0.2 s): it always rises first
		while (d.z / T + 0.5f * kLobGravity * T < 250.f && T < 2.5f)
			T += 0.05f;
		LobBall b;
		b.pos = a_from;
		b.vel = { d.x / T, d.y / T, d.z / T + 0.5f * kLobGravity * T };
		b.born = g_now;
		auto* parent = WorldParent(pc);
		if (auto* m = parent ? LoadModel("HiddenBlade\\throw\\smoke_proj.nif") : nullptr) {
			if (g_cfg.throwTrails)
				if (auto* t = LoadModel(kTrailNif[1])) {
					t->local.translate = { 0.f, kTrailAt[1], 0.f };
					m->AttachChild(t, true);
				}
			parent->AttachChild(m, true);
			b.node.reset(m);
			PoseLob(b);
		}
		SKSE::log::info("throw: aimed smoke bomb from ({:.0f} {:.0f} {:.0f}) to ({:.0f} {:.0f} {:.0f}), {:.0f} away, {:.2f} s in the air, model {}", a_from.x, a_from.y, a_from.z, a_to.x, a_to.y, a_to.z,
			horiz, T, b.node != nullptr);
		g_lobs.push_back(std::move(b));
	}

	void UpdateLobs(RE::PlayerCharacter* pc, float delta)
	{
		if (delta <= 0.f)
			return;
		const float dt = std::min(delta, 0.05f);
		for (auto it = g_lobs.begin(); it != g_lobs.end();) {
			const RE::NiPoint3 next = it->pos + it->vel * dt + RE::NiPoint3{ 0.f, 0.f, -0.5f * kLobGravity * dt * dt };
			RE::NiPoint3 hit;
			bool         actor = false;
			const bool   landed = RayHit(pc, it->pos, next, hit, &actor);
			if (landed || g_now - it->born > 4.) {
				if (it->node && it->node->parent)
					it->node->parent->DetachChild(it->node.get());
				const auto at = landed ? hit : next;
				SKSE::log::info("throw: aimed smoke bomb {} after {:.2f} s at ({:.0f} {:.0f} {:.0f})", landed ? (actor ? "hit someone" : "landed") : "timed out", g_now - it->born, at.x, at.y, at.z);
				SmokeBurstAt(pc, at + RE::NiPoint3{ 0.f, 0.f, 4.f });
				it = g_lobs.erase(it);
				continue;
			}
			it->vel.z -= kLobGravity * dt;
			it->pos = next;
			PoseLob(*it);
			++it;
		}
	}

	// the range on the ground while Y is held: a loop of short pieces round the landing point, each laid on the ground under it, and a dot in the middle
	struct AimRing
	{
		RE::NiPointer<RE::NiNode>                  root;
		std::vector<RE::NiPointer<RE::NiAVObject>> segs;
		RE::NiPointer<RE::NiAVObject>              dot;
		RE::NiPoint3                               target;
		bool                                       valid = false;
	} g_aim;

	void HideAim()
	{
		if (g_aim.root && g_aim.root->parent)
			g_aim.root->parent->DetachChild(g_aim.root.get());
		g_aim.root.reset();
		g_aim.segs.clear();
		g_aim.dot.reset();
	}

	bool GroundUnder(RE::PlayerCharacter* pc, const RE::NiPoint3& a_p, float a_up, float a_down, RE::NiPoint3& a_out)
	{
		return RayHit(pc, a_p + RE::NiPoint3{ 0.f, 0.f, a_up }, a_p - RE::NiPoint3{ 0.f, 0.f, a_down }, a_out);
	}

	// where the aimed bomb comes down: where the crosshair's line meets something, no farther than fSmokeRange from the player (beyond: the ground at the range along it)
	bool AimPoint(RE::PlayerCharacter* pc, RE::NiPoint3& a_out)
	{
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		if (!root)
			return false;
		const auto  eye = root->world.translate;
		const auto  fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
		const auto  me = pc->GetPosition();
		const float R = g_cfg.throwSmokeRange;
		const auto  flat = [&](const RE::NiPoint3& p) { return std::sqrt((p.x - me.x) * (p.x - me.x) + (p.y - me.y) * (p.y - me.y)); };
		const float reach = R + eye.GetDistance(me) + 300.f;
		RE::NiPoint3 hit;
		const bool   got = RayHit(pc, eye, eye + fwd * reach, hit);
		if (got && flat(hit) <= R) {
			a_out = hit;
			return true;
		}
		const auto  beyond = got ? hit : eye + fwd * reach;
		const float fh = flat(beyond);
		if (fh < 1.f)
			return false;
		const float hz = std::sqrt(fwd.x * fwd.x + fwd.y * fwd.y);
		RE::NiPoint3 q{ me.x + (beyond.x - me.x) / fh * R, me.y + (beyond.y - me.y) / fh * R, 0.f };
		q.z = std::clamp(eye.z + fwd.z * (R / std::max(hz, 0.2f)), me.z - 2000.f, eye.z + 300.f);
		return GroundUnder(pc, q, 150.f, 2500.f, a_out);
	}

	void ShowAim(RE::PlayerCharacter* pc, const RE::NiPoint3& c)
	{
		auto* parent = WorldParent(pc);
		if (!parent) {
			HideAim();
			return;
		}
		const float R = g_cfg.throwSmokeRadius;
		const int   N = std::clamp(static_cast<int>(std::round(2.f * 3.14159265f * R / (kAimSeg - 4.f))), 12, 96);
		if (!g_aim.root || g_aim.root->parent != parent || static_cast<int>(g_aim.segs.size()) != N) {
			HideAim();
			auto* root = RE::NiNode::Create(0);
			if (!root)
				return;
			root->name = "HiddenBlade_AimRing";
			parent->AttachChild(root, true);
			g_aim.root.reset(root);
			for (int k = 0; k < N; ++k)
				if (auto* s = LoadModel("HiddenBlade\\throw\\aim_seg.nif")) {
					root->AttachChild(s, true);
					g_aim.segs.emplace_back(s);
				}
			if (auto* d = LoadModel("HiddenBlade\\throw\\aim_dot.nif")) {
				root->AttachChild(d, true);
				g_aim.dot.reset(d);
			}
			if (static_cast<int>(g_aim.segs.size()) != N) {
				SKSE::log::warn("throw: aim_seg.nif not loaded, no ring");
				HideAim();
				return;
			}
			SKSE::log::info("throw: aim ring of {} pieces, radius {:.0f} (fSmokeRadius), dot {}, under '{}', at ({:.0f} {:.0f} {:.0f})", N, R, g_aim.dot != nullptr,
				parent->name.c_str(), c.x, c.y, c.z);
		}
		PlaceWorld(g_aim.root.get(), { 0.f, 0.f, 0.f }, RE::NiMatrix3{}, 1.f);   // the ring's own node at the world's origin: its pieces are placed in world terms
		std::vector<RE::NiPoint3> p(N + 1);
		for (int k = 0; k < N; ++k) {
			const float a = 2.f * 3.14159265f * static_cast<float>(k) / static_cast<float>(N);
			const RE::NiPoint3 at{ c.x + R * std::cos(a), c.y + R * std::sin(a), c.z };
			if (!GroundUnder(pc, at, 120.f, 260.f, p[k]))
				p[k] = at;
		}
		p[N] = p[0];
		const RE::NiPoint3 up{ 0.f, 0.f, 1.f };
		for (int k = 0; k < N; ++k) {
			auto        x = p[k + 1] - p[k];
			const float len = x.Length();
			if (len < 1e-3f)
				continue;
			x = x / len;
			auto z = up - x * x.Dot(up);
			if (z.SqrLength() < 1e-6f)
				z = { 0.f, 1.f, 0.f };
			z.Unitize();
			// a hair over the ground, a little longer than the gap so the pieces meet
			PlaceWorld(g_aim.segs[k].get(), p[k] + z * 2.5f - x * 2.f, Axes(x, z.Cross(x), z), (len + 4.f) / kAimSeg);
		}
		if (g_aim.dot)
			PlaceWorld(g_aim.dot.get(), c + up * 3.f, RE::NiMatrix3{}, 1.f);
		RE::NiUpdateData ud{};
		g_aim.root->Update(ud);
	}

	// the knife as a dagger of the player's: scaled by One-Handed the way a weapon is, Armsman, on a sneak attack a dagger's multiplier with Backstab and Assassin's Blade, then the wind-up and the armor
	float KnifeDamage(RE::PlayerCharacter* pc, RE::Actor* a_target, float a_charge, bool a_sneak, bool a_blocked, float* a_sneakMult)
	{
		auto* av = pc->AsActorValueOwner();
		float v = g_cfg.throwKnifeDamage * (1.f + av->GetActorValue(RE::ActorValue::kOneHanded) * g_cfg.knifeOneHanded) *
		          (1.f + av->GetActorValue(RE::ActorValue::kSneak) * g_cfg.knifeSneakSkill);   // 11-11: Sneak as well
		auto* dagger = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x01397E);   // IronDagger: what the perks' weapon conditions look at
		if (dagger)
			RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModAttackDamage, pc, dagger, a_target, &v);
		*a_sneakMult = 1.f;
		if (a_sneak) {
			auto* gs = RE::GameSettingCollection::GetSingleton();
			auto* s = gs ? gs->GetSetting("fCombatSneak1HDaggerMult") : nullptr;
			*a_sneakMult = s ? s->GetFloat() : 3.f;
			if (dagger)
				RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSneakAttackMult, pc, dagger, a_target, a_sneakMult);
			v *= *a_sneakMult;
		}
		v *= g_cfg.throwKnifeTap + (std::max(g_cfg.throwChargeMult, g_cfg.throwKnifeTap) - g_cfg.throwKnifeTap) * a_charge;   // no wind-up .. a full one
		v *= 1.f - std::clamp(a_target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDamageResist) * 0.0012f, 0.f, 0.8f);
		return a_blocked ? v * 0.3f : v;
	}

	struct Star
	{
		RE::ProjectileHandle h;
		RE::NiPoint3         last;
		double               born, movedAt;
		bool                 hit;   // it hit someone (HitSink)
	};
	std::vector<Star> g_stars;   // under g_mx
	std::atomic<double> g_throwShotAt{ -1e9 };   // 11-22 the last throwable out (ThrowLaunch: knife, smoke bomb, needles, star; set just before the launch): its noise muted (MuteNoise, any thread)
	void LureAt(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at, float a_range, int a_max, bool a_whistle);

	void StarsUpdate(RE::PlayerCharacter* pc)
	{
		std::vector<RE::NiPoint3> lures;
		{
			std::scoped_lock lk(g_mx);
			for (auto it = g_stars.begin(); it != g_stars.end();) {
				auto p = it->h.get();
				bool landed = !p;
				if (p) {
					const auto at = p->GetPosition();
					if (at.GetDistance(it->last) > 1.f) {
						it->last = at;
						it->movedAt = g_now;
					} else if (g_now - it->born > 0.15 && g_now - it->movedAt > 0.25)
						landed = true;   // stuck in something (11-22 QA: any movement at all counts; slow motion is not landing)
				}
				if (landed || g_now - it->born > 4.) {
					if (!it->hit)
						lures.push_back(it->last);
					const auto h = it->h;   // 11-22 QA
					std::erase_if(g_thrownQ, [&](const Thrown& q) { return q.item == 4 && q.proj == h; });
					SKSE::log::info("throw: the star {} at ({:.0f} {:.0f} {:.0f}) after {:.2f} s{}", it->hit ? "hit someone" : "landed", it->last.x, it->last.y, it->last.z,
						g_now - it->born, it->hit ? "" : " - a noise there");
					it = g_stars.erase(it);
				} else
					++it;
			}
		}
		for (auto at : lures)
			if (g_cfg.starLureRange > 0.f && g_cfg.starLureCount > 0) {
				RE::NiPoint3 hit;   // 11-22 QA: stuck high in a wall: the spot on the ground under it
				if (RayHit(pc, at + RE::NiPoint3{ 0.f, 0.f, 10.f }, at - RE::NiPoint3{ 0.f, 0.f, 3000.f }, hit, nullptr))
					at = hit;
				LureAt(pc, at, g_cfg.starLureRange, g_cfg.starLureCount, false);
			}
	}

	RE::ProjectileHandle ThrowLaunch(RE::PlayerCharacter* pc, int a_item, const RE::NiPoint3& a_from, float a_charge, const RE::NiPoint3* a_aim = nullptr,
		RE::Actor* a_sure = nullptr, double a_expire = 0.)
	{
		const int k = a_item == 0 ? 0 : a_item == 2 ? 1 : a_item == 3 ? 2 : a_item == 4 ? 4 : 3;
		if (!g_throwBow || !g_throwAmmo[k]) {
			SKSE::log::warn("throw: forms missing, nothing launched");
			return {};
		}
		RE::Actor*  target = nullptr;
		const char* how = "";
		auto        feet = pc->GetPosition();
		const float yaw = pc->GetAngleZ();
		feet += RE::NiPoint3{ std::sin(yaw), std::cos(yaw), 0.f } * 30.f;
		if (a_item == 1)
			how = "at the feet";
		const auto  aim = a_item == 1 ? feet : a_aim ? *a_aim : ThrowAim(pc, a_from, target, how);
		auto        dir = aim - a_from;
		const float dist = dir.Length();
		RE::Projectile::ProjectileRot rot{ std::atan2(-dir.z, std::sqrt(dir.x * dir.x + dir.y * dir.y)), std::atan2(dir.x, dir.y) };
		RE::ProjectileHandle h;
		const bool needle = a_item == 2 || a_item == 3;
		g_throwShotAt = g_now;
		if (needle)
			RE::Projectile::LaunchSpell(&h, pc, g_needleSpell[a_item - 2], a_from, rot);
		else {
			RE::Projectile::LaunchArrow(&h, pc, g_throwAmmo[k], g_throwBow, a_from, rot);
			if (a_item != 1)   // (the smoke bomb's short drop stays one)
				FlyStraight(h, kThrowFlySpeed);
		}
		auto p = h.get();
		if (p && needle)
			p->GetProjectileRuntimeData().power = 1.f + (g_cfg.throwChargeMult - 1.f) * a_charge;
		if (p && a_item != 1) {   // followed for the model's turn onto the flight; the streak only with bTrails
			Trail t;
			t.h = h;
			t.item = a_item;
			t.from = t.last = a_from;
			t.born = g_now;
			g_trails.push_back(t);
		}
		if (p && a_item == 0 && dist > 0.f) {
			FlyingBlade f;
			f.h = h;
			f.item = a_item;
			f.dir = dir / dist;
			f.prev = f.last = a_from;
			f.born = g_now;
			g_flying.push_back(f);
		}
		SKSE::log::info("throw: launched item {} charge {:.2f} from ({:.0f} {:.0f} {:.0f}) angles ({:.3f} {:.3f}), {} {:08X} '{}', {:.0f} away, projectile {}", a_item, a_charge, a_from.x, a_from.y, a_from.z, rot.x, rot.z,
			how, target ? target->GetFormID() : 0, target ? target->GetName() : "", dist, p ? "made" : "NOT made");
		{
			std::scoped_lock lk(g_mx);
			if (a_item == 0 || a_item == 4) {   // 11-21 the star's hit is told from the knife's by this
				g_thrownQ.push_back({ a_item, a_charge, g_now, a_sure != nullptr, a_sure ? a_sure->GetHandle() : RE::ActorHandle{}, a_expire, h });
				if (g_thrownQ.size() > 16)
					g_thrownQ.erase(g_thrownQ.begin());
			}
		}
		if (p && a_item == 4) {   // 11-21 followed to where it lands: no one hit there = a noise that draws the nearest (StarsUpdate)
			std::scoped_lock lk(g_mx);
			g_stars.push_back({ h, a_from, g_now, g_now, false });
		}
		// the knife's "flight into the hit" sound runs 0.44 s and ends on the hit
		if (a_item == 0 && target) {
			g_flyHitAt = aim;
			g_flyHitIn = std::max(0.f, dist / 3600.f - 0.3f);
		}
		return h;
	}

	// the item's model on the right hand, both skeletons. Under g_mx, main thread.
	// weapon's own model as well now, found the sure way: the biped slots (both skeletons) holding what the right hand has equipped. Main thread
	std::vector<RE::NiPointer<RE::NiAVObject>> g_hiddenWeapon;
	bool                                       g_weaponHidden = false;

	void HideDrawnWeapon(RE::PlayerCharacter* pc, bool a_hide)
	{
		if (a_hide == g_weaponHidden)
			return;
		g_weaponHidden = a_hide;
		if (!a_hide) {
			for (auto& o : g_hiddenWeapon)
				if (o)
					o->SetAppCulled(false);
			g_hiddenWeapon.clear();
			return;
		}
		auto* right = pc->GetEquippedObject(false);
		std::string seen;
		for (const bool fp : { false, true }) {
			const auto& biped = pc->GetBiped(fp);
			if (!biped || !right)
				continue;
			for (auto& slot : biped->objects)
				if (slot.item == right && slot.partClone && !slot.partClone->GetAppCulled()) {
					slot.partClone->SetAppCulled(true);
					g_hiddenWeapon.emplace_back(slot.partClone);
					auto* par = slot.partClone->parent;
					seen += fmt::format(" [{} '{}' under '{}']", fp ? "1st" : "3rd", slot.partClone->name.c_str(), par ? par->name.c_str() : "-");
				}
		}
		SKSE::log::info("throw: right-hand weapon {:08X} hidden:{}", right ? right->GetFormID() : 0, seen.empty() ? std::string(" nothing found in the biped") : seen);
	}

	void HoldThrowItem(int a_item)
	{
		constexpr const char* kNif[5] = { "HiddenBlade\\throw\\knife.nif", "HiddenBlade\\throw\\smoke.nif",
			"HiddenBlade\\throw\\needle_sleep.nif", "HiddenBlade\\throw\\needle_frenzy.nif", "HiddenBlade\\throw\\shuriken.nif" };
		// 11-21 the star held as the knife is (throw_pose.inc's tables are the four the clips were made for), its middle 2.5 in
		const int   pose = a_item == 4 ? 0 : a_item;
		const float gripY = a_item == 4 ? 2.5f : kThrowGripY[pose];
		const bool leftArm = g_throw.clip == kClipFlickL;   // 11-11 the backhand flick: the knife in the left hand (kFlickHold, the right's place mirrored)
		for (int r = 0; r < 2; ++r) {
			auto* hand = g_nodes.hand[r][leftArm ? kL : kR].get();
			auto* node = hand ? hand->AsNode() : nullptr;
			auto* m = node ? LoadModel(kNif[a_item]) : nullptr;
			if (!m) {
				if (node)
					SKSE::log::warn("throw: model {} not loaded", kNif[a_item]);
				continue;
			}
			// a blade sits where the game puts any one-handed weapon: the WEAPON node of this skeleton (the node itself is culled meanwhile, so the model hangs on the hand
			// at the same place, at its scale: the female 3rd-person hand is scaled 0.85). The ball has its own place, at full size
			auto* w = g_nodes.throwWeapon[r].get();
			bool  underHand = false;
			for (auto* o = w; o; o = o->parent)
				if (o == hand)
					underHand = true;
			RE::NiTransform t;
			if (leftArm) {
				const auto& h = kFlickHold[r];
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j)
						t.rotate.entry[i][j] = h.rotate[i * 3 + j];
				t.translate = { h.translate[0], h.translate[1], h.translate[2] };
				t.scale = hand->local.scale > 0.01f ? 1.f / hand->local.scale : 1.f;
			} else if ((a_item == 0 && !g_throw.flick) || a_item == 4) {
				// one of its points, the rest out past the fingers (kPinchHold / kStarHold, pinch_pose.py): the item's k*At at the pinch point, at its own size
				const bool  star = a_item == 4;
				const auto& h = star ? kStarHold[r] : kPinchHold[r];
				const float at = star ? kStarAt[r] : kPinchAt[r];
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j)
						t.rotate.entry[i][j] = h.rotate[i * 3 + j];
				t.scale = hand->local.scale > 0.01f ? 1.f / hand->local.scale : 1.f;
				t.translate = RE::NiPoint3{ h.translate[0], h.translate[1], h.translate[2] } - (t.rotate * RE::NiPoint3{ 0.f, at, 0.f }) * t.scale;
			} else if (a_item != 1 && underHand) {
				t = ModelOf(w, hand);
				t.translate += (t.rotate * RE::NiPoint3{ 0.f, -gripY, 0.f }) * t.scale;
			} else {
				const auto& h = kThrowHold[r][pose];
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j)
						t.rotate.entry[i][j] = h.rotate[i * 3 + j];
				t.translate = { h.translate[0], h.translate[1], h.translate[2] };
				t.scale = hand->local.scale > 0.01f ? 1.f / hand->local.scale : 1.f;
			}
			m->local = t;
			SKSE::log::info("throw: item {} on the {} hand at ({:.2f} {:.2f} {:.2f}) scale {:.3f} (hand scale {:.3f}, weapon node {})", a_item, r ? "1st-person" : "3rd-person",
				t.translate.x, t.translate.y, t.translate.z, t.scale, hand->world.scale, underHand ? "under the hand" : "not found");
			node->AttachChild(m, true);
			RE::NiUpdateData ud{};
			m->Update(ud);
			g_throw.held[r].reset(m);
		}
	}

	void DropThrowItem()
	{
		for (auto& h : g_throw.held) {
			if (h && h->parent)
				h->parent->DetachChild(h.get());
			h.reset();
		}
	}

	float  g_smokeIn = -1.f;      // seconds until the bomb goes off, -1 = none (main thread)
	double g_smokePress = -1.;    // when Y went down for a smoke bomb not yet told a tap from a hold, -1 = none (main thread)

	// the smoke bomb is down: the effect and the hazard (0x90A chain), the sounds, the cloud as the DLL knows it
	void SmokeCloudAt(const RE::NiPoint3& pos);

	// 11-06: the smoke you see is a movable static now (HB_SmokeFX: only the particle nif, no collision), placed here and deleted again by the DLL - no explosion and
	// no hazard: their references (10 s, like the cloud) turned every killmove in the cloud down, and the first try after they were gone went through. A bare
	constexpr const char* kSmokeNif = "HiddenBlade\\throw\\fxsmoke.nif";
	struct SmokeFxRef
	{
		RE::ObjectRefHandle ref;
		double              until = 0.;      // the cloud's end: the smoke stops coming
		double              deleteAt = -1.;  // then gone, once it has thinned out
		float               alpha = 0.f;     // the smoke's opacity, 0 = not smoke (the shot's light)
		double              born = 0.;
		RE::NiAVObject*     owned = nullptr; // the 3D whose materials are its own (only compared)
	};
	constexpr double kSmokeThin = 4.0;   // s from the cloud's end to the object deleted

	// 11-09 the "smoke" is four billboards with a scrolling fog texture: no particles, no emitters (StopEmitters found 0, and the smoke vanished at its end). What thins or thickens it is the alpha
	// of its effect material. The material is shared with every other copy of the model (the same smoke placed in the world, the other puffs): a_own gives this copy its own first.
	// Alpha over 1 is fine: it multiplies the fog texture's (mean about 0.25)
	int FxSetAlpha(RE::NiAVObject* a_root, float a_alpha, bool a_own)
	{
		int n = 0;
		if (!a_root)
			return 0;
		RE::BSVisit::TraverseScenegraphGeometries(a_root, [&](RE::BSGeometry* g) {
			auto* fx = netimmerse_cast<RE::BSEffectShaderProperty*>(g->GetGeometryRuntimeData().shaderProperty.get());
			auto* mat = fx ? static_cast<RE::BSEffectShaderMaterial*>(fx->material) : nullptr;
			if (mat) {
				if (a_own) {
					auto* copy = static_cast<RE::BSEffectShaderMaterial*>(mat->Create());
					copy->CopyMembers(mat);
					fx->SetMaterial(copy, true);   // true: the property makes a unique one of its own from this
					copy->~BSEffectShaderMaterial();
					RE::free(copy);
					mat = static_cast<RE::BSEffectShaderMaterial*>(fx->material);
				}
				mat->baseColor.alpha = a_alpha;
				++n;
			}
			return RE::BSVisit::BSVisitControl::kContinue;
		});
		return n;
	}
	std::vector<SmokeFxRef> g_smokeFxRefs;   // main thread

	bool SmokeVisual(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at)
	{
		auto* cell = pc->GetParentCell();
		auto* dh = RE::TESDataHandler::GetSingleton();
		bool  placed = false;
		for (int i = 0; i < 2 && g_smokeFx && dh && cell; ++i) {
			const RE::NiPoint3 at = a_at + RE::NiPoint3{ 0.f, 0.f, i == 0 ? 0.f : 20.f };
			auto h = dh->CreateReferenceAtLocation(g_smokeFx, at, RE::NiPoint3{}, cell, pc->GetWorldspace(), nullptr, nullptr, RE::ObjectRefHandle(), false, true);
			if (auto r = h.get()) {
				r->GetReferenceRuntimeData().refScale = static_cast<std::uint16_t>(i == 0 ? 100 : 62);
				g_smokeFxRefs.push_back({ h, g_now + g_cfg.throwSmokeTime, -1., g_cfg.throwSmokeDensity * (i == 0 ? 1.f : 0.75f), g_now, nullptr });
				placed = true;
			}
		}
		if (placed)
			return true;
		SKSE::log::warn("throw: the smoke object was not placed (form {}) - a particle effect instead", g_smokeFx != nullptr);
		return cell && RE::BSTempEffectParticle::Spawn(cell, g_cfg.throwSmokeTime + 1.5f, kSmokeNif, RE::NiPoint3{}, a_at, 1.f, 7, nullptr);
	}

	void UpdateSmokeFx()
	{
		const auto smooth = [](float x) {
			x = std::clamp(x, 0.f, 1.f);
			return x * x * (3.f - 2.f * x);
		};
		for (auto it = g_smokeFxRefs.begin(); it != g_smokeFxRefs.end();) {
			auto r = it->ref.get();
			if (it->alpha > 0.f && r)
				if (auto* o = r->Get3D()) {   // billows up, thins out
					float a = it->alpha * smooth(static_cast<float>(g_now - it->born) / 0.5f);
					if (it->deleteAt >= 0.)
						a *= smooth(static_cast<float>((it->deleteAt - g_now) / kSmokeThin));
					FxSetAlpha(o, a, o != it->owned);
					it->owned = o;
				}
			if (g_now < it->until) {
				++it;
				continue;
			}
			if (it->deleteAt < 0.) {   // the cloud is over: a few seconds to thin out
				it->deleteAt = g_now + (it->alpha > 0.f ? kSmokeThin : 0.);
				++it;
				continue;
			}
			if (g_now < it->deleteAt) {
				++it;
				continue;
			}
			if (r) {
				r->Disable();
				r->SetDelete(true);
			}
			it = g_smokeFxRefs.erase(it);
		}
	}

	void SmokeBurst(RE::PlayerCharacter* pc)
	{
		auto pos = pc->GetPosition();
		const float yaw = pc->GetAngleZ();
		pos += RE::NiPoint3{ std::sin(yaw), std::cos(yaw), 0.f } * 30.f;
		SmokeVisual(pc, pos);
		SmokeCloudAt(pos);
	}

	// the aimed one, wherever it came down
	void SmokeBurstAt(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at)
	{
		SmokeVisual(pc, a_at);
		SmokeCloudAt(a_at);
	}

	void SmokeCloudAt(const RE::NiPoint3& pos)
	{
		Play(g_sndSmokeBurst, nullptr, &pos);
		Play(g_sndSmokeHiss, nullptr, &pos);
		std::vector<RE::NiPointer<RE::Actor>> uncalm;   // the last cloud's calm off (whoever stands in this one is calmed again)
		{
			std::scoped_lock lk(g_mx);
			for (auto& c : g_smoke.choked)
				if (auto ap = c.who.get(); ap && c.calmed && !ap->IsDead())
					uncalm.push_back(ap);
		}
		for (auto& a : uncalm)
			ChokeCalm(a.get(), false);
		std::scoped_lock lk(g_mx);
		ReleaseChoked(true, "a new cloud");   // whoever stands in this one is caught again on the first scan
		g_smoke.pos = pos;
		g_smoke.until = g_now + g_cfg.throwSmokeTime;
		g_smoke.nextScan = 0.;
		SKSE::log::info("throw: smoke at ({:.0f} {:.0f} {:.0f}) for {:.1f} s (particle effect, no explosion / hazard)", pos.x, pos.y, pos.z, g_cfg.throwSmokeTime);
	}

	// and they came after the player - out of the cloud, so no longer lured, and the kill refused them as hunting the player). Each on a clock of its own
	void UpdateSmoke(RE::PlayerCharacter* pc)
	{
		static std::mt19937 rng{ std::random_device{}() };
		// the cough idle is 9.17 s long (nurelion_uncontrollable cough.hkx): the next one only as it ends - every 3 s it was started over mid-fit
		std::uniform_real_distribution<double> firstIn(0.1, 0.7), nextIn(9.2, 9.8);
		RE::NiPoint3 at;
		UpdateSmokeFx();
		struct Back
		{
			RE::NiPointer<RE::Actor> a;
			bool                     fight, graph;
		};
		std::vector<Back> back;
		{
			std::scoped_lock lk(g_mx);
			if (g_now > g_smoke.until && !g_smoke.choked.empty()) {
				// the hazard back then), nothing put them back on the player. Those hostile when caught, alive and not in a kill: after the player now.
				// combat were sent at the player; one the StopCombat had not taken (still in it, its graph in the cough, weapon state off) was left so.
				// Every one it held now goes through RestoreAI: out of the cough, the weapon state to match its graph, its packages, combat, drawn
				for (auto& c : g_smoke.choked) {
					auto ap = c.who.get();
					if (ap && !ap->IsDead() && ap->Is3DLoaded() && !ap->IsInKillMove())
						back.push_back({ ap, c.hostile || ap->IsHostileToActor(pc), c.stage > 0 || c.calmed });
				}
				ReleaseChoked(true, "the smoke is gone");
			}
		}
		for (auto& b : back)
			RestoreAI(b.a.get(), pc, b.fight, b.graph, "the smoke is gone");
		{
			std::scoped_lock lk(g_mx);
			if (g_now > g_smoke.until)
				return;
			if (g_now < g_smoke.nextScan)
				return;
			g_smoke.nextScan = g_now + 0.1;
			at = g_smoke.pos;
		}
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		for (auto& h : pl->highActorHandles) {   // newcomers
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || IsFriend(a) || a->IsInKillMove() || (g_kwNPC && !a->HasKeyword(g_kwNPC)) ||
				a->GetPosition().GetDistance(at) > g_cfg.throwSmokeRadius)
				continue;
			std::scoped_lock lk(g_mx);
			const auto me = a->GetHandle();
			if (std::none_of(g_smoke.choked.begin(), g_smoke.choked.end(), [&](const Choke& c) { return c.who == me; })) {
				Choke c;
				c.who = me;
				c.nextCough = g_now + firstIn(rng);
				c.hostile = a->IsHostileToActor(pc) || (a->IsInCombat() && a->GetActorRuntimeData().currentCombatTarget.get().get() == pc);
				g_smoke.choked.push_back(c);
				SKSE::log::info("throw: {:08X} '{}' caught in the smoke ({:.0f} from its middle){}", a->GetFormID(), a->GetName(), a->GetPosition().GetDistance(at),
					a->IsInCombat() ? ", in combat" : "");
			}
		}
		std::vector<RE::NiPointer<RE::Actor>> stop, cough, calm, sheathe, still;
		{
			std::scoped_lock lk(g_mx);
			for (auto& c : g_smoke.choked) {
				if (c.freed && c.freedAt >= 0. && g_now - c.freedAt > 2.0 && !g_killActive) {
					// let go for a kill that never started (the press given up): still in the cloud, held again
					auto ap = c.who.get();
					c.freedAt = -1.;
					if (ap && !ap->IsDead() && ap->Is3DLoaded() && !ap->IsInKillMove() && ap->GetPosition().GetDistance(at) <= g_cfg.throwSmokeRadius + 60.f) {
						c.freed = false;
						c.calmed = false;   // its calm was taken off for the kill: again
						c.stage = 0;        // and its AI is on again: weapon away, still, cough
						SKSE::log::info("throw: {:08X} '{}' held in the smoke again (no kill came of it)", ap->GetFormID(), ap->GetName());
					}
				}
				if (c.freed)
					continue;
				auto ap = c.who.get();
				if (!ap || ap->IsDead() || !ap->Is3DLoaded() || ap->IsInKillMove()) {
					if (ap)
						ChokeHold(ap.get(), c, false);
					c.freed = true;
					continue;
				}
				ChokeHold(ap.get(), c, true);
				if (!c.calmed) {
					c.calmed = true;
					calm.push_back(ap);
				}
				if (ap->IsInCombat() && g_now >= c.stopAt) {
					stop.push_back(ap);
					c.stopAt = g_now + 1.0;
					c.aiOff = false;   // the fight took it off its package: on again (below)
				}
				// plays over an idle. So: its weapon away first, then its AI off (no drawing, no turning, no walking off), then the cough sent to its graph
				// itself, a fit as long as the clip (9.17 s) after another
				if (c.stage == 0) {
					c.stage = 1;
					c.stageAt = g_now;
					sheathe.push_back(ap);
				} else if (c.stage == 1) {
					if (ap->AsActorState()->GetWeaponState() == RE::WEAPON_STATE::kSheathed || g_now - c.stageAt > 2.0) {
						c.stage = 2;
						c.nextCough = g_now;
					}
				}
				if (c.stage == 2 && !c.aiOff) {   // also again after a save took it off
					c.aiOff = true;
					still.push_back(ap);
				}
				if (c.stage == 2 && g_now >= c.nextCough) {
					cough.push_back(ap);
					c.nextCough = g_now + 0.3;   // not taken: again shortly (the full gap below when it is)
				}
			}
		}
		for (auto& a : calm) {
			ChokeCalm(a.get(), true);
			a->StopCombat();
			SKSE::log::info("throw: {:08X} '{}' calmed for the cloud (spell {})", a->GetFormID(), a->GetName(), g_smokeCalm != nullptr);
		}
		for (auto& a : stop)
			a->StopCombat();
		for (auto& a : sheathe)
			if (a->AsActorState()->IsWeaponDrawn())
				a->DrawWeaponMagicHands(false);
		// it just stands there
		for (auto& a : still) {
			a->InitiateDoNothingPackage();
			SKSE::log::info("throw: {:08X} '{}' still in the smoke (do-nothing package, weapon {}, combat {}, calmed {})", a->GetFormID(), a->GetName(),
				a->AsActorState()->IsWeaponDrawn() ? "still out" : "away", a->IsInCombat(), IsCalmed(a.get()));
		}
		for (auto& a : cough) {
			if (a->IsInCombat())
				a->StopCombat();
			if (a->AsActorState()->IsWeaponDrawn()) {   // out again: away first, the cough on a later try
				a->DrawWeaponMagicHands(false);
				continue;
			}
			const bool played = a->NotifyAnimationGraph("IdleUncontrollableCough");
			if (!played)
				continue;
			{
				std::scoped_lock lk(g_mx);
				for (auto& c : g_smoke.choked)
					if (c.who.get().get() == a.get())
						c.nextCough = g_now + nextIn(rng);
			}
			auto* base = a->GetActorBase();
			auto pos = a->GetPosition();
			pos.z += 100.f;
			Play(base && base->GetSex() == RE::SEX::kFemale ? g_sndCoughF : g_sndCoughM, nullptr, &pos);
			SKSE::log::info("throw: {:08X} '{}' coughs in the smoke (combat {}, weapon {})", a->GetFormID(), a->GetName(), a->IsInCombat(),
				a->AsActorState()->IsWeaponDrawn() ? "out" : "away");
		}
	}

	// the frame's side of RB + ABXY: starts the arm, runs its clock, hides the drawn weapon meanwhile, puts the item in the hand
#include "ward.inc"   // 11-17 Ezio's third quest: the ring of deflection
	namespace smpg
	{
		void PoseUpdate(RE::NiAVObject* o);   // 11-19 smp_guard.inc: NiAVObject::Update for our pose passes, FSMP's bones left as FSMP wrote them
	}
#include "gun.inc"
#include "hud_item.inc"

	void UpdateThrow(RE::PlayerCharacter* pc, float delta)
	{
		constexpr const char* kItemName[5] = { "Throwing Knife", "Smoke Bomb", "Sleep Needle", "Frenzy Needle", "Throwing Star" };
		constexpr const char* kItem[5] = { "knife", "smoke bomb", "sleep needle", "frenzy needle", "throwing star" };
		constexpr int         kItemClip[5] = { 0, 1, 0, 0, kClipFlickR };   // 11-22 the star: the chain flick's right backhand, from the side (was the knife's overhead)
		int req = g_throwReq.exchange(-1);
		RE::BGSSoundDescriptorForm* snd = nullptr;
		RE::NiPointer<RE::NiAVObject> sndAt;
		int launch = -1;
		float launchCharge = 0.f;
		RE::NiPoint3 launchFrom;
		bool flickNow = false;
		if (g_flyHitIn >= 0.f) {
			g_flyHitIn -= delta;
			if (g_flyHitIn < 0.f)
				Play(g_sndKnifeFlyHit, nullptr, &g_flyHitAt);
		}
		if (g_smokeIn >= 0.f) {
			g_smokeIn -= delta;
			if (g_smokeIn < 0.f)
				SmokeBurst(pc);
		}
		UpdateSmoke(pc);
		UpdateFlying(pc, delta);
		UpdateTrails(delta);
		UpdateLobs(pc, delta);
		StarsUpdate(pc);   // 11-21
		const auto owned = [&](int item) {
			auto* m = g_throwMisc[item];
			if (!m)
				return 0;
			auto inv = pc->GetInventoryCounts([m](RE::TESBoundObject& o) { return &o == m; });
			auto it = inv.find(m);
			return it != inv.end() ? it->second : 0;
		};
		const auto start = [&](int item, int clip) {
			DropThrowItem();
			g_throw = {};
			g_throw.clip = clip;
			g_throw.item = item;
			g_throw.aim = clip == 2;
			if (g_throw.aim)
				g_aim.valid = false;
			SKSE::log::info("throw {}: arm clip {} ({})", kItem[item], clip,
				pc->AsActorState()->IsWeaponDrawn() ? (RightHoldsWeapon(pc) ? "weapon drawn" : "fists / spell drawn") : "sheathed");
		};
		// LT let go / another throwable chosen in the hand (LT + RB): what is in the hand goes back, nothing used up
		{
			std::scoped_lock lk0(g_mx);
			if (g_throwCancel.exchange(false)) {
				if (g_throw.clip >= 0 && !g_throw.released && g_throw.quit < 0.f)
					g_throw.quit = 0.f;
				g_smokePress = -1.;
				g_thRestart = false;
				req = -1;
				if ((g_gun.state == 1 && g_gun.item >= 0) || (g_gunWant && g_gunReqItem >= 0))
					g_gunCancelReq = true;   // a needle's aim, called off by the block button (keyboard); LT says so itself
			}
			if (g_thRestart) {
				const int chosen = g_thSel.load();
				if (g_gun.state == 1 && g_gun.item >= 0) {   // aiming a needle, another chosen: the other needle at once, anything else once the arm is down
					if (chosen == 2 || chosen == 3) {
						g_gun.item = chosen;
						g_thRestart = false;
					} else
						g_gunCancelReq = true;
				} else if (g_throw.clip < 0 && GunBusy()) {
					// the arm is coming down: this waits for it
				} else if (g_throw.clip < 0) {
					g_thRestart = false;
					if (g_chThrowing)
						req = g_thSel.load();
				} else if (!g_throw.released && g_throw.quit < 0.f) {
					g_throw.quit = 0.f;
				}
			}
		}
		// 11-09 the needles go out like the gun: at the left wrist, held to aim, let go to fire, a small kick, a reload
		if (req == 2 || req == 3 || req == 5) {   // 11-21 + the crossbow
			if (GunNeedleAllowed(pc)) {
				g_gunReqItem = req;
				g_gunWant = true;
				SKSE::log::info("throw {}: to the gun", req == 5 ? "crossbow" : kItem[req]);
			}
			req = -1;
		}
		const int have = req >= 0 ? owned(req) : 0;
		bool aimNow = false, turnNow = false, aimOff = false;
		std::unique_lock lk(g_mx);
		if (req >= 0) {
			if (g_throw.aim && !g_throw.thrown && g_throw.quit < 0.f) {
				g_throw.quit = 0.f;   // another throwable's button while aiming: the bomb goes back
				SKSE::log::info("throw: aim called off by the {} button", kItem[req]);
			} else if (const char* why = ThrowBusy(pc)) {
				SKSE::log::info("throw {}: not now, {}", kItem[req], why);
			} else if (!g_cfg.throwFree && have <= 0) {
				PlayerNote(fmt::format(fmt::runtime(HbTr("no_item", "No {} left")), HbTr((req == 0 ? "item_knife" : req == 1 ? "item_smoke" : req == 2 ? "item_sleep" : req == 3 ? "item_frenzy" : req == 4 ? "item_star" : "item_xbow"), kItemName[req])).c_str());
				SKSE::log::info("throw {}: none owned", kItem[req]);
			} else if (req == 1) {
				g_smokePress = g_now;   // a tap or a hold: known once Y comes up or fSmokeAimDelay has passed
			} else {
				start(req, kItemClip[req]);
			}
		}
		// the smoke bomb: let go soon, it drops at the feet as before; held, it is aimed
		if (g_smokePress >= 0.) {
			const bool held = g_thAimHeld;
			if (!held || g_now - g_smokePress >= g_cfg.throwAimDelay) {
				g_smokePress = -1.;
				if (const char* why = ThrowBusy(pc))
					SKSE::log::info("throw smoke bomb: not now, {}", why);
				else
					start(1, held ? 2 : 1);
			}
		}
		if (g_throw.clip < 0) {
			lk.unlock();
			if (!GunBusy())
				HideDrawnWeapon(pc, false);
			if (g_aim.root)
				HideAim();
			return;
		}
		const auto& c = ThrowClipOf(g_throw.clip);
		// aiming, cut short: hit, staggered, a kill, a menu
		if (g_throw.aim && !g_throw.thrown && g_throw.quit < 0.f) {
			auto* as = pc->AsActorState();
			auto* ui = RE::UI::GetSingleton();
			const char* why = g_killActive || pc->IsInKillMove() ? "a kill" : as->IsStaggered() || as->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal ? "staggered / knocked" :
				Attacking(pc) ? "attacking" : (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME)) ? "a menu" : nullptr;
			if (why) {
				g_throw.quit = 0.f;
				g_thAimHeld = false;   // its release may never come through a menu
				SKSE::log::info("throw: aim called off, {}", why);
			}
		}
		if (g_throw.quit >= 0.f) {
			g_throw.quit += delta;
			if (g_throw.quit >= kThrowQuit) {
				DropThrowItem();
				for (auto& w : g_nodes.throwWeapon)
					if (w && w->GetAppCulled())
						w->SetAppCulled(false);
				HideDrawnWeapon(pc, false);
				g_throw = {};
			}
			lk.unlock();
			HideAim();
			return;
		}
		const float tScale = g_throw.flick ? g_throw.speed : g_cfg.throwSpeed;
		g_throw.t += delta * tScale;
		g_throw.blend = std::max(0.f, g_throw.blend - delta * tScale);
		if (g_throw.in >= 0.f)
			g_throw.in += delta;
		// the wind-up: stays above the shoulder as long as the button is held, at least kThrowMinHold; a full one (held to the end of it) hits harder.
		// The aimed bomb: held low as long as Y is, the ring shown; let go, the lob goes on from there at once
		const bool holding = g_throw.aim ? g_thAimHeld.load() : g_thCharging.load();
		if (g_throw.aim && !g_throw.thrown) {
			aimNow = holding;
			if (!holding)
				g_throw.thrown = true;
		}
		if (g_throw.aim && !g_throw.released)
			turnNow = true;
		if (g_throw.aim && g_throw.thrown)
			aimOff = true;
		if (c.full > 0.f && !g_throw.thrown && g_throw.t >= c.cock) {
			const float held = g_throw.t - c.cock;
			if (holding) {
				g_throw.t = std::min(g_throw.t, c.full);
			} else if (held >= kThrowMinHold) {
				g_throw.charge = std::clamp((std::min(g_throw.t, c.full) - c.cock - kThrowMinHold) / (c.full - c.cock - kThrowMinHold), 0.f, 1.f);
				g_throw.thrown = true;
				if (g_throw.t < c.full) {
					g_throw.fromT = g_throw.t;
					g_throw.blend = kThrowCross;
					g_throw.t = c.full;
				}
			}
		}
		if (!g_throw.grabbed && g_throw.t >= c.grab) {
			g_throw.grabbed = true;
			HoldThrowItem(g_throw.item);
			snd = g_throw.item == 1 ? g_sndDrawSmoke : g_sndDrawKnife;
			sndAt = g_nodes.hand[0][kR];
		}
		if (!g_throw.released && g_throw.t >= c.release) {
			g_throw.released = true;
			flickNow = g_throw.flick;
			auto* cam = RE::PlayerCamera::GetSingleton();
			auto* from = g_nodes.hand[cam && cam->IsInFirstPerson() ? 1 : 0][g_throw.clip == kClipFlickL ? kL : kR].get();
			if (from) {
				launch = g_throw.item;
				launchCharge = g_throw.charge;
				launchFrom = from->world.translate;
			}
			DropThrowItem();
			snd = g_throw.item == 1 && !g_throw.aim ? nullptr : g_sndThrow;   // the dropped smoke bomb: its sound comes with the burst
			sndAt = g_nodes.hand[0][kR];
		}
		const bool lob = g_throw.aim;
		const bool over = g_throw.t >= c.length;
		const bool hide = g_cfg.throwHideWeapon && !over && g_throw.t >= 0.04f && g_throw.t < c.length - 0.05f;
		for (auto& w : g_nodes.throwWeapon)
			if (w && w->GetAppCulled() != hide)
				w->SetAppCulled(hide);
		HideDrawnWeapon(pc, hide && pc->AsActorState()->IsWeaponDrawn());
		if (over) {
			DropThrowItem();
			g_throw = {};
		}
		lk.unlock();
		if (aimNow) {
			g_aim.valid = AimPoint(pc, g_aim.target);
			if (g_aim.valid)
				ShowAim(pc, g_aim.target);
			else
				HideAim();
		} else if (aimOff && g_aim.root) {
			HideAim();
		}
		// 3rd person: the body turned to where it goes (1st person looks there already) - only once Y is let go and the landing point is fixed.
		// that follows the body, which moved the point, which turned the body again (the 3rd-person camera sits off to the side, so the two never agree)
		if (turnNow && !aimNow && g_aim.valid) {
			auto* cam = RE::PlayerCamera::GetSingleton();
			if (cam && !cam->IsInFirstPerson()) {
				const auto  me = pc->GetPosition();
				const float want = std::atan2(g_aim.target.x - me.x, g_aim.target.y - me.y);
				float       dh = want - pc->GetAngleZ();
				while (dh > 3.14159265f) dh -= 6.2831853f;
				while (dh < -3.14159265f) dh += 6.2831853f;
				const float step = 12.f * delta;   // about 690 degrees a second
				const float turn = std::clamp(dh, -step, step);
				pc->SetHeading(pc->GetAngleZ() + turn);
				// from the body's heading, so turning the body swung it as far: the same angle off the offset, the view stays put
				if (auto* st = cam->currentState.get(); st && st->id == RE::CameraState::kThirdPerson)
					if (auto* tps = skyrim_cast<RE::ThirdPersonState*>(st); tps && tps->freeRotationEnabled)
						tps->freeRotation.x -= turn;
			}
		}
		if (snd)
			Play(snd, sndAt.get());
		if (launch >= 0) {
			bool used = true;
			if (lob) {
				RE::NiPoint3 to = g_aim.target;
				if (!g_aim.valid) {   // nowhere seen: straight ahead, half the range
					const float yaw = pc->GetAngleZ();
					to = pc->GetPosition() + RE::NiPoint3{ std::sin(yaw), std::cos(yaw), 0.f } * (g_cfg.throwSmokeRange * 0.5f);
				}
				LaunchLob(pc, launchFrom, to);
			} else if (flickNow) {
				used = FlickLaunch(pc, launchFrom);   // nobody left to throw at: the knife stays
			} else {
				ThrowLaunch(pc, launch, launchFrom, launchCharge);
			}
			if (launch == 1 && !lob)
				g_smokeIn = 0.18f;   // the short drop
			if (used && !g_cfg.throwFree && g_throwMisc[launch]) {
				pc->RemoveItem(g_throwMisc[launch], 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
				MinorNote(fmt::format(fmt::runtime(HbTr("item_count", "{} x{}")), HbTr((launch == 0 ? "item_knife" : launch == 1 ? "item_smoke" : launch == 2 ? "item_sleep" : launch == 3 ? "item_frenzy" : launch == 4 ? "item_star" : "item_xbow"), kItemName[launch]), std::max(0, owned(launch))).c_str());
			}
		}
	}

#include "chain_flick.inc"   // 11-11: the chain kill after a riposte, the knife flicked at the end of a kill
#include "brotherhood.inc"   // 11-12: LT + Y, the Brotherhood: recruits and the arrow storm
#include "quest_run.inc"     // 11-20 night: Ezio quest three - Solvar carried along his route
#include "leap.inc"          // 11-21: Ezio quest four - the leap of faith into water
#include "heading_guard.inc"
#include "parry_swipe.inc"   // 11-14: a parry sweeps the left arm up and out   // 11-14: TDM's yaw control held while one of ours has the player

	void QueueSettingsReread(const char* a_why);

	void OnFrame(RE::PlayerCharacter* pc, float delta)
	{
		SoundProbeTick();
		VictimWatchTick();
		ColKillTick();
		if (ColAny()) {
			if (!g_killActive)
				ColRestore(nullptr, true, true, "the kill is over");
			else if (g_refOffAt > 0. && g_now - g_refOffAt > 3.) {
				ColRestore(nullptr, false, true, "3 s");
				g_refOffAt = -1.;
			}
		}
		PollWhistleKey();
		UpdateLure();
		UpdateAiTouched(pc);   // 11-12: victims no kill came of, back in step (and the 6 s watch after)
		UpdateAir(pc);
		if (g_killActive || g_airBusy || g_airRun.state != 0)
			g_helloUntil = g_now + kHelloTail;
		HoldHelloBlock(g_now < g_helloUntil);
		UpdateICView(pc);
		if (g_whistleReq.exchange(false))
			Whistle();
		if (g_clear.exchange(false)) {
			std::scoped_lock lk(g_mx);
			g_nodes = {};
			BladeSlide::Sync(g_nodes.out, g_nodes.in, g_nodes.in1P, false);   // our nodes off the old skeletons, the skins on their own bones
			DropFirstPerson();
			for (auto& o : g_staleParts)
				o->SetAppCulled(false);   // the biped can outlive the load too
			g_staleParts.clear();
			g_throw = {};
			g_throwReq = -1;
			g_thrownQ.clear();
			g_stars.clear();           // 11-22 QA: no noise at an old game's spot
			g_rtNeedleHeld = false;
			for (auto& x : g_xbowM)    // the old skeletons' models: let go, not detached (gone with them)
				x = {};
			g_smoke = {};
			g_smokeFxRefs.clear();   // the refs went with the old game
			GunPuffsClear();
			g_gunPending.on = false;
			for (auto& o : g_hiddenWeapon)   // the biped can outlive the load
				if (o)
					o->SetAppCulled(false);
			g_hiddenWeapon.clear();
			g_weaponHidden = false;
			g_smokeIn = -1.f;
			g_smokePress = -1.;
			g_thAimHeld = false;
			if (g_gun.tdm)
				GunTdmHold(false);
			g_gun = {};
			g_chRB = g_chThrowing = g_ltChord = g_rtSwallow = g_thRestart = g_throwCancel = g_gunFireReq = g_gunCancelReq = false;
			g_gunWant = false;
			g_gunFlash = {};   // let go, not detached (as below)
			g_gunReqItem = -1;
			g_rtNeedle = false;
			g_flying.clear();
			// let go, not detached: what they hung under went with the old cells
			g_trails.clear();
			g_lobs.clear();
			g_aim = {};
			for (auto& s : g_side)
				s = {};
			g_snap1P[0].valid = g_snap1P[1].valid = false;
			g_rescanAcc = 1e9f;
			g_wanted = nullptr;
			g_lastOurs = g_displaced = false;
			if (g_killActive)
				pc->RemoveAnimationGraphEventSink(&g_killAnimSink);
			g_kill = {};
			g_pending = {};
			DualReset();
			PoseReset();
			AirDualReset();
			g_mark = {};
			g_mark2 = {};
			g_riposte = {};
			FlickReset();
			HeadingGuard::Reset();
			g_parryArmed.clear();
			g_precHit = {};
			g_killActive = false;
			g_killVictim = nullptr;
			g_killSpeed = 1.f;
		}
		auto* ui = RE::UI::GetSingleton();
		if (!ui || ui->GameIsPaused())
			return;

		struct Pending
		{
			RE::BGSSoundDescriptorForm* snd;
			RE::NiPointer<RE::NiAVObject> at;
		};
		std::vector<Pending> sounds;
		{
			std::scoped_lock lk(g_mx);
			g_now += delta;
			g_heading = pc->GetAngleZ();
			g_rescanAcc += delta;
			if (g_rescanAcc >= g_cfg.rescan || pc->Get3D(false) != g_nodes.root[0] || pc->Get3D(true) != g_nodes.root[1]) {
				g_rescanAcc = 0.f;
				RescanPlayer(pc);
			}
			g_npcAcc += delta;
			if (g_npcAcc >= g_cfg.npcRescan) {
				g_npcAcc = 0.f;
				HideNpcBlades();
			}
			for (int s = 0; s < 2; ++s) {
				auto& st = g_side[s];
				const bool want = Wanted(pc, s);
				const bool side = want && g_cfg.sidePose && !g_killActive && !pc->AsActorState()->IsWeaponDrawn() &&
				                  !pc->IsSneaking() &&
				                  !pc->IsOnMount() && pc->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kNormal;
				st.side = std::clamp(st.side + (side ? 1.f : -1.f) * delta / g_cfg.sideTime, 0.f, 1.f);
				if (s == kL) {
					float cap = 1.f;
					const bool g = GuardWanted(pc, want, cap);
					if (g)
						st.guardCap = cap;   // kept while it lowers
					st.guard = std::clamp(st.guard + (g ? 1.f : -1.f) * delta / g_cfg.guardTime, 0.f, 1.f);
					// the bracer block (OnHitData's BracerBlocking, minus the locks): LT held, fists / a spell drawn
					const bool b = g_cfg.blockPose && g_cfg.ltBlock && st.held && !g_ltChord && !g_killActive && !FlickHandBusy(kL) && !g_nodes.out[kL].empty() &&
					               pc->AsActorState()->IsWeaponDrawn() && !RightHoldsWeapon(pc) && HandEmpty(pc, kL) &&
					               !pc->IsOnMount() && pc->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kNormal;
					st.block = std::clamp(st.block + (b ? 1.f : -1.f) * delta / g_cfg.blockPoseTime, 0.f, 1.f);
					// log: the pose going on / off, and an LT held 0.3 s without it (which check failed)
					static bool   lastB = false, toldHeld = false;
					auto*         cam = RE::PlayerCamera::GetSingleton();
					const char*   view = cam && cam->IsInFirstPerson() ? "1st person" : "3rd person";
					if (b != lastB) {
						lastB = b;
						HB_DEBUG("block pose {} ({})", b ? "on" : "off", view);
					}
					if (!st.held)
						toldHeld = false;
					else if (!b && !toldHeld && g_now - st.pressAt > 0.3) {
						toldHeld = true;
						const char* why = !g_cfg.blockPose ? "bBlockPose off" : !g_cfg.ltBlock ? "bLTBlock off" :
						                  g_killActive ? "a kill is playing" : g_nodes.out[kL].empty() ? "no left blade" :
						                  !pc->AsActorState()->IsWeaponDrawn() ? "weapons sheathed" :
						                  RightHoldsWeapon(pc) ? "a weapon in the right hand (the game's own block)" :
						                  !HandEmpty(pc, kL) ? "left hand not empty" : pc->IsOnMount() ? "mounted" : "sitting / furniture";
						HB_DEBUG("LT held, no block pose: {} ({})", why, view);
					}
				}
				if (g_cfg.openHand)
					st.open = std::clamp(st.open + (want ? 1.f : -1.f) * delta / g_cfg.openTime, 0.f, 1.f);
				else
					st.open = want ? 1.f : 0.f;
				{   // wrist: damped spring toward 0/1, in small steps so a long frame stays stable
					const float target = want ? 1.f : 0.f, w0 = g_cfg.wristStiff, z = g_cfg.wristDamp;
					float left = std::min(delta, 0.1f);
					while (left > 0.f) {
						const float h = std::min(left, 0.004f);
						st.wristVel += (w0 * w0 * (target - st.wrist) - 2.f * z * w0 * st.wristVel) * h;
						st.wrist += st.wristVel * h;
						left -= h;
					}
					st.wrist = std::clamp(st.wrist, -0.2f, 1.3f);
					if (!g_cfg.openHand) {
						st.wrist = target;
						st.wristVel = 0.f;
					}
				}
				const bool out = want && st.wrist >= g_cfg.bladeAt;   // the blade springs out as the wrist goes back
				if (out != st.bladeOut) {
					st.bladeOut = out;
					sounds.push_back({ out ? g_sndOut : g_sndIn, g_nodes.hand[0][s] });
				}
				if (out)
					st.lastOut = g_now;
				// 11-11: hooked (blade_slide.inc), the extended blade slides along the rail and shows while it is anywhere out of the bracer;
				// the retracted one only when it is all the way in
				bool shown = out;
				if (BladeSlide::Hooked(s)) {
					BladeSlide::Step(s, out, delta, g_cfg.slideOutTime, g_cfg.slideInTime);
					shown = BladeSlide::g_pos[s] > 0.f;
				}
				for (auto& o : g_nodes.in1P[s])
					if (!o->GetAppCulled())
						o->SetAppCulled(true);
				for (auto& o : g_nodes.in[s])
					if (o->GetAppCulled() != shown)
						o->SetAppCulled(shown);
				for (auto& o : g_nodes.out[s])
					if (o->GetAppCulled() == shown)
						o->SetAppCulled(!shown);
			}
		}
		for (auto& p : sounds)
			Play(p.snd, p.at.get());
		HeadingGuard::Begin(pc);   // 11-14 TDM kept off the heading while ours play
		UpdateHuntScan(pc);
		UpdateFall(pc);
		UpdateSmokeRefunds(pc);   // 12-08
		UpdateDownWatch();        // 12-08 b
		UpdateCorpses();          // 12-09
		UpdateCutDown();          // 12-08 the slide cut's, down
		if (!g_killActive)
			Cover::Update(pc);   // 11-12: in cover or not (a kill from cover: the plain stab, back to the spot)
		HoldTick();            // 11-19 the victims held for a kill: on their spots, turning, let go when it is over
		Disguise::Tick(pc);    // 11-19 the robes: worn, in a fight, an assassination watched
		QuestRun::Tick(pc, delta);   // 11-20 night
		Leap::Tick(pc, delta);       // 11-21
		Grapple::Tick(pc, delta);    // 11-22 the rope launcher (stage 1: the aim)
		Chute::Tick(pc, delta);      // 11-26 the parachute (after UpdateAir: a leap from it lets it go first)
		SlideCut::Tick(pc, delta);   // 12-07 (2.1.1) the slide cut
		SleepPick::Tick(pc);   // 12-15
		UpdateKill(pc, delta);
		PairExitUpdate(pc);    // 11-30 scheme A
		UpdateSneakKeep(pc);   // 11-18
		UpdateKillHide(pc);    // 11-18 after it: off once sneaking again
		capeh::SkirtGuard(pc);   // 11-26
		UpdateFlick(pc, delta);
		UpdateFlickAnim(pc);
		UpdateChain(pc);
		UpdateAimWalk(pc);
		DualTick();
		AirDualTick(pc);
		UpdateMarker(pc, delta);
		UpdateParryArms();
		UpdateChord(pc);
		UpdateHoming(pc, delta);
		UpdateThrow(pc, delta);
		UpdateFlickShot(pc);
		UpdateFlickCam(pc, delta);
		UpdateGun(pc, delta);
		HudPoll(pc, delta);
		BhUpdate(pc, delta);
		HeadingGuard::End(pc, delta);

		// bracer pushed off by another slot-59 item -> back on once that item comes off
		g_bracerAcc += delta;
		if (g_cfg.reequip && g_kw && g_bracerAcc >= 0.5f) {
			g_bracerAcc = 0.f;
			auto* worn = pc->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight);
			if (worn && worn->HasKeyword(g_kw)) {
				g_wanted = worn;
				g_lastOurs = true;
				g_displaced = false;
			} else if (worn) {
				if (g_wanted && g_lastOurs) {
					g_displaced = true;
					SKSE::log::info("bracer pushed off by {:08X} '{}'", worn->GetFormID(), worn->GetName());
				}
				g_lastOurs = false;
			} else {
				if (g_displaced && g_wanted) {
					auto counts = pc->GetInventoryCounts([](RE::TESBoundObject& o) { return &o == g_wanted; });
					if (!counts.empty() && counts.begin()->second > 0) {
						RE::ActorEquipManager::GetSingleton()->EquipObject(pc, g_wanted, nullptr, 1, nullptr, true, false,
							false);
						SKSE::log::info("slot 59 free again: re-equipping {:08X}", g_wanted->GetFormID());
					}
				} else {
					g_wanted = nullptr;   // taken off by hand
				}
				g_displaced = false;
				g_lastOurs = false;
			}
		}
	}

	// bend the wrist back (AC blade pose): turn the hand's finger direction toward the back of the hand.
	// Works from the hand's freshly animated local rotation, never from last frame's world (that holds our bend).
	void BendWrist(int r, int s, float t, float bend)
	{
		auto& n = g_nodes;
		auto* hand = n.hand[r][s].get();
		auto* f10 = n.finger[r][s][3].get();
		auto* f20 = n.finger[r][s][6].get();
		auto* f40 = n.finger[r][s][12].get();
		if (!hand || !hand->parent || !f10 || !f20 || !f40)
			return;
		if (n.bent[r][s] && std::memcmp(&hand->local.rotate, &n.bentLocal[r][s], sizeof(RE::NiMatrix3)) == 0)
			return;   // the graph did not rewrite the hand this frame: our bend from last frame is still there
		const RE::NiMatrix3 anim = hand->parent->world.rotate * hand->local.rotate;
		// the bend starts from a straight wrist (bind pose under the forearm), not from whatever angle the idle holds
		// the wrist at - a hand-on-hip idle plus 60 degrees folded the hand over
		const RE::NiMatrix3 neutral = hand->parent->world.rotate * (r == 1 ? g_handBind1P[s] : g_handBind[s]);
		const auto knuckle = [&](RE::NiAVObject* o, int k) {
			if (r == 1)
				return RE::NiPoint3{ kFingerT1P[s][k][0], kFingerT1P[s][k][1], kFingerT1P[s][k][2] };
			return g_fingerBind ? g_fingerT[s][k] : o->local.translate;
		};
		RE::NiPoint3 f = neutral * knuckle(f20, 6);                                     // wrist -> middle knuckle
		RE::NiPoint3 k = neutral * (knuckle(f10, 3) - knuckle(f40, 12));                // pinky -> index knuckle
		RE::NiPoint3 back = k.Cross(f) * (s == kL ? 1.f : -1.f);                        // back of the hand (mirrored right)
		RE::NiPoint3 axis = f.Cross(back);
		if (axis.SqrLength() < 1e-8f)
			return;
		RE::NiMatrix3 target = AxisAngle(axis, g_cfg.wristBend * bend * 0.0174532925f) * neutral;
		if (s == kL)
			target = ParrySwipeHandTurn(r) * target;   // 11-14 the parry's wrist turn, the blade's half (parry_swipe.inc)
		hand->local.rotate = hand->parent->world.rotate.Transpose() * Slerp(anim, target, t);
		RE::NiUpdateData ud{};
		hand->Update(ud);   // CME Hand / CME Finger nodes sit between the hand and every finger joint
		n.bentLocal[r][s] = hand->local.rotate;
		n.bent[r][s] = true;
	}

	// rotation (axis, angle) taking direction a onto b
	RE::NiMatrix3 RotateToward(RE::NiPoint3 a, RE::NiPoint3 b, float t)
	{
		a.Unitize(); b.Unitize();
		RE::NiPoint3 axis = a.Cross(b);
		const float s = axis.Length(), c = std::clamp(a.Dot(b), -1.f, 1.f);
		if (s < 1e-6f)
			return RE::NiMatrix3{};
		return AxisAngle(axis, std::atan2(s, c) * t);
	}

	// left arm held at the side: an absolute pose taken from the bind pose (whose arm already hangs down and out),
	// nudged to the side-pose directions and carried by the 3D root - nothing of the idle's arm (or its twist) is kept,
	// so the arm sits in the same place every time
	void SidePose(int s, float t)
	{
		auto* up = g_nodes.upper[s].get();
		auto* fo = g_nodes.fore[s].get();
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* root = pc ? pc->Get3D(false) : nullptr;
		if (!up || !fo || !up->parent || !fo->parent || !root)
			return;
		const auto& b = g_armBind[s];
		const float m = s == kL ? 1.f : -1.f;
		// bind-pose model space; out / forward keep the hand off the hip, where a sheathed dagger hangs
		const RE::NiPoint3 wantUpper{ -g_cfg.sideOut * m, 0.12f, -0.95f }, wantFore{ -0.22f * m, g_cfg.sideForward, -0.85f };
		// carried by the torso (Spine2 now vs in the bind pose), not the root: leaning on a wall the arm hangs along the
		// leaning body instead of straight down through it
		auto* spine = g_nodes.spine.get();
		const RE::NiMatrix3 R = spine && b.haveSpine ? spine->world.rotate * b.spine.Transpose() : root->world.rotate;
		const RE::NiMatrix3 upperT = R * (RotateToward(b.upperDir, wantUpper, 1.f) * b.upper);
		const RE::NiMatrix3 foreT = R * (RotateToward(b.foreDir, wantFore, 1.f) * b.fore);
		RE::NiUpdateData ud{};
		// upper arm
		const RE::NiMatrix3 upAnim = up->parent->world.rotate * up->local.rotate;
		up->local.rotate = up->parent->world.rotate.Transpose() * Slerp(upAnim, upperT, t);
		up->Update(ud);
		// forearm (its parent is the CME node under the upper arm, now moved)
		const RE::NiMatrix3 foAnim = fo->parent->world.rotate * fo->local.rotate;
		fo->local.rotate = fo->parent->world.rotate.Transpose() * Slerp(foAnim, foreT, t);
		// twist bones back to their bind rotation (the idle's twist is what made the arm wander)
		static double lastLog = -1e9;
		const bool log = g_cfg.logPose && g_now - lastLog > 1.0;
		if (log)
			lastLog = g_now;
		for (int k = 0; k < 4; ++k)
			if (auto* tw = g_nodes.twist[s][k].get()) {
				if (log)
					SKSE::log::info("pose: side {:.2f} twist{} under '{}' anim vs bind {:.3f}", t, k,
						tw->parent ? tw->parent->name.c_str() : "?", MaxDiff(tw->local.rotate, b.twist[k]));
				tw->local.rotate = Slerp(tw->local.rotate, b.twist[k], t);
			}
		up->Update(ud);         // twist bones, hand, fingers follow; the wrist bend / fingers below build on this
	}

	// 1st person, weapon drawn: JellyFishFP DAGGER holds the left forearm across the chest, so the blade (on the forearm)
	// runs into the right arm - swing the forearm up about the elbow while the blade is out
	void LiftFirstPerson(int s, float t)
	{
		auto& n = g_nodes;
		auto* fo = n.fore1P[s].get();
		auto* ha = n.hand[1][s].get();
		auto* root = n.root[1];
		if (!fo || !fo->parent || !ha || !root || g_cfg.lift1P <= 0.f)
			return;
		if (n.lifted[s] && std::memcmp(&fo->local.rotate, &n.liftedLocal[s], sizeof(RE::NiMatrix3)) == 0)
			return;   // the graph did not rewrite the forearm: last frame's lift is still there
		const RE::NiPoint3 dir = ha->world.translate - fo->world.translate;
		const RE::NiPoint3 up = root->world.rotate * RE::NiPoint3{ 0.f, 0.f, 1.f };
		const RE::NiPoint3 axis = dir.Cross(up);
		if (axis.SqrLength() < 1e-6f)
			return;
		const RE::NiMatrix3 w = AxisAngle(axis, g_cfg.lift1P * t * 0.0174532925f) * fo->world.rotate;
		fo->local.rotate = fo->parent->world.rotate.Transpose() * w;
		RE::NiUpdateData ud{};
		fo->Update(ud);   // twist bones, hand and fingers follow; the wrist bend builds on this
		n.liftedLocal[s] = fo->local.rotate;
		n.lifted[s] = true;
	}

	// the guard: the left arm's locals eased toward the hand-to-hand idle's (absolute, so it sits the same every time)
	void GuardFirstPerson(float t)
	{
		auto& n = g_nodes;
		if (!n.guard[0] || !n.guard[0]->parent)
			return;
		for (std::size_t k = 0; k < std::size(kGuardBones); ++k)
			if (auto* o = n.guard[k].get())
				o->local.rotate = Slerp(o->local.rotate, g_guard[k], t);
		RE::NiUpdateData ud{};
		n.guard[0]->Update(ud);   // clavicle down: arm, twist, hand, fingers
	}

	// the bracer block: the left arm's locals eased toward kBlock3P / kBlock1P (absolute, like the guard)
	void BlockPose(float t)
	{
		auto& n = g_nodes;
		for (int r = 0; r < 2; ++r) {
			auto* top = r == 0 ? n.block3P[0].get() : n.guard[0].get();
			if (!top || !top->parent)
				continue;
			for (std::size_t k = 0; k < kBlockBones; ++k)
				if (auto* o = r == 0 ? n.block3P[k].get() : n.guard[k].get())
					o->local.rotate = Slerp(o->local.rotate, g_block[r][k], t);
			smpg::PoseUpdate(top);   // clavicle down: arm, twist, hand, fingers (11-19: FSMP's bones left alone)
		}
	}

	// the throw: the right arm's locals eased toward this moment of the baked clip (absolute, like the block), the fingers
	// toward the grip while the hand holds something. Under g_mx.
	void ThrowPose()
	{
		if (g_throw.clip < 0)
			return;
		const auto& c = ThrowClipOf(g_throw.clip);
		const bool  leftArm = g_throw.clip == kClipFlickL;
		const int   hs = leftArm ? kL : kR;
		auto&       armNodes = leftArm ? g_nodes.flickArm : g_nodes.throwArm;
		const auto smooth = [](float x) {
			x = std::clamp(x, 0.f, 1.f);
			return x * x * (3.f - 2.f * x);
		};
		const auto mat = [](const float* m) {
			RE::NiMatrix3 r;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					r.entry[i][j] = m[i * 3 + j];
			return r;
		};
		const float t = std::min(g_throw.t, c.length);
		const float w = smooth(t / c.ease) * (1.f - smooth((t - c.fade) / (c.length - c.fade))) * (g_throw.quit >= 0.f ? 1.f - smooth(g_throw.quit / kThrowQuit) : 1.f) *
		                (g_throw.in >= 0.f ? smooth(g_throw.in / kFlickIn) : 1.f);
		if (w <= 0.001f)
			return;
		const float grip = smooth(t / c.grab) * (1.f - smooth((t - c.release) / kThrowGripOut)) * w * c.gripAmt;
		const float at = t * kThrowFps;
		const int   i = std::clamp(static_cast<int>(at), 0, c.frames - 2);
		const float u = at - static_cast<float>(i);
		for (int r = 0; r < 2; ++r) {
			auto* top = armNodes[r][0].get();
			if (!top || !top->parent)
				continue;
			if (r == 0 && g_throw.flick && g_flickAnimOn)
				continue;   // 11-12 the flick's clip has the arm and the grip
			// 11-22 the star (the right backhand, not after a kill): its own 1st-person arm, the wind-up under the left fist (star_pose.py; same 73 frames)
			const bool  star = g_throw.item == 4 && !g_throw.flick && g_throw.clip == kClipFlickR;
			const auto* pose = r == 0 ? c.pose3P : star ? kStarR1P : c.pose1P;
			// the wind-up left before its end: from where the arm was into the throw
			const float fromAt = g_throw.fromT * kThrowFps;
			const int   fi = std::clamp(static_cast<int>(fromAt), 0, c.frames - 2);
			const float cross = g_throw.blend > 0.f ? smooth(1.f - g_throw.blend / kThrowCross) : 1.f;
			for (std::size_t k = 0; k < std::size(kThrowBones); ++k)
				if (auto* o = armNodes[r][k].get()) {
					auto want = Slerp(mat(pose[i][k]), mat(pose[i + 1][k]), u);
					if (cross < 1.f)
						want = Slerp(Slerp(mat(pose[fi][k]), mat(pose[fi + 1][k]), fromAt - static_cast<float>(fi)), want, cross);
					o->local.rotate = Slerp(o->local.rotate, want, w);
				}
			// 11-22 the thrown knife pinched by the blade, the star by a point (thumb + index, pinch_pose.py; not the flick's knife: that one is still held by the
			// handle). kThrowGrip has the four items the clips were made for: [r][4] read past the table
			const bool   pinchKnife = !leftArm && g_throw.item == 0 && !g_throw.flick;
			const bool   pinch = pinchKnife || (!leftArm && g_throw.item == 4);
			const float* gripTab = leftArm ? kFlickGrip[r][0] : pinchKnife ? kPinchGrip[r][0] : g_throw.item == 4 ? kStarGrip[r][0] : kThrowGrip[r][g_throw.item][0];
			if (grip > 0.001f)
				for (int k = 0; k < 15; ++k)
					if (auto* n = g_nodes.finger[r][hs][k].get()) {
						if (pinch && k < 3) {
							// the thumb by way of the open hand's: straight from the clip's fist it went through the index and middle fingers (1st person)
							const auto out = mat(kPinchThumbOut[k]);
							n->local.rotate = grip < 0.5f ? Slerp(n->local.rotate, out, grip * 2.f) : Slerp(out, mat(gripTab + k * 9), grip * 2.f - 1.f);
						} else
							n->local.rotate = Slerp(n->local.rotate, mat(gripTab + k * 9), grip);
					}
			smpg::PoseUpdate(top);   // clavicle down: arm, twist, hand, fingers (11-19: FSMP's bones left alone)
		}
		g_snap1P[hs].valid = false;   // ReassertFirstPersonHand must not put the open hand back over it
	}

	// only without the guard (b1PGuard=0): turning the forearm from its own world transform, which can still be last
	// frame's, made the arm jump between two poses (daggers, and every 1st-person kill where the guard drops)
	bool LiftWanted(int s)
	{
		if (s != kL || g_cfg.guard1P || g_killActive || g_side[kL].guard > 0.f)
			return false;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc || !pc->AsActorState()->IsWeaponDrawn())
			return false;
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (!cam || !cam->IsInFirstPerson())
			return false;
		if (!g_cfg.lift1PDagger)
			return true;
		auto* r = pc->GetEquippedObject(false);
		auto* wpn = r ? r->As<RE::TESObjectWEAP>() : nullptr;
		return wpn && wpn->IsOneHandedDagger();
	}

	// graph's own pose instead, then back. The graph's output reached the skeleton again after our pass (as an NPC's does after its UpdateAnimation,
	// PoseApplyLate; ReassertFirstPersonHand for the 1st-person hand). A few bones our passes write are noted after the pass; the camera update (after
	// that late write, before the render) looks again, and finding them rewritten runs the whole pass once more
	struct PoseSentinel
	{
		RE::NiMatrix3 rot[4];
		RE::NiPoint3  com;
		bool          valid = false;
	} g_poseSent, g_posePre;   // under g_mx: after our pass / as the graph left them before it
	int    g_lateOther = 0;   // rewritten to something else (another plugin's pass, a newer pose): left alone
	int    g_lateCount = 0;
	double g_lateSaid = -1e9;
	RE::NiAVObject* SentinelBone(int i)
	{
		switch (i) {
		case 0: return g_nodes.block3P[0].get();       // left clavicle (3rd person)
		case 1: return g_nodes.throwArm[0][0].get();   // right clavicle
		case 2: return g_nodes.bodySpine[0].get();
		default: return g_nodes.bodySpine[2].get();
		}
	}
	void SnapPose(PoseSentinel& a_into)   // under g_mx
	{
		for (int i = 0; i < 4; ++i)
			if (auto* o = SentinelBone(i))
				a_into.rot[i] = o->local.rotate;
		if (auto* c = g_nodes.bodyCom.get())
			a_into.com = c->local.translate;
		a_into.valid = true;
	}
	bool PoseEquals(const PoseSentinel& a)   // under g_mx: the bones as noted
	{
		for (int i = 0; i < 4; ++i)
			if (auto* o = SentinelBone(i); o && std::memcmp(&o->local.rotate, &a.rot[i], sizeof(RE::NiMatrix3)) != 0)
				return false;
		auto* c = g_nodes.bodyCom.get();
		return !c || std::memcmp(&c->local.translate, &a.com, sizeof(RE::NiPoint3)) == 0;
	}
	// 1 = the graph's own values written over ours again (the pass is due once more); 0 = as we left them; -1 = something else
	int PoseRewritten()   // under g_mx
	{
		if (!g_poseSent.valid || !g_posePre.valid || PoseEquals(g_poseSent))
			return 0;
		return PoseEquals(g_posePre) ? 1 : -1;
	}

#include "smp_guard.inc"   // 11-13: FSMP's physics kept through our passes
#include "cape_helper.inc"   // 11-26: the robe capes' helper bones (arm lift capped) + the player's skirt guard

	void PoseFingersPass();
	void PoseFingers()
	{
		std::scoped_lock lk(g_mx);
		SnapPose(g_posePre);
		smpg::PassBegin();
		PoseFingersPass();
		smpg::PassEnd();
		smpg::Report(g_gun.w > 0.001f || g_throw.clip >= 0);
		SnapPose(g_poseSent);
		if (PoseEquals(g_posePre))
			g_posePre.valid = false;   // nothing of ours on them: nothing to put back
	}

	// the camera update: the graph wrote the bones again after our pass - once more
	void PoseFingersLate()
	{
		std::scoped_lock lk(g_mx);
		const int r = PoseRewritten();
		if (r == 0) {
			Grapple::PoseLate();   // 11-25 the grapple's head / arm turns are not on the sentinels
			return;
		}
		if (r > 0) {
			PoseFingersPass();
			smpg::PassEnd();
			SnapPose(g_poseSent);
			++g_lateCount;
		} else {
			++g_lateOther;
			g_poseSent.valid = false;   // once per frame at most
		}
		if (g_now - g_lateSaid > 5.) {
			SKSE::log::info("pose: after our pass the bones were written again - the graph's own pose {} times (put back from the camera update), something else {} times (left), in the last 5 s",
				g_lateCount, g_lateOther);
			g_lateSaid = g_now;
			g_lateCount = g_lateOther = 0;
		}
	}

	// after the animation graph wrote this frame's bones: bend the wrist and ease the fingers toward g_open (under g_mx)
	void PoseFingersPass()
	{
		if (!g_cfg.openHand) {
			g_snap1P[0].valid = g_snap1P[1].valid = false;
			FlickRootPose();
			FlickBodyPose();
			ThrowUpperPose();
			ParrySwipePose();   // 11-14
			ParrySwipeTwist(0, true);
			ParrySwipeTwist(1, true);
			ThrowPose();
			GunPose();
			Grapple::Pose();   // 11-23
			bh::Pose();
			Chute::Lean();     // 11-26 e
			SlideCut::Pose();  // 12-07 (2.1.1)
			return;
		}
		for (int s = 0; s < 2; ++s) {
			if (const float sw = g_side[s].side; sw > 0.001f)
				SidePose(s, sw * sw * (3.f - 2.f * sw));
			if (const float gw = g_side[s].guard; s == kL && gw > 0.001f)
				GuardFirstPerson(gw * gw * (3.f - 2.f * gw) * g_side[s].guardCap);
			if (const float bw = g_side[s].block; s == kL && bw > 0.001f)
				BlockPose(bw * bw * (3.f - 2.f * bw));
			if (s == kL)
				ParrySwipePose();   // 11-14 on top of the block pose
			const float w = g_side[s].open;
			const float bend = g_side[s].wrist;
			// hold on to the hand while either the fingers or the wrist spring are still away from rest
			const float ctl = std::max(w, std::clamp(std::abs(bend) * 3.f, 0.f, 1.f));
			if (ctl <= 0.001f) {
				if (s == kL) {   // 11-14 no BendWrist: the hand takes the parry's other half of the turn with the twist bones
					ParrySwipeTwist(0, true);
					ParrySwipeTwist(1, true);
				}
				g_nodes.bent[0][s] = g_nodes.bent[1][s] = false;
				g_snap1P[s].valid = false;
				g_nodes.lifted[s] = false;
				continue;
			}
			const float t = w * w * (3.f - 2.f * w);   // smoothstep (fingers)
			const float c = ctl * ctl * (3.f - 2.f * ctl);
			const bool lift = LiftWanted(s);
			if (!lift)
				g_nodes.lifted[s] = false;
			for (int r = 0; r < 2; ++r) {
				if (r == 1 && lift)
					LiftFirstPerson(s, c);
				BendWrist(r, s, c, bend);
				if (s == kL)
					ParrySwipeTwist(r, false);   // 11-14 the twist bones' half (the hand's is in BendWrist's target)
				if (r == 0 && g_cfg.logPose && g_fingerBind) {
					static double lastLog[2] = { -1e9, -1e9 };
					if (g_now - lastLog[s] > 1.0) {
						lastLog[s] = g_now;
						float dt = 0.f, smin = 1e9f, smax = -1e9f;
						for (int k = 0; k < 15; ++k)
							if (auto* n = g_nodes.finger[0][s][k].get()) {
								dt = std::max(dt, n->local.translate.GetDistance(g_fingerT[s][k]));
								smin = std::min(smin, n->local.scale);
								smax = std::max(smax, n->local.scale);
							}
						SKSE::log::info("pose: {} fingers (open {:.2f}, side {:.2f}): joints off bind by up to {:.2f}, scale {:.3f}..{:.3f}",
							kTag[s], w, g_side[s].side, dt, smin, smax);
					}
				}
				for (int k = 0; k < 15; ++k) {   // finger*3+joint: parents before children
					auto* n = g_nodes.finger[r][s][k].get();
					if (!n)
						continue;
					n->local.rotate = Slerp(n->local.rotate, r == 1 ? g_open1P[s][k] : g_open[s][k], t);
					if (r == 1) {
						const RE::NiPoint3 bind{ kFingerT1P[s][k][0], kFingerT1P[s][k][1], kFingerT1P[s][k][2] };
						n->local.translate = n->local.translate + (bind - n->local.translate) * t;
					}
				}
				// every finger joint's parent is a CME node: setting world by hand left them on last frame's CME
				// transforms (fingers torn off the bent palm) - update the whole hand instead
				if (auto* hd = g_nodes.hand[r][s].get()) {
					RE::NiUpdateData ud{};
					hd->Update(ud);
				}
				if (r == 1) {
					auto& sn = g_snap1P[s];
					auto* hd = g_nodes.hand[1][s].get();
					sn.valid = hd != nullptr;
					if (hd)
						sn.hand = hd->local.rotate;
					for (int k = 0; k < 15; ++k)
						if (auto* n = g_nodes.finger[1][s][k].get()) {
							sn.rot[k] = n->local.rotate;
							sn.pos[k] = n->local.translate;
						} else
							sn.valid = false;
				}
				if (r == 1 && g_cfg.logPose) {
					// 1st person after our pose: how far the finger joints still are from the open-hand target (local),
					// and whether the nodes we posed hang under the 1st-person hand at all
					static double lastLog1P[2] = { -1e9, -1e9 };
					if (g_now - lastLog1P[s] > 1.0) {
						lastLog1P[s] = g_now;
						float dt = 0.f, dr = 0.f, smin = 1e9f, smax = -1e9f;
						int found = 0, underHand = 0;
						auto* hd = g_nodes.hand[1][s].get();
						for (int k = 0; k < 15; ++k)
							if (auto* n = g_nodes.finger[1][s][k].get()) {
								++found;
								const RE::NiPoint3 bind{ kFingerT1P[s][k][0], kFingerT1P[s][k][1], kFingerT1P[s][k][2] };
								dt = std::max(dt, n->local.translate.GetDistance(bind));
								dr = std::max(dr, MaxDiff(n->local.rotate, g_open1P[s][k]));
								smin = std::min(smin, n->local.scale);
								smax = std::max(smax, n->local.scale);
								for (auto* p = n->parent; p; p = p->parent)
									if (p == hd) {
										++underHand;
										break;
									}
							}
						auto* f0 = g_nodes.finger[1][s][0].get();
						SKSE::log::info("pose 1P: {} open {:.2f} wrist {:.2f}: {} finger joints ({} under the 1P hand '{}' <- '{}'), "
							"off target T {:.2f} R {:.3f}, scale {:.3f}..{:.3f}; F00 under '{}'; hand T ({:.2f} {:.2f} {:.2f}) S {:.3f}",
							kTag[s], w, bend, found, underHand, hd ? hd->name.c_str() : "-",
							hd && hd->parent ? hd->parent->name.c_str() : "-", dt, dr, smin, smax,
							f0 && f0->parent ? f0->parent->name.c_str() : "-", hd ? hd->local.translate.x : 0.f,
							hd ? hd->local.translate.y : 0.f, hd ? hd->local.translate.z : 0.f, hd ? hd->local.scale : 0.f);
					}
				}
			}
		}
		FlickRootPose();
		FlickBodyPose();
		ThrowUpperPose();
		ThrowPose();
		GunPose();
		Grapple::Pose();   // 11-23
		bh::Pose();
		Chute::Lean();     // 11-26 e
		SlideCut::Pose();  // 12-07 (2.1.1)
	}

	bool InFront(RE::PlayerCharacter* pc, RE::Actor* a, float a_angle);

	// LT opened a parry window: every attacker in front already winding up / swinging gets that swing parried when it lands
	void ArmParry()
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pc || !pl)
			return;
		const auto pp = pc->GetPosition();
		std::vector<ParryArm> arms;
		for (auto& h : pl->highActorHandles) {
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || a->GetPosition().GetDistance(pp) > 400.f)
				continue;
			if (!Attacking(a) || !InFront(pc, a, g_cfg.parryAngle))
				continue;
			arms.push_back({ a->GetHandle(), g_now + g_cfg.parryLead, g_now });
			HB_DEBUG("LT press: {:08X} '{}' is mid-attack - that swing is parried when it lands", a->GetFormID(), a->GetName());
		}
		if (arms.empty())
			return;
		std::scoped_lock lk(g_mx);
		for (auto& a : arms)
			g_parryArmed.push_back(a);
	}

	// main thread, after the animation: the 1st-person hand back to what PoseFingers left if something wrote it since
	void ReassertFirstPersonHand()
	{
		std::scoped_lock lk(g_mx);
		for (int s = 0; s < 2; ++s) {
			auto& sn = g_snap1P[s];
			auto* hd = g_nodes.hand[1][s].get();
			if (!sn.valid || !hd)
				continue;
			float dt = 0.f, dr = MaxDiff(hd->local.rotate, sn.hand);
			float dw = 0.f;   // 11-13 night: a finger's world not its parent's x its local - written world-only (the smp guard's PassEnd did, locals untouched)
			for (int k = 0; k < 15; ++k)
				if (auto* n = g_nodes.finger[1][s][k].get()) {
					dt = std::max(dt, n->local.translate.GetDistance(sn.pos[k]));
					dr = std::max(dr, MaxDiff(n->local.rotate, sn.rot[k]));
					if (n->parent)
						dw = std::max(dw, (n->parent->world * n->local).translate.GetDistance(n->world.translate));
				}
			if (dt < 1e-3f && dr < 1e-3f && dw < 0.05f)
				continue;
			if (dw >= 0.05f) {
				static double lastW = -1e9;
				if (g_now - lastW > 1.0) {
					lastW = g_now;
					SKSE::log::info("1P {} fingers' world off their locals by {:.2f} after our pose - recomputed", kTag[s], dw);
				}
			}
			hd->local.rotate = sn.hand;
			for (int k = 0; k < 15; ++k)
				if (auto* n = g_nodes.finger[1][s][k].get()) {
					n->local.rotate = sn.rot[k];
					n->local.translate = sn.pos[k];
				}
			RE::NiUpdateData ud{};
			hd->Update(ud);
			static double lastLog = -1e9;
			if (g_now - lastLog > 1.0) {
				lastLog = g_now;
				HB_DEBUG("1P {} hand was written again after our pose (fingers T {:.2f} R {:.3f}) - put back", kTag[s], dt, dr);
			}
		}
	}

	// the posed actor's bones again from the camera update: an NPC's graph output reaches its skeleton after its UpdateAnimation
	// (the high double kill's B moved not at all with only the write there), the camera runs after that, before the render
	void PoseApplyLate()
	{
		if (auto* a = g_poseActor.load())
			PoseApply(a);
		if (auto* v = g_dualVictim.load())
			DualShiftBones(v);   // the double kill's B: its body outward (dual_kill.inc) - once a frame, after the graph's write
		bh::LedgeLateHold();   // 11-12 a recruit's air kill: its body held where it was while the clip is not in yet (brotherhood_ledge.inc)
	}

	struct FirstPersonUpdate
	{
		static void thunk(RE::TESCameraState* a_this, RE::BSTSmartPointer<RE::TESCameraState>& a_next)
		{
			func(a_this, a_next);
			PoseFingersLate();   // 11-11 our pass again if the graph's output was written after it
			ReassertFirstPersonHand();
			PoseApplyLate();
			Grapple::RopeLate();
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct ThirdPersonUpdate
	{
		static void thunk(RE::TESCameraState* a_this, RE::BSTSmartPointer<RE::TESCameraState>& a_next)
		{
			func(a_this, a_next);
			PoseFingersLate();   // 11-11 our pass again if the graph's output was written after it
			PoseApplyLate();
			Grapple::RopeLate();   // 11-30
			RunCamApply(a_this);   // 11-22 b
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// 11-30 the attack / block hook's self-check. 1.7.99 put two input handler functions (motion gesture, sixaxis) ahead of the rest,
	// so AttackBlockHandler::ProcessButton moved from vtable slot 4 to 6; the hook picks its slot by game version. Should a later
	// version move it again: attack / block presses in play that the input sink sees while the hook was never called write one
	// warn. Logging only - nothing here changes what a press does
	std::atomic<std::uint32_t> g_abhCalls{ 0 };
	std::uint32_t              g_abhPresses = 0;
	std::size_t                g_abhSlot = 0x4;

	// ---- event sinks -----------------------------------------------------------------------------------------
	class InputSink : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			auto* ue = RE::UserEvents::GetSingleton();
			if (!a_event || !ue)
				return RE::BSEventNotifyControl::kContinue;
			for (auto* e = *a_event; e; e = e->next) {
				if (e->GetEventType() != RE::INPUT_EVENT_TYPE::kButton)
					continue;
				auto* b = e->AsButtonEvent();
				if (g_cfg.lure && b->GetDevice() == RE::INPUT_DEVICE::kKeyboard && b->GetIDCode() == static_cast<std::uint32_t>(g_cfg.whistleKey)) {
					// mapper presses and lets go of within one frame may never reach the game's input)
					if (b->IsDown() || b->IsUp()) {
						auto* ui = RE::UI::GetSingleton();
						const bool paused = !ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::Console::MENU_NAME);
						HB_DEBUG("whistle key {} (input event){}{}", b->IsDown() ? "down" : "up",
							b->IsUp() ? fmt::format(" after {:.2f} s", b->HeldDuration()) : std::string(), paused ? ", game paused / console" : "");
						if (b->IsUp() && b->HeldDuration() < g_cfg.whistleTap && !paused)
							g_whistleReq = true;
					}
					continue;
				}
				const auto& name = b->QUserEvent();
				if (b->IsDown() && name == ue->activate)
					SleepPick::OnActivateDown();   // 12-15
				if (b->IsDown())
					;   // (a diagnosis of the development build, not in this version)
				const int s = name == ue->leftAttack ? kL : name == ue->rightAttack ? kR : -1;
				if (s < 0)
					continue;
				if (b->IsDown() && g_abhPresses < 10 && g_abhCalls.load() == 0) {   // the attack / block hook's self-check (above): logging only
					auto* ui = RE::UI::GetSingleton();
					if (ui && !ui->GameIsPaused() && ++g_abhPresses == 10)
						SKSE::log::warn("attack / block hook (AttackBlockHandler vtable slot {}): 10 attack / block presses in play and not called yet - "
							"if LT / RT never starts a kill or a riposte, game {} moved that function", g_abhSlot, REL::Module::get().version().string());
				}
				std::scoped_lock lk(g_mx);
				auto& st = g_side[s];
				if (b->IsPressed()) {
					if (b->IsDown()) {
						// 11-17 bDualParryOnly: with one bracer (no right blade) LT is no parry - the right weapon's own block (under g_mx)
						const bool parryOn = g_cfg.parry && (!g_cfg.dualParryOnly || !g_nodes.out[kR].empty());
						if (s == kL && g_cfg.parry)
							HB_DEBUG("LT press: {}", !parryOn ? "no parry (bDualParryOnly, one bracer)" : g_now - st.pressAt >= g_cfg.parryCooldown ? "parry window open" :
								"no window (fParryCooldown since the last press)");
						if (g_now - st.pressAt >= g_cfg.parryCooldown) {
							st.windowAt = g_now;
							if (s == kL && parryOn && g_cfg.parryLead > 0.f)
								SKSE::GetTaskInterface()->AddTask([]() { ArmParry(); });
						}
						st.pressAt = g_now;
					}
					st.held = true;
					st.lastEvent = g_now;
				} else if (st.held) {
					st.held = false;
					st.released = g_now;
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_inputSink;

	// the inis read again when the journal closes (one edited by hand while the game runs). Main thread, under the pose lock
	class MenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* e, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (e && !e->opening && e->menuName == RE::JournalMenu::MENU_NAME)
				QueueSettingsReread("the journal closed");
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_menuSink;

	void QueueSettingsReread(const char* a_why)
	{
		SKSE::GetTaskInterface()->AddTask([a_why]() {
			std::scoped_lock lk(g_mx);
			LoadConfig();
			BuildOpenPose();
			g_bindSkel.clear();   // the skeleton-read hand pose again, with the new settings
			g_bind1P = false;
			g_rescanAcc = 1e9f;
			SKSE::log::info("settings re-read ({})", a_why);
		});
	}

#include "menu.inc"   // 3.0.1: the settings menu (SKSE Menu Framework)

	class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent* e, RE::BSTEventSource<RE::TESHitEvent>*) override
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			// 11-19 b the robes: the player struck someone (not an assassination's own blow: that one is the witnesses' business)
			if (e && pc && e->cause.get() == pc && e->target && !g_killActive &&
				!(g_throwProj[3] && e->projectile == g_throwProj[3]->GetFormID()))   // not the smoke bomb landing by someone
				if (auto* hitA = e->target->As<RE::Actor>(); hitA && hitA != pc)
					Disguise::PlayerStruck(hitA);
			if (e && pc && e->cause.get() == pc && BhStormHit(e))
				return RE::BSEventNotifyControl::kContinue;
			if (e && pc && g_gunBow && e->cause.get() == pc && e->target && e->source == g_gunBow->GetFormID()) {
				GunOnHit(e);
				return RE::BSEventNotifyControl::kContinue;
			}
			if (auto* xw = XbowWeap(); e && pc && xw && g_sndXbowHit && e->cause.get() == pc && e->target && e->source == xw->GetFormID() && g_now - g_xbowShotAt < 4. &&
										 pc->GetEquippedObject(false) != xw && pc->GetEquippedObject(true) != xw && !e->flags.any(RE::TESHitEvent::Flag::kHitBlocked))
				if (auto* t = e->target->As<RE::Actor>(); t && t != pc) {
					auto pos = t->GetPosition();
					pos.z += 90.f;
					Play(g_sndXbowHit, nullptr, &pos);
				}
			// crossbow not in hand) adds g_cfg.xbowBonus the gun's way: Archery, the bow perks, the sneak bonus, the armor
			if (auto* xw = XbowWeap(); e && pc && xw && g_cfg.xbowBonus > 0.f && e->cause.get() == pc && e->target && e->source == xw->GetFormID() &&
										 g_now - g_xbowShotAt < 4. && pc->GetEquippedObject(false) != xw && pc->GetEquippedObject(true) != xw) {
				if (auto* t = e->target->As<RE::Actor>(); t && !t->IsDead()) {
					auto th = t->GetHandle();
					SKSE::GetTaskInterface()->AddTask([th, blocked = e->flags.any(RE::TESHitEvent::Flag::kHitBlocked), flagged = e->flags.any(RE::TESHitEvent::Flag::kSneakAttack)]() {
						auto* me = RE::PlayerCharacter::GetSingleton();
						auto  ta = th.get();
						if (!me || !ta || ta->IsDead() || IsFriend(ta.get()))
							return;   // a friend in the way: the bolt's own damage only
						RangedKillOnExit tell{ ta.get(), "xbow" };
						const bool sneak = flagged || (me->IsSneaking() && ta->RequestDetectionLevel(me) <= 0);
						auto*      bow = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x03B562);   // Longbow: what the perks' conditions look at (as the gun)
						float      v = g_cfg.xbowBonus * (1.f + me->AsActorValueOwner()->GetActorValue(RE::ActorValue::kArchery) * g_cfg.gunArchery);
						if (bow)
							RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModAttackDamage, me, bow, ta.get(), &v);
						float sneakMult = 1.f;
						if (sneak) {
							auto* gs = RE::GameSettingCollection::GetSingleton();
							auto* s = gs ? gs->GetSetting("fCombatSneakBowMult") : nullptr;
							sneakMult = s ? s->GetFloat() : 2.f;
							if (bow)
								RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSneakAttackMult, me, bow, ta.get(), &sneakMult);
							v *= sneakMult;
						}
						v *= 1.f - std::clamp(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDamageResist) * 0.0012f, 0.f, 0.8f);
						if (blocked)
							v *= 0.3f;
						const float was = ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
						ta->DoDamage(v, me, false);
						SKSE::log::info("crossbow: hit {:08X} '{}' +{:.1f} on top of the bolt's own, health {:.1f} -> {:.1f}{}{}", ta->GetFormID(), ta->GetName(), v, was,
							ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth), sneak ? fmt::format(", sneak x{:.1f}", sneakMult) : std::string(), blocked ? ", blocked" : "");
					});
				}
				return RE::BSEventNotifyControl::kContinue;
			}
			// a thrown knife: the bow's 1 damage is the engine's, the rest is here. The needles are spells and make no hit event
			if (e && pc && g_throwBow && e->cause.get() == pc && e->target && e->source == g_throwBow->GetFormID()) {
				auto* t = e->target->As<RE::Actor>();
				const bool blocked = e->flags.any(RE::TESHitEvent::Flag::kHitBlocked);
				if (g_throwProj[3] && e->projectile == g_throwProj[3]->GetFormID())
					return RE::BSEventNotifyControl::kContinue;   // the smoke bomb landing
				if (t && ward::Turn(t, "a thrown knife"))   // 11-17 the ring of deflection
					return RE::BSEventNotifyControl::kContinue;
				// how hard: a hit on an actor names no projectile (only on statics), so the oldest still in the air
				float charge = 0.f;
				bool  sure = false;
				int   qItem = 0;
				{
					std::scoped_lock lk(g_mx);
					std::erase_if(g_thrownQ, [](const Thrown& q) { return g_now - q.at > 6. || (q.sure && g_now > q.expire); });
					// 11-22 QA: not simply the oldest - a knife that missed (it lies on the ground, 6 s in the queue) took the star's hit after it.
					// The one whose projectile is gone or within reach of the one hit, the oldest of those; none: the oldest
					auto pick = g_thrownQ.end();
					const auto tp = e->target->GetPosition();
					for (auto it = g_thrownQ.begin(); it != g_thrownQ.end(); ++it) {
						auto p = it->proj.get();
						if (!p || p->GetPosition().GetDistance(tp) < 400.f) {
							pick = it;
							break;
						}
					}
					if (pick == g_thrownQ.end() && !g_thrownQ.empty())
						pick = g_thrownQ.begin();
					RE::ProjectileHandle pickProj{};
					if (pick != g_thrownQ.end()) {
						charge = pick->charge;
						sure = pick->sure;
						qItem = pick->item;
						pickProj = pick->proj;
						g_thrownQ.erase(pick);
					}
					if (qItem == 4 || (g_throwProj[4] && e->projectile == g_throwProj[4]->GetFormID())) {
						qItem = 4;
						if (t)   // that star: no noise where it ends
							for (auto& st : g_stars)
								if (!st.hit && (!pickProj || st.h == pickProj)) {
									st.hit = true;
									break;
								}
					}
				}
				if (qItem == 4) {   // 11-21 the throwing star
					auto pos = e->target->GetPosition();
					pos.z += 90.f;
					if (t && !blocked)
						Play(g_sndKnifeHit, nullptr, &pos);
					if (t && !t->IsDead()) {
						auto th = t->GetHandle();
						SKSE::GetTaskInterface()->AddTask([th, blocked, flagged = e->flags.any(RE::TESHitEvent::Flag::kSneakAttack)]() {
							auto* me = RE::PlayerCharacter::GetSingleton();
							auto  ta = th.get();
							if (!me || !ta || IsFriend(ta.get()))
								return;
							RangedKillOnExit tell{ ta.get(), "star" };
							const bool sneak = flagged || (me->IsSneaking() && ta->RequestDetectionLevel(me) <= 0);
							float      sneakMult = 1.f;
							const float dmg = KnifeDamage(me, ta.get(), 0.f, sneak, blocked, &sneakMult) * g_cfg.starDamage;
							ta->DoDamage(dmg, me, false);
							me->AddSkillExperience(RE::ActorValue::kOneHanded, 3.f);
							if (!ta->IsDead() && !blocked && g_cfg.starStagger > 0.f && !ta->IsInKillMove()) {
								const float h = ta->GetHeadingAngle(me->GetPosition(), false);
								ta->SetGraphVariableFloat("staggerDirection", (h >= 0.f ? h : 360.f + h) / 360.f);
								ta->SetGraphVariableFloat("staggerMagnitude", g_cfg.starStagger);
								ta->NotifyAnimationGraph("staggerStart");
							}
							SKSE::log::info("throw hit: star on {:08X} '{}' {:.1f}{}{}, health now {:.1f}", ta->GetFormID(), ta->GetName(), dmg, sneak ? " (sneak)" : "",
								blocked ? " (blocked)" : "", ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth));
						});
					}
					return RE::BSEventNotifyControl::kContinue;
				}
				const float before = t ? t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) : 0.f;
				const bool flagged = e->flags.any(RE::TESHitEvent::Flag::kSneakAttack);
				SKSE::log::info("throw hit: {:08X} '{}' source {:08X} projectile {:08X} charge {:.2f}{}{}, health {:.1f}", e->target->GetFormID(), e->target->GetName(), e->source, e->projectile, charge,
					flagged ? " sneak" : "", blocked ? " blocked" : "", before);
				auto pos = e->target->GetPosition();
				pos.z += 90.f;
				if (t && !blocked)
					Play(g_sndKnifeHit, nullptr, &pos);
				// 11-11 the flick's knife: a humanoid enemy it hits dies (an essential one: knocked out, iEssential)
				if (sure && t && !t->IsDead() && (!g_kwNPC || t->HasKeyword(g_kwNPC)) && IsEnemy(t, pc)) {
					g_flickHitAt = g_now;
					auto th = t->GetHandle();
					SKSE::GetTaskInterface()->AddTask([th]() {
						auto* me = RE::PlayerCharacter::GetSingleton();
						auto  ta = th.get();
						if (!me || !ta)
							return;
						RangedKillOnExit tell{ ta.get(), "knife" };
						if (ta->IsEssential())
							ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
						else
							SureKill(ta.get(), me);
						me->AddSkillExperience(RE::ActorValue::kOneHanded, 10.f);
						SKSE::log::info("flick hit: {:08X} '{}' {}", ta->GetFormID(), ta->GetName(), ta->IsDead() ? "killed" : "knocked out / alive");
					});
					return RE::BSEventNotifyControl::kContinue;
				}
				if (sure)
					SKSE::log::info("flick hit: {:08X} '{}' is no humanoid enemy - a plain knife", e->target->GetFormID(), e->target->GetName());
				if (t && !t->IsDead()) {
					auto th = t->GetHandle();
					SKSE::GetTaskInterface()->AddTask([th, charge, flagged, blocked, before]() {
						auto* me = RE::PlayerCharacter::GetSingleton();
						auto  ta = th.get();
						if (!me || !ta)
							return;
						if (IsFriend(ta.get())) {   // 11-20 a follower walked into its line: the bow's 1 damage and no more (it was "caught unarmed": dead)
							SKSE::log::info("throw hit: {:08X} '{}' is on the player's side - nothing added to the engine's hit", ta->GetFormID(), ta->GetName());
							return;
						}
						RangedKillOnExit tell{ ta.get(), "knife" };
						const bool sneak = flagged || (me->IsSneaking() && ta->RequestDetectionLevel(me) <= 0);
						float      sneakMult = 1.f;
						if (g_cfg.killUnarmed && (!g_kwNPC || ta->HasKeyword(g_kwNPC)) && !ta->AsActorState()->IsWeaponDrawn()) {
							if (ta->IsEssential())
								ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
							else
								SureKill(ta.get(), me);
							me->AddSkillExperience(RE::ActorValue::kOneHanded, 5.f);
							SKSE::log::info("throw hit: {:08X} '{}' had no weapon drawn - {}", ta->GetFormID(), ta->GetName(), ta->IsDead() ? "killed" : "knocked out");
							return;
						}
						if (sneak && g_cfg.throwSneakKill && HumanoidPrey(ta.get())) {
							if (ta->IsEssential())
								ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
							else
								SureKill(ta.get(), me);
							me->AddSkillExperience(RE::ActorValue::kOneHanded, 8.f);
							SKSE::log::info("throw hit: {:08X} '{}' unseen (sneak attack{}) - {}", ta->GetFormID(), ta->GetName(), flagged ? ", flagged" : "", ta->IsDead() ? "killed" : "knocked out");
							return;
						}
						const float dmg = KnifeDamage(me, ta.get(), charge, sneak, blocked, &sneakMult);
						const float mid = ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
						ta->DoDamage(dmg, me, false);
						me->AddSkillExperience(RE::ActorValue::kOneHanded, 5.f);
						SKSE::log::info("throw hit: {:08X} health {:.1f} -> engine {:.1f} -> {:.1f}: knife {:.1f}, one-handed {:.0f}, sneak x{:.1f}{}, charge {:.2f}, armor {:.0f}", ta->GetFormID(), before, mid, ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth), dmg,
							me->AsActorValueOwner()->GetActorValue(RE::ActorValue::kOneHanded), sneakMult, flagged ? " (flagged)" : "", charge, ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDamageResist));
					});
				}
				return RE::BSEventNotifyControl::kContinue;
			}
			if (!g_cfg.enable || !g_cfg.damage || !e || !pc || e->cause.get() != pc || !e->target)
				return RE::BSEventNotifyControl::kContinue;
			if (e->source != 0 && e->source != kUnarmedID)
				return RE::BSEventNotifyControl::kContinue;
			if (e->flags.any(RE::TESHitEvent::Flag::kHitBlocked)) {
				// was struck; no damage of ours, as before
				auto* bt = e->target->As<RE::Actor>();
				if (bt && bt != pc && !IsFriend(bt)) {
					bool blade = false;
					{
						std::scoped_lock lk(g_mx);
						blade = g_now - g_side[kL].lastOut < 0.3 || g_now - g_side[kR].lastOut < 0.3;
						if (blade && bt == lastTarget_ && g_now - lastHit_ < 0.05)   // the same swing reported twice
							blade = false;
						else if (blade) {
							lastTarget_ = bt;
							lastHit_ = g_now;
						}
					}
					if (blade) {
						auto pos = bt->GetPosition();
						pos.z += 90.f;
						const int r = Play(g_sndBladeClash ? g_sndBladeClash : g_sndBlockHit, nullptr, &pos);
						HB_DEBUG("blade blocked by {:08X} '{}': the clash ({})", bt->GetFormID(), bt->GetName(), r);
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}
			auto* target = e->target->As<RE::Actor>();
			if (!target || target == pc || target->IsDead())
				return RE::BSEventNotifyControl::kContinue;
			if (IsFriend(target))   // 11-20 a swing that grazed a follower: the fist's own damage, not the blade's (sneaking, that was the one-hit kill)
				return RE::BSEventNotifyControl::kContinue;
			{
				std::scoped_lock lk(g_mx);
				const bool blade = g_now - g_side[kL].lastOut < 0.3 || g_now - g_side[kR].lastOut < 0.3;
				if (!blade)
					return RE::BSEventNotifyControl::kContinue;
				if (target == lastTarget_ && g_now - lastHit_ < 0.05)   // the same swing reported twice
					return RE::BSEventNotifyControl::kContinue;
				if (g_kill.active && g_kill.kit >= 0 && g_kill.target.get().get() == target)
					return RE::BSEventNotifyControl::kContinue;
				if (g_kill.active && g_mutePlayer.load() && g_kill.target.get().get() == target)   // 11-19 an unseen kill: no damage by the player on it
					return RE::BSEventNotifyControl::kContinue;
				lastTarget_ = target;
				lastHit_ = g_now;
			}
			const bool sneak = e->flags.any(RE::TESHitEvent::Flag::kSneakAttack);
			const float skill = pc->AsActorValueOwner()->GetActorValue(RE::ActorValue::kOneHanded);
			float dmg = g_cfg.bladeDamage + skill * g_cfg.skillMult;
			// (none: the right blade the only one out); the game's weapon formula, base x (1 + One-Handed / 200), then the perks
			// (Armsman ...) as for an Iron Sword (0x12EB7)
			bool rightSwing = false;
			{
				auto* proc = pc->GetActorRuntimeData().currentProcess;
				auto* high = proc ? proc->high : nullptr;
				auto* ad = high ? high->attackData.get() : nullptr;
				std::scoped_lock lk(g_mx);
				const bool rOut = g_now - g_side[kR].lastOut < 0.3, lOut = g_now - g_side[kL].lastOut < 0.3;
				rightSwing = rOut && (ad ? !ad->IsLeftAttack() : !lOut);
			}
			if (rightSwing && g_cfg.rightSword > 0.f) {
				dmg = g_cfg.rightSword * (1.f + skill * 0.005f);
				if (auto* sword = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x012EB7))   // IronSword
					RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModAttackDamage, pc, sword, target, &dmg);
			}
			float sneakX = g_cfg.sneakMult;
			if (sneak && !g_cfg.sneakKill && rightSwing && g_cfg.rightSword > 0.f) {
				auto* gs = RE::GameSettingCollection::GetSingleton();
				auto* s = gs ? gs->GetSetting("fCombatSneak1HDaggerMult") : nullptr;
				sneakX = s ? s->GetFloat() : 3.f;
				if (auto* dagger = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x01397E))   // IronDagger
					RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSneakAttackMult, pc, dagger, target, &sneakX);
			}
			if (sneak)
				dmg = g_cfg.sneakKill ? target->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) + 1000.f :
				                        dmg * sneakX;
			target->DoDamage(dmg, pc, true);
			auto pos = target->GetPosition();
			pos.z += 90.f;
			if (g_sndBladeHit)
				Play(g_sndBladeHit, nullptr, &pos, g_cfg.bladeHitVol);
			else
				Play(g_sndStab, nullptr, &pos);
			SKSE::log::info("blade hit {:08X} '{}' dmg {:.1f}{}{}", target->GetFormID(), target->GetName(), dmg,
				sneak ? fmt::format(" (sneak x{:.1f})", sneakX) : std::string{}, rightSwing ? " (right: as a sword)" : "");
			return RE::BSEventNotifyControl::kContinue;
		}

	private:
		RE::Actor* lastTarget_ = nullptr;
		double     lastHit_ = -1e9;
	} g_hitSink;

	// a corpse (checked there), and the line is voiced (not Fuz Ro D'oh's timing). The game keeps the subtitles in a list by speaker
	// (SubtitleManager) and a speaker's entry goes when its line is over - what a speaker does while it lives. One killed mid-sentence
	// leaves its entry behind (taken as the cause, not seen in a disassembly): the line stays until someone else speaks, and a floating-
	// subtitle mod keeps it over the body. So a dying one's entries are taken out here; with the kills from behind allowed in a fight it
	// happens more often. The log says whenever there was one to take out - or never, if this is not the cause
	class DeathSubtitleSink : public RE::BSTEventSink<RE::TESDeathEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent* e, RE::BSTEventSource<RE::TESDeathEvent>*) override
		{
			auto* a = e && e->actorDying ? e->actorDying->As<RE::Actor>() : nullptr;
			auto* sm = a && g_cfg.deadSubtitles ? RE::SubtitleManager::GetSingleton() : nullptr;
			if (!sm)
				return RE::BSEventNotifyControl::kContinue;
			const RE::ObjectRefHandle h = a->GetHandle();
			int  n = 0;
			bool cur = false;
			{
				RE::BSSpinLockGuard g(sm->lock);
				for (auto i = sm->subtitles.size(); i-- > 0;)
					if (sm->subtitles[i].speaker == h) {
						sm->subtitles.erase(sm->subtitles.begin() + i);
						++n;
					}
				if (sm->currentSpeaker == h) {
					sm->currentSpeaker.reset();
					cur = true;
				}
			}
			if (n || cur)
				SKSE::log::info("subtitles: {:08X} '{}' died mid-sentence - {} line(s) of its taken off the screen{}", a->GetFormID(), a->GetName(), n,
					cur ? " (it was the one shown)" : "");
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_deathSubtitleSink;

	// ---- RB + ABXY --------------------------------------------------------------------------------------------
	// (ThrowPadCode: pad.inc)
	bool          g_thHeld = false;    // RB down and taken by us
	bool          g_thUsed = false;    // something was asked for during this hold
	std::uint32_t g_thSwallow = 0;     // item buttons whose press we took, until they are released
	// the release injected one poll after a held-back tap of RB was replayed as a press
	RE::ButtonEvent*  g_thSynthUp = nullptr;
	bool              g_thPendingUp = false;
	RE::BSFixedString g_thUpEvent;
	std::uint32_t     g_thUpId = 0;
	// 11-22 the wrist's layer (D-pad left), and for both layers a tap given back to the game later (the double tap's wait) or right away
	bool g_wrHeld = false, g_wrUsed = false;
	struct LayerTap
	{
		bool              wait = false;      // a lone tap held back, from upAt
		double            upAt = 0.0;        // LayerClock (11-22 QA: real time - the game's stands still in a menu and the window never ended)
		bool              dropping = false;  // the second press of a double tap with the layer not ready: nobody's, until it is up
		bool              pendUp = false;    // the replayed press went out last poll: its release this one
		int               missed = 0;        // 11-22 QA: polls in a row with the layer held and no event of its button (LayerLost)
		RE::INPUT_DEVICE  dev = RE::INPUT_DEVICE::kGamepad;   // 11-25 the keyboard's bars give their taps back too (kb_bars.inc)
		RE::BSFixedString ev;
		std::uint32_t     id = 0;
		RE::ButtonEvent*  down = nullptr;
		RE::ButtonEvent*  up = nullptr;
	};
	LayerTap g_thTap, g_wrTap;
	int      g_faceMissed[kPadCodes] = {};   // 11-22 QA: the same for a swallowed A / B / X / Y (g_thSwallow; 3.0.1 any button, bit = its code - 266)
	inline double LayerClock() { return static_cast<double>(GetTickCount64()) * 0.001; }

	// a wheel of Wheeler is open: it slows time (wheelBehavior.ini SlowTimeScale), RB and B are its own then
	bool ThrowWheelOpen()
	{
		return RE::BSTimer::QGlobalTimeMultiplier() < 0.9f;
	}

	bool ThrowInGame()
	{
		auto* ui = RE::UI::GetSingleton();
		return ui && !ui->GameIsPaused() && !ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) && !ThrowWheelOpen();
	}

	// RB went down: does it open the layer?
	// 11-18 report (keyboard keys did nothing): a_pad = false for the keyboard's own keys - the shout slot only matters to RB
	// 11-22 QA: a_rb = the button asking is RB as the layer (iModifier 275). The D-pad's layers are not held up by RB's two rules (with 275 kept
	// from an old ini a shout in the slot / a bow drawn shut the wrist's layer on D-pad left); a keyboard key keeps the weapon rule as it was
	// (the key throws at once: not with a two-hander or a bow in the hands)
	bool ThrowLayerReady(bool a_pad = true, bool a_rb = true)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* cm = RE::ControlMap::GetSingleton();
		if (!pc || !cm || !ThrowInGame() || !cm->IsFightingControlsEnabled())
			return false;
		const bool rbLayer = a_pad && a_rb && g_cfg.throwMod == g_cfg.padUse;
		if (auto* power = pc->GetActorRuntimeData().selectedPower; rbLayer && power && power->Is(RE::FormType::Shout))   // 11-21 RB only
			return false;   // a shout in the slot: RB stays the game's (tap and multi-word hold)
		if (!WearsBracer(pc) || pc->IsOnMount() || pc->IsInKillMove() || g_killActive || g_airBusy || g_airRun.state != 0 ||
			pc->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			return false;
		if ((rbLayer || !a_pad) && pc->AsActorState()->IsWeaponDrawn())   // these need the right hand on them (ArcherPad has RB with its crossbow; 11-22 RB only)
			if (auto* w = pc->GetEquippedObject(false); w && w->Is(RE::FormType::Weapon)) {
				auto* weap = w->As<RE::TESObjectWEAP>();
				if (weap->IsTwoHandedSword() || weap->IsTwoHandedAxe() || weap->IsBow() || weap->IsCrossbow() || weap->IsStaff())
					return false;
			}
		return true;
	}

	void ThrowNeutralise(RE::ButtonEvent* a_b)
	{
		using namespace std::string_view_literals;
		a_b->SetUserEvent(""sv);
		a_b->SetIDCode(0);
		a_b->GetRuntimeData().value = 0.f;
		a_b->GetRuntimeData().heldDownSecs = 0.f;
	}

	bool LTIsBlade(RE::PlayerCharacter* pc);

	// LT + RB / RT can happen now: the left hand empty and on its blade, nothing else going on. The shout slot does not matter: with LT held, RB is not a shout
	bool ChordReady(RE::PlayerCharacter* pc)
	{
		auto* cm = RE::ControlMap::GetSingleton();
		if (!pc || !cm || !ThrowInGame() || !cm->IsFightingControlsEnabled())
			return false;
		if (!WearsBracer(pc) || pc->IsOnMount() || pc->IsInKillMove() || g_killActive || g_airBusy || g_airRun.state != 0 ||
			pc->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			return false;
		return LTIsBlade(pc);
	}

	bool RiposteOpen()
	{
		std::scoped_lock lk(g_mx);
		return g_now >= g_riposte.from && g_now <= g_riposte.until;
	}

	// 11-21: two choices in one global - the tool + 8 x the wrist's (0 gun, 1 sleep, 2 frenzy). A needle asked for as a tool (a keyboard key,
	// an old save) is the wrist's
	void SelSave()
	{
		if (g_selGlobal)
			g_selGlobal->value = static_cast<float>(g_thSel.load() + 8 * WristIdx(g_wristSel.load()));
	}
	namespace Chute
	{
		extern std::atomic<int> g_owned;   // chute.inc (twice a second)
	}
	inline bool ChuteOwned() { return Chute::g_owned.load() > 0; }
	void WristSelect(int a_w)
	{
		g_wristSel = a_w;
		SelSave();
		g_hudPingW = g_now;
		RE::PlaySound("UIMenuFocus");
	}
	// the throwing star (6 recruits since 11-26 g; 3 before) and the crossbow (6) earned; 11-22 test: or the MCM's 'Craft without Ezio's quests'
	// (HiddenBlade_Ezio.esp 0x801) on - it opens the Brotherhood, so these as well
	bool ToolEarned(int a_item)
	{
		if (a_item != 4 && a_item != 5)
			return true;
		if ((bh::g_ezioCraft && bh::g_ezioCraft->value >= 1.f) || HbNoQuests())
			return true;
		return g_bhRecruits.load() >= (a_item == 4 ? kStarRecruits : kXbowRecruits);
	}
	// 11-26 lock the grapple (grapple.inc's CanAim, its LB + RB note): 9 recruits, or the MCM's 'Craft without Ezio's quests' as the tools above
	bool GrappleEarned()
	{
		return (bh::g_ezioCraft && bh::g_ezioCraft->value >= 1.f) || HbNoQuests() || g_bhRecruits.load() >= kGrappleRecruits;
	}

	void ThrowSelect(int a_item)
	{
		if (a_item == 2 || a_item == 3) {
			WristSelect(a_item);
			return;
		}
		if (!ToolEarned(a_item)) {
			RE::PlaySound("UIMenuCancel");
			SKSE::log::info("throw: tool {} locked ({} recruit(s))", a_item, g_bhRecruits.load());
			return;
		}
		g_thSel = a_item;
		SelSave();
		g_hudPing = g_now;
		RE::PlaySound("UIMenuFocus");
	}
	// the tools not made yet (11-21: the throwing star comes next, the crossbow later): chosen, shown, not used
	RE::TESObjectWEAP* XbowWeap();
	bool ToolReady(int a_item)
	{
		return a_item == 0 || a_item == 1 || (a_item == 4 && g_throwAmmo[4] && g_throwMisc[4] && ToolEarned(4)) ||
		       (a_item == 5 && XbowWeap() && ToolEarned(5));   // 11-21 + the crossbow; both earned by recruits
	}

	void ChordStartThrow()
	{
		const int item = g_thSel.load();
		if (g_thHeld)
			g_thUsed = true;   // 11-22 QA: LB held through the chord: its release is no dodge
		if (g_wrHeld)
			g_wrUsed = true;
		if (!ToolReady(item)) {   // 11-21: RB taken all the same (no shout out of LT + RB)
			g_chRB = true;
			g_ltChord = true;
			g_hudPing = g_now;
			RE::PlaySound("UIMenuCancel");
			SKSE::log::info("chord: LT + RB, tool {} not there yet", item);
			return;
		}
		g_chRB = true;
		g_chThrowing = true;
		g_ltChord = true;
		g_chBlockStop = true;
		g_throwReq = item;
		g_thCharging = item != 4;   // 11-21 the throwing star: no wind-up, out as soon as the arm can
		g_thAimHeld = item == 1;
		g_hudPing = g_now;
		SKSE::log::info("chord: LT + RB, throwable {}", item);
	}

	std::uint32_t g_kbSwallow = 0;

	// a key of its own per item (MCM, keyboard): pressed = the same request as LT + RB, held = the wind-up / the aim, released = thrown; the choice follows
	void ThrowKeyboard(RE::ButtonEvent* a_b)
	{
		int item = -1;
		for (int i = 0; i < 4; ++i)
			if (g_cfg.throwKb[i] > 0 && a_b->GetIDCode() == static_cast<std::uint32_t>(g_cfg.throwKb[i]))
				item = i;
		if (item < 0)
			return;
		const std::uint32_t bit = 1u << item;
		if (a_b->IsDown()) {
			if (ThrowLayerReady(false)) {
				g_kbSwallow |= bit;
				ThrowNeutralise(a_b);
				// 11-22 QA: a needle's key fires that needle and leaves the wrist's choice alone (ThrowSelect made it the wrist's for good:
				// block + attack then fired needles, and no key chooses the gun again)
				if (item < 2)
					ThrowSelect(item);
				g_throwReq = item;
				g_thCharging = true;
				g_thAimHeld = item == 1;
			}
		} else if (g_kbSwallow & bit) {
			if (!a_b->IsPressed()) {
				g_kbSwallow &= ~bit;
				g_thCharging = false;
				g_thAimHeld = false;
			}
			ThrowNeutralise(a_b);
		}
	}

	// the left trigger / the left mouse-block button, by its user event (keyboards and rebinds included)
	// 11-11: LT as it comes, and since when it is held (the flick) - a bounce (up and down again within the debounce) keeps the time
	void LTTrack(RE::ButtonEvent* b)
	{
		if (b->IsPressed()) {
			if (!g_ltRaw && g_now - g_ltUpAt.load() >= g_cfg.triggerDebounce)
				g_ltDownAt = g_now;
			g_ltRaw = true;
			g_ltSeen = g_now;
		} else if (g_ltRaw) {
			g_ltRaw = false;
			g_ltUpAt = g_now;
		}
	}

	void RTTrack(RE::ButtonEvent* b)
	{
		if (b->IsPressed()) {
			if (!g_rtRaw && g_now - g_rtUpAt.load() >= g_cfg.triggerDebounce)
				g_rtDownAt = g_now;
			g_rtRaw = true;
			g_rtSeen = g_now;
		} else if (g_rtRaw) {
			g_rtRaw = false;
			g_rtUpAt = g_now;
		}
	}

	void ChordLT(RE::ButtonEvent* b)
	{
		if (b->IsPressed() && !g_ltRaw && g_now - g_ltUpAt.load() >= g_cfg.triggerDebounce)
			g_ltDownAt = g_now;
		if (b->IsPressed()) {
			if (b->IsDown()) {
				auto* pc = RE::PlayerCharacter::GetSingleton();
				// RB first, then LT: LT + RB, and no kill out of the LT (11-21: only while RB is still the layer's button, iModifier 275)
				if (g_cfg.throwMod == g_cfg.padUse && g_thHeld && !g_thUsed && ChordReady(pc)) {
					g_thHeld = false;
					g_thUsed = false;
					ChordStartThrow();
				}
				if (g_kbSwallow != 0) {   // a keyboard key held: the block button calls it off
					g_throwCancel = true;
					g_thCharging = false;
					g_thAimHeld = false;
					if (g_kbSwallow & 0x300u) {   // 11-25 Shift + V / B (kb_bars.inc kKbUseBit): the gun as well, and its release fires nothing
						g_gunCancelReq = true;
						g_rtNeedleHeld = false;
						g_kbSwallow &= ~0x300u;
						SKSE::log::info("kb: the block button - the keyboard's use called off");
					}
				}
			}
			g_ltRaw = true;
			g_ltSeen = g_now;
		} else if (g_ltRaw) {
			g_ltRaw = false;
			g_ltUpAt = g_now;
		}
	}

	void ChordRT(RE::ButtonEvent* b)
	{
		if (b->IsDown()) {
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!g_rtRaw && g_now - g_rtUpAt.load() >= g_cfg.triggerDebounce)
				g_rtDownAt = g_now;   // 11-11 the flick: RT held since
			g_rtRaw = true;
			g_rtSeen = g_now;
			if (!g_rtSwallow && g_ltRaw && !g_chThrowing && pc && (g_wristSel.load() == 6 || pc->IsInMidair()) && Chute::Ask(pc)) {   // 11-26 the parachute: open / fold / the updraft (11-26 g: in the air whatever is chosen)
				g_rtSwallow = true;
				g_ltChord = true;
				g_chBlockStop = true;
				if (g_wrHeld)
					g_wrUsed = true;
				g_hudPingW = g_now;
				SKSE::log::info("chord: LT + RT (the parachute)");
			}
			if (!g_rtSwallow && g_ltRaw && !g_chThrowing && g_wristSel.load() != 6 && (g_cfg.gunEnable || g_wristSel.load() >= 2) && HbUnlocked() && pc && !RiposteOpen() && !pc->IsInMidair() && ChordReady(pc)) {   // 11-22 QA: needles without the gun's switch
				// 11-21: what the wrist has chosen (LT + ABX): the gun, or a needle - held to aim, let go to fire, as LT + RB did it
				const int w = g_wristSel.load();
				const bool needle = (w == 2 || w == 3) && GunNeedleAllowed(pc);
				if (!needle && !g_cfg.gunEnable)
					return;   // the gun off, the needle not allowed now: RT is the game's
				g_rtSwallow = true;
				g_ltChord = true;
				g_chBlockStop = true;
				if (g_thHeld)
					g_thUsed = true;   // 11-22 QA
				if (g_wrHeld)
					g_wrUsed = true;
				g_gunReqItem = needle ? w : -1;
				g_rtNeedleHeld = needle;
				g_gunWant = true;
				g_hudPingW = g_now;
				SKSE::log::info("chord: LT + RT ({})", needle ? (w == 2 ? "sleep needle" : "frenzy needle") : "gun");
			}
			if (!g_rtSwallow && g_chThrowing && g_gunReqItem >= 0 && (g_gunWant || GunBusy()))
				g_rtNeedle = true;   // a needle aimed: no swing with the weapon put away
			if (g_rtSwallow || g_rtNeedle)
				ThrowNeutralise(b);
		} else if (b->IsPressed()) {
			g_rtRaw = true;
			g_rtSeen = g_now;
			if (g_rtSwallow || g_rtNeedle)
				ThrowNeutralise(b);
		} else {
			if (g_rtRaw) {
				g_rtRaw = false;
				g_rtUpAt = g_now;
			}
			if (g_rtSwallow || g_rtNeedle)
				ThrowNeutralise(b);
			g_rtNeedle = false;   // (g_rtNeedleHeld: UpdateChord, on the debounced release - 11-22 QA: a trigger's bounce let the needle go)
		}
	}

#include "brotherhood_input.inc"   // 11-12 BhPad

	// 11-22 a layer's button other than RB (LB, the D-pad): held = the layer (ABXY choose); held fModifierHold with nothing chosen = the game's from
	// there (this held event goes as its press); a tap goes to the game on release, or after a_dtap when nothing else came, and a second tap
	// within a_dtap is nobody's
	void LayerButton(RE::ButtonEvent* b, bool& held, bool& used, LayerTap& x, float a_dtap)
	{
		if (b->IsDown()) {
			x.missed = 0;
			x.dropping = false;   // 11-22 QA: one left over (its release lost) took this press's release
			if (x.wait && LayerClock() - x.upAt <= a_dtap) {
				x.wait = false;   // the tap held back is dropped
				if (ThrowInGame()) {   // 11-22 QA: in a menu that came inside the window this press is a plain one (below)
					// the second press of a double tap. 11-22 QA: it is the layer all the same (a tap, then a hold + Y chose nothing and
					// jumped) - used, so that its release replays nothing and a long hold gives nothing back
					const auto id = b->GetIDCode();
					held = ThrowLayerReady(true, false);
					used = true;
					x.dropping = !held;
					ThrowNeutralise(b);
					HB_DEBUG("throw: a double tap of button {:X}: nobody's", id);
					return;
				}
			}
			held = ThrowLayerReady(true, false);
			used = false;
			if (held)
				ThrowNeutralise(b);
		} else if (x.dropping) {
			if (!b->IsPressed())
				x.dropping = false;
			ThrowNeutralise(b);
		} else if (held && b->IsPressed()) {
			const auto code = ThrowPadCode(b->GetIDCode());   // 11-22 test: the event has the XInput bit (0x0004), not 268
			if (!used && b->GetRuntimeData().heldDownSecs >= g_cfg.modPass && !ThrowInGame()) {   // a menu came: nothing to it
				ThrowNeutralise(b);
				held = false;
			} else if (!used && code >= 266 && code <= 269 && b->GetRuntimeData().heldDownSecs >= g_cfg.modPass) {
				// wheel / hotkey is a tap); a long hold with nothing chosen is nobody's, its release replays nothing either
				used = true;
				ThrowNeutralise(b);
				HB_DEBUG("throw: the D-pad layer {} held {:.2f} s, nothing chosen - nobody's", code, g_cfg.modPass);
			} else if (!used && b->GetRuntimeData().heldDownSecs >= g_cfg.modPass) {
				// the real hold time stays on the events after this one: DodgeFramework (LB) sees no tap, Wheeler's hold-to-open works
				b->GetRuntimeData().heldDownSecs = 0.f;
				b->GetRuntimeData().value = 1.f;
				held = false;
				HB_DEBUG("throw: the layer's button held {:.2f} s, nothing chosen - the game's", g_cfg.modPass);
			} else
				ThrowNeutralise(b);
		} else if (held) {   // released
			if (used) {
				ThrowNeutralise(b);
			} else if (ThrowInGame()) {
				x.ev = b->GetUserEvent();
				x.id = b->GetIDCode();
				if (a_dtap > 0.f) {   // held back: ThrowDispatch gives it out when no second tap came
					x.wait = true;
					x.upAt = LayerClock();
					ThrowNeutralise(b);
				} else {   // this release becomes the press, the release follows next poll
					b->GetRuntimeData().value = 1.f;
					b->GetRuntimeData().heldDownSecs = 0.f;
					x.pendUp = true;
				}
			}
			held = false;
			used = false;
		}
	}

	// ThrowDispatch, each poll, after ThrowFilter: a held-back tap's press, or a replayed press's release, put in front of the events.
	// 11-22 QA: a_up = the release was owed before this poll's filter. One set by the filter this very poll (a tap with no double-tap
	// window: its release event went out as the press) waits for the next poll - it went out in front of its own press, and the button
	// stayed down for everything after us
	RE::InputEvent* LayerInject(LayerTap& x, float a_dtap, RE::InputEvent* a_head, bool a_up)
	{
		RE::ButtonEvent* e = nullptr;
		if (x.pendUp && !a_up)
			return a_head;
		if (x.pendUp) {
			x.pendUp = false;
			if (!x.up)
				x.up = RE::ButtonEvent::Create(x.dev, x.ev, x.id, 0.f, 0.1f);
			if ((e = x.up)) {
				e->GetRuntimeData().value = 0.f;
				e->GetRuntimeData().heldDownSecs = 0.1f;
			}
		} else if (x.wait && LayerClock() - x.upAt > a_dtap) {
			x.wait = false;
			if (!ThrowInGame())
				return a_head;   // a menu came meanwhile: dropped
			if (!x.down)
				x.down = RE::ButtonEvent::Create(x.dev, x.ev, x.id, 1.f, 0.f);
			if ((e = x.down)) {
				e->GetRuntimeData().value = 1.f;
				e->GetRuntimeData().heldDownSecs = 0.f;
				x.pendUp = true;
			}
		}
		if (!e)
			return a_head;
		e->device = x.dev;   // 11-25 night review: made once with the first tap's device (a keyboard tap after a gamepad one)
		e->SetUserEvent(x.ev);
		e->SetIDCode(x.id);
		e->next = a_head;
		return e;
	}

#include "kb_bars.inc"   // 11-25 V / B: the keyboard's bars and the four-way preview (the gamepad's too)
#include "grapple.inc"   // 11-22 the rope launcher: after LayerTap / LayerInject / ThrowNeutralise, before ThrowDispatch
#include "chute.inc"     // 11-26 the parachute (after grapple.inc: its fist, its clip restart)
#include "slide_cut.inc"  // 12-07 (2.1.1) the slide cut

	void ThrowFilter(RE::InputEvent* const* a_events)
	{
		if (!a_events)
			return;
		for (auto* e = *a_events; e; e = e->next)   // 11-12 LT + Y (the Brotherhood): taken first, a neutralised Y is nothing to what follows
			if (e->GetEventType() == RE::INPUT_EVENT_TYPE::kButton) {
				if (!(g_cfg.throwEnable && HbUnlocked()) && !g_cfg.flick)   // nothing below follows LT then: it is tracked here for LT + Y
					if (auto* ue1 = RE::UserEvents::GetSingleton(); ue1 && e->AsButtonEvent()->QUserEvent() == ue1->leftAttack)
						LTTrack(e->AsButtonEvent());
				BhPad(e->AsButtonEvent());
			}
		if (!(g_cfg.throwEnable && HbUnlocked())) {   // 11-11 the flick still needs to know LT / RT is held
			if (!g_cfg.flick)
				return;
			auto* ue0 = RE::UserEvents::GetSingleton();
			for (auto* e = *a_events; e; e = e->next) {
				if (e->GetEventType() != RE::INPUT_EVENT_TYPE::kButton || !ue0)
					continue;
				if (e->AsButtonEvent()->QUserEvent() == ue0->leftAttack)
					LTTrack(e->AsButtonEvent());
				else if (e->AsButtonEvent()->QUserEvent() == ue0->rightAttack)
					RTTrack(e->AsButtonEvent());
			}
			return;
		}
		KbBarsFilter(a_events);   // 11-25 V / B and the mouse under the preview: taken ones are code 0 below
		auto* ue = RE::UserEvents::GetSingleton();
		bool          sawTh = false, sawWr = false;   // 11-22 QA: this poll had an event of the layer's button / of a face button (LayerLost)
		std::uint32_t sawFace = 0;
		for (auto* e = *a_events; e; e = e->next) {
			if (e->GetEventType() != RE::INPUT_EVENT_TYPE::kButton)
				continue;
			auto* b = e->AsButtonEvent();
			if (ue && b->QUserEvent() == ue->leftAttack) {
				ChordLT(b);
				continue;
			}
			if (ue && b->QUserEvent() == ue->rightAttack) {
				ChordRT(b);
				continue;
			}
			if (e->GetDevice() == RE::INPUT_DEVICE::kKeyboard) {
				ThrowKeyboard(b);
				continue;
			}
			if (e->GetDevice() != RE::INPUT_DEVICE::kGamepad)
				continue;
			const auto code = ThrowPadCode(b->GetIDCode());
			if (code == 0)
				continue;
			// 3.0.1: the buttons are the player's to choose. What the layers' items are on (the ini's iSel* / iWrist*): any button
			const auto on = [&](const int (&a_keys)[4]) { return std::find(std::begin(a_keys), std::end(a_keys), static_cast<int>(code)) != std::end(a_keys); };
			const bool pick = !g_chRB && (g_thSwallow & (1u << (code - kPadFirst)) || (g_thHeld && on(g_cfg.toolKey)) || (g_wrHeld && on(g_cfg.wristKey)));
			const auto use = static_cast<std::uint32_t>(g_cfg.padUse);   // RB
			// 11-21: RB is the use (LT + RB) and nothing else when the layer is on another button: alone it is the game's (shouts, powers)
			if (code == use && g_cfg.throwMod != g_cfg.padUse && !pick) {
				if (b->IsDown()) {
					auto* pc = RE::PlayerCharacter::GetSingleton();
					if (g_ltRaw && ChordReady(pc)) {
						ChordStartThrow();
						ThrowNeutralise(b);
					}
				} else if (g_chRB) {
					if (!b->IsPressed()) {
						g_chRB = false;
						if (g_chThrowing.exchange(false)) {
							g_thCharging = false;
							g_thAimHeld = false;
						}
					}
					ThrowNeutralise(b);
				}
				continue;
			}
			if (static_cast<int>(code) == g_cfg.throwMod && code != use) {   // 11-22 LB / the D-pad
				sawTh = true;
				LayerButton(b, g_thHeld, g_thUsed, g_thTap, g_cfg.modDTap);
				continue;
			}
			if (g_cfg.wristMod > 0 && static_cast<int>(code) == g_cfg.wristMod && code != use) {
				sawWr = true;
				LayerButton(b, g_wrHeld, g_wrUsed, g_wrTap, g_cfg.wristDTap);
				continue;
			}
			if (static_cast<int>(code) == g_cfg.throwMod) {   // RB, the old way
				sawTh = true;
				if (b->IsDown()) {
					auto* pc = RE::PlayerCharacter::GetSingleton();
					if (code == use && g_ltRaw && ChordReady(pc)) {   // LT + RB: what is chosen comes out (RB as the layer's button)
						g_thHeld = false;
						g_thUsed = false;
						ChordStartThrow();
						ThrowNeutralise(b);
					} else {
						g_thHeld = ThrowLayerReady();
						g_thUsed = false;
						if (g_thHeld)
							ThrowNeutralise(b);
					}
				} else if (code == use && g_chRB) {   // 11-21 RB's own release (the layer's button only when it is RB)
					if (!b->IsPressed()) {   // thrown (UpdateThrow), unless LT already called it off
						g_chRB = false;
						if (g_chThrowing.exchange(false)) {
							g_thCharging = false;
							g_thAimHeld = false;
						}
					}
					ThrowNeutralise(b);
				} else if (g_thHeld && b->IsPressed()) {
					// 11-21 LB: held fModifierHold with nothing chosen = the game's from here (sprint): this held event goes as its press.
					// Its hold time stays the real one, so DodgeFramework (dodge = a sprint tap under fSprintHoldDuration 0.25) sees no tap
					if (code != use && !g_thUsed && b->GetRuntimeData().heldDownSecs >= g_cfg.modPass && !ThrowInGame()) {   // 11-22 QA: a menu came: nothing to it
						ThrowNeutralise(b);
						g_thHeld = false;
					} else if (code != use && !g_thUsed && b->GetRuntimeData().heldDownSecs >= g_cfg.modPass) {
						b->GetRuntimeData().heldDownSecs = 0.f;
						b->GetRuntimeData().value = 1.f;
						g_thHeld = false;
						HB_DEBUG("throw: the layer's button held {:.2f} s, nothing chosen - the game's", g_cfg.modPass);
					} else
						ThrowNeutralise(b);
				} else if (g_thHeld) {   // released
					if (g_thUsed) {
						ThrowNeutralise(b);
					} else if (ThrowInGame()) {
						// plain tap: replay it, this release becomes the press and the release follows next poll
						g_thUpEvent = b->GetUserEvent();
						g_thUpId = b->GetIDCode();
						b->GetRuntimeData().value = 1.f;
						b->GetRuntimeData().heldDownSecs = 0.f;
						g_thPendingUp = true;
					}
					g_thHeld = false;
					g_thUsed = false;
				}
				continue;
			}
			// 11-21: the layer's button + ABXY chooses the tool; LT + ABX the wrist's (LT + Y is the Brotherhood's, taken before this)
			const std::uint32_t bit = 1u << (code - kPadFirst);
			const bool          face = code >= 276 && code <= 279;
			sawFace |= bit;
			int tool = -9, wrist = -9;
			for (int i = 0; i < 4; ++i)
				if (g_cfg.toolKey[i] == static_cast<int>(code))
					tool = kToolOfKey[i];
			for (int i = 0; i < 4; ++i)
				if (g_cfg.wristKey[i] == static_cast<int>(code))
					wrist = kWristOfKey[i];
			if (!face && tool == -9 && wrist == -9 && !(g_thSwallow & bit))
				continue;   // 3.0.1: a button nothing is on
			if (b->IsDown()) {
				// 11-22 QA: RB as the layer (iModifier 275, an ini kept from before): LT + RB has let the layer go (ChordStartThrow), and a
				// button pressed with the tool in the hand changes it as it did - it went to the game (a jump with the knife wound up)
				const bool rbInHand = g_cfg.throwMod == g_cfg.padUse && g_chRB && g_chThrowing;
				if ((g_thHeld || rbInHand) && tool != -9 && ThrowInGame()) {   // LB + ABXY: chooses, nothing thrown
					g_thSwallow |= bit;
					if (g_thHeld)
						g_thUsed = true;
					ThrowNeutralise(b);
					ThrowSelect(tool);
					if (g_chRB && g_chThrowing && ToolReady(tool)) {   // in the hand already (LT + RB): that one goes back, this one comes
						g_thRestart = true;
						g_thCharging = tool != 4;   // 11-22 QA: the star, no wind-up
						g_thAimHeld = tool == 1;
					}
				} else if (g_wrHeld && wrist != -9 && ThrowInGame()) {   // 11-22 D-pad left + ABX: the wrist's
					g_thSwallow |= bit;
					g_wrUsed = true;
					ThrowNeutralise(b);
					if (wrist == 6 && !Chute::Earned()) {   // 11-26 g the parachute from 3 recruits (the star's way; 11-30 no note, the sound only)
						RE::PlaySound("UIMenuCancel");
						SKSE::log::info("throw: layer + button {}: the parachute - locked ({} recruit(s))", code, g_bhRecruits.load());
					} else if (wrist == 6 && !ChuteOwned()) {   // 11-26 the parachute: none on the player
						RE::PlaySound("UIMenuCancel");
						RE::SendHUDMessage::ShowHUDMessage(HbTr("chute_none", "No parachute on you"));
						SKSE::log::info("throw: layer + button {}: the parachute - none on the player", code);
					} else {
						WristSelect(wrist);
						SKSE::log::info("throw: layer + button {}: the wrist's is now {}", code, wrist < 0 ? "the gun" : wrist == 2 ? "the sleep needle" : wrist == 3 ? "the frenzy needle" : "the parachute");
					}
				} else if (face && g_wrHeld && ThrowInGame()) {
					// the wrist's layer has nothing on is nobody's while it is held
					g_thSwallow |= bit;
					g_wrUsed = true;
					ThrowNeutralise(b);
					HB_DEBUG("throw: the wrist's layer + button {}: nothing on it yet", code);
				} else if (g_cfg.wristMod <= 0 && !g_thHeld && wrist != -9 && g_ltRaw && ThrowInGame()) {
					auto* pc = RE::PlayerCharacter::GetSingleton();
					if (pc && ChordReady(pc) && wrist != 6) {   // LT + ABX: the wrist's (11-22 QA: only with LT on the blade, as LT + RB / RT; 11-26 not the parachute: LT + Y is the Brotherhood's)
						g_thSwallow |= bit;
						ThrowNeutralise(b);
						WristSelect(wrist);
						SKSE::log::info("chord: LT + button {}: the wrist's is now {}", code, wrist < 0 ? "the gun" : wrist == 2 ? "the sleep needle" : "the frenzy needle");
					}
				}
			} else if (g_thSwallow & bit) {
				if (!b->IsPressed())
					g_thSwallow &= ~bit;
				ThrowNeutralise(b);
			}
		}
		// 11-22 QA: a button that is down sends an event every poll. A layer held (or a face button swallowed) with none of its events
		// for kLostPolls polls: its release never came (a menu took it, the pad went away, the window lost the focus) - let go here, or
		// the layer stayed on and ate every A / B / X / Y until its button was pressed again
		constexpr int kLostPolls = 6;
		const auto    lost = [](bool saw, bool& held, bool& used, LayerTap& x, const char* what) {
			if (saw || (!held && !x.dropping)) {
				x.missed = 0;
				return;
			}
			if (++x.missed < kLostPolls)
				return;
			x.missed = 0;
			held = used = x.dropping = false;
			SKSE::log::info("throw: {} layer's button - no release came, let go", what);
		};
		lost(sawTh, g_thHeld, g_thUsed, g_thTap, "the tools'");   // (RB as the layer too)
		lost(sawWr, g_wrHeld, g_wrUsed, g_wrTap, "the wrist's");
		for (int i = 0; i < kPadCodes; ++i) {
			const std::uint32_t bit = 1u << i;
			if (!(g_thSwallow & bit) || (sawFace & bit))
				g_faceMissed[i] = 0;
			else if (++g_faceMissed[i] >= kLostPolls) {
				g_faceMissed[i] = 0;
				g_thSwallow &= ~bit;
			}
		}
		KbPadPreview();   // 11-25 the D-pad layers held: their preview
	}

	struct ThrowDispatch
	{
		static void thunk(RE::BSTEventSource<RE::InputEvent*>* a_source, RE::InputEvent* const* a_events)
		{
			if (g_thPendingUp) {
				g_thPendingUp = false;
				if (!g_thSynthUp)
					g_thSynthUp = RE::ButtonEvent::Create(RE::INPUT_DEVICE::kGamepad, g_thUpEvent, g_thUpId, 0.f, 0.1f);
				if (g_thSynthUp) {
					g_thSynthUp->SetUserEvent(g_thUpEvent);
					g_thSynthUp->SetIDCode(g_thUpId);
					g_thSynthUp->GetRuntimeData().value = 0.f;
					g_thSynthUp->GetRuntimeData().heldDownSecs = 0.1f;
					g_thSynthUp->next = a_events ? *a_events : nullptr;
					RE::InputEvent* head = g_thSynthUp;
					Grapple::Filter(&head);   // 11-22
					ThrowFilter(&head);
					func(a_source, &head);
					return;
				}
			}
			const bool thUp = g_thTap.pendUp, wrUp = g_wrTap.pendUp;   // 11-22 QA: owed from the poll before
			const bool gLB = Grapple::g_tapLB.pendUp, gRB = Grapple::g_tapRB.pendUp;   // 11-22 the rope launcher's held-back LB / RB taps
			const bool gY = Grapple::g_tapY.pendUp;   // 11-25 night a Y tap standing on a bridge: the game's jump
			if (Chute::g_wantJump.exchange(false))       // 11-26 e the updraft: the game's own jump (a Y press, its release the next poll)
				if (auto* ue = RE::UserEvents::GetSingleton()) {
					auto& t = Chute::g_tapJump;
					t.dev = RE::INPUT_DEVICE::kGamepad;
					t.ev = ue->jump;
					t.id = 0x8000;   // XInput Y
					t.pendUp = false;
					t.upAt = LayerClock() - 1.0;
					t.wait = true;
				}
			const bool cJ = Chute::g_tapJump.pendUp;
			const bool kb0Up = g_kb[0].tap.pendUp, kb1Up = g_kb[1].tap.pendUp;   // 11-25 V / B taps given back
			Grapple::Filter(a_events);   // 11-22 first: LB / RB it takes are code 0 to ThrowFilter
			ThrowFilter(a_events);
			if (g_thTap.wait || thUp || g_wrTap.wait || wrUp || gLB || gRB || gY || kb0Up || kb1Up || Grapple::WalkWanted() || Chute::g_tapJump.wait || cJ) {   // 11-22 the layers' taps, after the filter: they are the game's
				RE::InputEvent* head = a_events ? *a_events : nullptr;
				head = LayerInject(g_thTap, g_cfg.modDTap, head, thUp);
				head = LayerInject(g_wrTap, g_cfg.wristDTap, head, wrUp);
				head = LayerInject(g_kb[0].tap, 0.f, head, kb0Up);
				head = LayerInject(g_kb[1].tap, 0.f, head, kb1Up);
				head = LayerInject(Grapple::g_tapLB, 0.f, head, gLB);
				head = LayerInject(Grapple::g_tapRB, 0.f, head, gRB);
				head = LayerInject(Grapple::g_tapY, 0.f, head, gY);   // 11-25 night
				head = LayerInject(Chute::g_tapJump, 0.f, head, cJ);   // 11-26 e the updraft's jump
				head = Grapple::WalkInject(head);   // 11-23 the walk out's left stick
				func(a_source, &head);
				return;
			}
			func(a_source, a_events);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// ---- hooks -----------------------------------------------------------------------------------------------
	// a kill under way: an event that would take the player or the victim out of it is dropped. A list of what interrupts rather than of
	// what may pass: the engine sends all kinds of events a paired state ignores, and dropping a needed one would be the worse mistake.
	// What is not on it passes, and is in the log (bDebugLog) to go by
	bool GuardDrops(const RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
	{
		if (BhGuard(a_this, a_event))   // 11-12 a recruit's killmove
			return true;
		if (!g_guardOn || g_guardPassOwn)
			return false;
		const double t = g_now - g_guardStart.load();
		if (g_now > g_guardUntil.load()) {
			g_guardOn = false;
			SKSE::log::info("assassinate: kill guard timed out at +{:.2f} s", t);
			return false;
		}
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* v = g_guardVictim.load();
		auto* v2 = g_dualVictim.load();
		const char* who = a_this == static_cast<const RE::IAnimationGraphManagerHolder*>(pc) ? "player" :
		                  v && a_this == static_cast<const RE::IAnimationGraphManagerHolder*>(v) ? "victim" :
		                  v2 && a_this == static_cast<const RE::IAnimationGraphManagerHolder*>(v2) ? "victim B" : nullptr;
		if (!who || !a_event.c_str())
			return false;
		std::string low = a_event.c_str();
		std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		static constexpr std::array<std::string_view, 19> kInterrupts{ "recoil", "stagger", "attack", "bash", "block", "dodge", "tkdodge", "tk_", "jump",
			"idleforcedefaultstate", "idlestop", "pairedstop", "mco_", "bfco_", "weapequip", "unequip", "magicforce", "mlh_", "mrh_" };
		// a stop starts nothing, and dropped it would leave the state behind after the kill (a block still up, ...); sneak / sprint are left out for
		// that reason too: the actor's own flag changes either way. idlestop / pairedstop do end the kill
		if (low.ends_with("stop") && low != "idlestop" && low != "pairedstop") {
			HB_DEBUG("  kill guard: '{}' to the {} at +{:.2f} s passes", a_event.c_str(), who, t);
			return false;
		}
		for (const auto i : kInterrupts) {
			if (low.starts_with(i)) {
				SKSE::log::info("assassinate: kill guard dropped '{}' to the {} at +{:.2f} s", a_event.c_str(), who, t);
				return true;
			}
		}
		HB_DEBUG("  kill guard: '{}' to the {} at +{:.2f} s passes", a_event.c_str(), who, t);
		return false;
	}

	struct PlayerNotifyGraph
	{
		static bool thunk(RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
		{
			return GuardDrops(a_this, a_event) || Grapple::GraphGuard(a_this, a_event) || Chute::Guard(a_this, a_event) ? false : func(a_this, a_event);   // 11-25 late night the rope's landings; 11-26 the parachute's
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct CharacterNotifyGraph
	{
		static bool thunk(RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
		{
			return DeadGetUp(a_this, a_event) || GuardDrops(a_this, a_event) ? false : func(a_this, a_event);   // 12-09 no get-up for a corpse
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// blade out and the hand empty (fists): HB_Swing at the hand. Not in a kill (their clips may swing too). On the main thread: the event
	// may come from the graph's update
	void SwingSound(int s)
	{
		SKSE::GetTaskInterface()->AddTask([s]() {
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!pc || !g_sndSwing || g_killActive || !HandEmpty(pc, s))
				return;
			RE::NiPointer<RE::NiAVObject> hand;
			{
				std::scoped_lock lk(g_mx);
				if (!g_side[s].bladeOut && g_now - g_side[s].lastOut > 0.3)
					return;
				hand = g_nodes.hand[0][s];
			}
			const int r = Play(g_sndSwing, hand.get());
			HB_DEBUG("blade swing ({}): {}", s == kL ? "left" : "right", r);
		});
	}

	// the player's own handling of its graph events (TESObjectREFR's sink, where SoundPlay.* turn into sounds); sinks added with
	// AddAnimationGraphEventSink get them separately (KillAnimSink still sees these)
	struct PlayerGraphEvent
	{
		static RE::BSEventNotifyControl thunk(RE::BSTEventSink<RE::BSAnimationGraphEvent>* a_sink, const RE::BSAnimationGraphEvent* a_event,
			RE::BSTEventSource<RE::BSAnimationGraphEvent>* a_source)
		{
			if (Grapple::FurnEventSwallow(a_event))   // 11-26 the grapple's way up in its furniture: the vanilla lever pull's own events (PathTweenerEnd threw the player out)
				return RE::BSEventNotifyControl::kContinue;
			if (g_pairExitWatch && a_event && a_event->tag.c_str() && std::string_view(a_event->tag.c_str()) == "PairEnd")
				g_pairExitSeen = true;   // 11-30 KillMoveState left (its PairEnd_OnDeactivateMod): scheme A's pairedStop took
			if (g_sndSwing && a_event && a_event->tag.c_str()) {
				const std::string_view tag = a_event->tag.c_str();
				if (tag == "weaponSwing" || tag == "weaponLeftSwing")
					SwingSound(tag == "weaponLeftSwing" ? kL : kR);
			}
			if (g_holdGameStabIn && a_event && a_event->tag.c_str() && std::string_view(a_event->tag.c_str()) == "SoundPlay.NPCKillStabIn") {
				SKSE::log::info("assassinate: graph sound held back: SoundPlay.NPCKillStabIn (bGameStab 0)");
				return RE::BSEventNotifyControl::kContinue;
			}
			if (g_holdGraphStab && a_event && a_event->tag.c_str()) {
				const std::string_view tag = a_event->tag.c_str();
				if (tag == "SoundPlay.NPCKillStabIn" || tag == "SoundPlay.NPCKillStabOut" || tag == "SoundPlay.NPCHumanVampireFeed" ||
					tag == "SoundPlay.NPCKillChop" ||   // ShortA's (the quick sets): an axe's chop
					(g_holdSlotSounds && tag.starts_with("SoundPlay.NPCKill") && tag != "SoundPlay.NPCKillStruggle")) {
					SKSE::log::info("assassinate: graph sound held back: {}", tag);
					return RE::BSEventNotifyControl::kContinue;
				}
			}
			return func(a_sink, a_event, a_source);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// 11-12 the run query (PlayerControls, id 41264: a gamepad connected OR the run toggle) at the player's speed: "walking" while aiming
	struct RunQuery
	{
		static bool thunk(RE::PlayerControls* a_this)
		{
			return g_aimWalkOn.load() ? false : func(a_this);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct PlayerUpdate
	{
		static void thunk(RE::PlayerCharacter* a_this, float a_delta)
		{
			func(a_this, a_delta);
			OnFrame(a_this, a_delta);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct PlayerUpdateAnimation
	{
		static void thunk(RE::PlayerCharacter* a_this, float a_delta)
		{
			func(a_this, g_killActive ? a_delta * g_killSpeed.load() : a_delta);
			SlideCut::BrakePost(a_this);   // 12-09 the hook's brake after the graph (its root motion is in by now)
			AirLandApply(a_this, g_killActive ? a_delta * g_killSpeed.load() : a_delta);   // 11-18
			RunEndApply(a_this);   // 11-21 c
			PoseFingers();
			capeh::Apply(a_this);   // 11-26 the cape helpers: locals only, after the graph and our arm passes (their final locals)
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	bool LTIsBlade(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.enable || !g_cfg.ltBladeOnly || pc->IsOnMount() || !WearsBracer(pc) || !HandEmpty(pc, kL))
			return false;
		std::scoped_lock lk(g_mx);
		return !g_nodes.out[kL].empty();
	}

	bool RightHoldsWeapon(RE::PlayerCharacter* pc)
	{
		auto* r = pc->GetEquippedObject(false);
		auto* w = r ? r->As<RE::TESObjectWEAP>() : nullptr;
		return w && !w->IsHandToHandMelee();
	}

	// LT: 0 = not ours, 1 = ours alone (the blade; with fists / a spell drawn also the bracer guard), 2 = ours and the
	// game's (bLTBlock, a weapon drawn in the right hand, in combat: the press also goes on to the vanilla block with it.
	// Out of combat it stays ours: holding block there is JellyFishFP DAGGER's weapon inspection)
	int LTMode(RE::PlayerCharacter* pc)
	{
		if (!LTIsBlade(pc))
			return 0;
		return g_cfg.ltBlock && pc->AsActorState()->IsWeaponDrawn() && RightHoldsWeapon(pc) && pc->IsInCombat() ? 2 : 1;
	}

	// RT with the weapons sheathed, the right hand empty and the right blade worn: the blade, not the weapon draw
	bool RTIsBlade(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.enable || !g_cfg.rtBladeOnly || pc->IsOnMount() || pc->AsActorState()->IsWeaponDrawn() ||
			!WearsBracer(pc) || !HandEmpty(pc, kR))
			return false;
		std::scoped_lock lk(g_mx);
		return !g_nodes.out[kR].empty();
	}

	// ---- combat: parry (LT press) and the bracer block (LT held) -------------------------------------------------
	// the left blade can meet this hit: worn, the left hand empty, nothing else going on
	bool LeftGuardReady(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.enable || !g_cfg.ltBlock || g_killActive || g_ltChord || pc->IsOnMount() || pc->IsInKillMove() || !WearsBracer(pc) ||
			!HandEmpty(pc, kL))
			return false;
		std::scoped_lock lk(g_mx);
		return !g_nodes.out[kL].empty();
	}

	bool InFront(RE::PlayerCharacter* pc, RE::Actor* a, float a_angle)
	{
		return std::abs(pc->GetHeadingAngle(a->GetPosition(), false)) <= a_angle;
	}

	bool IsPowerAttacking(RE::Actor* a)
	{
		auto* proc = a->GetActorRuntimeData().currentProcess;
		auto* high = proc ? proc->high : nullptr;
		auto* ad = high ? high->attackData.get() : nullptr;
		return ad && ad->data.flags.any(RE::AttackData::AttackFlag::kPowerAttack);
	}

	RE::ActorHandle g_lastParried;
	double          g_lastParryAt = -1e9;

	// why the left blade cannot meet a hit right now (LeftGuardReady's checks), for the log
	const char* GuardWhy(RE::PlayerCharacter* pc)
	{
		if (!g_cfg.enable || !g_cfg.ltBlock)
			return "bLTBlock off";
		if (g_killActive)
			return "a kill is playing";
		if (pc->IsOnMount() || pc->IsInKillMove())
			return "mounted / in a killmove";
		if (!WearsBracer(pc))
			return "no bracer worn";
		if (!HandEmpty(pc, kL))
			return "left hand not empty";
		std::scoped_lock lk(g_mx);
		return g_nodes.out[kL].empty() ? "no left blade nodes" : "?";
	}

	// one log line per attacker per 0.5 s: a melee hit on the player that was not parried, and why
	void LogNoParry(RE::Actor* a, const char* stage, const char* why, double windowAge)
	{
		static std::mutex      mx;
		static RE::FormID      last = 0;
		static double          lastAt = -1e9;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		{
			std::scoped_lock lk(mx);
			if (a->GetFormID() == last && g_now - lastAt < 0.5)
				return;
			last = a->GetFormID();
			lastAt = g_now;
		}
		HB_DEBUG("hit on player by {:08X} '{}' ({}): not parried - {} (LT press {:.2f} s ago, attacker at {:.0f} deg)",
			a->GetFormID(), a->GetName(), stage, why, windowAge, pc ? pc->GetHeadingAngle(a->GetPosition(), false) : 0.f);
	}

	// a melee hit of a_aggressor on the player inside the parry window: true = parried (the caller drops the hit)
	bool TryParry(RE::Actor* a_aggressor, RE::Actor* a_victim, bool a_power, const char* a_stage)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!g_cfg.parry || !pc || a_victim != pc || !a_aggressor || a_aggressor == pc || a_aggressor->IsDead())
			return false;
		double age;
		{
			std::scoped_lock lk(g_mx);
			if (g_cfg.dualParryOnly && g_nodes.out[kR].empty())
				return false;   // 11-17 bDualParryOnly: one bracer - no parry, the hit goes to the right weapon's block
			if (a_aggressor->GetHandle() == g_lastParried && g_now - g_lastParryAt < 0.3)
				return true;   // the same swing once more (a second contact / the hit-data stage)
			age = g_now - g_side[kL].windowAt;
			const auto h = a_aggressor->GetHandle();
			for (auto it = g_parryArmed.begin(); it != g_parryArmed.end(); ++it)
				if (it->attacker == h && g_now <= it->until) {
					age = 0.;   // caught on the swing
					g_parryArmed.erase(it);
					break;
				}
		}
		if (a_power && !g_cfg.parryPower) {
			LogNoParry(a_aggressor, a_stage, "power attack (bParryPowerAttacks=0)", age);
			return false;
		}
		if (age > g_cfg.parryWindow) {
			LogNoParry(a_aggressor, a_stage, "no parry window open", age);
			return false;
		}
		if (!LeftGuardReady(pc)) {
			LogNoParry(a_aggressor, a_stage, GuardWhy(pc), age);
			return false;
		}
		if (!pc->AsActorState()->IsWeaponDrawn()) {
			LogNoParry(a_aggressor, a_stage, "weapons sheathed", age);
			return false;
		}
		if (!InFront(pc, a_aggressor, g_cfg.parryAngle)) {
			LogNoParry(a_aggressor, a_stage, "attacker not in front (fParryAngle)", age);
			return false;
		}
		RE::NiPointer<RE::NiAVObject> hand;
		{
			std::scoped_lock lk(g_mx);
			g_lastParried = a_aggressor->GetHandle();
			g_lastParryAt = g_now;
			g_swipeAt = g_now;   // 11-14 the left arm sweeps the blow aside
			hand = g_nodes.hand[0][kL];
		}
		// 11-20 a follower's stray swing: the hit is dropped as any parried one, and that is all - no riposte window (LT / RT killed the
		// follower), no recoil (it is fighting on the player's side)
		const bool friendly = IsFriend(a_aggressor);
		SKSE::log::info("parry {:08X} '{}'{}{}", a_aggressor->GetFormID(), a_aggressor->GetName(), a_power ? " (power attack)" : "",
			friendly ? " - on the player's side: the hit dropped, no riposte, no recoil" : "");
		if (g_cfg.riposte && !friendly && SkipGhost(a_aggressor))   // 11-30: the parry holds, no riposte kill
			SKSE::log::info("parry: {:08X} is a ghost (bSkipGhosts) - no riposte window", a_aggressor->GetFormID());
		if (g_cfg.riposte && !friendly && !SkipGhost(a_aggressor)) {
			std::scoped_lock lk(g_mx);
			g_riposte.target = a_aggressor->GetHandle();
			g_riposte.from = g_now + g_cfg.riposteDelay;
			g_riposte.until = g_riposte.from + g_cfg.riposteWindow;
			g_riposte.shown = false;   // UpdateMarker marks it the moment the window opens
			g_riposte.chain = false;   // a parry's window, whatever the last one was
		}
		auto ah = a_aggressor->GetHandle();
		SKSE::GetTaskInterface()->AddTask([ah, a_power, hand, friendly]() {
			auto ap = ah.get();
			auto* pl = RE::PlayerCharacter::GetSingleton();
			if (!ap || !pl)
				return;
			auto* a = ap.get();
			// knocked back off the blade: the recoil (what a swing into a block gets), a stagger where there is none
			if (!friendly && !a->NotifyAnimationGraph("recoilLargeStart")) {
				const float h = a->GetHeadingAngle(pl->GetPosition(), false);
				a->SetGraphVariableFloat("staggerDirection", (h >= 0.f ? h : 360.f + h) / 360.f);
				a->SetGraphVariableFloat("staggerMagnitude", a_power ? 1.f : 0.6f);
				a->NotifyAnimationGraph("staggerStart");
			}
			Play(g_sndDeflect, hand.get());
			if (g_cfg.parryShake)
				RE::ShakeCamera(a_power ? 0.45f : 0.25f, pl->GetPosition(), 0.2f);
		});
		return true;
	}

	// LT held, weapons drawn, no weapon in the right hand (fists / a spell): the bracer takes the hit
	bool BracerBlocking(RE::PlayerCharacter* pc)
	{
		if (!pc->AsActorState()->IsWeaponDrawn() || RightHoldsWeapon(pc) || !LeftGuardReady(pc))
			return false;
		std::scoped_lock lk(g_mx);
		return g_side[kL].held;
	}

	// the hit data of any hit on a_victim, before it is applied: true = drop it (parried)
	bool OnHitData(RE::Actor* a_victim, RE::HitData& a_hit)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc || a_victim != pc || !a_hit.flags.any(RE::HitData::Flag::kMeleeAttack, RE::HitData::Flag::kBash))
			return false;
		auto ap = a_hit.aggressor.get();
		auto* aggr = ap.get();
		if (!aggr)
			return false;
		{
			std::scoped_lock lk(g_mx);
			if (g_precHit.attacker == aggr->GetHandle() && g_now - g_precHit.at < 0.3)
				return false;   // a Precision hit: its pre-hit callback already parried / blocked it
		}
		if (TryParry(aggr, pc, a_hit.flags.any(RE::HitData::Flag::kPowerAttack), "hit data"))
			return true;
		if (a_hit.flags.any(RE::HitData::Flag::kBlocked) || !BracerBlocking(pc) || !InFront(pc, aggr, g_cfg.blockAngle))
			return false;
		auto* av = pc->AsActorValueOwner();
		const float blocked = a_hit.totalDamage * g_cfg.blockReduce;
		const float cost = g_cfg.blockStaminaBase + blocked * g_cfg.blockStaminaMult;
		RE::NiPointer<RE::NiAVObject> hand;
		{
			std::scoped_lock lk(g_mx);
			hand = g_nodes.hand[0][kL];
		}
		if (av->GetActorValue(RE::ActorValue::kStamina) < cost) {
			SKSE::log::info("block: out of stamina ({:.0f} needed) - {:08X} '{}' hits in full", cost, aggr->GetFormID(), aggr->GetName());
			return false;
		}
		const float keep = 1.f - g_cfg.blockReduce;
		SKSE::log::info("block {:08X} '{}': {:.1f} -> {:.1f} damage, {:.1f} stamina", aggr->GetFormID(), aggr->GetName(),
			a_hit.totalDamage, a_hit.totalDamage * keep, cost);
		a_hit.totalDamage *= keep;
		a_hit.physicalDamage *= keep;
		a_hit.percentBlocked = g_cfg.blockReduce;
		a_hit.stagger = 0.f;
		a_hit.flags.set(RE::HitData::Flag::kBlocked);
		av->DamageActorValue(RE::ActorValue::kStamina, cost);
		Play(g_sndBlockHit, hand.get());
		return false;
	}

	// ---- Precision: its collisions make the hits; the pre-hit callback parries / blocks them -------------------
	PRECISION_API::PreHitCallbackReturn OnPrecisionPreHit(const PRECISION_API::PrecisionHitData& a_data)
	{
		using Mod = PRECISION_API::PreHitModifier;
		PRECISION_API::PreHitCallbackReturn r;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* aggr = a_data.attacker;
		if (pc && aggr == pc && a_data.target && KillHitQuiet(pc, a_data.target->As<RE::Actor>())) {   // 11-19 an unseen kill's own blow: no hit
			r.bIgnoreHit = true;
			return r;
		}
		if (pc && aggr && aggr != pc && a_data.target && a_data.target->As<RE::Actor>() == pc && Untouchable()) {
			// the last moment of the tail: the kill is over, the player may well parry
			if (!g_killActive)
				TryParry(aggr, pc, IsPowerAttacking(aggr), "precision");
			HB_DEBUG("untouchable: {:08X}'s hit ignored (precision melee) at +{:.2f} s", aggr->GetFormID(), g_now - g_untouchStart.load());
			r.bIgnoreHit = true;
			return r;
		}
		if (g_guardOn && pc && aggr && aggr != pc && a_data.target) {
			auto* hit = a_data.target->As<RE::Actor>();
			if (hit && (hit == g_guardVictim.load() || hit == g_dualVictim.load())) {   // the victim is the blade's: no one else's hit lands on it
				SKSE::log::info("assassinate: kill guard: {:08X}'s hit on the victim ignored (precision) at +{:.2f} s", aggr->GetFormID(), g_now - g_guardStart.load());
				r.bIgnoreHit = true;
				return r;
			}
			if (hit == pc) {                            // the player is hurt as ever, only not knocked out of it; nor does it parry mid-kill
				SKSE::log::info("assassinate: kill guard: {:08X}'s hit on the player: no stagger (precision) at +{:.2f} s", aggr->GetFormID(), g_now - g_guardStart.load());
				r.modifiers.push_back({ Mod::ModifierType::Stagger, Mod::ModifierOperation::Multiplicative, 0.f });
				return r;
			}
		}
		if (!pc || !aggr || !a_data.target || a_data.target->As<RE::Actor>() != pc || aggr == pc)
			return r;
		{
			std::scoped_lock lk(g_mx);
			g_precHit = { aggr->GetHandle(), g_now, false };
		}
		if (TryParry(aggr, pc, IsPowerAttacking(aggr), "precision")) {
			r.bIgnoreHit = true;
			return r;
		}
		if (!BracerBlocking(pc) || !InFront(pc, aggr, g_cfg.blockAngle))
			return r;
		if (pc->AsActorValueOwner()->GetActorValue(RE::ActorValue::kStamina) < g_cfg.blockStaminaBase) {
			SKSE::log::info("block: out of stamina - {:08X} '{}' hits in full (precision)", aggr->GetFormID(), aggr->GetName());
			return r;
		}
		r.modifiers.push_back({ Mod::ModifierType::Damage, Mod::ModifierOperation::Multiplicative, 1.f - g_cfg.blockReduce });
		r.modifiers.push_back({ Mod::ModifierType::Stagger, Mod::ModifierOperation::Multiplicative, 0.f });
		RE::NiPointer<RE::NiAVObject> hand;
		{
			std::scoped_lock lk(g_mx);
			g_precHit.blocked = true;
			hand = g_nodes.hand[0][kL];
		}
		Play(g_sndBlockHit, hand.get());
		return r;
	}

	// after the hit: the stamina for what the bracer took (the damage is known only now)
	void OnPrecisionPostHit(const PRECISION_API::PrecisionHitData& a_data, const RE::HitData& a_hit)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* aggr = a_data.attacker;
		if (!pc || !aggr || !a_data.target || a_data.target->As<RE::Actor>() != pc)
			return;
		{
			std::scoped_lock lk(g_mx);
			if (!g_precHit.blocked || g_precHit.attacker != aggr->GetHandle())
				return;
			g_precHit.blocked = false;
		}
		const float keep = 1.f - g_cfg.blockReduce;
		const float blocked = keep > 0.01f ? a_hit.totalDamage * g_cfg.blockReduce / keep : 0.f;
		const float cost = g_cfg.blockStaminaBase + blocked * g_cfg.blockStaminaMult;
		pc->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kStamina, cost);
		SKSE::log::info("block {:08X} '{}' (precision): {:.1f} -> {:.1f} damage, {:.1f} stamina", aggr->GetFormID(), aggr->GetName(),
			a_hit.totalDamage + blocked, a_hit.totalDamage, cost);
	}

	void RegisterPrecision()
	{
		auto* api = static_cast<PRECISION_API::IVPrecision1*>(PRECISION_API::RequestPluginAPI(PRECISION_API::InterfaceVersion::V1));
		if (!api) {
			SKSE::log::info("Precision: not installed - the vanilla hit hooks do the parry / bracer block");
			return;
		}
		const auto h = SKSE::GetPluginHandle();
		const auto pre = api->AddPreHitCallback(h, OnPrecisionPreHit);
		const auto post = api->AddPostHitCallback(h, OnPrecisionPostHit);
		SKSE::log::info("Precision: pre-hit callback {}, post-hit callback {} (0 = ok)", static_cast<int>(pre), static_cast<int>(post));
	}

	// 37650+0x38B: the melee collision calls the hit (37673) on its victim - a parried one is dropped whole
	struct MeleeHit
	{
		static void thunk(RE::Actor* a_aggressor, RE::Actor* a_victim, std::int64_t a_3, bool a_4, void* a_5)
		{
			if (KillHitQuiet(a_aggressor, a_victim))   // 11-19 an unseen kill's own blow: no hit
				return;
			// another of them lands on nobody ([General] bNoFriendlyFights)
			if (g_cfg.noFriendFights && a_aggressor && a_victim && a_aggressor != a_victim && !a_aggressor->IsPlayerRef() && !a_victim->IsPlayerRef() &&
				IsFriend(a_aggressor) && IsFriend(a_victim)) {
				static double lastLog = -1e9;
				if (g_now - lastLog > 2.)
					SKSE::log::info("friends: {:08X} '{}''s swing on {:08X} '{}' dropped - both on the player's side", a_aggressor->GetFormID(),
						a_aggressor->GetName(), a_victim->GetFormID(), a_victim->GetName());
				lastLog = g_now;
				return;
			}
			if (a_aggressor && a_victim == RE::PlayerCharacter::GetSingleton() && a_aggressor != a_victim && Untouchable()) {
				if (!g_killActive)
					TryParry(a_aggressor, a_victim, IsPowerAttacking(a_aggressor), "melee");
				HB_DEBUG("untouchable: {:08X}'s hit ignored (melee) at +{:.2f} s", a_aggressor->GetFormID(), g_now - g_untouchStart.load());
				return;
			}
			if (g_guardOn && a_aggressor && a_victim && a_aggressor != RE::PlayerCharacter::GetSingleton()) {
				if (a_victim == g_guardVictim.load() || (a_victim && a_victim == g_dualVictim.load())) {
					SKSE::log::info("assassinate: kill guard: {:08X}'s hit on the victim ignored (melee) at +{:.2f} s", a_aggressor->GetFormID(), g_now - g_guardStart.load());
					return;
				}
				if (a_victim == RE::PlayerCharacter::GetSingleton()) {   // hurt as ever (no stagger: ApplyHitData), no parry mid-kill
					func(a_aggressor, a_victim, a_3, a_4, a_5);
					return;
				}
			}
			if (a_aggressor && a_victim && TryParry(a_aggressor, a_victim, IsPowerAttacking(a_aggressor), "melee"))
				return;
			func(a_aggressor, a_victim, a_3, a_4, a_5);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// 37673+0x3C0: that hit applies its hit data (37633) to the victim
	struct ApplyHitData
	{
		static void thunk(RE::Actor* a_victim, RE::HitData& a_hit)
		{
			if (a_victim == RE::PlayerCharacter::GetSingleton() && Untouchable()) {
				HB_DEBUG("untouchable: hit data dropped (melee path), {:.1f} damage at +{:.2f} s", a_hit.totalDamage, g_now - g_untouchStart.load());
				return;
			}
			// 12-08 the ring of deflection: an actor's arrows and bolts come this way, not ApplyHitOther (42943+0x175 / 43013+0x37A -> 43027 ->
			// 37673, the shooter's weapon hit, read off the 1.5.97 exe). Melee has no projectile as its source: ward::Hit leaves it be
			if (ward::Hit(a_victim, a_hit))
				return;
			if (g_mutePlayer.load())   // 11-19 an unseen kill's own blow, come another way (Precision calls the hit itself): no hit
				if (auto ag = a_hit.aggressor.get(); ag && KillHitQuiet(ag.get(), a_victim))
					return;
			if (g_guardOn && a_victim == RE::PlayerCharacter::GetSingleton()) {
				if (a_hit.stagger > 0.f)
					SKSE::log::info("assassinate: kill guard: hit on the player: stagger {:.2f} taken off at +{:.2f} s", a_hit.stagger, g_now - g_guardStart.load());
				a_hit.stagger = 0.f;
				func(a_victim, a_hit);
				return;
			}
			if (OnHitData(a_victim, a_hit))
				return;
			func(a_victim, a_hit);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// the same hit data from everywhere else: arrows, spell projectiles' physical part, traps
	struct ApplyHitOther
	{
		static void thunk(RE::Actor* a_victim, RE::HitData& a_hit)
		{
			if (a_victim == RE::PlayerCharacter::GetSingleton() && Untouchable()) {
				auto ag = a_hit.aggressor.get();
				HB_DEBUG("untouchable: hit data dropped (arrow / projectile / trap) from {:08X}, {:.1f} damage at +{:.2f} s", ag ? ag->GetFormID() : 0, a_hit.totalDamage,
					g_now - g_untouchStart.load());
				return;
			}
			if (ward::Hit(a_victim, a_hit))   // 11-17 the ring of deflection
				return;
			if (BhStormSpare(a_victim, a_hit))   // 11-24 the arrow storm hits enemies only
				return;
			func(a_victim, a_hit);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// knocked down: explosions, shouts, scripts (AIProcess::KnockExplosion, from all its 9 call sites)
	struct KnockSite
	{
		static void thunk(RE::AIProcess* a_this, RE::Actor* a_actor, const RE::NiPoint3& a_from, float a_force)
		{
			if (a_actor == RE::PlayerCharacter::GetSingleton() && Untouchable()) {
				HB_DEBUG("untouchable: knockdown dropped, force {:.1f} at +{:.2f} s", a_force, g_now - g_untouchStart.load());
				return;
			}
			func(a_this, a_actor, a_from, a_force);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// spells, enchantments, poisons, explosions' effects, hazards landing on the player. Hostile ones from anyone but the player themselves
	struct PlayerAddTarget
	{
		static bool thunk(RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData& a_data)
		{
			if (ward::Spell(RE::PlayerCharacter::GetSingleton(), a_data))   // 11-17 the ring of deflection
				return false;
			if (Untouchable() && a_data.caster != RE::PlayerCharacter::GetSingleton() && a_data.effect && a_data.effect->baseEffect) {
				auto* mgef = a_data.effect->baseEffect;
				if (mgef->IsHostile() || mgef->IsDetrimental()) {
					HB_DEBUG("untouchable: effect {:08X} from {:08X} ({}) dropped at +{:.2f} s", mgef->GetFormID(), a_data.caster ? a_data.caster->GetFormID() : 0,
						a_data.magicItem ? a_data.magicItem->GetName() : "", g_now - g_untouchStart.load());
					return false;
				}
			}
			return func(a_this, a_data);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// 11-17 spells on any other character (the ring of deflection on Solvar): Character's MagicTarget::AddTarget
	struct CharacterAddTarget
	{
		static bool thunk(RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData& a_data)
		{
			auto* who = a_this->GetTargetStatsObject();
			auto* a = who ? who->As<RE::Actor>() : nullptr;
			if (a && ward::Spell(a, a_data))
				return false;
			return func(a_this, a_data);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// the engine's own word: Actor::DoDamage asks this first and does nothing to an invulnerable actor
	struct PlayerIsInvulnerable
	{
		static bool thunk(RE::MagicTarget* a_this)
		{
			return Untouchable() || func(a_this);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// the last net: health going down by any other road (a poison or fire already burning)
	struct PlayerModAV
	{
		static void thunk(RE::ActorValueOwner* a_this, RE::ACTOR_VALUE_MODIFIER a_mod, RE::ActorValue a_av, float a_value)
		{
			if (a_av == RE::ActorValue::kHealth && a_mod == RE::ACTOR_VALUE_MODIFIER::kDamage && a_value < 0.f && Untouchable()) {
				HB_DEBUG("untouchable: {:.2f} health damage dropped at +{:.2f} s", a_value, g_now - g_untouchStart.load());
				return;
			}
			func(a_this, a_mod, a_av, a_value);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct VictimUpdateAnimation
	{
		static void thunk(RE::Character* a_this, float a_delta)
		{
			if (g_killActive && (a_this == g_killVictim.load() || a_this == g_dualVictim.load()))   // the double kill's B on the same clock
				a_delta *= g_killSpeed.load();
			func(a_this, a_delta);
			capeh::Apply(a_this);   // 11-26 the cape helpers (recruits / NPCs in the robes)
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// 22073 (a handler in a table: the ref's actor, its own level), 33668 (magic: the effect's casting level), 34197, 42696 (melee: the
	// weapon's level), 43022 / 43025 (projectiles: impact / launch), 55623 (Papyrus CreateDetectionEvent). Each call site goes through here
	// (its own original kept: another plugin may be on one): while the player is unseen for a kill none whose source or ref is the player,
	// while a kill plays and 3 s after it none of its victim's. Any thread
	constexpr std::array<std::pair<std::uint64_t, std::uintptr_t>, 7> kNoiseSites{ { { 22073, 0xA4 }, { 33668, 0x8B }, { 34197, 0x1D5 },
		{ 42696, 0x30C }, { 43022, 0x14F }, { 43025, 0x543 }, { 55623, 0x2C } } };
	bool MuteNoise(int a_site, RE::Actor* a_actor, std::int32_t a_level, RE::TESObjectREFR* a_ref)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		// they land / hit, as any arrow. The gun is heard (its own fLoudness). The launch site (43025) and the cast's (33668: the needles are spells), the
		// player's, within a moment of our own launch of one (the stamps are set just before it: the noise is raised inside the launch)
		if ((a_site == 5 || a_site == 1) && pc && (a_actor == pc || a_ref == pc) && (g_now - g_xbowShotAt.load() < 0.5 || g_now - g_throwShotAt.load() < 0.5)) {
			HB_DEBUG("noise: the {} going (site {}), level {} - not heard", g_now - g_xbowShotAt.load() < 0.5 ? "crossbow bolt" : "throwable", kNoiseSites[a_site].first, a_level);
			return true;
		}
		const bool player = g_mutePlayer && pc && (a_actor == pc || a_ref == pc);
		auto* v = g_muteVictim.load();
		auto* v2 = g_dualVictim.load();
		const bool victim = !player && ((v && (a_actor == v || a_ref == v) && (g_killActive || g_now <= g_muteVictimUntil.load())) ||
		                                   (v2 && (a_actor == v2 || a_ref == v2)));
		const bool cutDown = !player && !victim && (CutDownNow(a_actor) || CutDownNow(a_ref));   // 12-08 the slide cut's, down
		if (!player && !victim && !cutDown)
			return false;
		++g_mutedCount;
		HB_DEBUG("noise: from {} {:08X} (ID {} site, level {}) not heard - the kill", player ? "the player" : "the victim",
			a_actor ? a_actor->GetFormID() : 0u, kNoiseSites[a_site].first, a_level);
		return true;
	}
	template <int I>
	struct NoiseSite
	{
		static void thunk(RE::AIProcess* a_proc, RE::Actor* a_actor, const RE::NiPoint3& a_loc, std::int32_t a_level, RE::TESObjectREFR* a_ref)
		{
			if (MuteNoise(I, a_actor, a_level, a_ref))
				return;
			func(a_proc, a_actor, a_loc, a_level, a_ref);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
	template <int I>
	bool HookNoiseSite(SKSE::Trampoline& tr, std::uintptr_t a_target)
	{
		const auto site = REL::ID(kNoiseSites[I].first).address() + kNoiseSites[I].second;
		const auto info = LookAtCallSite(site, a_target);
		if (!info.call) {
			SKSE::log::warn("noise: site {} +{:X} is no call any more (another plugin rewrote it) - not hooked", kNoiseSites[I].first, kNoiseSites[I].second);
			return false;
		}
		if (!info.vanilla)   // 11-19 on top of theirs: ours first, then on to it
			SKSE::log::info("noise: site {} +{:X} is {}'s already - hooked on top of it", kNoiseSites[I].first, kNoiseSites[I].second, info.owner);
		NoiseSite<I>::func = tr.write_call<5>(site, NoiseSite<I>::thunk);
		return true;
	}

	struct AttackButton
	{
		static void thunk(RE::AttackBlockHandler* a_this, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data)
		{
			if (g_abhCalls.fetch_add(1) == 0)   // the self-check (before InputSink): the hook is live
				SKSE::log::info("attack / block hook live (AttackBlockHandler vtable slot {})", g_abhSlot);
			auto* ue = RE::UserEvents::GetSingleton();
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (a_event && ue && pc) {
				const auto& name = a_event->QUserEvent();
				const int s = name == ue->leftAttack ? kL : name == ue->rightAttack ? kR : -1;
				if (s >= 0) {
					if (s == kL && g_ltChord)   // LT + RB / RT: from the moment the chord starts until LT comes up the game gets none of it
						return;
					if (g_killActive && !a_event->IsUp()) {   // no punches while the backstab plays; let releases through
						if (a_event->IsDown())
							ChainPressLog(s, true);
						return;
					}
					// 11-11 RT started the kill and is still held (the flick): its held events stay ours until it comes up - no power attack out of them
					if (s == kR && g_rtHoldEat) {
						if (a_event->IsUp() || a_event->IsDown())
							g_rtHoldEat = false;
						else
							return;
					}
					if (a_event->IsDown())
						g_pressKey = s;   // which key a kill starting from this press came from (the flick: that key held)
					if (a_event->IsDown() && TryAirKill(pc, s))
						return;
					if (a_event->IsDown() && TryRiposte(pc, s))
						return;
					if (a_event->IsDown())
						ChainPressLog(s, false);
					if (a_event->IsDown() && TryAssassinate(pc, s))
						return;
					if (s == kL && LTMode(pc) == 1)   // no left punch / block, no weapon draw: the blade (Wanted/OnFrame)
						return;
					if (s == kR && RTIsBlade(pc))   // weapons sheathed: the right blade, not the weapon draw
						return;
				}
			}
			func(a_this, a_event, a_data);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	template <class T>
	T* Lookup(RE::FormID id)
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		auto* f = dh ? dh->LookupForm<T>(id, kPlugin) : nullptr;
		if (!f)
			SKSE::log::warn("{} {:03X} not found", kPlugin, id);
		return f;
	}

	void OnDataLoaded()
	{
		RegisterPrecision();
		g_kw = Lookup<RE::BGSKeyword>(kKeywordID);
		g_sndOut = Lookup<RE::BGSSoundDescriptorForm>(kSndOutID);
		g_sndIn = Lookup<RE::BGSSoundDescriptorForm>(kSndInID);
		g_sndStab = Lookup<RE::BGSSoundDescriptorForm>(kSndStabID);
		g_sndDrawKnife = Lookup<RE::BGSSoundDescriptorForm>(kSndDrawKnifeID);
		g_sndDrawSmoke = Lookup<RE::BGSSoundDescriptorForm>(kSndDrawSmokeID);
		g_sndThrow = Lookup<RE::BGSSoundDescriptorForm>(kSndThrowID);
		g_sndKnifeFlyHit = Lookup<RE::BGSSoundDescriptorForm>(kSndKnifeFlyHitID);
		g_sndKnifeHit = Lookup<RE::BGSSoundDescriptorForm>(kSndKnifeHitID);
		g_sndNeedleHit = Lookup<RE::BGSSoundDescriptorForm>(kSndNeedleHitID);
		g_throwBow = Lookup<RE::TESObjectWEAP>(kThrowBowID);
		for (int i = 0; i < 5; ++i) {
			g_throwAmmo[i] = Lookup<RE::TESAmmo>(kThrowAmmoID[i]);
			g_throwProj[i] = Lookup<RE::BGSProjectile>(kThrowProjID[i]);
			g_throwMisc[i] = Lookup<RE::TESObjectMISC>(kThrowMiscID[i]);
		}
		g_smokeExpl = Lookup<RE::BGSExplosion>(kSmokeExplID);
		g_smokeCalm = Lookup<RE::SpellItem>(kSmokeCalmID);
		g_smokeFx = Lookup<RE::BGSMovableStatic>(kSmokeFxID);   // by its own type: LookupForm<T> checks T::FORMTYPE, TESBoundObject has none ("913 not found")
		g_gunBow = Lookup<RE::TESObjectWEAP>(0x914);
		g_gunAmmo = Lookup<RE::TESAmmo>(0x916);
		g_gunBullet = Lookup<RE::TESObjectMISC>(0x917);
		g_selGlobal = Lookup<RE::TESGlobal>(0x919);
		g_sndGunFire = Lookup<RE::BGSSoundDescriptorForm>(0x91A);
		g_sndGunReload = Lookup<RE::BGSSoundDescriptorForm>(0x91C);
		g_sndGunFireOut = Lookup<RE::BGSSoundDescriptorForm>(0x91F);
		g_sndGunSlide = Lookup<RE::BGSSoundDescriptorForm>(0x921);
		g_sndGunDry = Lookup<RE::BGSSoundDescriptorForm>(0x923);
		g_sndNeedleFire = Lookup<RE::BGSSoundDescriptorForm>(0x925);
		g_gunLight = Lookup<RE::TESObjectLIGH>(0x91E);
		SKSE::log::info("gun: bow {} ammo {} bullets {} choice global {} sound {}", g_gunBow != nullptr, g_gunAmmo != nullptr, g_gunBullet != nullptr, g_selGlobal != nullptr, g_sndGunFire != nullptr);
		HudInit();
		BhInit();
		g_sndSmokeBurst = Lookup<RE::BGSSoundDescriptorForm>(kSndSmokeBurstID);
		g_sndSmokeHiss = Lookup<RE::BGSSoundDescriptorForm>(kSndSmokeHissID);
		g_sndCoughM = Lookup<RE::BGSSoundDescriptorForm>(kSndCoughMID);
		g_sndCoughF = Lookup<RE::BGSSoundDescriptorForm>(kSndCoughFID);
		g_coughIdle = RE::TESForm::LookupByID<RE::TESIdleForm>(0xD8736);   // IdleUncontrollableCough
		for (int i = 0; i < 2; ++i)
			g_needleSpell[i] = Lookup<RE::SpellItem>(kNeedleSpellID[i]);
		SKSE::log::info("throwables: bow {} ammo {} {} {} {} proj {} {} {} {} spells {} {} items {} {} {} {} smoke {} cough {}", g_throwBow != nullptr, g_throwAmmo[0] != nullptr, g_throwAmmo[1] != nullptr, g_throwAmmo[2] != nullptr, g_throwAmmo[3] != nullptr,
			g_throwProj[0] != nullptr, g_throwProj[1] != nullptr, g_throwProj[2] != nullptr, g_throwProj[3] != nullptr, g_needleSpell[0] != nullptr, g_needleSpell[1] != nullptr,
			g_throwMisc[0] != nullptr, g_throwMisc[1] != nullptr, g_throwMisc[2] != nullptr, g_throwMisc[3] != nullptr, g_smokeExpl != nullptr, g_coughIdle != nullptr);
		g_sndKillBG = Lookup<RE::BGSSoundDescriptorForm>(kSndKillBGID);
		g_sndKillGround = Lookup<RE::BGSSoundDescriptorForm>(kSndKillGroundID);
		g_sndKillAir = Lookup<RE::BGSSoundDescriptorForm>(kSndKillAirID);
		if (auto* dh = RE::TESDataHandler::GetSingleton()) {   // 11-21 the running kills' shove / body-down (by plugin and local id: any game version)
			g_sndVanShove = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x0E0D24, "Skyrim.esm");
			g_sndVanBodyfall = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x0DAB80, "Skyrim.esm");
			SKSE::log::info("running kills: shove sound {}, body-down sound {}", g_sndVanShove ? "found" : "MISSING", g_sndVanBodyfall ? "found" : "MISSING");
		}
		g_airIdle = RE::TESForm::LookupByID<RE::TESIdleForm>(kAirIdleID);
		for (int s = 0; s < 2; ++s) {
			g_airSpell[s] = Lookup<RE::SpellItem>(kAirSpellID[s]);
			g_airBackSpell[s] = Lookup<RE::SpellItem>(kAirBackSpellID[s]);
		}
		g_sndDeflect = Lookup<RE::BGSSoundDescriptorForm>(kSndDeflectID);
		g_sndBlockHit = Lookup<RE::BGSSoundDescriptorForm>(kSndBlockHitID);
		(void)kSndDeflectHeavyID;   // 11-25 record gone (its files are the metal clash's now)
		g_sndWhistle = Lookup<RE::BGSSoundDescriptorForm>(kSndWhistleID);
		g_sndSwing = Lookup<RE::BGSSoundDescriptorForm>(kSndSwingID);
		g_sndBladeHit = Lookup<RE::BGSSoundDescriptorForm>(kSndBladeHitID);
		g_sndBladeClash = Lookup<RE::BGSSoundDescriptorForm>(kSndBladeClashID);
		g_sndXbowFire = Lookup<RE::BGSSoundDescriptorForm>(kSndXbowFireID);
		g_sndXbowHit = Lookup<RE::BGSSoundDescriptorForm>(kSndXbowHitID);
		g_sndXbowReload = Lookup<RE::BGSSoundDescriptorForm>(kSndXbowReloadID);
		SKSE::log::info("sounds 11-25: swing {}, blade hit {}, blade clash {}, crossbow shot {}, bolt hit {}, reload {}", g_sndSwing != nullptr, g_sndBladeHit != nullptr,
			g_sndBladeClash != nullptr, g_sndXbowFire != nullptr, g_sndXbowHit != nullptr, g_sndXbowReload != nullptr);
		g_lureQuest = Lookup<RE::TESQuest>(kLureQuestID);
		g_xmarker = RE::TESForm::LookupByID<RE::TESBoundObject>(kXMarkerID);
		g_killIdle = RE::TESForm::LookupByID<RE::TESIdleForm>(kSneakKillIdleID);
		g_shortAIdle = RE::TESForm::LookupByID<RE::TESIdleForm>(kShortAKillIdleID);
		g_frontIdle = RE::TESForm::LookupByID<RE::TESIdleForm>(kFrontKillIdleID);
		{
			int kits = 0;
			for (int i = 0; i < kKitCount; ++i)
				for (int h = 0; h < 2; ++h)
					if ((g_kitSpell[i][h] = Lookup<RE::SpellItem>(KitSpellID(i, h))) != nullptr)
						++kits;
			for (int j = 0; j < 2; ++j)
				for (int h = 0; h < 2; ++h)
					if ((g_creatureSpell[j][h] = Lookup<RE::SpellItem>(kCreatureSpellBase + static_cast<RE::FormID>((j * 2 + h) * 2))) != nullptr)
						++kits;
			g_airDualSpell = Lookup<RE::SpellItem>(kAirDualSpellID);
			SKSE::log::info("air dual: marker spell {:X} {}", kAirDualSpellID, g_airDualSpell ? "found" : "MISSING (an old ESP) - no high double kill");
			g_dualSpell = Lookup<RE::SpellItem>(kDualSpellID);
			SKSE::log::info("dual: marker spell {:X} {}", kDualSpellID, g_dualSpell ? "found" : "MISSING (an old ESP) - no double kill");
			g_dualSpellF = Lookup<RE::SpellItem>(kDualSpellIDF);
			g_airDualBSpell = Lookup<RE::SpellItem>(kAirDualBMarkerID);
			{
				int n = 0;
				for (int i = 0; i < 6; ++i)
					if ((g_flickAnimSpell[i] = Lookup<RE::SpellItem>(0x941 + static_cast<RE::FormID>(i * 2))) != nullptr)
						++n;
				SKSE::log::info("flick: clip markers {} of 6 found{}", n, n < 6 ? " (an old ESP: the overlays)" : "");
			}
			g_dualBSpell[0] = Lookup<RE::SpellItem>(kDualBMarkerID);
			g_dualBSpell[1] = Lookup<RE::SpellItem>(kDualBMarkerIDF);
			g_dualPushSpell[0] = Lookup<RE::SpellItem>(kDualPushSpellID);
			g_dualPushSpell[1] = Lookup<RE::SpellItem>(kDualPushSpellIDF);
			g_dualPushBSpell[0] = Lookup<RE::SpellItem>(kDualPushBMarkerID);
			g_dualPushBSpell[1] = Lookup<RE::SpellItem>(kDualPushBMarkerIDF);
			SKSE::log::info("dual push: markers A {} {} B {} {} (MISSING: an old ESP - the throat one only)", g_dualPushSpell[0] != nullptr, g_dualPushSpell[1] != nullptr,
				g_dualPushBSpell[0] != nullptr, g_dualPushBSpell[1] != nullptr);
			SKSE::log::info("dual: B marker spells {:X} {} / {:X} {}", kDualBMarkerID, g_dualBSpell[0] ? "found" : "MISSING", kDualBMarkerIDF,
				g_dualBSpell[1] ? "found" : "MISSING");
			SKSE::log::info("dual: front marker spell {:X} {}", kDualSpellIDF, g_dualSpellF ? "found" : "MISSING (an old ESP) - no front double kill");
			for (int j = 0; j < 2; ++j)
				g_creatureIdle[j] = RE::TESForm::LookupByID<RE::TESIdleForm>(kCreatureIdleID[j]);
			for (int j = 0; j < 2; ++j)
				g_creatureSetIdle[j] = RE::TESForm::LookupByID<RE::TESIdleForm>(kCreatureSetIdleID[j]);
			SKSE::log::info("kill sets on creatures: idles {} {}, {} sets made for the draugr, {} for the falmer", g_creatureSetIdle[0] != nullptr,
				g_creatureSetIdle[1] != nullptr, std::count_if(std::begin(kCreatureSetClips[0]), std::end(kCreatureSetClips[0]), [](const KitClip& c) { return c.length > 0.f; }),
				std::count_if(std::begin(kCreatureSetClips[1]), std::end(kCreatureSetClips[1]), [](const KitClip& c) { return c.length > 0.f; }));
			SKSE::log::info("kill sets: {} of {} markers, creature idles {} {}", kits, (kKitCount + 2) * 2, g_creatureIdle[0] != nullptr, g_creatureIdle[1] != nullptr);
		}
		for (int s = 0; s < 2; ++s)
			g_killSpell[s] = Lookup<RE::SpellItem>(kKillSpellID[s]);
		for (int v = 0; v < kBedClipCount; ++v)
			g_bedIdle[v] = RE::TESForm::LookupByID<RE::TESIdleForm>(kBedClips[v].idle);
		for (int s = 0; s < 2; ++s)
			g_pinSpell[s] = Lookup<RE::SpellItem>(kPinSpellID[s]);
		for (int s = 0; s < 2; ++s)
			g_sideSpell[s] = Lookup<RE::SpellItem>(kSideSpellID[s]);
		SKSE::log::info("ground kills (2.1.1): pin markers {} {}, side stab markers {} {} (an ESP without them: the old bedroll lean / the ride), iGroundPinStyle {}",
			g_pinSpell[0] != nullptr, g_pinSpell[1] != nullptr, g_sideSpell[0] != nullptr, g_sideSpell[1] != nullptr, g_cfg.groundPinStyle);
		for (int s = 0; s < 2; ++s)
			g_sitSpell[s] = Lookup<RE::SpellItem>(kSitSpellID[s]);
		g_kwNPC = RE::TESForm::LookupByID<RE::BGSKeyword>(kActorTypeNPCID);
		g_kwGhost = RE::TESForm::LookupByID<RE::BGSKeyword>(kActorTypeGhostID);   // 11-30
		g_followerFaction = RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84E);   // 11-20 CurrentFollowerFaction (IsFriend)
		FindIC();
		if (auto* dh = RE::TESDataHandler::GetSingleton()) {   // 11-15 the surrendered / captives are no targets
			if (dh->LookupModByName("DB Surrender.esp")) {
				g_dbsMarker = dh->LookupForm<RE::SpellItem>(0x807, "DB Surrender.esp");
				g_dbsCalm = dh->LookupForm<RE::EffectSetting>(0x801, "DB Surrender.esp");
				g_dbsAfterCalm = dh->LookupForm<RE::EffectSetting>(0x823, "DB Surrender.esp");
				g_dbsYes = dh->LookupForm<RE::TESFaction>(0x817, "DB Surrender.esp");
			}
			if (dh->LookupModByName("Surrender Bounty Hunter.esp"))
				g_sbhCaptive = dh->LookupForm<RE::TESFaction>(0x09, "Surrender Bounty Hunter.esp");
			g_essAtLoad.clear();   // 11-21 (Unsurrender)
			for (auto* n : dh->GetFormArray<RE::TESNPC>())
				if (n && n->actorData.actorBaseFlags.all(RE::ACTOR_BASE_DATA::Flag::kEssential))
					g_essAtLoad.insert(n->GetFormID());
			SKSE::log::info("surrender: {} NPCs essential in the plugins", g_essAtLoad.size());
			SKSE::log::info("surrender: DB Surrender marker {} calm {} after-calm {} yes-faction {} | SBH captive faction {} - these are no targets",
				g_dbsMarker != nullptr, g_dbsCalm != nullptr, g_dbsAfterCalm != nullptr, g_dbsYes != nullptr, g_sbhCaptive != nullptr);
		}
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_PlayerCharacter[0] };
		PlayerUpdate::func = vtbl.write_vfunc(0xAD, PlayerUpdate::thunk);
		REL::Relocation<std::uintptr_t> vtblSink{ RE::VTABLE_PlayerCharacter[2] };
		PlayerGraphEvent::func = vtblSink.write_vfunc(0x1, PlayerGraphEvent::thunk);
		REL::Relocation<std::uintptr_t> vtblHolderPC{ RE::VTABLE_PlayerCharacter[3] };
		PlayerNotifyGraph::func = vtblHolderPC.write_vfunc(0x1, PlayerNotifyGraph::thunk);
		REL::Relocation<std::uintptr_t> vtblHolderChar{ RE::VTABLE_Character[3] };
		CharacterNotifyGraph::func = vtblHolderChar.write_vfunc(0x1, CharacterNotifyGraph::thunk);
		PlayerUpdateAnimation::func = vtbl.write_vfunc(0x7D, PlayerUpdateAnimation::thunk);
		REL::Relocation<std::uintptr_t> fps{ RE::VTABLE_FirstPersonState[0] };
		FirstPersonUpdate::func = fps.write_vfunc(0x3, FirstPersonUpdate::thunk);
		REL::Relocation<std::uintptr_t> tps{ RE::VTABLE_ThirdPersonState[0] };
		ThirdPersonUpdate::func = tps.write_vfunc(0x3, ThirdPersonUpdate::thunk);   // the posed actor's bones after its graph's (pose_play.inc)
		REL::Relocation<std::uintptr_t> cvt{ RE::VTABLE_Character[0] };
		VictimUpdateAnimation::func = cvt.write_vfunc(0x7D, VictimUpdateAnimation::thunk);
		QuestRun::InstallPostChannel();   // 11-23: quest three's runner - his graph's Speed after the engine's own
		REL::Relocation<std::uintptr_t> abh{ RE::VTABLE_AttackBlockHandler[0] };
		// 11-30 ProcessButton: slot 4 on 1.5.97 / 1.6, 6 from 1.7.99 on (two input handler functions inserted ahead of it). The fixed 4
		// hooked the thumbstick function there, which attack / block presses never reach: no kill, riposte or air kill from LT / RT
		g_abhSlot = REL::VersionShift(0x4, RE::PlayerInputHandler::kAE1799AddedVFuncCount, SKSE::RUNTIME_SSE_1_7_99);
		AttackButton::func = abh.write_vfunc(g_abhSlot, AttackButton::thunk);
		SKSE::log::info("attack / block hook: AttackBlockHandler vtable slot {}", g_abhSlot);
		auto& tr = SKSE::GetTrampoline();
		// 11-20 (a player on 1.7.104: kills without their animation, a crash a few seconds after a smoke bomb): these three sites are
		// hooked on every game version, their offsets known for 1.5.97 / 1.6. A game whose code moved has no call there any more -
		// writing one into the middle of other code crashes later. So each is checked to be a call first; the log names any left alone
		SKSE::log::info("game {} ({})", REL::Module::get().version().string(), REL::Module::IsSE() ? "SE" : REL::Module::IsAE() ? "AE" : "VR");
		const auto isCall = [](std::uintptr_t a_site) { return *reinterpret_cast<const std::uint8_t*>(a_site) == 0xE8; };
		if (const auto site = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(37650, 38603) }.address() + REL::Relocate(0x38B, 0x45A); isCall(site))
			MeleeHit::func = tr.write_call<5>(site, MeleeHit::thunk);
		else
			SKSE::log::warn("melee hit site is no call on this game version - not hooked (parries keep the vanilla hit)");
		if (const auto site = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(37673, 38627) }.address() + REL::Relocate(0x3C0, 0x4A8); isCall(site))
			ApplyHitData::func = tr.write_call<5>(site, ApplyHitData::thunk);
		else
			SKSE::log::warn("hit data site is no call on this game version - not hooked");
		// the call sites were read off the 1.5.97 exe: each is checked to be a call to that function before it is touched
		if (REL::Module::IsSE()) {
			const auto callsTo = [](std::uintptr_t a_site, std::uintptr_t a_target) {
				return *reinterpret_cast<const std::uint8_t*>(a_site) == 0xE8 &&
				       a_site + 5 + *reinterpret_cast<const std::int32_t*>(a_site + 1) == a_target;
			};
			const auto applyHit = REL::ID(37633).address();
			const auto knock = REL::ID(38858).address();
			int nHit = 0, nKnock = 0;
			for (const auto& [id, off] : std::array<std::pair<std::uint64_t, std::uintptr_t>, 7>{ { { 36016, 0x926 }, { 36509, 0x43 }, { 37186, 0x21C }, { 42677, 0x3DC }, { 42943, 0x272 }, { 43013, 0x3A3 }, { 47987, 0x1B0 } } }) {
				const auto site = REL::ID(id).address() + off;
				if (callsTo(site, applyHit)) {
					ApplyHitOther::func = tr.write_call<5>(site, ApplyHitOther::thunk);
					++nHit;
				} else {
					SKSE::log::warn("untouchable: hit site {} +{:X} is not the expected call", id, off);
				}
			}
			for (const auto& [id, off] : std::array<std::pair<std::uint64_t, std::uintptr_t>, 9>{ { { 21980, 0xD3 }, { 33559, 0x17D }, { 33564, 0x13C }, { 33636, 0xC0 }, { 36016, 0x884 }, { 36872, 0x382 }, { 37633, 0xCED }, { 42681, 0x4A }, { 55682, 0x7B } } }) {
				const auto site = REL::ID(id).address() + off;
				if (callsTo(site, knock)) {
					KnockSite::func = tr.write_call<5>(site, KnockSite::thunk);
					++nKnock;
				} else {
					SKSE::log::warn("untouchable: knock site {} +{:X} is not the expected call", id, off);
				}
			}
			SKSE::log::info("untouchable: {} of 7 hit sites, {} of 9 knock sites hooked", nHit, nKnock);
			const auto runQ = REL::ID(41264).address();
			int nRun = 0;
			for (const auto& [id, off] : std::array<std::pair<std::uint64_t, std::uintptr_t>, 2>{ { { 40937, 0x272 }, { 41085, 0x11E } } }) {
				const auto site = REL::ID(id).address() + off;
				if (callsTo(site, runQ)) {
					RunQuery::func = tr.write_call<5>(site, RunQuery::thunk);
					++nRun;
				} else {
					SKSE::log::warn("aim walk: run query site {} +{:X} is not the expected call", id, off);
				}
			}
			g_aimWalkHooked = nRun == 2;
			SKSE::log::info("aim walk: {} of 2 run query sites hooked{}", nRun, g_aimWalkHooked ? "" : " - the run toggle instead (keyboard only)");
			{   // 11-18 a kill makes no noise
				const auto det = REL::ID(38311).address();
				const int  nNoise = HookNoiseSite<0>(tr, det) + HookNoiseSite<1>(tr, det) + HookNoiseSite<2>(tr, det) + HookNoiseSite<3>(tr, det) +
				                    HookNoiseSite<4>(tr, det) + HookNoiseSite<5>(tr, det) + HookNoiseSite<6>(tr, det);
				SKSE::log::info("noise: {} of 7 detection event sites hooked", nNoise);
				Disguise::Install(tr);   // 11-19 the robes: attack on sight / warn (7 sites, all or none)
				Disguise::DataLoaded();  // 11-19 the enchantment, given to the robes
			}
			// 11-13 FSMP's frame sync (it writes the physics there): Main::Update +0x56D, a call - to FSMP's hook by now (FSMP hooks it at kPostPostLoad)
			if (const auto site = REL::ID(35565).address() + 0x56D; *reinterpret_cast<const std::uint8_t*>(site) == 0xE8) {
				const bool orig = callsTo(site, REL::ID(90944).address());
				smpg::FrameSync::func = tr.write_call<5>(site, smpg::FrameSync::thunk);
				smpg::hooked = true;
				SKSE::log::info("smp guard: frame sync site hooked ({}){}", orig ? "the engine's own call - FSMP is not on it" : "on top of another plugin's hook (FSMP)",
					g_cfg.smpGuard ? "" : " - [Smp] bGuard=0, off");
			} else {
				SKSE::log::warn("smp guard: Main::Update +0x56D is not a call - not hooked");
			}
		}
		REL::Relocation<std::uintptr_t> vtblMagic{ RE::VTABLE_PlayerCharacter[4] };
		PlayerAddTarget::func = vtblMagic.write_vfunc(0x1, PlayerAddTarget::thunk);
		{   // 11-17 Character's MagicTarget part: checked by its RTTI locator's offset (0x98, as the player's) before it is touched
			REL::Relocation<std::uintptr_t> vtblCharMagic{ RE::VTABLE_Character[4] };
			const auto col = *reinterpret_cast<const std::uintptr_t*>(vtblCharMagic.address() - 8);
			const auto off = *reinterpret_cast<const std::uint32_t*>(col + 4);
			if (off == 0x98) {
				CharacterAddTarget::func = vtblCharMagic.write_vfunc(0x1, CharacterAddTarget::thunk);
				SKSE::log::info("ward: Character's MagicTarget hooked");
			} else
				SKSE::log::warn("ward: Character's vtable 4 is at offset {:X}, not the MagicTarget's - spells on NPCs not turned aside", off);
		}
		PlayerIsInvulnerable::func = vtblMagic.write_vfunc(0x4, PlayerIsInvulnerable::thunk);
		REL::Relocation<std::uintptr_t> vtblAV{ RE::VTABLE_PlayerCharacter[5] };
		PlayerModAV::func = vtblAV.write_vfunc(0x6, PlayerModAV::thunk);
		if (const auto site = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(67315, 68617) }.address() + 0x7B; isCall(site))
			ThrowDispatch::func = tr.write_call<5>(site, ThrowDispatch::thunk);
		else
			SKSE::log::warn("input dispatch site is no call on this game version - not hooked (the gadget buttons may reach the game too)");
		KillProbe::Install(tr);
		if (auto* idm = RE::BSInputDeviceManager::GetSingleton())
			idm->AddEventSink(&g_inputSink);
		if (auto* src = RE::ScriptEventSourceHolder::GetSingleton())
			src->AddEventSink<RE::TESHitEvent>(&g_hitSink);
		if (auto* src = RE::ScriptEventSourceHolder::GetSingleton())
			src->AddEventSink<RE::TESDeathEvent>(&g_deathSubtitleSink);   // 11-20
		if (auto* ui = RE::UI::GetSingleton())
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&g_menuSink);
		SKSE::log::info("hooked PlayerCharacter::Update/UpdateAnimation, AttackBlockHandler, melee hit; keyword {} sounds {} {} {} "
						"killIdle {} npcKw {} bedIdles {}", g_kw != nullptr, g_sndOut != nullptr, g_sndIn != nullptr,
			g_sndStab != nullptr, g_killIdle != nullptr, g_kwNPC != nullptr,
			g_bedIdle[0] && g_bedIdle[1] && g_bedIdle[2] && g_bedIdle[3]);
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_intfc)
{
	SKSE::Init(a_intfc);
	SKSE::AllocTrampoline(64 + 16 * 72);   // 11-20 +1 the queued StartCombat request   // 11-19 b +10 combat start sites, +6 script / console sites   // 11-11 +11 kill probe sites, 11-12 +2 run query, 11-13 +1 FSMP frame sync, 11-18 +7 noise sites, 11-19 +7 disguise sites
	LoadConfig();
	BuildOpenPose();
	if (auto* pap = SKSE::GetPapyrusInterface())
		pap->Register(bhpex::Register);   // 11-12 HiddenBladeBH (the Brotherhood's members)
	if (auto* pap = SKSE::GetPapyrusInterface())
		pap->Register(QuestRun::Register);   // 11-20 night: HiddenBladeBH.QuestRunRoute / QuestRunStop
	SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* m) {
		switch (m->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			OnDataLoaded();
			{   // 12-11: the contract rewards' script scan at load, not as a stall on the first reward's Papyrus thread
				std::scoped_lock lk(bh::g_poolMx);
				bh::ScanScripted();
			}
			ward::Load();   // 11-17
			recruitq::Load();
			Leap::Load();   // 11-21
			menu::Install();   // 3.0.1
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
			QuestRun::Stop("a game is loading");   // 11-20 night
			Leap::Stop();   // 11-21
			Grapple::Reset();   // 11-22
			Chute::Reset();     // 11-26
			SlideCut::Stop("a game loaded");   // 12-07 (2.1.1)
			DropMarker();   // main thread, the 3D still alive: g_clear only forgets it
			VictimWatchStop();
			AiForget();   // 11-12: the touched / watched ones belong to the old game
			ColRestore(nullptr, true, true, "a game is loading");
			HoldOffKind(-1, "a game is loading");   // 11-18 / 11-19 every held one
			g_holds.clear();
			Disguise::Reset();
			g_killHidden = false;   // 11-18 the loaded player has no modifier of ours (never saved with one)
			g_mutePlayer = false;
			g_muteVictim = nullptr;
			{
				std::scoped_lock lk(g_cutDownMx);   // 12-08
				g_cutDown.clear();
			}
			g_downWatch.clear();                    // 12-08 b
			g_corpses.clear();                      // 12-09
			CorpseIdsSync();
			g_floorRisingId = 0;
			SlideCut::BrakeEnd("a game loaded");    // 12-08 b the movement controls back if the brake had them
			SlideCut::HoldForget();                 // 12-09 the slide's clip: its graph is new
			g_killSneak = false;
			g_sneakAgainAt = -1.;
			{
				std::scoped_lock lk(g_mx);
				DropFirstPerson();   // the 1st-person skeleton can outlive the load: forgotten, the copy would stay on it for good
			}
			g_clear = true;
			g_thHeld = g_thUsed = g_thPendingUp = false;
			g_wrHeld = g_wrUsed = false;   // 11-22
			g_thTap.wait = g_thTap.dropping = g_thTap.pendUp = false;
			g_wrTap.wait = g_wrTap.dropping = g_wrTap.pendUp = false;
			g_thSwallow = 0;
			g_helloHeld = false;   // the save's own value comes in (never one with our hold: let go before each save)
			g_helloUntil = -1e9;
			g_icView = {};        // IC Patch forgets it on a load too
			{
				std::scoped_lock lk(g_huntMx);
				g_notHunting.clear();
				g_lostSight.clear();
			}
			g_huntLoaded = true;
			g_guardOn = false;
			BhPreLoad();
			g_untouchUntil = -1.;
			{
				std::scoped_lock lk(g_mx);
				ReleaseChoked(true, "a game is loading");   // their bits off while the handles still lead to them
			}
			break;
		case SKSE::MessagingInterface::kSaveGame:
			HoldHelloBlock(false);   // sent before the save is written: no hold kept in it (taken again next frame)
			if (auto* pl = RE::PlayerCharacter::GetSingleton())
				KillHideSet(pl, false, "saving - on again next frame");   // 11-18 never saved invisible
			BhPreSave();   // 11-21 nor a recruit / a quest's own NPC running in
			Grapple::PreSave();   // 11-23 nor the rope launcher's clip rank
			Chute::PreSave();     // 11-26 nor the parachute's (rank, gravity)
			HoldOffKind(-1, "saving");   // 11-18 / 11-19 nobody saved unable to move
			DisabledPreSave();           // 12-09 e nobody of ours saved disabled
			{
				std::scoped_lock lk(g_mx);
				ReleaseChoked(false, "saving");   // nobody saved unable to move; held again on the next scan
			}
			break;
		case SKSE::MessagingInterface::kNewGame:
			BhPreLoad();
			Grapple::Reset();   // 11-22
			Chute::Reset();     // 11-26
			SlideCut::Stop("a game loaded");   // 12-07 (2.1.1)
			// 11-18 review: a new game from the main menu after quitting mid-kill gets no kPreLoadGame - the same flags dropped, or a
			// leftover kill ending later would take -1 Invisibility / +1 MovementNoiseMult off the new character for good
			HoldOffKind(-1, "a new game");
			g_holds.clear();
			Disguise::Reset();
			g_killHidden = false;
			g_mutePlayer = false;
			g_muteVictim = nullptr;
			{
				std::scoped_lock lk(g_cutDownMx);   // 12-08
				g_cutDown.clear();
			}
			g_downWatch.clear();                    // 12-08 b
			g_corpses.clear();                      // 12-09
			CorpseIdsSync();
			g_floorRisingId = 0;
			SlideCut::BrakeEnd("a game loaded");    // 12-08 b the movement controls back if the brake had them
			SlideCut::HoldForget();                 // 12-09 the slide's clip: its graph is new
			g_killSneak = false;
			g_sneakAgainAt = -1.;
			g_killActive = false;
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			g_lureLoaded = true;
			g_huntLoaded = true;
			BhPostLoad();
			break;
		default:
			break;
		}
	});
	return true;
}
