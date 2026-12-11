// The engine pairs two actors at most and OAR cannot swap a clip played outside a scene, so a double kill's B gets no clip of ours
// that way. Instead the DLL writes B's bones itself: after the actor's own animation update (VictimUpdateAnimation) every bone of a
// skeleton's world transforms are brought up to date from NPC Root down. One actor at a time. Log lines start with "pose:".

struct PoseTable
{
	int                       frames, bones;
	const char* const*        names;
	const float*              data;   // [frames][bones][7]: translation xyz, Havok quat xyzw
};

struct PosePlay
{
	RE::ActorHandle              who;
	const PoseTable*             table = nullptr;
	double                       start = -1.;
	double                       holdFrom = -1.;   // >= 0: frozen on the frame of that moment
	double                       fadeFrom = -1.;   // >= 0: from then on blended into what the actor's own graph gives its bones ...
	double                       fadeLen = 0.1;    // ... over this long
	std::vector<RE::NiAVObject*> nodes;   // per table bone, null = not in this skeleton
	RE::NiAVObject*              root = nullptr;     // NPC Root [Root]: updated from here down
	RE::NiAVObject*              root3D = nullptr;   // whose bones these are (a new 3D = look them up again)
	int                          found = 0;
} g_pose;   // main thread
std::atomic<RE::Actor*> g_poseActor{ nullptr };   // identity only, for the animation hook

RE::NiMatrix3 PoseMatrix(const float* q)
{
	const float x = q[0], y = q[1], z = q[2], w = q[3];
	RE::NiMatrix3 r;
	r.entry[0][0] = 1 - 2 * (y * y + z * z); r.entry[0][1] = 2 * (x * y - z * w); r.entry[0][2] = 2 * (x * z + y * w);
	r.entry[1][0] = 2 * (x * y + z * w); r.entry[1][1] = 1 - 2 * (x * x + z * z); r.entry[1][2] = 2 * (y * z - x * w);
	r.entry[2][0] = 2 * (x * z - y * w); r.entry[2][1] = 2 * (y * z + x * w); r.entry[2][2] = 1 - 2 * (x * x + y * y);
	return r;
}

void PoseStart(RE::Actor* a, const PoseTable* t)
{
	g_pose = {};
	g_pose.who = a->GetHandle();
	g_pose.table = t;
	g_pose.start = g_now;
	g_poseActor = a;
}

void PoseFade(double a_len)   // from now on into the graph's pose (only the first call counts)
{
	if (g_pose.start >= 0. && g_pose.fadeFrom < 0.) {
		g_pose.fadeFrom = g_now;
		g_pose.fadeLen = std::max(a_len, 0.01);
	}
}

// the rotation part of a node's local as a quat xyzw (the graph's pose, read back for the fade)
void PoseQuat(const RE::NiMatrix3& m, float* q)
{
	const auto& e = m.entry;
	const float tr = e[0][0] + e[1][1] + e[2][2];
	if (tr > 0.f) {
		const float s = std::sqrt(tr + 1.f) * 2.f;
		q[3] = 0.25f * s; q[0] = (e[2][1] - e[1][2]) / s; q[1] = (e[0][2] - e[2][0]) / s; q[2] = (e[1][0] - e[0][1]) / s;
	} else if (e[0][0] > e[1][1] && e[0][0] > e[2][2]) {
		const float s = std::sqrt(1.f + e[0][0] - e[1][1] - e[2][2]) * 2.f;
		q[3] = (e[2][1] - e[1][2]) / s; q[0] = 0.25f * s; q[1] = (e[0][1] + e[1][0]) / s; q[2] = (e[0][2] + e[2][0]) / s;
	} else if (e[1][1] > e[2][2]) {
		const float s = std::sqrt(1.f + e[1][1] - e[0][0] - e[2][2]) * 2.f;
		q[3] = (e[0][2] - e[2][0]) / s; q[0] = (e[0][1] + e[1][0]) / s; q[1] = 0.25f * s; q[2] = (e[1][2] + e[2][1]) / s;
	} else {
		const float s = std::sqrt(1.f + e[2][2] - e[0][0] - e[1][1]) * 2.f;
		q[3] = (e[1][0] - e[0][1]) / s; q[0] = (e[0][2] + e[2][0]) / s; q[1] = (e[1][2] + e[2][1]) / s; q[2] = 0.25f * s;
	}
}

// a toward b by u (the shorter way), normalised, into out
void PoseSlerp(const float* a, const float* b0, float u, float* out)
{
	float b[4] = { b0[0], b0[1], b0[2], b0[3] };
	float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
	if (d < 0.f) {
		for (auto& c : b)
			c = -c;
		d = -d;
	}
	if (d > 0.9995f) {
		for (int c = 0; c < 4; ++c)
			out[c] = a[c] + (b[c] - a[c]) * u;
	} else {
		const float th = std::acos(d), s = std::sin(th);
		const float wa = std::sin((1.f - u) * th) / s, wb = std::sin(u * th) / s;
		for (int c = 0; c < 4; ++c)
			out[c] = a[c] * wa + b[c] * wb;
	}
	const float len = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);
	for (int c = 0; c < 4; ++c)
		out[c] /= len;
}

void PoseHold()   // frozen on where it is now
{
	if (g_pose.start >= 0. && g_pose.holdFrom < 0.)
		g_pose.holdFrom = g_now;
}

void PoseStop(const char* a_why)
{
	if (g_pose.start < 0.)
		return;
	auto ap = g_pose.who.get();
	SKSE::log::info("pose: stopped ({}) on {:08X} at {:.2f} s", a_why, ap ? ap->GetFormID() : 0, g_now - g_pose.start);
	g_poseActor = nullptr;
	g_pose = {};
}

double PoseTime()
{
	return g_pose.start < 0. ? -1. : (g_pose.holdFrom >= 0. ? g_pose.holdFrom : g_now) - g_pose.start;
}

// VictimUpdateAnimation, after the actor's own update: the table's frame of this moment onto its bones
void PoseApply(RE::Actor* a)
{
	const auto* tb = g_pose.table;
	if (g_poseActor.load() != a || g_pose.start < 0. || !tb)
		return;
	auto* r3 = a->Get3D(false);
	if (!r3)
		return;
	if (r3 != g_pose.root3D) {
		g_pose.root3D = r3;
		g_pose.nodes.assign(tb->bones, nullptr);
		g_pose.found = 0;
		for (int b = 0; b < tb->bones; ++b)
			if ((g_pose.nodes[b] = r3->GetObjectByName(tb->names[b])) != nullptr)
				++g_pose.found;
		g_pose.root = r3->GetObjectByName("NPC Root [Root]");
		SKSE::log::info("pose: {:08X} '{}': {} of {} table bones in its skeleton, root {}", a->GetFormID(), a->GetName(), g_pose.found, tb->bones,
			g_pose.root != nullptr);
	}
	if (!g_pose.root)
		return;
	const double f = std::clamp(PoseTime() * 30.0, 0.0, static_cast<double>(tb->frames - 1));
	const int i = static_cast<int>(f);
	const int j = std::min(i + 1, tb->frames - 1);
	const float u = static_cast<float>(f - i);
	// fading out: w of ours, the rest what the graph just wrote (this runs after the graph's write: PoseApplyLate)
	const float w = g_pose.fadeFrom < 0. ? 1.f : std::clamp(1.f - static_cast<float>((g_now - g_pose.fadeFrom) / g_pose.fadeLen), 0.f, 1.f);
	for (int b = 0; b < tb->bones; ++b) {
		auto* n = g_pose.nodes[b];
		if (!n)
			continue;
		const float* p0 = tb->data + (static_cast<std::size_t>(i) * tb->bones + b) * 7;
		const float* p1 = tb->data + (static_cast<std::size_t>(j) * tb->bones + b) * 7;
		float q[4];
		PoseSlerp(p0 + 3, p1 + 3, u, q);
		RE::NiPoint3 t{ p0[0] + (p1[0] - p0[0]) * u, p0[1] + (p1[1] - p0[1]) * u, p0[2] + (p1[2] - p0[2]) * u };
		if (w < 1.f) {
			float g[4], m[4];
			PoseQuat(n->local.rotate, g);
			PoseSlerp(g, q, w, m);
			std::copy(m, m + 4, q);
			t = n->local.translate + (t - n->local.translate) * w;
		}
		n->local.rotate = PoseMatrix(q);
		n->local.translate = t;
	}
	RE::NiUpdateData ud{};
	g_pose.root->Update(ud);
}

void PoseReset()   // a game was loaded (under g_mx: no lock taken here)
{
	g_poseActor = nullptr;
	g_pose = {};
}
