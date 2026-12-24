// Hidden Blade - Eagle Sense (HiddenBladeEagle.dll)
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

// HiddenBladeEagle: the eagle sense of Hidden Blade. While the player wears a hidden blade bracer, people are lit as solid
// silhouettes by what they are to the player: a contract's / a tracked quest's target gold, a hostile one red, a companion or
// a friend blue. Everyone else is left as they are.
//
// Two ways in, one set of rules:
//   * Scavenger Sense (optional, by KShakes) is installed and sweeps: the glow it puts on such a person is recoloured where it
//     is - its own effect, with its own life and end; no second effect is put on anyone. Its name tags, its objects and its
//     neutral people are not touched. Nothing of Scavenger Sense is in here: its effect shaders are only recognised by their
//     place in ScavengerSense.esp.
//
// How the engine ends a membrane effect (ShaderReferenceEffect::Update, 1.5.97): the lifetime only marks it finished; it is
// taken off once it is finished AND the shader's own alpha envelope (fade in + full + fade out) has run out AND both alphas
// are back at 0. A shader whose full alpha time is "forever" therefore never leaves. Each frame the fill colour and the two
// alphas are read again from the shader form; the rim colour, the blend and the greyscale switches are fixed when the effect
// is made and live in its BSEffectShaderData.
//   * without Scavenger Sense: the plugin's own key (HiddenBladeEagle.ini [Pulse]; Scavenger Sense's default keys, a double
//     tap of Y / gamepad A) gives one pulse over the loaded actors around the player. The press is never swallowed.
//
// The three effect shaders live in HiddenBlade_Eagle.esp (0x800 gold, 0x801 red, 0x802 blue); their colours, blend, depth
// test and alpha envelope are written from the ini once the data is loaded and again after each load of a save.
#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include "Keep.h"

#include <Windows.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
	constexpr const char* kOwnPlugin = "HiddenBlade_Eagle.esp";
	constexpr const char* kBladePlugin = "HiddenBlade.esp";
	constexpr const char* kRecruitPlugin = "HiddenBlade_Recruit.esp";
	constexpr const char* kSensePlugin = "ScavengerSense.esp";
	constexpr const char* kMissivesPlugin = "HiddenBlade_Missives.esp";

	constexpr RE::FormID kShaderGold = 0x800, kShaderRed = 0x801, kShaderBlue = 0x802;
	constexpr RE::FormID kBracerKw = 0x800;            // HiddenBlade.esp HB_HiddenBladeKW: on every bracer
	constexpr RE::FormID kRecruitKw = 0xA02;           // HiddenBlade.esp HB_RecruitKW
	constexpr RE::FormID kBrotherFaction = 0xA03;      // HiddenBlade.esp HB_BrotherhoodFaction
	constexpr RE::FormID kMemberFaction = 0xA04;       // HiddenBlade.esp HB_BrotherhoodMemberFaction
	constexpr RE::FormID kContractKw = 0x806;          // HiddenBlade_Recruit.esp HBRQ_ContractTarget
	constexpr RE::FormID kMissiveKw = 0x801;           // HiddenBlade_Missives.esp HBMS_Target: a board contract's target
	constexpr RE::FormID kUnlockGlob = 0x801;          // HiddenBlade_Recruit.esp HBRQ_Next: the next contract's number, 13 once the twelfth is done
	constexpr RE::FormID kAllyKw = 0x825;              // HiddenBlade_Recruit.esp HBRQ_RecruitAlly (absent in older builds)
	constexpr RE::FormID kFollowerFaction = 0x5C84E;   // Skyrim.esm CurrentFollowerFaction
	constexpr RE::FormID kNpcKw = 0x13794;             // Skyrim.esm ActorTypeNPC
	// ScavengerSense.esp: its 128 effect shaders. It takes the last one it can resolve for its target lock (an effect with
	// no end) and sweeps with the rest; so do we - the lock's shader is not in our pool
	constexpr RE::FormID kSenseFirst = 0x800, kSenseLast = 0x87F;

	enum Kind : int { kNone = 0, kGold = 1, kRed = 2, kBlue = 3 };

	struct Config
	{
		bool          enable = true;
		bool          requireBlade = true;
		bool          takeOver = true;       // recolour Scavenger Sense's sweep
		bool          questTargets = true;   // tracked quests' targets are gold
		bool          relationship = true;   // friends by the relationship record are blue
		bool          creatures = true;      // 0 = people only
		bool          throughWalls = true;
		bool          additive = false;
		bool          log = false;
		int           unlock = 1;            // 1 = only once the twelfth recruit contract is done (when that plugin is there)
		Keep::Config  keep;
		int           pulseMode = 2;         // the own pulse: 0 never, 1 always, 2 only without Scavenger Sense
		int           key = 21;              // DirectX scan code; 21 = Y (Scavenger Sense's default). 0 = no key
		int           gamepad = 276;         // SKSE gamepad code; 276 = A. 0 = no button
		bool          doubleTap = true;      // two taps inside tapWindow, as Scavenger Sense's default; 0 = one press
		float         tapWindow = 0.3f;
		int           fillStyle = 1;
		float         radius = 3000.f;
		float         duration = 6.f;
		float         cooldown = 1.f;
		float         fillAlpha = 0.9f;
		float         fillBrightness = 0.85f;
		float         strength = 1.f;
		float         edgeFalloff = 1.6f;
		float         fadeIn = 0.1f;
		float         fadeOut = 0.4f;
		float         pulseAmplitude = 0.f;
		float         pulseFrequency = 1.f;
		std::uint32_t gold = 0xFFC83D, red = 0xD92626, blue = 0x3D9BFF;
	} g_cfg;

	RE::TESEffectShader* g_shader[4] = {};
	RE::BGSKeyword*      g_kwBracer = nullptr;
	RE::BGSKeyword*      g_kwRecruit = nullptr;
	RE::BGSKeyword*      g_kwContract = nullptr;
	RE::BGSKeyword*      g_kwMissive = nullptr;
	RE::BGSKeyword*      g_kwAlly = nullptr;
	RE::BGSKeyword*      g_kwNpc = nullptr;
	RE::TESFaction*      g_facBrother = nullptr;
	RE::TESFaction*      g_facMember = nullptr;
	RE::TESFaction*      g_facFollower = nullptr;
	RE::TESGlobal*       g_unlock = nullptr;
	bool                 g_ready = false;

	std::unordered_set<RE::TESEffectShader*> g_sensePool;
	bool                                     g_senseDll = false;   // ScavengerSense.dll is loaded: its sweep can come

	bool SenseThere() { return g_senseDll && !g_sensePool.empty(); }

	std::unordered_set<RE::FormID> g_questActors;
	double                         g_questAt = -1.0e9;

	double g_nextPoll = 0.0, g_fastUntil = 0.0, g_nextPulse = 0.0;
	double g_lastTap = -1.0e9;
	double g_nextReap = 0.0;
	double g_wornAt = -1.0e9;
	bool   g_worn = false;

	double Now() { return static_cast<double>(::GetTickCount64()) / 1000.0; }

	// ---- the ini -----------------------------------------------------------------------------------------------------

	std::wstring IniPath()
	{
		std::error_code ec;
		auto            p = std::filesystem::current_path(ec) / L"Data" / L"SKSE" / L"Plugins" / L"HiddenBladeEagle.ini";
		return p.wstring();
	}

	// The file is read here, as UTF-8 (comments in any language, CRLF or LF): not through the profile API, which reads it
	// in the system code page and can lose the keys that follow a line it cannot make sense of.
	std::map<std::string, std::string> g_ini;

	std::string Lower(std::string s)
	{
		for (auto& c : s)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
		return s;
	}
	std::string Trim(const std::string& s)
	{
		const auto a = s.find_first_not_of(" \t\r\n");
		if (a == std::string::npos)
			return {};
		return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
	}

	// a_menu (1.0.8): Hidden Blade's Settings.ini - only its [Eagle.*] sections, over what is there
	void ReadIni(const std::wstring& a_path, bool a_menu = false)
	{
		if (!a_menu)
			g_ini.clear();
		std::ifstream in(std::filesystem::path(a_path), std::ios::binary);
		if (!in)
			return;
		std::string line, section;
		bool        first = true;
		while (std::getline(in, line)) {
			if (first && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
				line.erase(0, 3);
			first = false;
			if (const auto c = line.find(';'); c != std::string::npos)
				line.erase(c);
			line = Trim(line);
			if (line.empty())
				continue;
			if (line.front() == '[' && line.back() == ']') {
				section = Lower(Trim(line.substr(1, line.size() - 2)));
				continue;
			}
			if (a_menu && section.rfind("eagle.", 0) != 0)
				continue;
			if (const auto eq = line.find('='); eq != std::string::npos)
				g_ini[(a_menu ? section.substr(6) : section) + "|" + Lower(Trim(line.substr(0, eq)))] = Trim(line.substr(eq + 1));
		}
	}

	std::wstring IniStr(const std::wstring&, const wchar_t* a_sec, const wchar_t* a_key)
	{
		std::string key;
		for (const wchar_t* c = a_sec; *c; ++c)
			key.push_back(static_cast<char>(*c));
		key.push_back('|');
		for (const wchar_t* c = a_key; *c; ++c)
			key.push_back(static_cast<char>(*c));
		const auto it = g_ini.find(Lower(key));
		if (it == g_ini.end())
			return {};
		return std::wstring(it->second.begin(), it->second.end());
	}

	void IniBool(const std::wstring& p, const wchar_t* s, const wchar_t* k, bool& v)
	{
		if (auto t = IniStr(p, s, k); !t.empty()) {
			for (auto& c : t)
				c = static_cast<wchar_t>(::towlower(c));
			if (t == L"true" || t == L"yes" || t == L"on")
				v = true;
			else if (t == L"false" || t == L"no" || t == L"off")
				v = false;
			else
				v = std::wcstol(t.c_str(), nullptr, 0) != 0;
		}
	}
	void IniInt(const std::wstring& p, const wchar_t* s, const wchar_t* k, int& v)
	{
		if (const auto t = IniStr(p, s, k); !t.empty())
			v = static_cast<int>(std::wcstol(t.c_str(), nullptr, 0));
	}
	void IniFloat(const std::wstring& p, const wchar_t* s, const wchar_t* k, float& v, float lo, float hi)
	{
		if (const auto t = IniStr(p, s, k); !t.empty())
			v = std::clamp(static_cast<float>(std::wcstod(t.c_str(), nullptr)), lo, hi);
	}
	void IniColour(const std::wstring& p, const wchar_t* s, const wchar_t* k, std::uint32_t& v)
	{
		if (const auto t = IniStr(p, s, k); !t.empty())
			v = static_cast<std::uint32_t>(std::wcstoul(t.c_str(), nullptr, 16)) & 0xFFFFFF;
	}

	void LoadIni()
	{
		g_cfg = Config{};
		const auto p = IniPath();
		ReadIni(p);
		ReadIni((std::filesystem::path(p).parent_path() / L"HiddenBlade" / L"Settings.ini").wstring(), true);   // 1.0.8: set in the menu
		IniBool(p, L"General", L"bEnable", g_cfg.enable);
		IniBool(p, L"General", L"bRequireBlade", g_cfg.requireBlade);
		IniBool(p, L"General", L"bLog", g_cfg.log);
		IniInt(p, L"General", L"iUnlock", g_cfg.unlock);
		IniBool(p, L"Keep", L"bEnable", g_cfg.keep.enable);
		IniBool(p, L"Keep", L"bDebug", g_cfg.keep.debug);
		IniBool(p, L"Keep", L"bDepth", g_cfg.keep.depth);
		IniFloat(p, L"Keep", L"fHueTolerance", g_cfg.keep.hueTolerance, 1.f, 90.f);
		IniFloat(p, L"Keep", L"fMinSaturation", g_cfg.keep.minSaturation, 0.f, 1.f);
		IniFloat(p, L"Keep", L"fMinBrightness", g_cfg.keep.minBrightness, 0.f, 1.f);
		IniFloat(p, L"Keep", L"fGamutSlack", g_cfg.keep.gamut, 0.f, 0.5f);
		IniBool(p, L"Rules", L"bQuestTargets", g_cfg.questTargets);
		IniBool(p, L"Rules", L"bRelationshipFriends", g_cfg.relationship);
		IniBool(p, L"Rules", L"bCreatures", g_cfg.creatures);
		IniBool(p, L"ScavengerSense", L"bTakeOver", g_cfg.takeOver);
		IniInt(p, L"Pulse", L"iMode", g_cfg.pulseMode);
		IniInt(p, L"Pulse", L"iKey", g_cfg.key);
		IniInt(p, L"Pulse", L"iGamepad", g_cfg.gamepad);
		IniBool(p, L"Pulse", L"bDoubleTap", g_cfg.doubleTap);
		IniFloat(p, L"Pulse", L"fTapWindow", g_cfg.tapWindow, 0.1f, 1.f);
		IniFloat(p, L"Pulse", L"fRadius", g_cfg.radius, 200.f, 20000.f);
		IniFloat(p, L"Pulse", L"fDuration", g_cfg.duration, 0.5f, 120.f);
		IniFloat(p, L"Pulse", L"fCooldown", g_cfg.cooldown, 0.f, 60.f);
		IniColour(p, L"Look", L"sGold", g_cfg.gold);
		IniColour(p, L"Look", L"sRed", g_cfg.red);
		IniColour(p, L"Look", L"sBlue", g_cfg.blue);
		IniBool(p, L"Look", L"bThroughWalls", g_cfg.throughWalls);
		IniBool(p, L"Look", L"bAdditive", g_cfg.additive);
		IniInt(p, L"Look", L"iFillStyle", g_cfg.fillStyle);
		IniFloat(p, L"Look", L"fFillAlpha", g_cfg.fillAlpha, 0.f, 1.f);
		IniFloat(p, L"Look", L"fFillBrightness", g_cfg.fillBrightness, 0.f, 2.f);
		IniFloat(p, L"Look", L"fStrength", g_cfg.strength, 0.f, 3.f);
		IniFloat(p, L"Look", L"fEdgeFalloff", g_cfg.edgeFalloff, 0.1f, 10.f);
		IniFloat(p, L"Look", L"fFadeIn", g_cfg.fadeIn, 0.f, 5.f);
		IniFloat(p, L"Look", L"fFadeOut", g_cfg.fadeOut, 0.f, 5.f);
		IniFloat(p, L"Look", L"fPulseAmplitude", g_cfg.pulseAmplitude, 0.f, 1.f);
		IniFloat(p, L"Look", L"fPulseFrequency", g_cfg.pulseFrequency, 0.f, 10.f);
		g_cfg.keep.colour[kGold] = g_cfg.gold;
		g_cfg.keep.colour[kRed] = g_cfg.red;
		g_cfg.keep.colour[kBlue] = g_cfg.blue;
		Keep::Configure(g_cfg.keep);
	}

	// ---- the forms ---------------------------------------------------------------------------------------------------

	template <class T>
	T* Look(RE::FormID a_id, const char* a_file)
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		return dh && dh->LookupModByName(a_file) ? dh->LookupForm<T>(a_id, a_file) : nullptr;
	}

	RE::Color Tint(std::uint32_t a_rgb, float a_scale)
	{
		const auto ch = [&](std::uint32_t v) { return static_cast<std::uint8_t>(std::clamp(static_cast<float>(v & 0xFF) * a_scale, 0.f, 255.f)); };
		RE::Color  c;
		c.red = ch(a_rgb >> 16);
		c.green = ch(a_rgb >> 8);
		c.blue = ch(a_rgb);
		c.alpha = 0;
		return c;
	}

	void TuneShader(RE::TESEffectShader* a_shader, std::uint32_t a_rgb)
	{
		if (!a_shader)
			return;
		using Flags = RE::EffectShaderData::Flags;
		auto& d = a_shader->data;

		d.flags.set(Flags::kGreyscaleToColor, Flags::kDisableParticleShader, Flags::kIgnoreTexAlpha, Flags::kIgnoreBaseGeomTexAlpha);
		// 0: the fill texture's brightness is the fill's alpha too (a cloudy fill); 1: an even fill
		if (g_cfg.fillStyle == 1)
			d.flags.reset(Flags::kGreyscaleToAlpha);
		else
			d.flags.set(Flags::kGreyscaleToAlpha);

		d.membraneShaderSourceBlendMode = static_cast<RE::D3DBLEND>(5);                     // SRCALPHA
		d.membraneShaderBlendOperation = static_cast<RE::D3DBLENDOP>(1);                    // ADD
		d.membraneShaderDestBlendMode = static_cast<RE::D3DBLEND>(g_cfg.additive ? 2 : 6);  // ONE / INVSRCALPHA
		d.membraneShaderZTestFunction = g_cfg.throughWalls ? RE::D3DCMPFUNC::kAlways : RE::D3DCMPFUNC::kEqual;

		const auto edge = Tint(a_rgb, g_cfg.strength);
		const auto fill = Tint(a_rgb, g_cfg.strength * g_cfg.fillBrightness);
		d.edgeEffectColor = edge;
		d.edgeColor = edge;
		d.fillTextureEffectColorKey1 = fill;
		d.fillTextureEffectColorKey2 = fill;
		d.fillTextureEffectColorKey3 = fill;
		d.edgeEffectFallOff = g_cfg.edgeFalloff;

		// the envelope is as long as a pulse: the engine takes an effect off only once its shader's envelope has run out
		const float full = std::max(0.f, g_cfg.duration - g_cfg.fadeIn - g_cfg.fadeOut);
		d.edgeEffectAlphaFadeInTime = g_cfg.fadeIn;
		d.edgeEffectFullAlphaTime = full;
		d.edgeEffectAlphaFadeOutTime = g_cfg.fadeOut;
		d.edgeEffectAlphaPulseAmplitude = g_cfg.pulseAmplitude;
		d.edgeEffectAlphaPulseFrequency = g_cfg.pulseFrequency;
		d.edgeEffectFullAlphaRatio = 1.f;
		d.edgeEffectPersistentAlphaRatio = 0.f;

		d.fillTextureEffectAlphaFadeInTime = g_cfg.fadeIn;
		d.fillTextureEffectFullAlphaTime = full;
		d.fillTextureEffectAlphaFadeOutTime = g_cfg.fadeOut;
		d.fillTextureEffectAlphaPulseAmplitude = g_cfg.pulseAmplitude;
		d.fillTextureEffectAlphaPulseFrequency = g_cfg.pulseFrequency;
		d.fillTextureEffectFullAlphaRatio = g_cfg.fillAlpha;
		d.fillTextureEffectPersistentAlphaRatio = 0.f;
	}

	void TuneShaders()
	{
		TuneShader(g_shader[kGold], g_cfg.gold);
		TuneShader(g_shader[kRed], g_cfg.red);
		TuneShader(g_shader[kBlue], g_cfg.blue);
	}

	void LoadForms()
	{
		g_shader[kGold] = Look<RE::TESEffectShader>(kShaderGold, kOwnPlugin);
		g_shader[kRed] = Look<RE::TESEffectShader>(kShaderRed, kOwnPlugin);
		g_shader[kBlue] = Look<RE::TESEffectShader>(kShaderBlue, kOwnPlugin);
		g_kwBracer = Look<RE::BGSKeyword>(kBracerKw, kBladePlugin);
		g_kwRecruit = Look<RE::BGSKeyword>(kRecruitKw, kBladePlugin);
		g_facBrother = Look<RE::TESFaction>(kBrotherFaction, kBladePlugin);
		g_facMember = Look<RE::TESFaction>(kMemberFaction, kBladePlugin);
		g_kwContract = Look<RE::BGSKeyword>(kContractKw, kRecruitPlugin);
		g_kwAlly = Look<RE::BGSKeyword>(kAllyKw, kRecruitPlugin);
		g_kwMissive = Look<RE::BGSKeyword>(kMissiveKw, kMissivesPlugin);
		SKSE::log::info("missives contract keyword {}", g_kwMissive ? "found" : "none");
		g_facFollower = Look<RE::TESFaction>(kFollowerFaction, "Skyrim.esm");
		g_kwNpc = Look<RE::BGSKeyword>(kNpcKw, "Skyrim.esm");
		g_unlock = Look<RE::TESGlobal>(kUnlockGlob, kRecruitPlugin);

		g_sensePool.clear();
		std::vector<RE::TESEffectShader*> found;
		for (RE::FormID id = kSenseFirst; id <= kSenseLast; ++id)
			if (auto* s = Look<RE::TESEffectShader>(id, kSensePlugin))
				found.push_back(s);
		if (found.size() > 8)
			found.pop_back();   // its target lock's
		g_sensePool.insert(found.begin(), found.end());
		g_senseDll = ::GetModuleHandleW(L"ScavengerSense.dll") != nullptr;

		g_ready = g_shader[kGold] && g_shader[kRed] && g_shader[kBlue];
		SKSE::log::info("shaders {}, bracer keyword {}, recruit keyword {}, brotherhood factions {}/{}, contract keyword {}, ally keyword {}, "
						"Scavenger Sense shaders {} (its dll {})",
			g_ready ? "found" : "MISSING (HiddenBlade_Eagle.esp not loaded) - off", g_kwBracer ? "found" : "none", g_kwRecruit ? "found" : "none",
			g_facBrother ? "found" : "none", g_facMember ? "found" : "none", g_kwContract ? "found" : "none", g_kwAlly ? "found" : "none",
			g_sensePool.size(), g_senseDll ? "loaded" : "not loaded");
	}

	// ---- who is what -------------------------------------------------------------------------------------------------

	bool WearsBracer(RE::PlayerCharacter* a_pc)
	{
		auto* worn = a_pc->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight);   // slot 59, as HiddenBlade.dll asks
		return worn && g_kwBracer && worn->HasKeyword(g_kwBracer);
	}

	bool Active(RE::PlayerCharacter* a_pc, double a_now)
	{
		if (!g_ready || !g_cfg.enable || !a_pc)
			return false;
		// locked until the twelfth recruit contract is done; a game without that plugin has nothing to wait for
		const bool locked = g_cfg.unlock != 0 && g_unlock && g_unlock->value < 12.5f;
		if (static int said = -1; said != static_cast<int>(locked)) {
			said = static_cast<int>(locked);
			SKSE::log::info("unlock: {}", locked ? "locked until the twelfth recruit contract is done" : "open");
		}
		if (locked)
			return false;
		if (!g_cfg.requireBlade)
			return true;
		if (a_now - g_wornAt > 0.5) {
			g_wornAt = a_now;
			g_worn = WearsBracer(a_pc);
		}
		return g_worn;
	}

	// the actors the tracked quests' shown objectives point at (what the compass marks)
	void ReadQuestTargets(RE::PlayerCharacter* a_pc, double a_now)
	{
		if (a_now - g_questAt < 1.0)
			return;
		g_questAt = a_now;
		g_questActors.clear();
		if (!g_cfg.questTargets)
			return;
		for (auto& o : a_pc->GetPlayerRuntimeData().objectives) {
			auto* obj = o.Objective;
			if (!obj || o.InstanceState != RE::QUEST_OBJECTIVE_STATE::kDisplayed)
				continue;
			auto* quest = obj->ownerQuest;
			if (!quest || !quest->IsActive() || !obj->targets)
				continue;
			for (std::uint32_t i = 0; i < obj->numTargets; ++i) {
				auto* target = obj->targets[i];
				if (!target)
					continue;
				if (const auto ref = quest->GetAliasedRef(target->alias).get(); ref && ref->Is(RE::FormType::ActorCharacter))
					g_questActors.insert(ref->GetFormID());
			}
		}
		if (g_cfg.log)
			SKSE::log::info("quest targets: {} actor(s)", g_questActors.size());
	}

	bool IsFriend(RE::Actor* a, RE::PlayerCharacter* a_pc)
	{
		if (a->IsPlayerTeammate())
			return true;
		if (g_facFollower && a->IsInFaction(g_facFollower))
			return true;
		if (a->IsCommandedActor()) {
			if (const auto c = a->GetCommandingActor(); c && c.get() == a_pc)
				return true;
		}
		if ((g_kwRecruit && a->HasKeyword(g_kwRecruit)) || (g_kwAlly && a->HasKeyword(g_kwAlly)))
			return true;
		if ((g_facBrother && a->IsInFaction(g_facBrother)) || (g_facMember && a->IsInFaction(g_facMember)))
			return true;
		if (g_cfg.relationship) {
			auto* them = a->GetActorBase();
			auto* you = a_pc->GetActorBase();
			if (them && you) {
				if (const auto* bond = RE::BGSRelationship::GetRelationship(them, you); bond) {
					using Level = RE::BGSRelationship::RELATIONSHIP_LEVEL;
					switch (bond->level.get()) {
					case Level::kLover:
					case Level::kAlly:
					case Level::kConfidant:
					case Level::kFriend:
						return true;
					default:
						break;
					}
				}
			}
		}
		return false;
	}

	Kind Classify(RE::Actor* a, RE::PlayerCharacter* a_pc)
	{
		if (!a || a == a_pc || a->IsDead() || a->IsDisabled())
			return kNone;
		if (!g_cfg.creatures && g_kwNpc && !a->HasKeyword(g_kwNpc))
			return kNone;
		if ((g_kwContract && a->HasKeyword(g_kwContract)) || (g_kwMissive && a->HasKeyword(g_kwMissive)) || g_questActors.contains(a->GetFormID()))
			return kGold;
		if (a->IsHostileToActor(a_pc))
			return kRed;
		if (IsFriend(a, a_pc))
			return kBlue;
		return kNone;
	}

	Kind KindOf(const RE::TESEffectShader* a_shader)
	{
		for (int k = kGold; k <= kBlue; ++k)
			if (a_shader == g_shader[k])
				return static_cast<Kind>(k);
		return kNone;
	}

	// ---- lighting ----------------------------------------------------------------------------------------------------

	using Mine = std::unordered_map<RE::FormID, RE::ShaderReferenceEffect*>;

	// our own live effects, by the actor they are on (main thread: nothing frees them under us before we return)
	Mine CollectMine(RE::ProcessLists* a_lists)
	{
		Mine mine;
		a_lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* e) {
			if (e && e->effectData && KindOf(e->effectData) != kNone) {
				if (const auto ref = e->target.get(); ref)
					mine[ref->GetFormID()] = e;
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		return mine;
	}

	// end one now: finished, and every clock past the envelope, so the engine fades it out and takes it off
	void End(RE::ShaderReferenceEffect* e)
	{
		constexpr float kPast = 1.0e6f;
		e->finished = true;
		e->lifetime = 0.f;
		e->age = std::max(e->age, kPast);
		e->effectShaderAge = std::max(e->effectShaderAge, kPast);
		e->alphaTimer = std::max(e->alphaTimer, kPast);
	}

	// the own pulse on one actor. Never a second effect on somebody who still has one of ours: a geometry holds one membrane
	void Light(RE::Actor* a, Kind a_kind, Mine& a_mine)
	{
		if (auto it = a_mine.find(a->GetFormID()); it != a_mine.end()) {
			auto* e = it->second;
			if (KindOf(e->effectData) == a_kind && !e->finished) {   // lit in this colour: its clocks go back to "just lit"
				e->lifetime = g_cfg.duration;
				e->age = e->effectShaderAge = e->alphaTimer = std::min(e->age, g_cfg.fadeIn);
			}
			return;
		}
		if (auto* e = a->ApplyEffectShader(g_shader[a_kind], g_cfg.duration))
			a_mine[a->GetFormID()] = e;
	}

	// every effect of ours ends. a_stale: only those past their time (left by 1.0.1, whose shaders never let go - they are
	// in saves made since)
	int EndOurs(bool a_stale)
	{
		auto* lists = RE::ProcessLists::GetSingleton();
		if (!lists || !g_ready)
			return 0;
		int n = 0;
		lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* e) {
			if (e && e->effectData && KindOf(e->effectData) != kNone && e->age < 1.0e6f) {
				if (!a_stale || e->finished || e->lifetime < 0.f || e->age > e->lifetime) {
					End(e);
					++n;
				}
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		return n;
	}

	// Scavenger Sense's sweep: its own glow on a gold / red / blue actor takes our colour and a solid fill, where it is
	struct Marked
	{
		RE::FormID actor = 0;
		Kind       kind = kNone;
		// what Scavenger Sense had there, to give back if the eagle sense goes off while its glow is still up
		bool      formKept = false, liveKept = false;
		RE::Color edgeEffect, edge, key1, key2, key3;
		float     fullRatio = 0.f, persistentRatio = 0.f;
		float     rim[3] = {}, exponent = 0.f;
		RE::NiAlphaProperty::AlphaFunction destBlend{};
		bool                               greyToAlpha = false;
	};
	std::unordered_map<RE::ShaderReferenceEffect*, Marked> g_marked;
	int                                                    g_sweep[4] = {};

	void Recolour(RE::ShaderReferenceEffect* e, Marked& m)
	{
		const std::uint32_t rgb = m.kind == kGold ? g_cfg.gold : m.kind == kRed ? g_cfg.red : g_cfg.blue;
		const auto          edge = Tint(rgb, g_cfg.strength);
		const auto          fill = Tint(rgb, g_cfg.strength * g_cfg.fillBrightness);

		// read by the engine each frame: the fill's colour and how much of it there is. Scavenger Sense writes all of
		// these again before it uses this shader of its pool for the next thing
		auto& d = e->effectData->data;
		if (!m.formKept) {
			m.formKept = true;
			m.edgeEffect = d.edgeEffectColor;
			m.edge = d.edgeColor;
			m.key1 = d.fillTextureEffectColorKey1;
			m.key2 = d.fillTextureEffectColorKey2;
			m.key3 = d.fillTextureEffectColorKey3;
			m.fullRatio = d.fillTextureEffectFullAlphaRatio;
			m.persistentRatio = d.fillTextureEffectPersistentAlphaRatio;
		}
		d.edgeEffectColor = edge;
		d.edgeColor = edge;
		d.fillTextureEffectColorKey1 = fill;
		d.fillTextureEffectColorKey2 = fill;
		d.fillTextureEffectColorKey3 = fill;
		d.fillTextureEffectFullAlphaRatio = g_cfg.fillAlpha;
		d.fillTextureEffectPersistentAlphaRatio = 0.f;   // it leaves with the rim, inside Scavenger Sense's own fade

		// fixed when the effect was made: only this one effect's copy is changed
		if (auto* live = e->effectShaderData) {
			if (!m.liveKept) {
				m.liveKept = true;
				m.rim[0] = live->rimColor.red;
				m.rim[1] = live->rimColor.green;
				m.rim[2] = live->rimColor.blue;
				m.exponent = live->edgeExponent;
				m.destBlend = live->destBlend;
				m.greyToAlpha = live->grayscaleToAlpha;
			}
			live->rimColor.red = static_cast<float>(edge.red) / 255.f;
			live->rimColor.green = static_cast<float>(edge.green) / 255.f;
			live->rimColor.blue = static_cast<float>(edge.blue) / 255.f;
			live->edgeExponent = g_cfg.edgeFalloff;
			live->destBlend = g_cfg.additive ? RE::NiAlphaProperty::AlphaFunction::kOne : RE::NiAlphaProperty::AlphaFunction::kInvSrcAlpha;
			live->grayscaleToAlpha = g_cfg.fillStyle != 1;
		}
	}

	// the eagle sense went off (bracer off, or locked) while Scavenger Sense's glow is still up: what was recoloured goes
	// back to what Scavenger Sense made it, nothing new is touched, and no colour is kept through its grade any more
	void GiveBack()
	{
		int n = 0;
		if (auto* lists = RE::ProcessLists::GetSingleton()) {
			lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* e) {
				if (!e || !e->effectData || !g_sensePool.contains(e->effectData))
					return RE::BSContainer::ForEachResult::kContinue;
				const auto it = g_marked.find(e);
				if (it == g_marked.end() || it->second.kind == kNone)
					return RE::BSContainer::ForEachResult::kContinue;
				const auto& m = it->second;
				const auto  ref = e->target.get();
				if (!ref || ref->GetFormID() != m.actor)
					return RE::BSContainer::ForEachResult::kContinue;
				if (m.formKept) {
					auto& d = e->effectData->data;
					d.edgeEffectColor = m.edgeEffect;
					d.edgeColor = m.edge;
					d.fillTextureEffectColorKey1 = m.key1;
					d.fillTextureEffectColorKey2 = m.key2;
					d.fillTextureEffectColorKey3 = m.key3;
					d.fillTextureEffectFullAlphaRatio = m.fullRatio;
					d.fillTextureEffectPersistentAlphaRatio = m.persistentRatio;
				}
				if (auto* live = e->effectShaderData; live && m.liveKept) {
					live->rimColor.red = m.rim[0];
					live->rimColor.green = m.rim[1];
					live->rimColor.blue = m.rim[2];
					live->edgeExponent = m.exponent;
					live->destBlend = m.destBlend;
					live->grayscaleToAlpha = m.greyToAlpha;
				}
				++n;
				return RE::BSContainer::ForEachResult::kContinue;
			});
		}
		SKSE::log::info("eagle sense off during a sweep: {} glow(s) given back to Scavenger Sense", n);
		g_marked.clear();
		g_sweep[0] = g_sweep[1] = g_sweep[2] = g_sweep[3] = 0;
		Keep::Clear();
	}

	void TakeOver(RE::PlayerCharacter* a_pc, double a_now)
	{
		auto* lists = RE::ProcessLists::GetSingleton();
		if (!lists)
			return;

		struct Seen
		{
			RE::ShaderReferenceEffect* effect;
			RE::NiPointer<RE::Actor>   actor;
		};
		std::vector<Seen>                                 seen, lit;   // lit: every effect of its pool on an actor, the fading ones too
		std::unordered_map<RE::TESEffectShader*, int>     users;   // live effects on one shader of the pool
		bool                                              any = false;
		lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* e) {
			if (!e || !e->effectData || !g_sensePool.contains(e->effectData))
				return RE::BSContainer::ForEachResult::kContinue;
			++users[e->effectData];
			if (e->lifetime > 0.f) {
				any = true;   // only an effect with an end is a sweep's
				if (const auto ref = e->target.get(); ref)
					if (auto* actor = ref->As<RE::Actor>()) {
						lit.push_back({ e, RE::NiPointer<RE::Actor>(actor) });
						if (!e->finished)
							seen.push_back(lit.back());
					}
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		if (!any) {
			if (!g_marked.empty()) {
				SKSE::log::info("sweep over: {} gold, {} red, {} blue, {} left as they were", g_sweep[kGold], g_sweep[kRed], g_sweep[kBlue], g_sweep[kNone]);
				g_marked.clear();
				g_sweep[0] = g_sweep[1] = g_sweep[2] = g_sweep[3] = 0;
				Keep::Clear();
			}
			return;
		}
		g_fastUntil = a_now + 2.0;   // a sweep is on: look every frame while it lasts

		if (!seen.empty())
			ReadQuestTargets(a_pc, a_now);
		for (auto& s : seen) {
			const auto id = s.actor->GetFormID();
			auto       it = g_marked.find(s.effect);
			if (it == g_marked.end() || it->second.actor != id) {
				const auto kind = Classify(s.actor.get(), a_pc);
				Marked fresh;
				fresh.actor = id;
				fresh.kind = kind;
				it = g_marked.insert_or_assign(s.effect, fresh).first;
				++g_sweep[kind];
			}
			// the same shader on two live effects (the pool went round): its form is not ours to write
			if (it->second.kind != kNone && users[s.effect->effectData] == 1)
				Recolour(s.effect, it->second);
		}

		// where the gold / red / blue ones are on the screen: there, and only there, their colour is kept through
		// Scavenger Sense's grade
		std::vector<Keep::Rect> rects;
		if (g_cfg.keep.enable) {
			if (auto* camera = RE::Main::WorldRootCamera()) {
				const auto& toCam = camera->GetRuntimeData().worldToCam;
				const auto& port = camera->GetRuntimeData2().port;
				for (auto& s : lit) {
					const auto it = g_marked.find(s.effect);
					if (it == g_marked.end() || it->second.kind == kNone || it->second.actor != s.actor->GetFormID() || !s.actor->Is3DLoaded())
						continue;
					const auto  at = s.actor->GetPosition();
					const float tall = std::max(s.actor->GetHeight(), 60.f) + 14.f, wide = 52.f;
					Keep::Rect  r{ 1.f, 1.f, 0.f, 0.f, it->second.kind };
					bool        whole = true;
					for (int c = 0; c < 8; ++c) {
						const RE::NiPoint3 corner{ at.x + ((c & 1) ? wide : -wide), at.y + ((c & 2) ? wide : -wide), at.z + ((c & 4) ? tall : -8.f) };
						float              x = 0.f, y = 0.f, z = 0.f;
						if (!RE::NiCamera::WorldPtToScreenPt3(toCam, port, corner, x, y, z, 1.0e-5f) || z <= 0.f) {
							whole = false;
							break;
						}
						y = 1.f - y;
						r.x0 = std::min(r.x0, x); r.x1 = std::max(r.x1, x);
						r.y0 = std::min(r.y0, y); r.y1 = std::max(r.y1, y);
					}
					if (!whole) {   // partly behind the camera: right on top of us. The whole screen is its rectangle
						r.x0 = r.y0 = 0.f;
						r.x1 = r.y1 = 1.f;
						r.whole = true;   // by depth only: by hue the sky behind would take the colour
					}
					r.ax = at.x;
					r.ay = at.y;
					r.az = at.z;
					r.height = tall - 14.f;
					r.x0 = std::clamp(r.x0, 0.f, 1.f); r.x1 = std::clamp(r.x1, 0.f, 1.f);
					r.y0 = std::clamp(r.y0, 0.f, 1.f); r.y1 = std::clamp(r.y1, 0.f, 1.f);
					if (r.x1 > r.x0 && r.y1 > r.y0 && rects.size() < 48)
						rects.push_back(r);
				}
			}
		}
		Keep::SetTargets(std::move(rects), a_now);
	}

	// the plugin's own pulse
	void Pulse(RE::PlayerCharacter* a_pc, double a_now)
	{
		auto* lists = RE::ProcessLists::GetSingleton();
		if (!lists)
			return;
		const auto                            at = a_pc->GetPosition();
		const float                           r2 = g_cfg.radius * g_cfg.radius;
		std::vector<RE::NiPointer<RE::Actor>> around;
		lists->ForEachHighActor([&](RE::Actor* a) {
			if (a && a != a_pc && a->Is3DLoaded() && a->GetPosition().GetSquaredDistance(at) <= r2)
				around.emplace_back(a);
			return RE::BSContainer::ForEachResult::kContinue;
		});

		g_questAt = -1.0e9;
		ReadQuestTargets(a_pc, a_now);
		auto mine = CollectMine(lists);
		int  n[4] = {};
		for (auto& a : around) {
			const auto kind = Classify(a.get(), a_pc);
			if (kind == kNone)
				continue;
			Light(a.get(), kind, mine);
			++n[kind];
		}
		if (g_cfg.log)
			SKSE::log::info("pulse: {} near, {} gold, {} red, {} blue", around.size(), n[kGold], n[kRed], n[kBlue]);
	}

	// ---- the frame and the key ---------------------------------------------------------------------------------------

	// a gamepad button event's id (the XInput mask, the triggers 9 / 10) as the code SKSE's scripts and other mods' inis use
	int GamepadCode(std::uint32_t a_id)
	{
		switch (a_id) {
		case 0x0001: return 266;   // D-pad up
		case 0x0002: return 267;   // D-pad down
		case 0x0004: return 268;   // D-pad left
		case 0x0008: return 269;   // D-pad right
		case 0x0010: return 270;   // Start
		case 0x0020: return 271;   // Back
		case 0x0040: return 272;   // left stick
		case 0x0080: return 273;   // right stick
		case 0x0100: return 274;   // LB
		case 0x0200: return 275;   // RB
		case 0x1000: return 276;   // A
		case 0x2000: return 277;   // B
		case 0x4000: return 278;   // X
		case 0x8000: return 279;   // Y
		case 0x0009: return 280;   // LT
		case 0x000A: return 281;   // RT
		default:     return -1;
		}
	}

	struct InputSink : RE::BSTEventSink<RE::InputEvent*>
	{
		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			const double now = Now();
			auto*        pc = RE::PlayerCharacter::GetSingleton();
			auto*        ui = RE::UI::GetSingleton();
			if (!g_ready || !g_cfg.enable || !pc || !ui || !pc->Is3DLoaded() || ui->GameIsPaused())
				return RE::BSEventNotifyControl::kContinue;

			// the own pulse. The press is only watched, never taken: the key / button still does what the game has it do.
			// With Scavenger Sense in the load order (iMode 2) there is no own pulse at all - its sweep is what gets recoloured
			const bool own = g_cfg.pulseMode == 1 || (g_cfg.pulseMode == 2 && !SenseThere());
			bool       pressed = false;
			if (own && a_events) {
				for (auto* e = *a_events; e; e = e->next) {
					const auto* b = e->AsButtonEvent();
					if (!b || !b->IsDown())
						continue;
					const bool hit = (b->GetDevice() == RE::INPUT_DEVICE::kKeyboard && g_cfg.key > 0 && static_cast<int>(b->GetIDCode()) == g_cfg.key) ||
									 (b->GetDevice() == RE::INPUT_DEVICE::kGamepad && g_cfg.gamepad > 0 && GamepadCode(b->GetIDCode()) == g_cfg.gamepad);
					if (!hit)
						continue;
					if (!g_cfg.doubleTap)
						pressed = true;
					else if (now - g_lastTap <= g_cfg.tapWindow) {
						pressed = true;
						g_lastTap = -1.0e9;
					} else
						g_lastTap = now;
				}
			}
			if (pressed && now >= g_nextPulse && !ui->IsMenuOpen(RE::Console::MENU_NAME) && Active(pc, now)) {
				g_nextPulse = now + g_cfg.cooldown;
				Pulse(pc, now);
			}

			if (now >= g_nextReap) {   // nothing of ours outlives its time (1.0.1's effects never ended, and are in saves)
				g_nextReap = now + 1.0;
				if (const int n = EndOurs(true); n)
					SKSE::log::info("{} leftover effect(s) of ours ended", n);
			}

			if (g_cfg.takeOver && SenseThere() && now >= g_nextPoll) {
				g_nextPoll = now < g_fastUntil ? now : now + 0.1;
				if (Active(pc, now))
					TakeOver(pc, now);
				else if (!g_marked.empty())
					GiveBack();
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_input;

	// a menu that stops the game, or a conversation: nothing of ours stays lit behind it
	struct MenuSink : RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (a_event && a_event->opening && g_ready) {
				SKSE::GetTaskInterface()->AddTask([] {
					auto* ui = RE::UI::GetSingleton();
					if (ui && (ui->GameIsPaused() || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME)))
						EndOurs(false);
				});
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_menu;

	// 1.0.8: a setting of ours changed in Hidden Blade's menu (sent from the main thread)
	void OnHiddenBlade(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type != 0x48425354 || !g_ready)
			return;
		LoadIni();
		TuneShaders();
		SKSE::log::info("settings read again: key {}, gamepad {}, {}, radius {:.0f}, duration {:.1f}", g_cfg.key, g_cfg.gamepad,
			g_cfg.doubleTap ? "double tap" : "single press", g_cfg.radius, g_cfg.duration);
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			if (!SKSE::GetMessagingInterface()->RegisterListener("HiddenBlade", OnHiddenBlade))
				SKSE::log::warn("HiddenBlade.dll is not there: its menu's changes come with the next load");
			break;
		case SKSE::MessagingInterface::kInputLoaded:
			if (auto* in = RE::BSInputDeviceManager::GetSingleton())
				in->AddEventSink(&g_input);
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			LoadIni();
			LoadForms();
			TuneShaders();
			Keep::Install();
			if (auto* ui = RE::UI::GetSingleton())
				ui->AddEventSink<RE::MenuOpenCloseEvent>(&g_menu);
			SKSE::log::info("own pulse: mode {} ({}), key {}, gamepad {}, {}", g_cfg.pulseMode,
				g_cfg.pulseMode == 1 || (g_cfg.pulseMode == 2 && !SenseThere()) ? "on" : "off", g_cfg.key, g_cfg.gamepad,
				g_cfg.doubleTap ? "double tap" : "single press");
			SKSE::log::info("enable {}, blade needed {}, take over {}, radius {:.0f}, duration {:.1f}, gold {:06X}, red {:06X}, blue {:06X}, "
							"additive {}, fill style {}, fill alpha {:.2f}, fill brightness {:.2f}, unlock {} ({}), keep {} (depth {}, hue +-{:.0f}, saturation >= {:.2f}, debug {})",
				g_cfg.enable, g_cfg.requireBlade, g_cfg.takeOver, g_cfg.radius, g_cfg.duration, g_cfg.gold, g_cfg.red, g_cfg.blue, g_cfg.additive,
				g_cfg.fillStyle, g_cfg.fillAlpha, g_cfg.fillBrightness, g_cfg.unlock,
				!g_unlock ? "no recruit plugin: open" : g_unlock->value >= 12.5f ? "open" : "locked until the twelfth contract", g_cfg.keep.enable,
				g_cfg.keep.depth, g_cfg.keep.hueTolerance, g_cfg.keep.minSaturation, g_cfg.keep.debug);
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			LoadIni();   // the ini is read again with each load: a colour can be tried without leaving the game
			TuneShaders();
			g_questAt = g_wornAt = -1.0e9;
			g_nextPoll = g_fastUntil = g_nextPulse = g_nextReap = 0.0;
			g_marked.clear();
			g_sweep[0] = g_sweep[1] = g_sweep[2] = g_sweep[3] = 0;
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_intfc)
{
	SKSE::Init(a_intfc);
	if (auto* m = SKSE::GetMessagingInterface(); !m || !m->RegisterListener(OnMessage)) {
		SKSE::log::error("no messaging interface");
		return false;
	}
	return true;
}
