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

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include "Keep.h"

#include <Windows.h>
#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>

namespace Keep
{
	namespace
	{
		// ---- SKSE Menu Framework, looked up at run time (no link to it) ------------------------------------------------
		using RenderFunction = void(__stdcall*)();
		using RegisterHudElementFn = void* (*)(RenderFunction);
		using DrawCallback = void(__cdecl*)(const void* a_list, const void* a_cmd);
		using GetDrawListFn = void* (*)();
		using AddCallbackFn = void (*)(void* a_list, DrawCallback a_callback, void* a_data);

		GetDrawListFn g_foreground = nullptr;
		AddCallbackFn g_addCallback = nullptr;
		bool          g_installed = false;

		// ---- what the main thread hands over ---------------------------------------------------------------------------
		std::mutex        g_lock;
		std::vector<Rect> g_rects;
		double            g_rectsAt = -1.0e9;
		Config            g_cfg;

		double Now() { return static_cast<double>(::GetTickCount64()) / 1000.0; }

		// ---- Scavenger Sense's grade parameters, read only -------------------------------------------------------------
		// The 64 bytes its pass keeps of what it last sent to its pixel shader:
		//   saturation, brightness, contrast, strength | tint r g b, tint amount |
		//   vignette inner, outer, strength, uv scale x | wash r g b, uv scale y
		struct Grade
		{
			float sat, bri, con, strength;
			float tint[3], tintAmount;
			float vigInner, vigOuter, vigStrength, uvX;
			float wash[3], uvY;
		};
		static_assert(sizeof(Grade) == 64);

		std::atomic<const Grade*> g_grade{ nullptr };
		double                    g_nextScan = 0.0;
		bool                      g_saidNoGrade = false;

		bool LooksLikeGrade(const Grade& g)
		{
			const auto in = [](float v, float lo, float hi) { return v >= lo && v <= hi; };   // false for NaN
			if (g.vigOuter != 1.05f || (g.vigInner != 0.45f && g.vigInner != 0.30f))
				return false;
			if (!in(g.sat, 0.f, 2.f) || !in(g.bri, 0.01f, 4.f) || !in(g.con, 0.01f, 4.f) || !in(g.strength, 0.f, 1.f))
				return false;
			if (!in(g.tintAmount, 0.f, 1.f) || !in(g.vigStrength, 0.f, 1.f) || !in(g.uvX, 0.01f, 1.0001f) || !in(g.uvY, 0.01f, 1.0001f))
				return false;
			for (int i = 0; i < 3; ++i)
				if (!in(g.tint[i], 0.f, 1.f) || !in(g.wash[i], 0.f, 1.f))
					return false;
			return true;
		}

		// its module's writable sections, for the one place that looks like the block above
		void FindGrade()
		{
			const auto* base = reinterpret_cast<const std::uint8_t*>(::GetModuleHandleW(L"ScavengerSense.dll"));
			if (!base)
				return;
			const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
			const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
			const auto* sec = IMAGE_FIRST_SECTION(nt);
			const Grade* found = nullptr;
			int          hits = 0;
			for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
				if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE))
					continue;
				const auto* p = base + sec->VirtualAddress;
				const auto  size = static_cast<std::size_t>(sec->Misc.VirtualSize);
				MEMORY_BASIC_INFORMATION mbi{};
				for (std::size_t off = 0; off + sizeof(Grade) <= size;) {
					if (!::VirtualQuery(p + off, &mbi, sizeof(mbi)))
						break;
					const auto regionEnd = static_cast<std::size_t>((static_cast<const std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize) - p);
					const auto end = (std::min)(regionEnd, size);
					if (end <= off)
						break;
					if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
						for (std::size_t o = off; o + sizeof(Grade) <= end; o += 4) {
							Grade g;
							std::memcpy(&g, p + o, sizeof(g));
							if (LooksLikeGrade(g)) {
								found = reinterpret_cast<const Grade*>(p + o);
								++hits;
							}
						}
					}
					off = (end + 3) & ~std::size_t{ 3 };
				}
			}
			if (hits == 1) {
				g_grade.store(found);
				SKSE::log::info("keep: Scavenger Sense's grade parameters found (saturation {:.2f}, brightness {:.2f}, contrast {:.2f})", found->sat,
					found->bri, found->con);
			} else if (!g_saidNoGrade) {
				g_saidNoGrade = true;
				SKSE::log::info("keep: Scavenger Sense's grade parameters not found yet ({} candidate(s)) - colours are not kept until they are", hits);
			}
		}

		// ---- the pass --------------------------------------------------------------------------------------------------
		const char* kShader = R"(
cbuffer C : register(b0)
{
    float4 Rect;    // x0 y0 x1 y1, 0..1
    float4 Inv0;    // rows of the inverse of the grade's matrix
    float4 Inv1;
    float4 Inv2;
    float4 Offset;  // xyz the grade's constant term, w vignette strength
    float4 Wash;    // rgb, w vignette inner
    float4 Key;     // hue (degrees), tolerance, least saturation, least brightness
    float4 Misc;    // vignette outer, debug, gamut slack, unused
    float4 Size;    // target width, height
    float4 Paint;   // rgb the eagle colour (its brightest channel 1), w brightness gain
};
Texture2D Frame : register(t0);

float4 VSMain(uint id : SV_VertexID) : SV_Position
{
    float2 c = float2(id & 1, id >> 1);
    float2 uv = lerp(Rect.xy, Rect.zw, c);
    return float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
}

float4 PSMain(float4 pos : SV_Position) : SV_Target
{
    float3 seen = Frame.Load(int3(pos.xy, 0)).rgb;
    float2 uv = pos.xy / Size.xy;

    // the vignette went on last: off first
    float2 offset = uv - 0.5;
    float  radius = length(offset * float2(1.0, 0.82)) * 1.4142;
    float  amount = saturate((radius - Wash.w) / max(Misc.x - Wash.w, 0.0001));
    float  m = amount * amount * Offset.w;
    float3 graded = (seen - Wash.rgb * m) / max(1.0 - m, 0.001);

    // the grade, backwards
    float3 d = graded - Offset.xyz;
    float3 was = float3(dot(Inv0.xyz, d), dot(Inv1.xyz, d), dot(Inv2.xyz, d));

    // something drawn after the grade (a name tag) works back to a colour that cannot be
    float slack = Misc.z;
    if (any(was < -slack) || any(was > 1.0 + slack))
        discard;
    was = saturate(was);

    float mx = max(was.r, max(was.g, was.b));
    float mn = min(was.r, min(was.g, was.b));
    float span = mx - mn;
    if (mx < Key.w || span < Key.z * mx || span < 0.0001)
        discard;

    float hue;
    if (mx == was.r)      hue = (was.g - was.b) / span;
    else if (mx == was.g) hue = (was.b - was.r) / span + 2.0;
    else                  hue = (was.r - was.g) / span + 4.0;
    hue *= 60.0;
    float away = abs(fmod(hue - Key.x + 540.0, 360.0) - 180.0);
    if (away > Key.y)
        discard;

    // painted with the eagle colour itself, as bright as the pixel: whatever else greyed it is not worked back
    float3 result = Misc.y > 0.5 ? float3(1.0, 0.0, 1.0) : Paint.rgb * saturate(mx * Paint.w);
    result = lerp(result, Wash.rgb, m);
    return float4(result, 1.0);
}
)";

		struct Constants
		{
			float rect[4];
			float inv0[4], inv1[4], inv2[4];
			float offset[4];
			float wash[4];
			float key[4];
			float misc[4];
			float size[4];
			float paint[4];
		};
		static_assert(sizeof(Constants) % 16 == 0);

		ID3D11VertexShader*      g_vs = nullptr;
		ID3D11PixelShader*       g_ps = nullptr;
		ID3D11Buffer*            g_cb = nullptr;
		ID3D11BlendState*        g_blend = nullptr;
		ID3D11DepthStencilState* g_depth = nullptr;
		ID3D11RasterizerState*   g_raster = nullptr;
		ID3D11Texture2D*         g_copy = nullptr;
		ID3D11ShaderResourceView* g_srv = nullptr;
		UINT                     g_copyW = 0, g_copyH = 0;
		DXGI_FORMAT              g_copyFormat = DXGI_FORMAT_UNKNOWN;
		bool                     g_failed = false;   // something that cannot come right: off for the session
		bool                     g_saidRan = false, g_saidSkip = false;

		void Fail(const std::string& a_why)
		{
			if (!g_failed)
				SKSE::log::error("keep: off for this session - {}", a_why);
			g_failed = true;
		}

		template <class T>
		void Release(T*& a_ptr)
		{
			if (a_ptr) {
				a_ptr->Release();
				a_ptr = nullptr;
			}
		}

		bool Prepare(ID3D11Device* a_device)
		{
			if (g_vs && g_ps && g_cb && g_blend && g_depth && g_raster)
				return true;

			using CompileFn = HRESULT(WINAPI*)(LPCVOID, SIZE_T, LPCSTR, const void*, void*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
			HMODULE lib = ::LoadLibraryW(L"d3dcompiler_47.dll");
			auto*   compile = lib ? reinterpret_cast<CompileFn>(::GetProcAddress(lib, "D3DCompile")) : nullptr;
			if (!compile) {
				Fail("d3dcompiler_47.dll is not available");
				return false;
			}
			const auto build = [&](const char* a_entry, const char* a_target) -> ID3DBlob* {
				ID3DBlob* out = nullptr;
				ID3DBlob* errors = nullptr;
				const auto hr = compile(kShader, std::strlen(kShader), "HiddenBladeEagle", nullptr, nullptr, a_entry, a_target, 0, 0, &out, &errors);
				if (FAILED(hr) || !out) {
					Fail(std::string(a_entry) + " did not compile: " + (errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no detail"));
					Release(out);
				}
				Release(errors);
				return out;
			};
			ID3DBlob* vs = build("VSMain", "vs_5_0");
			ID3DBlob* ps = vs ? build("PSMain", "ps_5_0") : nullptr;
			bool      ok = vs && ps;
			if (ok) {
				ok = SUCCEEDED(a_device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_vs)) &&
					 SUCCEEDED(a_device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_ps));
			}
			Release(vs);
			Release(ps);

			if (ok) {
				D3D11_BUFFER_DESC cb{};
				cb.ByteWidth = sizeof(Constants);
				cb.Usage = D3D11_USAGE_DYNAMIC;
				cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
				cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
				ok = SUCCEEDED(a_device->CreateBuffer(&cb, nullptr, &g_cb));
			}
			if (ok) {
				D3D11_BLEND_DESC blend{};
				blend.RenderTarget[0].BlendEnable = FALSE;
				blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
				D3D11_DEPTH_STENCIL_DESC depth{};
				depth.DepthEnable = FALSE;
				depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
				depth.DepthFunc = D3D11_COMPARISON_ALWAYS;
				D3D11_RASTERIZER_DESC raster{};
				raster.FillMode = D3D11_FILL_SOLID;
				raster.CullMode = D3D11_CULL_NONE;
				ok = SUCCEEDED(a_device->CreateBlendState(&blend, &g_blend)) && SUCCEEDED(a_device->CreateDepthStencilState(&depth, &g_depth)) &&
					 SUCCEEDED(a_device->CreateRasterizerState(&raster, &g_raster));
			}
			if (!ok && !g_failed)
				Fail("the device refused the shaders or the states");
			return ok;
		}

		// 0 for a format this pass does not handle
		DXGI_FORMAT ViewFormat(DXGI_FORMAT a_format)
		{
			switch (a_format) {
			case DXGI_FORMAT_R8G8B8A8_TYPELESS:
			case DXGI_FORMAT_R8G8B8A8_UNORM:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
			case DXGI_FORMAT_B8G8R8A8_TYPELESS:
			case DXGI_FORMAT_B8G8R8A8_UNORM:
				return DXGI_FORMAT_B8G8R8A8_UNORM;
			case DXGI_FORMAT_B8G8R8X8_TYPELESS:
			case DXGI_FORMAT_B8G8R8X8_UNORM:
				return DXGI_FORMAT_B8G8R8X8_UNORM;
			default:
				return DXGI_FORMAT_UNKNOWN;
			}
		}

		bool PrepareCopy(ID3D11Device* a_device, const D3D11_TEXTURE2D_DESC& a_target, DXGI_FORMAT a_view)
		{
			if (g_copy && g_srv && g_copyW == a_target.Width && g_copyH == a_target.Height && g_copyFormat == a_target.Format)
				return true;
			Release(g_srv);
			Release(g_copy);
			D3D11_TEXTURE2D_DESC desc = a_target;
			desc.Usage = D3D11_USAGE_DEFAULT;
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			desc.CPUAccessFlags = 0;
			desc.MiscFlags = 0;
			if (FAILED(a_device->CreateTexture2D(&desc, nullptr, &g_copy)) || !g_copy)
				return false;
			D3D11_SHADER_RESOURCE_VIEW_DESC srv{};
			srv.Format = a_view;
			srv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			srv.Texture2D.MipLevels = 1;
			if (FAILED(a_device->CreateShaderResourceView(g_copy, &srv, &g_srv)) || !g_srv) {
				Release(g_copy);
				return false;
			}
			g_copyW = a_target.Width;
			g_copyH = a_target.Height;
			g_copyFormat = a_target.Format;
			SKSE::log::info("keep: frame copy {}x{}, format {}", g_copyW, g_copyH, static_cast<int>(a_target.Format));
			return true;
		}

		// the grade as result = M * source + c (before the vignette); false when it cannot be turned round
		bool Inverse(const Grade& g, float a_inv[3][3], float a_c[3])
		{
			const double w[3] = { 0.2126, 0.7152, 0.0722 };
			const double k = g.strength, a = g.sat, b = g.bri, c = g.con, t = g.tintAmount;
			double       m[3][3];
			for (int i = 0; i < 3; ++i) {
				for (int j = 0; j < 3; ++j) {
					const double grey = (1.0 - a) * w[j];
					double       v = (1.0 - t) * c * b * ((i == j ? a : 0.0) + grey) + 2.0 * t * g.tint[i] * w[j];
					m[i][j] = (i == j ? 1.0 - k : 0.0) + k * v;
				}
				a_c[i] = static_cast<float>(k * (1.0 - t) * 0.5 * (1.0 - c));
			}
			const double det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
							   m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
			if (std::abs(det) < 1.0e-4)
				return false;
			const double r[3][3] = {
				{ (m[1][1] * m[2][2] - m[1][2] * m[2][1]), (m[0][2] * m[2][1] - m[0][1] * m[2][2]), (m[0][1] * m[1][2] - m[0][2] * m[1][1]) },
				{ (m[1][2] * m[2][0] - m[1][0] * m[2][2]), (m[0][0] * m[2][2] - m[0][2] * m[2][0]), (m[0][2] * m[1][0] - m[0][0] * m[1][2]) },
				{ (m[1][0] * m[2][1] - m[1][1] * m[2][0]), (m[0][1] * m[2][0] - m[0][0] * m[2][1]), (m[0][0] * m[1][1] - m[0][1] * m[1][0]) }
			};
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					a_inv[i][j] = static_cast<float>(r[i][j] / det);
			return true;
		}

		float HueOf(std::uint32_t a_rgb)
		{
			const float r = static_cast<float>((a_rgb >> 16) & 0xFF), g = static_cast<float>((a_rgb >> 8) & 0xFF), b = static_cast<float>(a_rgb & 0xFF);
			const float mx = (std::max)({ r, g, b }), mn = (std::min)({ r, g, b });
			const float span = mx - mn;
			if (span <= 0.f)
				return 0.f;
			float h = mx == r ? (g - b) / span : mx == g ? (b - r) / span + 2.f : (r - g) / span + 4.f;
			h *= 60.f;
			return h < 0.f ? h + 360.f : h;
		}

		// everything of the pipeline this pass touches, put back before ImGui carries on drawing
		struct Saved
		{
			ID3D11RenderTargetView*  rtv = nullptr;
			ID3D11DepthStencilView*  dsv = nullptr;
			UINT                     viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
			D3D11_VIEWPORT           viewport[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
			ID3D11RasterizerState*   raster = nullptr;
			ID3D11BlendState*        blend = nullptr;
			FLOAT                    blendFactor[4] = {};
			UINT                     sampleMask = 0;
			ID3D11DepthStencilState* depth = nullptr;
			UINT                     stencilRef = 0;
			ID3D11ShaderResourceView* srv = nullptr;
			ID3D11PixelShader*       ps = nullptr;
			ID3D11VertexShader*      vs = nullptr;
			ID3D11GeometryShader*    gs = nullptr;
			ID3D11ClassInstance*     psInst[256];
			ID3D11ClassInstance*     vsInst[256];
			ID3D11ClassInstance*     gsInst[256];
			UINT                     psInstN = 256, vsInstN = 256, gsInstN = 256;
			ID3D11Buffer*            psCB = nullptr;
			ID3D11Buffer*            vsCB = nullptr;
			D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
			ID3D11InputLayout*       layout = nullptr;

			void Take(ID3D11DeviceContext* c)
			{
				c->OMGetRenderTargets(1, &rtv, &dsv);
				c->RSGetViewports(&viewports, viewport);
				c->RSGetState(&raster);
				c->OMGetBlendState(&blend, blendFactor, &sampleMask);
				c->OMGetDepthStencilState(&depth, &stencilRef);
				c->PSGetShaderResources(0, 1, &srv);
				c->PSGetShader(&ps, psInst, &psInstN);
				c->VSGetShader(&vs, vsInst, &vsInstN);
				c->GSGetShader(&gs, gsInst, &gsInstN);
				c->PSGetConstantBuffers(0, 1, &psCB);
				c->VSGetConstantBuffers(0, 1, &vsCB);
				c->IAGetPrimitiveTopology(&topology);
				c->IAGetInputLayout(&layout);
			}
			void Give(ID3D11DeviceContext* c)
			{
				c->OMSetRenderTargets(1, &rtv, dsv);
				c->RSSetViewports(viewports, viewport);
				c->RSSetState(raster);
				c->OMSetBlendState(blend, blendFactor, sampleMask);
				c->OMSetDepthStencilState(depth, stencilRef);
				c->PSSetShaderResources(0, 1, &srv);
				c->PSSetShader(ps, psInst, psInstN);
				c->VSSetShader(vs, vsInst, vsInstN);
				c->GSSetShader(gs, gsInst, gsInstN);
				c->PSSetConstantBuffers(0, 1, &psCB);
				c->VSSetConstantBuffers(0, 1, &vsCB);
				c->IASetPrimitiveTopology(topology);
				c->IASetInputLayout(layout);
				Release(rtv); Release(dsv); Release(raster); Release(blend); Release(depth); Release(srv); Release(ps); Release(vs); Release(gs);
				Release(psCB); Release(vsCB); Release(layout);
				for (UINT i = 0; i < psInstN; ++i) Release(psInst[i]);
				for (UINT i = 0; i < vsInstN; ++i) Release(vsInst[i]);
				for (UINT i = 0; i < gsInstN; ++i) Release(gsInst[i]);
			}
		};

		// render thread, from ImGui's foreground draw list: after Scavenger Sense's grade
		std::vector<Rect> g_drawRects;
		Config            g_drawCfg;

		void Skip(const char* a_why)
		{
			if (!g_saidSkip) {
				g_saidSkip = true;
				SKSE::log::info("keep: frame skipped - {} (said once)", a_why);
			}
		}

		// Which surface Scavenger Sense grades: 1 the swap chain's back buffer (its default), 0 whatever is bound, -1 not
		// known. Read from its settings, found by the grade's own numbers: four tint flags, postProcess,
		// postProcessBackBuffer, two bytes of padding, then saturation / brightness / contrast / strength, the cast colour
		// and its amount.
		const std::uint8_t* g_senseSettings = nullptr;
		double              g_nextSettingsScan = 0.0;

		bool LooksLikeSettings(const std::uint8_t* p, const Grade& g)
		{
			float         f[4];
			std::uint32_t colour;
			float         amount;
			std::memcpy(f, p, sizeof(f));
			std::memcpy(&colour, p + 16, 4);
			std::memcpy(&amount, p + 20, 4);
			if (f[0] != g.sat || f[1] != g.bri || f[2] != g.con || amount != g.tintAmount || !(f[3] >= 0.f && f[3] <= 1.f))
				return false;
			const float r = static_cast<float>((colour >> 16) & 0xFF) / 255.f, gr = static_cast<float>((colour >> 8) & 0xFF) / 255.f,
						b = static_cast<float>(colour & 0xFF) / 255.f;
			if (r != g.tint[0] || gr != g.tint[1] || b != g.tint[2])
				return false;
			for (int i = 3; i <= 8; ++i)
				if (p[-i] > 1)
					return false;
			return p[-4] == 1;   // postProcess: it is grading by its own pass
		}

		int SenseGradesBackBuffer(const Grade& g)
		{
			if (g_senseSettings && LooksLikeSettings(g_senseSettings, g))
				return g_senseSettings[-3] ? 1 : 0;
			g_senseSettings = nullptr;
			if (Now() < g_nextSettingsScan)
				return -1;
			g_nextSettingsScan = Now() + 2.0;
			const auto* base = reinterpret_cast<const std::uint8_t*>(::GetModuleHandleW(L"ScavengerSense.dll"));
			if (!base)
				return -1;
			const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
			const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
			const auto* sec = IMAGE_FIRST_SECTION(nt);
			const std::uint8_t* found = nullptr;
			int                 hits = 0;
			bool                differ = false;   // more than one copy of its settings, and they do not say the same
			for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
				if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE))
					continue;
				const auto* p = base + sec->VirtualAddress;
				const auto  size = static_cast<std::size_t>(sec->Misc.VirtualSize);
				MEMORY_BASIC_INFORMATION mbi{};
				for (std::size_t off = 0; off + 24 <= size;) {
					if (!::VirtualQuery(p + off, &mbi, sizeof(mbi)))
						break;
					const auto regionEnd = static_cast<std::size_t>((static_cast<const std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize) - p);
					const auto end = (std::min)(regionEnd, size);
					if (end <= off)
						break;
					if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
						for (std::size_t o = (std::max)(off, std::size_t{ 8 }); o + 24 <= end; o += 4) {
							if (LooksLikeSettings(p + o, g)) {
								if (hits && found[-3] != p[o - 3])
									differ = true;
								found = p + o;
								++hits;
							}
						}
					}
					off = (end + 3) & ~std::size_t{ 3 };
				}
			}
			if (hits < 1 || differ)
				return -1;
			g_senseSettings = found;
			return found[-3] ? 1 : 0;
		}

		bool g_saidTarget = false;

		// ---- 1.0.6: what the pixels of a target look like, worked back as the shader does (the first sweeps, in the log) ----
		ID3D11Texture2D* g_stage = nullptr;
		int              g_samplesLeft = 3;
		double           g_lastSample = -100.0;

		struct Effective
		{
			float sat, bri, tol, minSat, gain;
		};

		// Scavenger Sense pushes the same saturation / brightness into the image space too (before its pass, so not worked back)
		Effective EffectiveOf(const Grade& g, const Config& c)
		{
			Effective e{};
			e.sat = std::clamp(1.f - g.strength * (1.f - g.sat), 0.15f, 1.f);
			e.bri = std::clamp(1.f - g.strength * (1.f - g.bri), 0.4f, 1.f);
			e.tol = (std::min)(c.hueTolerance * (2.f - e.sat), 60.f);
			e.minSat = c.minSaturation * e.sat;
			e.gain = 1.f / e.bri;
			return e;
		}

		void Sample(ID3D11Device* a_device, ID3D11DeviceContext* a_context, const D3D11_TEXTURE2D_DESC& a_desc, DXGI_FORMAT a_view,
			const Grade& a_grade, const float a_inv[3][3], const float a_off[3], const std::vector<Rect>& a_rects, const Config& a_cfg)
		{
			if (g_samplesLeft <= 0 || Now() - g_lastSample < 3.0)
				return;
			D3D11_TEXTURE2D_DESC sd{};
			if (g_stage)
				g_stage->GetDesc(&sd);
			if (!g_stage || sd.Width != a_desc.Width || sd.Height != a_desc.Height || sd.Format != a_desc.Format) {
				Release(g_stage);
				sd = a_desc;
				sd.Usage = D3D11_USAGE_STAGING;
				sd.BindFlags = 0;
				sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
				sd.MiscFlags = 0;
				if (FAILED(a_device->CreateTexture2D(&sd, nullptr, &g_stage)) || !g_stage) {
					g_samplesLeft = 0;
					SKSE::log::info("keep: sample - no staging copy");
					return;
				}
			}
			--g_samplesLeft;
			g_lastSample = Now();
			a_context->CopyResource(g_stage, g_copy);
			D3D11_MAPPED_SUBRESOURCE map{};
			if (FAILED(a_context->Map(g_stage, 0, D3D11_MAP_READ, 0, &map)))
				return;
			const bool bgr = a_view != DXGI_FORMAT_R8G8B8A8_UNORM;
			const Effective e = EffectiveOf(a_grade, a_cfg);
			const char* names[4] = { "?", "gold", "red", "blue" };
			for (const auto& r : a_rects) {
				if (r.kind < 1 || r.kind > 3)
					continue;
				const int x0 = (std::max)(0, static_cast<int>(r.x0 * a_desc.Width)), x1 = (std::min)(static_cast<int>(a_desc.Width), static_cast<int>(r.x1 * a_desc.Width));
				const int y0 = (std::max)(0, static_cast<int>(r.y0 * a_desc.Height)), y1 = (std::min)(static_cast<int>(a_desc.Height), static_cast<int>(r.y1 * a_desc.Height));
				if (x1 <= x0 || y1 <= y0)
					continue;
				const int   step = (std::max)(1, static_cast<int>(std::sqrt(static_cast<double>(x1 - x0) * (y1 - y0) / 4000.0)));
				const float key = HueOf(a_cfg.colour[r.kind]);
				int n = 0, gamut = 0, dark = 0, grey = 0, oldPass = 0, newPass = 0, hist[12] = {};
				double satSum = 0.0, seenSat = 0.0;
				for (int y = y0; y < y1; y += step) {
					const auto* row = static_cast<const std::uint8_t*>(map.pData) + static_cast<std::size_t>(y) * map.RowPitch;
					for (int x = x0; x < x1; x += step) {
						const std::uint8_t* px = row + static_cast<std::size_t>(x) * 4;
						float seen[3] = { px[bgr ? 2 : 0] / 255.f, px[1] / 255.f, px[bgr ? 0 : 2] / 255.f };
						++n;
						{
							const float smx = (std::max)({ seen[0], seen[1], seen[2] }), smn = (std::min)({ seen[0], seen[1], seen[2] });
							seenSat += smx > 0.f ? (smx - smn) / smx : 0.f;
						}
						const float u = (x + 0.5f) / a_desc.Width - 0.5f, v = ((y + 0.5f) / a_desc.Height - 0.5f) * 0.82f;
						const float radius = std::sqrt(u * u + v * v) * 1.4142f;
						const float amount = std::clamp((radius - a_grade.vigInner) / (std::max)(a_grade.vigOuter - a_grade.vigInner, 0.0001f), 0.f, 1.f);
						const float m = amount * amount * a_grade.vigStrength;
						float d[3], was[3];
						for (int i = 0; i < 3; ++i)
							d[i] = (seen[i] - a_grade.wash[i] * m) / (std::max)(1.f - m, 0.001f) - a_off[i];
						bool out = false;
						for (int i = 0; i < 3; ++i) {
							was[i] = a_inv[i][0] * d[0] + a_inv[i][1] * d[1] + a_inv[i][2] * d[2];
							out = out || was[i] < -a_cfg.gamut || was[i] > 1.f + a_cfg.gamut;
							was[i] = std::clamp(was[i], 0.f, 1.f);
						}
						if (out) { ++gamut; continue; }
						const float mx = (std::max)({ was[0], was[1], was[2] }), mn = (std::min)({ was[0], was[1], was[2] }), span = mx - mn;
						if (mx < a_cfg.minBrightness) { ++dark; continue; }
						if (span < 0.0001f) { ++grey; continue; }
						const float sat = span / mx;
						float h = mx == was[0] ? (was[1] - was[2]) / span : mx == was[1] ? (was[2] - was[0]) / span + 2.f : (was[0] - was[1]) / span + 4.f;
						h *= 60.f;
						if (h < 0.f) h += 360.f;
						satSum += sat;
						if (sat >= 0.08f)
							++hist[(std::min)(11, static_cast<int>(h / 30.f))];
						const float away = std::abs(std::fmod(h - key + 540.f, 360.f) - 180.f);
						if (sat >= a_cfg.minSaturation && away <= a_cfg.hueTolerance) ++oldPass;
						if (sat >= e.minSat && away <= e.tol) ++newPass;
					}
				}
				std::string hs;
				for (int i = 0; i < 12; ++i)
					hs += std::to_string(i * 30) + ":" + std::to_string(hist[i]) + (i < 11 ? " " : "");
				const int coloured = n - gamut - dark - grey;
				SKSE::log::info("keep: sample {} target (hue {:.0f}) {}x{} px, {} read: outside the grade {}, too dark {}, grey {}, mean saturation as seen {:.2f} / "
					"worked back {:.2f}; would keep - 1.0.5 rule {}, 1.0.6 rule {} (saturation >= {:.2f}, hue +-{:.0f}); hues (saturation >= 0.08) {}",
					names[r.kind], key, x1 - x0, y1 - y0, n, gamut, dark, grey, n ? seenSat / n : 0.0, coloured > 0 ? satSum / coloured : 0.0,
					oldPass, newPass, e.minSat, e.tol, hs);
			}
			a_context->Unmap(g_stage, 0);
		}

		void __cdecl Execute(const void*, const void*)
		{
			if (g_failed || g_drawRects.empty())
				return;
			const auto* live = g_grade.load();
			if (!live)
				return;
			Grade grade;
			std::memcpy(&grade, live, sizeof(grade));
			if (!LooksLikeGrade(grade) || grade.strength < 0.02f)
				return;   // not grading (or not what we took it for): nothing to work back
			if (grade.uvX < 0.999f || grade.uvY < 0.999f) {
				Skip("Scavenger Sense is grading a part of the target only");
				return;
			}

			float inv[3][3], offset[3];
			if (!Inverse(grade, inv, offset))
				return;

			auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
			if (!renderer)
				return;
			auto& data = renderer->GetRuntimeData();
			auto* device = reinterpret_cast<ID3D11Device*>(data.forwarder);
			auto* context = reinterpret_cast<ID3D11DeviceContext*>(data.context);
			auto* swap = reinterpret_cast<IDXGISwapChain*>(data.renderWindows[0].swapChain);
			if (!device || !context || !swap || !Prepare(device))
				return;

			Saved saved;
			saved.Take(context);

			// the surface Scavenger Sense graded: the same one is worked back
			ID3D11Texture2D* back = nullptr;
			ID3D11Texture2D* bound = nullptr;
			(void)swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back));
			if (saved.rtv) {
				ID3D11Resource* res = nullptr;
				saved.rtv->GetResource(&res);
				if (res) {
					res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&bound));
					res->Release();
				}
			}
			ID3D11Texture2D* target = back;
			const char*      which = "the back buffer, which is also what is bound";
			if (back && bound && back != bound) {
				const int choice = SenseGradesBackBuffer(grade);
				if (choice == 0) {
					target = bound;
					which = "the bound target, as Scavenger Sense is set to";
				} else if (choice == 1) {
					which = "the back buffer, as Scavenger Sense is set to (something else is bound)";
				} else {
					target = nullptr;
					which = nullptr;
				}
			} else if (!back) {
				target = bound;
				which = "the bound target (no back buffer)";
			} else if (!bound) {
				which = "the back buffer (nothing is bound)";
			}
			const auto done = [&] {
				saved.Give(context);
				Release(back);
				Release(bound);
			};
			if (!target) {
				Skip(which ? "no surface to work on" :
							 "the bound target is not the back buffer and which of them Scavenger Sense grades could not be read");
				done();
				return;
			}
			if (!g_saidTarget) {
				g_saidTarget = true;
				SKSE::log::info("keep: working on {}", which);
			}

			D3D11_TEXTURE2D_DESC desc{};
			target->GetDesc(&desc);
			DXGI_FORMAT view = ViewFormat(desc.Format);
			if (target == bound && target != back && saved.rtv) {
				D3D11_RENDER_TARGET_VIEW_DESC bd{};
				saved.rtv->GetDesc(&bd);
				view = ViewFormat(bd.Format);
			}
			if (view == DXGI_FORMAT_UNKNOWN || desc.SampleDesc.Count != 1) {
				Skip("the surface is not a plain 8 bit target");
				done();
				return;
			}
			D3D11_RENDER_TARGET_VIEW_DESC rtvDesc{};
			rtvDesc.Format = view;
			rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
			ID3D11RenderTargetView* rtv = nullptr;
			if (FAILED(device->CreateRenderTargetView(target, &rtvDesc, &rtv)) || !rtv || !PrepareCopy(device, desc, view)) {
				Skip("no view or copy of the surface");
				Release(rtv);
				done();
				return;
			}

			ID3D11ShaderResourceView* none = nullptr;
			context->PSSetShaderResources(0, 1, &none);
			context->CopyResource(g_copy, target);
			Sample(device, context, desc, view, grade, inv, offset, g_drawRects, g_drawCfg);

			D3D11_VIEWPORT vp{ 0.f, 0.f, static_cast<float>(desc.Width), static_cast<float>(desc.Height), 0.f, 1.f };
			const FLOAT    factor[4] = { 0.f, 0.f, 0.f, 0.f };
			context->OMSetRenderTargets(1, &rtv, nullptr);
			context->RSSetViewports(1, &vp);
			context->RSSetState(g_raster);
			context->OMSetBlendState(g_blend, factor, 0xFFFFFFFF);
			context->OMSetDepthStencilState(g_depth, 0);
			context->IASetInputLayout(nullptr);
			context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
			context->VSSetShader(g_vs, nullptr, 0);
			context->GSSetShader(nullptr, nullptr, 0);
			context->PSSetShader(g_ps, nullptr, 0);
			context->VSSetConstantBuffers(0, 1, &g_cb);
			context->PSSetConstantBuffers(0, 1, &g_cb);
			context->PSSetShaderResources(0, 1, &g_srv);

			Constants k{};
			for (int i = 0; i < 3; ++i) {
				k.inv0[i] = inv[0][i];
				k.inv1[i] = inv[1][i];
				k.inv2[i] = inv[2][i];
				k.offset[i] = offset[i];
				k.wash[i] = grade.wash[i];
			}
			k.offset[3] = grade.vigStrength;
			k.wash[3] = grade.vigInner;
			k.misc[0] = grade.vigOuter;
			k.misc[1] = g_drawCfg.debug ? 1.f : 0.f;
			k.misc[2] = g_drawCfg.gamut;
			k.size[0] = static_cast<float>(desc.Width);
			k.size[1] = static_cast<float>(desc.Height);

			const Effective eff = EffectiveOf(grade, g_drawCfg);
			k.paint[3] = eff.gain;
			int drawn = 0;
			for (const auto& r : g_drawRects) {
				if (r.kind < 1 || r.kind > 3 || r.x1 <= r.x0 || r.y1 <= r.y0)
					continue;
				k.rect[0] = r.x0; k.rect[1] = r.y0; k.rect[2] = r.x1; k.rect[3] = r.y1;
				k.key[0] = HueOf(g_drawCfg.colour[r.kind]);
				k.key[1] = eff.tol;
				k.key[2] = eff.minSat;
				{
					const std::uint32_t c = g_drawCfg.colour[r.kind];
					const float rgb[3] = { ((c >> 16) & 0xFF) / 255.f, ((c >> 8) & 0xFF) / 255.f, (c & 0xFF) / 255.f };
					const float top = (std::max)({ rgb[0], rgb[1], rgb[2], 0.01f });
					for (int i = 0; i < 3; ++i)
						k.paint[i] = rgb[i] / top;
				}
				k.key[3] = g_drawCfg.minBrightness;
				D3D11_MAPPED_SUBRESOURCE map{};
				if (FAILED(context->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &map)))
					break;
				std::memcpy(map.pData, &k, sizeof(k));
				context->Unmap(g_cb, 0);
				context->Draw(4, 0);
				++drawn;
			}

			context->PSSetShaderResources(0, 1, &none);
			rtv->Release();
			done();

			if (drawn && !g_saidRan) {
				g_saidRan = true;
				SKSE::log::info("keep: first pass ran, {} target(s), grade strength {:.2f}, {}x{}; keeping saturation >= {:.2f}, hue +-{:.0f}, "
					"painted with the eagle colour x{:.2f}", drawn, grade.strength, desc.Width, desc.Height, eff.minSat, eff.tol, eff.gain);
			}
		}

		// render thread, once a frame, while SKSE Menu Framework draws its HUD elements
		void __stdcall RenderThunk()
		{
			if (g_failed || !g_foreground || !g_addCallback)
				return;
			{
				std::scoped_lock guard{ g_lock };
				if (!g_cfg.enable || g_rects.empty() || Now() - g_rectsAt > 0.2) {
					g_drawRects.clear();
					return;
				}
				g_drawRects = g_rects;
				g_drawCfg = g_cfg;
			}
			if (!g_grade.load())
				return;
			if (auto* list = g_foreground())
				g_addCallback(list, &Execute, nullptr);
		}
	}

	void Install()
	{
		if (g_installed)
			return;
		const HMODULE smf = ::GetModuleHandleW(L"SKSEMenuFramework.dll");
		if (!smf) {
			SKSE::log::info("keep: SKSE Menu Framework is not loaded - colours are not kept through a full-screen grade");
			return;
		}
		auto* reg = reinterpret_cast<RegisterHudElementFn>(::GetProcAddress(smf, "RegisterHudElement"));
		g_foreground = reinterpret_cast<GetDrawListFn>(::GetProcAddress(smf, "igGetForegroundDrawList_Nil"));
		g_addCallback = reinterpret_cast<AddCallbackFn>(::GetProcAddress(smf, "ImDrawList_AddCallback"));
		if (!reg || !g_foreground || !g_addCallback) {
			SKSE::log::info("keep: this SKSE Menu Framework has no HUD elements (3.13 or newer is needed) - colours are not kept");
			g_foreground = nullptr;
			return;
		}
		// the shaders are compiled now, at load, not inside the first sweep's frame
		if (auto* renderer = RE::BSGraphics::Renderer::GetSingleton()) {
			if (auto* device = reinterpret_cast<ID3D11Device*>(renderer->GetRuntimeData().forwarder); device && Prepare(device))
				SKSE::log::info("keep: shaders compiled");
		}
		if (g_failed) {
			g_foreground = nullptr;
			return;
		}
		(void)reg(&RenderThunk);
		g_installed = true;
		SKSE::log::info("keep: HUD element registered");
	}

	void Configure(const Config& a_config)
	{
		std::scoped_lock guard{ g_lock };
		g_cfg = a_config;
	}

	void SetTargets(std::vector<Rect>&& a_rects, double a_now)
	{
		if (!g_installed)
			return;
		if (!g_grade.load() && a_now >= g_nextScan) {
			g_nextScan = a_now + 2.0;
			FindGrade();
		}
		std::scoped_lock guard{ g_lock };
		g_rects = std::move(a_rects);
		g_rectsAt = Now();
	}

	void Clear()
	{
		std::scoped_lock guard{ g_lock };
		g_rects.clear();
	}
}
