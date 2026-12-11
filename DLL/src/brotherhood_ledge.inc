	// When the victim has a platform above it (navmesh 150-1500 up, out to fLedgeMaxOut away) and the player does not see where the recruit
	// stands (or at least not in the middle of the view), the recruit is put there for real (no shimmer), runs to the edge on its own feet
	// (the engine's KeepOffsetFromActor: navmesh pathing, the run animation) and leaps off it onto the hang point - from there the air kill
	// as before (kFall -> kArm's r.air branch). While it runs it has Invisibility 1 (a plain recruit): the detection maths drops the sight
	// part for it, and no see-through look (that is only the spell effect's own SetRefraction). No ledge: the ground kill (AirPlan asks
	// nothing else any more). The run going wrong: it is put behind the victim unseen and kills from the ground.
	// Its state is kept here by the victim's handle (one recruit per victim: Claimed), so brotherhood.inc only carries the hooks.
	namespace bh
	{
		void Fight(Recruit& r, RE::Actor* a, RE::PlayerCharacter* pc);   // brotherhood.inc
		bool GroundPlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r);
		int  PickKit();
		void Leave(Recruit& r, const char* why);
		RE::NiPoint3 PinSpot(const Recruit& r, const RE::NiPoint3& a_from, float a_heading, double a_t);

		constexpr int kLedgeWalk = 100;   // a Recruit::st of its own (after kLeave: none of the "st <= kArm" tests take it)
		constexpr int kApproach = 101;    // 11-13 the ground kill's run in from a hidden spot
		constexpr int kExit = 102;        // 11-14 after the kill: off to a spot the player cannot see, gone there

		struct LedgeCfg
		{
			bool  on = true;          // bLedge
			float minUp = 150.f;      // fLedgeMinUp: the edge this far over the victim's feet ...
			float maxUp = 1500.f;     // fLedgeMaxUp (11-13: 600 -> 1500, the higher ones too)
			float maxOut = 1000.f;    // fLedgeMaxOut: ... and no further out than this
			float walkTime = 3.0f;    // fLedgeWalkTime: then it leaps from where it is (or the ground kill)
			bool  invis = true;       // bLedgeInvisibility (the ground kill's run in too): Invisibility 1 + MovementNoiseMult 0 on the way
			                          // (11-13: the detection maths (36758 -> 25812) takes the sight part off for Invisibility > 0 and
			                          // multiplies the movement sound by MovementNoiseMult - Muffle's value; 0 = its steps, run and armour unheard)
			bool  wallTop = true;     // bLedgeWallTop: no navmesh ledge - the top of a wall / cliff beside the victim the player is not looking at
			bool  approach = true;    // bHiddenApproach: the ground kill out of a spot the player cannot see, running in
			float apMin = 300.f;      // fApproachMin / fApproachMax: that spot this far from the victim
			float apMax = 1500.f;
			float apTime = 6.f;       // fApproachTime: not there by then - put behind it as before
			bool  exitHide = true;    // bExitOutOfSight: after the kill it runs off and is gone once the player does not see it
			float exitTime = 8.f;     // fExitTime: still in sight by then - the shimmer as before
		} ledgeCfg;

		void LedgeLoadConfig(const char* p)
		{
			auto& c = ledgeCfg;
			c.on = ReadI("Brotherhood", "bLedge", 1, p) != 0;
			c.minUp = std::clamp(ReadF("Brotherhood", "fLedgeMinUp", 150.f, p), 60.f, 2000.f);
			c.maxUp = std::clamp(ReadF("Brotherhood", "fLedgeMaxUp", 1500.f, p), c.minUp + 20.f, 3000.f);
			c.maxOut = std::clamp(ReadF("Brotherhood", "fLedgeMaxOut", 1000.f, p), 150.f, 2000.f);
			c.walkTime = std::clamp(ReadF("Brotherhood", "fLedgeWalkTime", 3.0f, p), 0.5f, 10.f);
			c.invis = ReadI("Brotherhood", "bLedgeInvisibility", 1, p) != 0;
			c.wallTop = ReadI("Brotherhood", "bLedgeWallTop", 1, p) != 0;
			c.approach = ReadI("Brotherhood", "bHiddenApproach", 1, p) != 0;
			c.apMin = std::clamp(ReadF("Brotherhood", "fApproachMin", 300.f, p), 100.f, 3000.f);
			c.apMax = std::clamp(ReadF("Brotherhood", "fApproachMax", 1500.f, p), c.apMin + 100.f, 4000.f);
			c.apTime = std::clamp(ReadF("Brotherhood", "fApproachTime", 6.f, p), 1.f, 30.f);
			c.exitHide = ReadI("Brotherhood", "bExitOutOfSight", 1, p) != 0;
			c.exitTime = std::clamp(ReadF("Brotherhood", "fExitTime", 8.f, p), 1.f, 60.f);
		}

		struct LedgeRun
		{
			RE::NiPoint3 L, E;               // where it stands up there / the edge it leaps from
			bool         hidden = false;     // the player cannot see L at all (else only off the middle of the view)
			bool         walk = true;        // L is not E: it runs first
			bool         keep = false, invis = false;
			bool         reinvis = false;    // 11-21: taken off for a save (LedgeSaveOff), on again next frame
			bool         leapt = false;
			double       born = 0.;              // the recruit's (Recruit::born): an entry of an earlier one on the same victim is not its
			float        arc = 30.f, h0 = 0.f;
			double       issuedAt = -1e9;
			RE::NiPoint3 issuedV;
			float        issuedH = 0.f;
			float        bestD = 1e9f;
			double       gainAt = 0.;
			int          mode = 0;           // 0 a ledge (the air kill), 1 the ground kill's run in (11-13)
			RE::NiPoint3 G;                  // mode 1: the ground spot behind the victim, as planned
			float        apLimit = 0.f;      // 11-19 mode 1 from a quest's spot (a longer run): its own time limit (0 = fApproachTime)
			float        dOff = 0.f;         // mode 1: the kill's heading off the victim's (it follows the victim's turns)
			// 11-14 (the test of 15:02: the engine moved a recruit it could not see 500+ in one frame, 85 short of the spot, and there it stood):
			RE::NiPoint3 lastP;              // where it was last frame (a jump of more than 120 is the engine's, put back)
			bool         hasLast = false;
			int          warps = 0;
			double       slideAt = -1.;      // the last bit slid by us (it stopped short)
			RE::NiPoint3 slideFrom;
			double       slideDur = 0.2;
			double       hiddenSince = -1.;  // mode 2 (the way out): out of the player's sight since
			double       highAt = -1e9;      // 11-14: its AI process looked at last (EnsureHigh)
		};
		std::unordered_map<std::uint32_t, LedgeRun> g_ledge;   // main thread; by the victim's handle

		LedgeRun* LedgeOf(const Recruit& r)
		{
			const auto it = g_ledge.find(r.target.native_handle());
			return it == g_ledge.end() || it->second.born != r.born ? nullptr : &it->second;
		}

		void LedgeReset() { g_ledge.clear(); }

		// the engine's Actor.KeepOffsetFromActor / ClearKeepOffsetFromActor (what the Papyrus natives 53897 / 54121 call: the offset in the
		// target's own frame, x right / y ahead; the angles in radians), called straight - no wait on a busy script VM
		// 11-20 both are known to this build by their 1.5.97 numbers alone (CommonLib has no entry for them; there is no newer exe here
		// to read theirs off) - on a newer game those numbers are other functions. Every run of a recruit goes through them (the ledge
		// and the wall top, the run in behind the victim, the walk off out of sight): on any other game version none of it is planned,
		// and the recruit is put on its spot and goes with the shimmer, as it did before those runs were made
		bool RunKnown()
		{
			static const bool known = REL::Module::IsSE();
			static bool       said = false;
			if (!known && !said) {
				said = true;
				SKSE::log::warn("brotherhood: the recruits' runs (ledge, run in, walk off) need two game functions this build knows for 1.5.97 only - "
								"on this game version they are put on their spots instead");
			}
			return known;
		}
		void KeepOffset(RE::Actor* a, RE::Actor* t, const RE::NiPoint3& a_local, float a_catchUp, float a_follow)
		{
			if (!RunKnown())
				return;
			using func_t = void (*)(RE::Actor*, const RE::ActorHandle&, const RE::NiPoint3&, const RE::NiPoint3&, float, float);
			static REL::Relocation<func_t> func{ REL::ID(36870) };
			const RE::ActorHandle h = t->GetHandle();
			const RE::NiPoint3    ang{ 0.f, 0.f, 0.f };
			func(a, h, a_local, ang, a_catchUp, a_follow);
		}
		void ClearKeepOffset(RE::Actor* a)
		{
			if (!RunKnown())
				return;
			using func_t = void (*)(RE::Actor*);
			static REL::Relocation<func_t> func{ REL::ID(36871) };
			func(a);
		}

		// 11-14 (the test of 15:02: a recruit moved 500+ in one frame, 85 short of its spot): an actor's movement controller follows its path
		// for real (MovementAgentPathFollowerStandard, the run animation) only in the High AI process - in any lower one it gets the virtual
		// path follower, which moves it along the path without it (Actor::InitMovementController 36777: process level 0 -> template 40690,
		// else 40691; Character::MoveToHigh 36613 switches it to the standard one, MoveToMiddleHigh / MiddleLow / Low 36614-36616 back).
		// A recruit just placed may not be High yet: put there with the game's own MoveToHigh (vfunc 0xF1), nothing forced on the controller
		bool EnsureHigh(RE::Actor* a, const char* a_for)
		{
			const auto lv = a->GetProcessLevel();
			if (lv == RE::PROCESS_TYPE::kHigh)
				return true;
			const bool ok = a->MoveToHigh();
			SKSE::log::info("brotherhood: recruit {:08X} in AI process {} (not High: the engine would move it without walking) - MoveToHigh {} ({})", a->GetFormID(),
				static_cast<int>(lv), ok && a->GetProcessLevel() == RE::PROCESS_TYPE::kHigh ? "done" : "did not take", a_for);
			return a->GetProcessLevel() == RE::PROCESS_TYPE::kHigh;
		}
		void KeepHigh(RE::Actor* a, LedgeRun& lr, const char* a_for)
		{
			if (g_now - lr.highAt < 0.5)
				return;
			lr.highAt = g_now;
			EnsureHigh(a, a_for);
		}

		float LeapArc(float len) { return std::clamp(0.15f * len, 30.f, 120.f); }

		// a line with nothing but people on it (DualRay goes on through them)
		bool LedgeClear(RE::PlayerCharacter* pc, const RE::NiPoint3& a, const RE::NiPoint3& b)
		{
			auto        d = b - a;
			const float len = d.Unitize();
			return len <= 1.f || DualRay(pc, a, d, len) < 0.f;
		}

		// the leap's line: up off the edge, over the arc, down onto the hang point (the body's chest along it)
		bool LedgeArcClear(RE::PlayerCharacter* pc, const RE::NiPoint3& E, const RE::NiPoint3& Q, float arc)
		{
			auto e = E, q = Q;
			e.z += 90.f;
			q.z += 60.f;
			auto mid = (e + q) * 0.5f;
			mid.z += arc;
			return LedgeClear(pc, e, mid) && LedgeClear(pc, mid, q);
		}

		// how the player sees a spot where someone stands: 0 not at all (off screen / behind something), 1 at the side of the view, 2 in its middle
		int PlayerSees(RE::PlayerCharacter* pc, const RE::NiPoint3& feet)
		{
			auto* cam = RE::PlayerCamera::GetSingleton();
			auto* root = cam ? cam->cameraRoot.get() : nullptr;
			auto* wc = RE::Main::WorldRootCamera();
			if (!root || !wc)
				return 2;
			const auto eye = root->world.translate;
			const auto fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
			int        best = 0;
			for (const float up : { 20.f, 75.f, 120.f }) {
				auto p = feet;
				p.z += up;
				float x, y, z;
				if (!wc->WorldPtToScreenPt3(p, x, y, z, 1e-5f) || z <= 0.f || x < 0.f || x > 1.f || y < 0.f || y > 1.f)
					continue;
				RE::NiPoint3 hit;
				bool         actor = false;
				if (RayHit(pc, eye, p, hit, &actor) && !actor && hit.GetDistance(p) > 30.f)
					continue;   // a wall / the platform's lip in the way
				auto        to = p - eye;
				const float d = to.Unitize();
				best = std::max(best, d > 1.f && to.Dot(fwd) > std::cos(30.f * 0.0174532925f) ? 2 : 1);
			}
			return best;
		}

		// the navmesh's height at (x, y) near z on that mesh (point in a triangle), or false
		bool NavZ(const RE::BSNavmesh& nm, float x, float y, float z, float a_tol, float& a_out)
		{
			const auto& V = nm.vertices;
			for (const auto& tri : nm.triangles) {
				if (tri.triangleFlags.any(RE::BSNavmeshTriangle::TriangleFlag::kDeleted))
					continue;
				if (tri.vertices[0] >= V.size() || tri.vertices[1] >= V.size() || tri.vertices[2] >= V.size())
					continue;
				const auto& a = V[tri.vertices[0]].location;
				const auto& b = V[tri.vertices[1]].location;
				const auto& c = V[tri.vertices[2]].location;
				if (std::abs(a.z - z) > a_tol + 200.f)
					continue;
				const float d = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
				if (std::abs(d) < 1e-3f)
					continue;
				const float w0 = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / d;
				const float w1 = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / d;
				const float w2 = 1.f - w0 - w1;
				if (w0 < -0.01f || w1 < -0.01f || w2 < -0.01f)
					continue;
				const float h = w0 * a.z + w1 * b.z + w2 * c.z;
				if (std::abs(h - z) <= a_tol) {
					a_out = h;
					return true;
				}
			}
			return false;
		}

		// the loaded cells round a spot (the interior, or the attached exterior grid cells that reach within a_r of it)
		std::vector<RE::TESObjectCELL*> CellsNear(RE::Actor* t, float a_r)
		{
			std::vector<RE::TESObjectCELL*> out;
			auto*                           tes = RE::TES::GetSingleton();
			auto*                           own = t->GetParentCell();
			if (own && own->IsInteriorCell()) {
				out.push_back(own);
				return out;
			}
			const auto V = t->GetPosition();
			if (tes && tes->gridCells && tes->gridCells->length > 0) {
				const auto n = tes->gridCells->length;
				for (std::uint32_t x = 0; x < n; ++x)
					for (std::uint32_t y = 0; y < n; ++y) {
						auto* c = tes->gridCells->GetCell(x, y);
						if (!c || !c->IsAttached())
							continue;
						const auto* xy = c->GetCoordinates();
						if (!xy)
							continue;
						if (xy->worldX < V.x + a_r && xy->worldX + 4096.f > V.x - a_r && xy->worldY < V.y + a_r && xy->worldY + 4096.f > V.y - a_r)
							out.push_back(c);
					}
			}
			if (out.empty() && own)
				out.push_back(own);
			return out;
		}

		// does not look (behind the lip, off the screen; a person in the way is no cover) and leaps off it, as if it came down the hill.
		// The wall: a line out of the victim's chest; its top: the lowest height the same line passes over it, then down onto it 40 in
		bool WallTopPlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r)
		{
			if (!ledgeCfg.wallTop || !RunKnown())
				return false;
			const auto  V = t->GetPosition();
			const float va = t->GetAngleZ();
			const RE::NiPoint3 down{ 0.f, 0.f, -1.f }, upv{ 0.f, 0.f, 1.f };
			struct Pick
			{
				RE::NiPoint3 E, Q;
				int          type = kAir;
				float        heading = 0.f, arc = 30.f, score = 1e30f, d = 0.f;
			} best;
			int walls = 0, tooHigh = 0, noTop = 0, tops = 0, arcBad = 0, seen = 0;
			const float off0 = Rand(0.f, 6.2831853f / 24.f);
			for (int i = 0; i < 24; ++i) {
				const float        ang = off0 + 6.2831853f * static_cast<float>(i) / 24.f;
				const RE::NiPoint3 dir{ std::sin(ang), std::cos(ang), 0.f };
				auto               chest = V;
				chest.z += 100.f;
				const float d = DualRay(pc, chest, dir, ledgeCfg.maxOut);
				if (d < 50.f)
					continue;
				++walls;
				float clear = -1.f;
				for (float hh = ledgeCfg.minUp; hh <= ledgeCfg.maxUp + 80.f; hh += 80.f) {
					auto from = V;
					from.z += hh;
					if (DualRay(pc, from, dir, d + 60.f) < 0.f) {
						clear = hh;
						break;
					}
				}
				if (clear < 0.f) {
					++tooHigh;
					continue;   // higher than fLedgeMaxUp, or it leans out over the victim
				}
				auto above = V + dir * (d + 40.f);
				above.z = V.z + clear + 40.f;
				const float g = DualRay(pc, above, down, 240.f);
				if (g < 0.f) {
					++noTop;
					continue;
				}
				auto H = above;
				H.z -= g;
				const float up = H.z - V.z;
				if (up < ledgeCfg.minUp || up > ledgeCfg.maxUp) {
					++noTop;
					continue;
				}
				// level enough round it to stand on, and room over it
				const RE::NiPoint3 side{ dir.y, -dir.x, 0.f };
				bool flat = true;
				for (const auto& o : { side * 25.f, side * -25.f, dir * 30.f }) {
					auto q = H + o;
					q.z += 60.f;
					const float g2 = DualRay(pc, q, down, 140.f);
					if (g2 < 0.f || std::abs((q.z - g2) - H.z) > 25.f) {
						flat = false;
						break;
					}
				}
				auto head = H;
				head.z += 5.f;
				if (!flat || DualRay(pc, head, upv, 160.f) >= 0.f) {
					++noTop;
					continue;
				}
				++tops;
				// it stands on the lip (or where it found the top, if the lip is not there to stand on)
				auto E = V + dir * (d + 25.f);
				E.z = H.z + 60.f;
				if (const float g3 = DualRay(pc, E, down, 120.f); g3 >= 0.f && std::abs((E.z - g3) - H.z) < 30.f)
					E.z -= g3;
				else
					E = H;
				const bool         behind = std::sin(va) * (E.x - V.x) + std::cos(va) * (E.y - V.y) < 0.f;
				const int          type = behind && g_airBackSpell[kL] ? kAirBack : kAir;
				const float        heading = type == kAirBack ? va : va + 3.14159265f;
				const RE::NiPoint3 hd{ std::sin(heading), std::cos(heading), 0.f };
				auto               Q = V + hd * kAirStartFwd;
				Q.z = V.z + kAirStartUp;
				const float arc = LeapArc((Q - E).Length());
				if (!LedgeClear(pc, chest, Q) || !LedgeArcClear(pc, E, Q, arc)) {
					++arcBad;
					continue;
				}
				if (PlayerSees(pc, E) != 0) {
					++seen;
					continue;   // the player looks at that top: not there
				}
				const float score = std::abs(d - 350.f) + std::abs(up - 400.f) * 0.25f + Rand(0.f, 60.f);
				if (score < best.score)
					best = { E, Q, type, heading, arc, score, d };
			}
			if (best.score >= 1e29f) {
				SKSE::log::info("brotherhood: ledge: no wall top over {:08X} either ({} wall(s) round it: too high {}, no top to stand on {}, tops {}, the leap blocked {}, "
								"in the player's view {}) - a ground kill",
					t->GetFormID(), walls, tooHigh, noTop, tops, arcBad, seen);
				return false;
			}
			std::erase_if(g_ledge, [](const auto& kv) { return g_now - kv.second.born > 600.; });
			LedgeRun lr;
			lr.born = r.born;
			lr.L = lr.E = best.E;
			lr.walk = false;
			lr.hidden = true;
			lr.arc = best.arc;
			r.type = best.type;
			r.heading = best.heading;
			r.Q = best.Q;
			r.S = best.E;
			g_ledge[r.target.native_handle()] = lr;
			SKSE::log::info("brotherhood: wall top over {:08X}: {:.0f} up, the wall {:.0f} out, the player cannot see it - {}", t->GetFormID(), best.E.z - V.z, best.d,
				best.type == kAirBack ? "from behind" : "from the front");
			return true;
		}

		// AirPlan: a ledge over the victim. True: r is set for it (type, heading, Q, S = where it stands up there); false: r untouched,
		// the ground kill
		bool LedgePlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r)
		{
			if (!ledgeCfg.on || !RunKnown())
				return false;
			const auto  V = t->GetPosition();
			const float va = t->GetAngleZ();
			struct Cand
			{
				RE::NiPoint3       M, n;
				const RE::NavMesh* nm;
				float              quick;
			};
			std::vector<Cand> cands;
			int               meshes = 0, edges = 0;
			const float       reach = ledgeCfg.maxOut + 100.f;
			for (auto* cell : CellsNear(t, reach)) {
				auto* arr = cell->GetRuntimeData().navMeshes;
				if (!arr)
					continue;
				for (auto& sp : arr->navMeshes) {
					const RE::NavMesh* nm = sp.get();
					if (!nm)
						continue;
					++meshes;
					const auto& Vs = nm->vertices;
					for (const auto& tri : nm->triangles) {
						if (tri.triangleFlags.any(RE::BSNavmeshTriangle::TriangleFlag::kDeleted))
							continue;
						if (tri.vertices[0] >= Vs.size() || tri.vertices[1] >= Vs.size() || tri.vertices[2] >= Vs.size())
							continue;
						const RE::NiPoint3 P[3] = { Vs[tri.vertices[0]].location, Vs[tri.vertices[1]].location, Vs[tri.vertices[2]].location };
						const float        zMin = std::min({ P[0].z, P[1].z, P[2].z }), zMax = std::max({ P[0].z, P[1].z, P[2].z });
						if (zMax < V.z + ledgeCfg.minUp - 10.f || zMin > V.z + ledgeCfg.maxUp + 10.f)
							continue;
						if (std::hypot(P[0].x - V.x, P[0].y - V.y) > reach + 600.f)
							continue;
						const auto C = (P[0] + P[1] + P[2]) * (1.f / 3.f);
						for (int e = 0; e < 3; ++e) {
							if (tri.triangles[e] != 0xFFFF)
								continue;   // a neighbour on that side
							if (tri.triangleFlags.any(static_cast<RE::BSNavmeshTriangle::TriangleFlag>(1 << e)))
								continue;   // linked on to the next mesh: no border
							const auto& A = P[e];
							const auto& B = P[(e + 1) % 3];
							RE::NiPoint3 n{ B.y - A.y, A.x - B.x, 0.f };
							const float len = std::hypot(B.x - A.x, B.y - A.y);
							if (len < 20.f)
								continue;
							n = n * (1.f / len);
							const auto mid = (A + B) * 0.5f;
							if (n.x * (mid.x - C.x) + n.y * (mid.y - C.y) < 0.f)
								n = n * -1.f;   // out of the triangle
							++edges;
							const int k = std::clamp(static_cast<int>(len / 100.f), 1, 8);
							for (int i = 0; i < k; ++i) {
								const float u = (static_cast<float>(i) + 0.5f) / static_cast<float>(k);
								const auto  M = A + (B - A) * u;
								const float up = M.z - V.z, out = std::hypot(M.x - V.x, M.y - V.y);
								if (up < ledgeCfg.minUp || up > ledgeCfg.maxUp || out < 60.f || out > ledgeCfg.maxOut)
									continue;
								// it leaps toward the victim: an edge facing away from it is no use
								const float toward = (n.x * (V.x - M.x) + n.y * (V.y - M.y)) / std::max(out, 1.f);
								if (toward < 0.2f)
									continue;
								cands.push_back({ M, n, nm, std::abs(out - 400.f) + std::abs(up - 400.f) * 0.25f + (1.f - toward) * 200.f });
							}
						}
					}
				}
			}
			if (cands.empty()) {
				SKSE::log::info("brotherhood: ledge: none over {:08X} ({} navmeshes, {} border edges in range) - a wall top?", t->GetFormID(), meshes, edges);
				return WallTopPlan(pc, t, r);
			}
			std::sort(cands.begin(), cands.end(), [](const Cand& x, const Cand& y) { return x.quick < y.quick; });
			if (cands.size() > 48)
				cands.resize(48);
			struct Pick
			{
				RE::NiPoint3 L, E, Q;
				int          type = kAir, sees = 2;
				float        heading = 0.f, arc = 30.f, score = 1e30f;
				bool         walk = false;
			} best;
			int tried = 0, noDrop = 0, wall = 0, arcBad = 0, seen = 0;
			for (const auto& c : cands) {
				++tried;
				// a real drop past the edge, not a step down to more navmesh or a wall
				auto past = c.M + c.n * 45.f;
				past.z += 30.f;
				if (const float g = DualRay(pc, past, { 0.f, 0.f, -1.f }, 150.f); g >= 0.f) {
					++noDrop;
					continue;
				}
				auto chestM = c.M;
				chestM.z += 60.f;
				if (DualRay(pc, chestM, c.n, 70.f) >= 0.f) {
					++wall;
					continue;
				}
				const auto E = c.M - c.n * 25.f;
				// the kill's type by the side it comes from, as the player's air kill: from behind it falls on its face
				const bool  behind = std::sin(va) * (E.x - V.x) + std::cos(va) * (E.y - V.y) < 0.f;
				const int   type = behind && g_airBackSpell[kL] ? kAirBack : kAir;
				const float heading = type == kAirBack ? va : va + 3.14159265f;
				const RE::NiPoint3 dir{ std::sin(heading), std::cos(heading), 0.f };
				auto Q = V + dir * kAirStartFwd;
				Q.z = V.z + kAirStartUp;
				auto chest = V;
				chest.z += 100.f;
				if (!LedgeClear(pc, chest, Q)) {
					++arcBad;
					continue;
				}
				const float arc = LeapArc((Q - E).Length());
				if (!LedgeArcClear(pc, E, Q, arc)) {
					++arcBad;
					continue;
				}
				// where it stands at first: back from the edge on the same mesh, a clear run to the edge
				// (11-13: further back too, and of them the one the player sees least - off the screen or behind something is as good as hidden)
				RE::NiPoint3 L = E;
				bool         walk = false;
				int          sees = 3;
				for (const float back : { 240.f, 320.f, 160.f, 420.f, 110.f }) {
					auto  p = c.M - c.n * back;
					float z = 0.f;
					if (!NavZ(*c.nm, p.x, p.y, c.M.z, 80.f, z))
						continue;
					p.z = z;
					auto a1 = p, b1 = E;
					a1.z += 60.f;
					b1.z += 60.f;
					if (!LedgeClear(pc, a1, b1))
						continue;
					const int s2 = PlayerSees(pc, p);
					if (s2 < sees) {
						L = p;
						walk = true;
						sees = s2;
					}
					if (sees == 0)
						break;
				}
				if (!walk)
					sees = PlayerSees(pc, L);
				if (sees == 2) {
					++seen;
					continue;   // in the middle of the player's view: no
				}
				const float out = std::hypot(E.x - V.x, E.y - V.y), up = E.z - V.z;
				const float score = c.quick + (sees ? 250.f : 0.f) + (walk ? 0.f : 120.f);
				if (score < best.score)
					best = { L, E, Q, type, sees, heading, arc, score, walk };
				if (sees == 0 && walk && out > 150.f && up > 180.f)
					break;   // good enough
			}
			if (best.score >= 1e29f) {
				SKSE::log::info("brotherhood: ledge: {} spot(s) over {:08X}, none usable (tried {}: no drop {}, a wall {}, the leap blocked {}, in the player's view {}) - a wall top?",
					cands.size(), t->GetFormID(), tried, noDrop, wall, arcBad, seen);
				return WallTopPlan(pc, t, r);
			}
			std::erase_if(g_ledge, [](const auto& kv) { return g_now - kv.second.born > 600.; });
			LedgeRun lr;
			lr.born = r.born;
			lr.L = best.L;
			lr.E = best.E;
			lr.walk = best.walk;
			lr.hidden = best.sees == 0;
			lr.arc = best.arc;
			r.type = best.type;
			r.heading = best.heading;
			r.Q = best.Q;
			r.S = best.L;   // placed and held there (kSpawn) till it is ready
			g_ledge[r.target.native_handle()] = lr;
			SKSE::log::info("brotherhood: ledge over {:08X}: edge {:.0f} up {:.0f} out, {} ({}), the player {} - {}", t->GetFormID(), best.E.z - V.z,
				std::hypot(best.E.x - V.x, best.E.y - V.y), best.walk ? "runs to it" : "starts on it", best.walk ? std::format("{:.0f} back", best.L.GetDistance(best.E)) : "no room behind",
				lr.hidden ? "cannot see it" : "sees it only at the side", best.type == kAirBack ? "from behind" : "from the front");
			return true;
		}

		void LedgeEnd(Recruit& r, RE::Actor* a)
		{
			auto* lr = LedgeOf(r);
			if (!lr)
				return;
			if (a) {
				if (lr->keep)
					ClearKeepOffset(a);
				if (lr->invis)
					if (auto* av = a->AsActorValueOwner())
					{
						av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, -1.f);
						av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, 1.f);
					}
			}
			lr->keep = lr->invis = lr->reinvis = false;
		}

		// 11-21 (Ezio's fourth quest calls a follower, Laura, with keep: a save in her run would keep Invisibility 1 on her in that save for
		// good - a temporary modifier is saved and nothing of ours is there to take it off). Off before the save is written, on next frame
		void LedgeSaveOff(Recruit& r, RE::Actor* a)
		{
			auto* lr = LedgeOf(r);
			if (lr && lr->keep && a) {   // 11-21 b: the run issues it again by itself (lr->keep false)
				ClearKeepOffset(a);
				lr->keep = false;
			}
			auto* av = a ? a->AsActorValueOwner() : nullptr;
			if (!lr || !lr->invis || !av)
				return;
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, -1.f);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, 1.f);
			lr->invis = false;
			lr->reinvis = true;
		}
		void LedgeSaveOn(Recruit& r, RE::Actor* a)
		{
			auto* lr = LedgeOf(r);
			auto* av = a ? a->AsActorValueOwner() : nullptr;
			if (!lr || !lr->reinvis || !av)
				return;
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, 1.f);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -1.f);
			lr->invis = true;
			lr->reinvis = false;
		}

		// the markers (they last 4 s) and the leap: JumpStandingStart off the edge, kFall steers it onto the hang point with the arc
		void LedgeLeap(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t, LedgeRun& lr, const char* why)
		{
			LedgeEnd(r, a);
			lr.leapt = true;
			if (auto* spell = MarkerSpell(r.type, kL, r.kit))
				for (RE::Actor* x : { a, t }) {
					DropMarkers(x);
					if (auto* caster = x->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
						caster->CastSpellImmediate(spell, true, x, 1.f, false, 0.f, x);
				}
			const RE::NiPoint3 dir{ std::sin(r.heading), std::cos(r.heading), 0.f };
			const auto         V = t->GetPosition();
			r.Q = V + dir * kAirStartFwd;
			r.Q.z = V.z + kAirStartUp;
			r.S = a->GetPosition();
			const float len = (r.Q - r.S).Length();
			lr.arc = LeapArc(len);
			lr.h0 = a->GetAngleZ();
			r.dur = std::clamp(static_cast<double>(len) / 800., 0.35, 1.3);   // 11-13: 0.8 at most was for 600; a 1500 drop 1.3 s
			a->NotifyAnimationGraph("JumpStandingStart");
			if (g_cfg.killSting) {
				auto at = r.S;
				Play(g_sndKillAir, nullptr, &at);
			}
			r.st = kFall;
			r.stAt = g_now;
			SKSE::log::info("brotherhood: recruit {:08X} leaps off the ledge ({}): {:.0f} to the hang point over {:.2f} s, {:.0f} down", a->GetFormID(), why, len, r.dur,
				r.S.z - r.Q.z);
		}

		// the ground kill (kArm, as any ground recruit: its kill set picked now). No room behind it either: a plain fight it wins
		void LedgeFallback(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t, LedgeRun& lr, const char* why)
		{
			LedgeEnd(r, a);
			lr.leapt = true;   // no more of the ledge for it (LedgeBegin / LedgeFall)
			lr.arc = 0.f;
			DropMarkers(a);
			DropMarkers(t);
			r.air = false;
			r.kit = PickKit();
			if (!GroundPlan(pc, t, r)) {
				SKSE::log::info("brotherhood: recruit {:08X}: the ledge run failed ({}), no room behind the victim either - a plain fight, it dies in 0.8 s", a->GetFormID(), why);
				Fight(r, a, pc);
				r.sureAt = g_now + 0.8;
				return;
			}
			a->SetAlpha(0.f);
			r.visible = false;
			r.alpha = 0.f;
			r.ownedCharge = false;   // it was out there: no slot back if the victim dies first
			a->SetPosition(r.spot, true);
			a->SetAngle({ 0.f, 0.f, r.heading });
			if (auto* cc = a->GetCharController()) {
				cc->fallStartHeight = r.spot.z;
				cc->fallTime = 0.f;
			}
			if (auto* spell = MarkerSpell(r.type, kL, r.kit))
				for (RE::Actor* x : { a, t })
					if (auto* caster = x->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
						caster->CastSpellImmediate(spell, true, x, 1.f, false, 0.f, x);
			r.st = kArm;
			r.armAt = g_now;
			r.nextTry = g_now + g_cfg.leftDelay;
			SKSE::log::info("brotherhood: recruit {:08X}: the ledge run failed ({}) - moved behind the victim, a ground kill ({})", a->GetFormID(), why,
				r.kit >= 0 ? KitOf(r.kit).name : "the plain stab");
		}

		// kSpawn, ready: on the ledge for real, then off to the edge. False: not a ledge kill (the old air branch goes on)
		bool LedgeBegin(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			auto* lr = LedgeOf(r);
			if (!lr || lr->leapt || lr->mode != 0)
				return false;
			r.visible = true;   // seen from here on (no slot back), but no shimmer where nobody sees it come
			r.alpha = 1.f;
			a->SetAlpha(1.f);
			if (auto* root = a->Get3D(false); root && root->GetAppCulled())
				root->SetAppCulled(false);
			if (!lr->hidden && g_shimmer)
				a->ApplyEffectShader(g_shimmer, 0.6f);
			if (ledgeCfg.invis && !r.member)
				if (auto* av = a->AsActorValueOwner()) {
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, 1.f);
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -1.f);   // 11-13 silent too
					lr->invis = true;
				}
			EnsureHigh(a, "the ledge");
			lr->highAt = g_now;
			if (!lr->walk) {
				// on the edge already: a breath, then off
				const auto dv = r.Q - a->GetPosition();
				a->SetAngle({ 0.f, 0.f, std::atan2(dv.x, dv.y) });
				r.st = kLedgeWalk;
				r.stAt = g_now;
				lr->gainAt = g_now;
				SKSE::log::info("brotherhood: recruit {:08X} on the ledge's edge", a->GetFormID());
				return true;
			}
			const auto dv = lr->E - a->GetPosition();
			a->SetAngle({ 0.f, 0.f, std::atan2(dv.x, dv.y) });
			r.st = kLedgeWalk;
			r.stAt = g_now;
			lr->gainAt = g_now;
			lr->bestD = std::hypot(dv.x, dv.y);
			SKSE::log::info("brotherhood: recruit {:08X} on the ledge, running {:.0f} to its edge{}", a->GetFormID(), lr->bestD, lr->invis ? " (Invisibility 1)" : "");
			return true;
		}

		void LedgeUpdate(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			auto* lr = LedgeOf(r);
			if (!lr) {
				Fight(r, a, pc);
				return;
			}
			if (!t || t->IsDead() || t->IsInKillMove()) {
				LedgeEnd(r, a);
				DropMarkers(a);
				Fight(r, a, pc);
				return;
			}
			if (a->IsInCombat())
				a->StopCombat();   // it is on its way: not off to fight what it sees
			KeepHigh(a, *lr, "the ledge");
			const double tt = g_now - r.stAt;
			const auto   P = a->GetPosition();
			const float  d = std::hypot(lr->E.x - P.x, lr->E.y - P.y);
			if (!lr->walk) {
				if (tt >= 0.25)
					LedgeLeap(pc, r, a, t, *lr, "from where it stood");
				return;
			}
			if (P.z < lr->E.z - 90.f) {
				LedgeFallback(pc, r, a, t, *lr, "it came off the platform");
				return;
			}
			// (re)aimed at the edge: the offset is in the victim's frame, so again when the victim moves or turns
			const auto  V = t->GetPosition();
			const float vh = t->GetAngleZ();
			float       dh = vh - lr->issuedH;
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			if (!lr->keep || (g_now - lr->issuedAt > 0.3 && (V.GetDistance(lr->issuedV) > 40.f || std::abs(dh) > 0.25f))) {
				const auto         rel = lr->E - V;
				const RE::NiPoint3 fwd{ std::sin(vh), std::cos(vh), 0.f }, right{ std::cos(vh), -std::sin(vh), 0.f };
				const RE::NiPoint3 local{ rel.Dot(right), rel.Dot(fwd), rel.z };
				KeepOffset(a, t, local, 20.f, 5.f);
				if (!lr->keep)
					HB_DEBUG("brotherhood: recruit {:08X} KeepOffsetFromActor({:08X}, {:.0f}, {:.0f}, {:.0f})", a->GetFormID(), t->GetFormID(), local.x, local.y, local.z);
				lr->keep = true;
				lr->issuedAt = g_now;
				lr->issuedV = V;
				lr->issuedH = vh;
			}
			if (d < lr->bestD - 15.f) {
				lr->bestD = d;
				lr->gainAt = g_now;
			}
			if (d < 45.f) {
				LedgeLeap(pc, r, a, t, *lr, "at the edge");
				return;
			}
			const bool stuck = g_now - lr->gainAt > 0.8;
			if (stuck || tt > ledgeCfg.walkTime) {
				// from where it is, if that still is up there with a clear leap
				const float up = P.z - V.z;
				auto        Q = r.Q;
				const RE::NiPoint3 dir{ std::sin(r.heading), std::cos(r.heading), 0.f };
				Q = V + dir * kAirStartFwd;
				Q.z = V.z + kAirStartUp;
				if (up > ledgeCfg.minUp - 40.f && std::hypot(Q.x - P.x, Q.y - P.y) < ledgeCfg.maxOut + 100.f && LedgeArcClear(pc, P, Q, LeapArc((Q - P).Length())))
					LedgeLeap(pc, r, a, t, *lr, stuck ? "stuck short of the edge" : "out of time short of the edge");
				else
					LedgeFallback(pc, r, a, t, *lr, stuck ? "stuck" : "out of time");
			}
		}

		// kFall: the arc over the straight drop and the turn onto the kill's heading; returns the heading for this frame
		float LedgeFall(const Recruit& r, RE::NiPoint3& pos, float u, float e)
		{
			const auto* lr = LedgeOf(r);
			if (!lr || !lr->leapt)
				return r.heading;
			pos.z += lr->arc * 4.f * u * (1.f - u);
			float dh = r.heading - lr->h0;
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			return lr->h0 + dh * std::min(1.f, e * 1.6f);
		}
	
		// reference on the victim's feet (kArm, as the player's), but for a frame or two the graph still shows its own pose there before
		// the clip's first frame puts the body back up on the hang point. From the camera update (after the graph's write, before the
		// render) that one break is covered, through NPC Root as the double kill's B is shifted (DualShiftBones).
		// 11-13 (the test of 22:47, 18-20 fps): held "while it would jump 80 in a frame" also caught the clip's own drop (90-120 a frame at
		// that rate) and let go of it in one step - 119, then 75 and 52. Now once a kill: the break at the arrival / the first 0.12 s of the
		// killmove is held (the pelvis kept where it was shown) until the clip is in (bIsSynced, or the pose back within 40, or 0.35 s),
		// then what is left eased off over 0.2 s. Nothing after that is touched - the clip's fast drop is the clip's
		struct HoldMem
		{
			RE::NiAVObject* root = nullptr;
			RE::NiPoint3    written, offLocal;
			RE::NiPoint3    shown;   // the pelvis as rendered last frame
			RE::NiPoint3    H;       // phase 1: where the pelvis is kept
			RE::NiPoint3    O;       // phase 2: the offset eased off
			bool            has = false;
			int             phase = 0;   // 0 watching, 1 held, 2 easing off, 3 done (this kill)
			double          at = 0., seen = 0.;
		};
		std::unordered_map<RE::FormID, HoldMem> g_hold;   // main thread

		void LedgeLateHold()
		{
			if (g_recruits.empty()) {
				if (!g_hold.empty())
					g_hold.clear();
				return;
			}
			constexpr double kEase = 0.2;
			for (auto& r : g_recruits) {
				if (!r.air || !(r.st == kFall || r.st == kArm || r.st == kKill))
					continue;
				auto  ap = r.self.get();
				auto* a = ap.get();
				auto* r3 = a ? a->Get3D(false) : nullptr;
				auto* root = r3 ? r3->GetObjectByName("NPC Root [Root]") : nullptr;
				auto* pel = r3 ? r3->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
				if (!root || !root->parent || !pel)
					continue;
				auto& m = g_hold[a->GetFormID()];
				m.seen = g_now;
				// the graph's own value under what we wrote last frame (an animation update skipped leaves ours in)
				auto       base = root->local.translate;
				const bool ours = m.root == root && (base - m.written).Length() < 1e-4f;
				if (ours)
					base -= m.offLocal;
				root->local.translate = base;
				RE::NiUpdateData ud{};
				root->Update(ud);
				const auto  graphPel = pel->world.translate;
				const char* where = r.st == kArm ? "arm" : r.st == kKill ? "kill" : "fall";
				const double since = g_now - (r.st == kArm ? r.armAt : r.stAt);
				RE::NiPoint3 w{};
				if (m.phase == 0) {
					const bool window = r.st == kArm || (r.st == kKill && since < 0.12);
					if (window && m.has && graphPel.GetDistance(m.shown) > 60.f) {
						m.phase = 1;
						m.at = g_now;
						m.H = m.shown;
						SKSE::log::info("brotherhood: recruit {:08X} air kill: body held ({:.0f}, z {:+.0f}) while the clip comes in ({} at {:.2f} s)", a->GetFormID(),
							(m.H - graphPel).Length(), m.H.z - graphPel.z, where, since);
					}
				}
				if (m.phase == 1) {
					bool synced = false;
					a->GetGraphVariableBool("bIsSynced", synced);
					const float off = graphPel.GetDistance(m.H);
					if ((r.st == kKill && synced) || off < 40.f || g_now - m.at > 0.35) {
						m.phase = 2;
						m.O = m.H - graphPel;
						SKSE::log::info("brotherhood: recruit {:08X} air kill: the clip is in ({} at {:.2f} s, {}, the pose {:.0f} off) - eased off over {:.1f} s",
							a->GetFormID(), where, since, synced ? "synced" : off < 40.f ? "near" : "timed out", off, kEase);
						m.at = g_now;
					} else
						w = m.H - graphPel;
				}
				if (m.phase == 2) {
					const float u = static_cast<float>(std::clamp((g_now - m.at) / kEase, 0., 1.));
					const float k = 1.f - u * u * (3.f - 2.f * u);
					w = m.O * k;
					if (u >= 1.f)
						m.phase = 3;
				}
				const auto&        pw = root->parent->world;
				const float        ps = pw.scale > 1e-4f ? pw.scale : 1.f;
				const RE::NiPoint3 off = (pw.rotate.Transpose() * w) * (1.f / ps);
				root->local.translate = base + off;
				if (w.Length() > 0.f)
					root->Update(ud);
				m.root = root;
				m.written = root->local.translate;
				m.offLocal = off;
				m.shown = graphPel + w;
				m.has = true;
			}
			std::erase_if(g_hold, [](const auto& kv) { return g_now - kv.second.seen > 1.0; });
		}

		// person in the way is no cover), running in behind the victim (Invisibility 1 on the way, KeepOffsetFromActor onto the kill's
		// spot, which turns with the victim), then the kill as any ground recruit's. No such spot, stuck, or too long: put behind it as
		// before (unseen, the shimmer at the kill)
		bool ApproachPlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r)
		{
			if (!ledgeCfg.approach || !RunKnown())
				return false;
			const auto  V = t->GetPosition();
			const float va = t->GetAngleZ();
			const RE::NiPoint3 vf{ std::sin(va), std::cos(va), 0.f };
			const auto  P = pc->GetPosition();
			const auto  G = r.spot;
			float       dOff = r.heading - va;
			while (dOff > 3.14159265f) dOff -= 6.2831853f;
			while (dOff < -3.14159265f) dOff += 6.2831853f;
			struct Cand
			{
				RE::NiPoint3 C;
				float        quick;
				bool         behind;
			};
			std::vector<Cand> cands;
			int               meshes = 0;
			for (auto* cell : CellsNear(t, ledgeCfg.apMax + 100.f)) {
				auto* arr = cell->GetRuntimeData().navMeshes;
				if (!arr)
					continue;
				for (auto& sp : arr->navMeshes) {
					const RE::NavMesh* nm = sp.get();
					if (!nm)
						continue;
					++meshes;
					const auto& Vs = nm->vertices;
					for (const auto& tri : nm->triangles) {
						if (tri.triangleFlags.any(RE::BSNavmeshTriangle::TriangleFlag::kDeleted))
							continue;
						if (tri.vertices[0] >= Vs.size() || tri.vertices[1] >= Vs.size() || tri.vertices[2] >= Vs.size())
							continue;
						const auto C = (Vs[tri.vertices[0]].location + Vs[tri.vertices[1]].location + Vs[tri.vertices[2]].location) * (1.f / 3.f);
						if (std::abs(C.z - V.z) > 200.f)
							continue;   // another floor
						const float dv = std::hypot(C.x - V.x, C.y - V.y);
						if (dv < ledgeCfg.apMin || dv > ledgeCfg.apMax || std::hypot(C.x - P.x, C.y - P.y) < 350.f)
							continue;
						const bool behind = vf.x * (C.x - V.x) + vf.y * (C.y - V.y) < 0.f;
						cands.push_back({ C, std::abs(dv - 700.f) + (behind ? 0.f : 250.f) + Rand(0.f, 80.f), behind });
					}
				}
			}
			std::sort(cands.begin(), cands.end(), [](const Cand& x, const Cand& y) { return x.quick < y.quick; });
			if (cands.size() > 80)
				cands.resize(80);
			RE::NiPoint3 best;
			float        bestScore = 1e30f;
			bool         bestHidV = false, bestStraight = false;
			int          seen = 0;
			auto         eye = V;
			eye.z += 120.f;
			auto g60 = G;
			g60.z += 60.f;
			for (const auto& c : cands) {
				if (PlayerSees(pc, c.C) != 0) {
					++seen;
					continue;
				}
				auto c100 = c.C;
				c100.z += 100.f;
				RE::NiPoint3 hit;
				bool         actor = false;
				const bool   hidV = (RayHit(pc, eye, c100, hit, &actor) && !actor && hit.GetDistance(c100) > 30.f) || c.behind;
				auto         c60 = c.C;
				c60.z += 60.f;
				const bool  straight = LedgeClear(pc, c60, g60);
				const float score = c.quick + (hidV ? 0.f : 150.f) + (straight ? 0.f : 200.f);
				if (score < bestScore) {
					bestScore = score;
					best = c.C;
					bestHidV = hidV;
					bestStraight = straight;
				}
				if (hidV && straight && c.quick < 300.f)
					break;   // good enough
			}
			if (bestScore >= 1e29f) {
				SKSE::log::info("brotherhood: approach: no spot hidden from the player round {:08X} ({} navmeshes, {} spot(s) in range, {} in the player's view) - put behind it",
					t->GetFormID(), meshes, cands.size(), seen);
				return false;
			}
			std::erase_if(g_ledge, [](const auto& kv) { return g_now - kv.second.born > 600.; });
			LedgeRun lr;
			lr.born = r.born;
			lr.mode = 1;
			lr.L = best;
			lr.G = G;
			lr.dOff = dOff;
			lr.hidden = true;
			g_ledge[r.target.native_handle()] = lr;
			r.spot = best;   // placed and held there (kSpawn) till it is ready
			SKSE::log::info("brotherhood: approach on {:08X} from {:.0f} away ({} the victim, {}), the player cannot see it", t->GetFormID(),
				std::hypot(best.x - V.x, best.y - V.y), bestHidV ? "out of sight of" : "in view of", bestStraight ? "a straight run" : "round something");
			return true;
		}

		// 11-19 (Ezio quest three): the run in from where the quest put the recruit (QuestSummonEx akFrom) - it stands there already
		void ApproachFrom(RE::Actor* t, Recruit& r, const RE::NiPoint3& a_from)
		{
			if (!RunKnown())
				return;   // 11-20 no run on this game version: on its spot, as any ground recruit
			const float va = t->GetAngleZ();
			float       dOff = r.heading - va;
			while (dOff > 3.14159265f) dOff -= 6.2831853f;
			while (dOff < -3.14159265f) dOff += 6.2831853f;
			std::erase_if(g_ledge, [](const auto& kv) { return g_now - kv.second.born > 600.; });
			LedgeRun lr;
			lr.born = r.born;
			lr.mode = 1;
			lr.L = a_from;
			lr.G = r.spot;
			lr.dOff = dOff;
			lr.hidden = true;
			const float dist = std::hypot(a_from.x - r.spot.x, a_from.y - r.spot.y);
			lr.apLimit = std::clamp(dist / 300.f + 2.f, ledgeCfg.apTime, 20.f);   // a run's pace, with room
			g_ledge[r.target.native_handle()] = lr;
			r.spot = a_from;
			SKSE::log::info("brotherhood: approach on {:08X} from the quest's spot {:.0f} away (limit {:.1f} s)", t->GetFormID(), dist, lr.apLimit);
		}

		// kSpawn, ready: shown where nobody sees it come (no shimmer), off toward the victim
		bool ApproachBegin(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			auto* lr = LedgeOf(r);
			if (!lr || lr->mode != 1 || lr->leapt)
				return false;
			r.visible = true;
			r.alpha = 1.f;
			a->SetAlpha(1.f);
			if (auto* root = a->Get3D(false); root && root->GetAppCulled())
				root->SetAppCulled(false);
			if (ledgeCfg.invis && !r.member)
				if (auto* av = a->AsActorValueOwner()) {
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, 1.f);
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -1.f);   // 11-13 silent too
					lr->invis = true;
				}
			EnsureHigh(a, "the run in");
			lr->highAt = g_now;
			const auto dv = lr->G - a->GetPosition();
			a->SetAngle({ 0.f, 0.f, std::atan2(dv.x, dv.y) });
			r.st = kApproach;
			r.stAt = g_now;
			lr->gainAt = g_now;
			lr->bestD = std::hypot(dv.x, dv.y);
			SKSE::log::info("brotherhood: recruit {:08X} out of its hidden spot, {:.0f} to run{}", a->GetFormID(), lr->bestD, lr->invis ? " (Invisibility 1)" : "");
			return true;
		}

		void ApproachArmed(Recruit& r, RE::Actor* a, RE::Actor* t, float h, const RE::NiPoint3& G)
		{
			r.heading = h;
			r.spot = G;
			if (auto* spell = MarkerSpell(r.type, kL, r.kit))   // they last 4 s: on again for the kill
				for (RE::Actor* x : { a, t }) {
					DropMarkers(x);
					if (auto* caster = x->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
						caster->CastSpellImmediate(spell, true, x, 1.f, false, 0.f, x);
				}
			r.st = kArm;
			r.armAt = g_now;
			r.nextTry = g_now + g_cfg.leftDelay;
		}

		// the run in gone wrong: as before - gone from sight, put on the spot, seen (the shimmer) when the kill starts
		void ApproachFallback(Recruit& r, RE::Actor* a, RE::Actor* t, LedgeRun& lr, float h, const RE::NiPoint3& G, const char* why, double tt, float d)
		{
			LedgeEnd(r, a);
			lr.leapt = true;
			a->SetAlpha(0.f);
			r.visible = false;
			r.alpha = 0.f;
			r.ownedCharge = false;
			a->SetPosition(G, true);
			a->SetAngle({ 0.f, 0.f, h });
			if (auto* cc = a->GetCharController()) {
				cc->fallStartHeight = G.z;
				cc->fallTime = 0.f;
			}
			ApproachArmed(r, a, t, h, G);
			SKSE::log::info("brotherhood: recruit {:08X}: the run in {} ({:.1f} s, {:.0f} short) - put behind its victim", a->GetFormID(), why, tt, d);
		}

		void ApproachUpdate(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			auto* lr = LedgeOf(r);
			if (!lr) {
				Fight(r, a, pc);
				return;
			}
			if (!t || t->IsDead() || t->IsInKillMove()) {
				LedgeEnd(r, a);
				lr->leapt = true;
				DropMarkers(a);
				Fight(r, a, pc);
				return;
			}
			if (a->IsInCombat())
				a->StopCombat();   // on its way: not off to fight what it sees
			KeepHigh(a, *lr, "the run in");
			const auto   V = t->GetPosition();
			const float  vh = t->GetAngleZ();
			const float  h = vh + lr->dOff;
			auto         G = V - (PinSpot(r, V, h, 0.) - V);   // the kill's spot behind it now (it turns with the victim)
			G.z = V.z;
			auto         P = a->GetPosition();
			const double tt = g_now - r.stAt;
			// the last bit: slid by us
			if (lr->slideAt >= 0.) {
				const float u = static_cast<float>(std::clamp((g_now - lr->slideAt) / lr->slideDur, 0., 1.));
				const float e = u * u * (3.f - 2.f * u);
				auto        at = lr->slideFrom + (G - lr->slideFrom) * e;
				at.z = lr->slideFrom.z + (G.z - lr->slideFrom.z) * e;
				a->SetPosition(at, true);
				a->SetAngle({ 0.f, 0.f, h });
				if (u >= 1.f) {
					lr->leapt = true;
					ApproachArmed(r, a, t, h, G);
					SKSE::log::info("brotherhood: recruit {:08X} slid the last {:.0f} onto its spot after {:.2f} s - the kill", a->GetFormID(),
						lr->slideFrom.GetDistance(G), tt);
				}
				return;
			}
			if (lr->hasLast && P.GetDistance(lr->lastP) > 120.f) {
				++lr->warps;
				SKSE::log::info("brotherhood: recruit {:08X} moved {:.0f} in one frame by the engine at {:.2f} s ({} so far, the player {})", a->GetFormID(),
					P.GetDistance(lr->lastP), tt, lr->warps, PlayerSees(pc, P) == 0 ? "cannot see where it is now" : "can see where it is now");
			}
			lr->lastP = P;
			lr->hasLast = true;
			const float d = std::hypot(G.x - P.x, G.y - P.y);
			if (d < 60.f) {
				LedgeEnd(r, a);
				lr->leapt = true;
				a->SetAngle({ 0.f, 0.f, h });
				ApproachArmed(r, a, t, h, G);
				SKSE::log::info("brotherhood: recruit {:08X} behind its victim after {:.2f} s ({:.0f} off the spot) - the kill", a->GetFormID(), tt, d);
				return;
			}
			float dh = vh - lr->issuedH;
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			if (!lr->keep || (g_now - lr->issuedAt > 0.3 && (V.GetDistance(lr->issuedV) > 40.f || std::abs(dh) > 0.25f))) {
				const auto         rel = G - V;
				const RE::NiPoint3 fwd{ std::sin(vh), std::cos(vh), 0.f }, right{ std::cos(vh), -std::sin(vh), 0.f };
				KeepOffset(a, t, { rel.Dot(right), rel.Dot(fwd), 0.f }, 20.f, 5.f);
				lr->keep = true;
				lr->issuedAt = g_now;
				lr->issuedV = V;
				lr->issuedH = vh;
			}
			if (d < lr->bestD - 15.f) {
				lr->bestD = d;
				lr->gainAt = g_now;
			}
			// stopped short (the path ends off the spot, the victim's body in the way): the rest slid by us, at a run's pace
			if (d < 160.f && g_now - lr->gainAt > 0.4) {
				LedgeEnd(r, a);
				lr->slideAt = g_now;
				lr->slideFrom = P;
				lr->slideDur = std::clamp(static_cast<double>(d) / 450., 0.1, 0.35);
				return;
			}
			const bool stuck = g_now - lr->gainAt > 1.5;
			if (stuck || tt > (lr->apLimit > 0.f ? lr->apLimit : ledgeCfg.apTime))
				ApproachFallback(r, a, t, *lr, h, G, stuck ? "got stuck" : "took too long", tt, d);
		}

		// player cannot see (a person in the way is no cover) and is gone the moment the player has not seen it for 0.3 s - no shimmer.
		// Still in sight after fExitTime: the shimmer as before
		bool ExitBegin(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			if (!ledgeCfg.exitHide || r.keep || !RunKnown())   // 11-17 a quest's own NPC stays
				return false;
			const auto P = a->GetPosition();
			const auto pp = pc->GetPosition();
			struct Cand
			{
				RE::NiPoint3 C;
				float        quick;
			};
			std::vector<Cand> cands;
			for (auto* cell : CellsNear(a, 1600.f)) {
				auto* arr = cell->GetRuntimeData().navMeshes;
				if (!arr)
					continue;
				for (auto& sp : arr->navMeshes) {
					const RE::NavMesh* nm = sp.get();
					if (!nm)
						continue;
					const auto& Vs = nm->vertices;
					for (const auto& tri : nm->triangles) {
						if (tri.triangleFlags.any(RE::BSNavmeshTriangle::TriangleFlag::kDeleted))
							continue;
						if (tri.vertices[0] >= Vs.size() || tri.vertices[1] >= Vs.size() || tri.vertices[2] >= Vs.size())
							continue;
						const auto C = (Vs[tri.vertices[0]].location + Vs[tri.vertices[1]].location + Vs[tri.vertices[2]].location) * (1.f / 3.f);
						if (std::abs(C.z - P.z) > 200.f)
							continue;
						const float d = std::hypot(C.x - P.x, C.y - P.y), dp = std::hypot(C.x - pp.x, C.y - pp.y);
						if (d < 250.f || d > 1500.f || dp < 500.f)
							continue;
						cands.push_back({ C, std::abs(d - 500.f) - 0.3f * dp + Rand(0.f, 80.f) });   // near it, away from the player
					}
				}
			}
			std::sort(cands.begin(), cands.end(), [](const Cand& x, const Cand& y) { return x.quick < y.quick; });
			if (cands.size() > 80)
				cands.resize(80);
			auto p60 = P;
			p60.z += 60.f;
			RE::NiPoint3 best;
			float        bestScore = 1e30f;
			int          seen = 0;
			for (const auto& c : cands) {
				if (PlayerSees(pc, c.C) != 0) {
					++seen;
					continue;
				}
				auto c60 = c.C;
				c60.z += 60.f;
				const float score = c.quick + (LedgeClear(pc, p60, c60) ? 0.f : 250.f);
				if (score < bestScore) {
					bestScore = score;
					best = c.C;
				}
			}
			if (bestScore >= 1e29f) {
				SKSE::log::info("brotherhood: recruit {:08X}: no spot out of the player's sight to go to ({} spot(s), {} in sight) - the shimmer", a->GetFormID(), cands.size(), seen);
				return false;
			}
			std::erase_if(g_ledge, [](const auto& kv) { return g_now - kv.second.born > 600.; });
			LedgeRun lr;
			lr.born = r.born;
			lr.mode = 2;
			lr.leapt = true;   // nothing of the ledge / the run in for it any more
			lr.L = best;
			lr.gainAt = g_now;
			lr.bestD = std::hypot(best.x - P.x, best.y - P.y);
			g_ledge[r.target.native_handle()] = lr;
			auto* L = &g_ledge[r.target.native_handle()];
			if (ledgeCfg.invis && !r.member)
				if (auto* av = a->AsActorValueOwner()) {
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kInvisibility, 1.f);
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMovementNoiseMult, -1.f);
					L->invis = true;
				}
			a->StopCombat();
			EnsureHigh(a, "the way out");
			L->highAt = g_now;
			r.st = kExit;
			r.stAt = g_now;
			SKSE::log::info("brotherhood: recruit {:08X}: its kill done, no enemy near it - off to a spot out of the player's sight {:.0f} away", a->GetFormID(), L->bestD);
			return true;
		}

		void ExitUpdate(RE::PlayerCharacter* pc, Recruit& r, RE::Actor* a)
		{
			auto* lr = LedgeOf(r);
			if (!lr || lr->mode != 2) {
				Leave(r, "its kill done, no enemy near it");
				return;
			}
			if (a->IsInCombat())
				a->StopCombat();
			KeepHigh(a, *lr, "the way out");
			const auto   P = a->GetPosition();
			const double tt = g_now - r.stAt;
			// gone the moment the player has not seen it for 0.3 s: no shimmer
			if (PlayerSees(pc, P) == 0) {
				if (lr->hiddenSince < 0.)
					lr->hiddenSince = g_now;
				if (g_now - lr->hiddenSince >= 0.3) {
					r.visible = false;   // no shimmer as it goes
					a->SetAlpha(0.f);
					Leave(r, "out of the player's sight");
					return;
				}
			} else
				lr->hiddenSince = -1.;
			// on toward the spot (the offset in the player's frame, asked again as the player moves / turns)
			const auto  pp = pc->GetPosition();
			const float ph = pc->GetAngleZ();
			float       dh = ph - lr->issuedH;
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			if (!lr->keep || (g_now - lr->issuedAt > 0.3 && (pp.GetDistance(lr->issuedV) > 40.f || std::abs(dh) > 0.25f))) {
				const auto         rel = lr->L - pp;
				const RE::NiPoint3 fwd{ std::sin(ph), std::cos(ph), 0.f }, right{ std::cos(ph), -std::sin(ph), 0.f };
				KeepOffset(a, pc, { rel.Dot(right), rel.Dot(fwd), 0.f }, 20.f, 5.f);
				lr->keep = true;
				lr->issuedAt = g_now;
				lr->issuedV = pp;
				lr->issuedH = ph;
			}
			const float d = std::hypot(lr->L.x - P.x, lr->L.y - P.y);
			if (d < lr->bestD - 15.f) {
				lr->bestD = d;
				lr->gainAt = g_now;
			}
			if (tt > ledgeCfg.exitTime || (g_now - lr->gainAt > 2.0 && d > 80.f))
				Leave(r, tt > ledgeCfg.exitTime ? "still in sight after fExitTime" : "stuck on its way out of sight");
		}
	}
