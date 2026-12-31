// The launcher's text: DirectWrite's glyphs, drawn into the window's own pixels (GDI+ draws text soft, and thickens
// Albertus, which is bold already, a second time). The same glyphs, spacing and gamma as the WPF launcher.
// Everything here is in pixels; a text is rasterised once and then copied.

#pragma once

#include <windows.h>
#include <dwrite.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace mdtext
{
	// coverage of a rasterised text (or of its blurred shape), relative to the start of its baseline
	struct Mask
	{
		int x = 0, y = 0, w = 0, h = 0;
		std::vector<BYTE> a;
	};

	enum Face { kLabel, kUI, kSemi, kBold, kSymbols, kFaces };

	template <class T> void Release(T*& p)
	{
		if (p)
		{
			p->Release();
			p = nullptr;
		}
	}

	// ---- the label font, from the exe's resource (custom loaders: works on every Windows with DirectWrite) ----

	struct FontBytes
	{
		const void* data = nullptr;
		UINT32 size = 0;
	};
	inline FontBytes g_label_bytes;

	template <class I> class Unknown : public I
	{
	public:
		virtual ~Unknown() = default;
		HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override
		{
			if (id == __uuidof(IUnknown) || id == __uuidof(I))
			{
				*out = static_cast<I*>(this);
				AddRef();
				return S_OK;
			}
			*out = nullptr;
			return E_NOINTERFACE;
		}
		ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
		ULONG STDMETHODCALLTYPE Release() override
		{
			const LONG left = InterlockedDecrement(&refs);
			if (left == 0)
			{
				delete this;
			}
			return left;
		}
	private:
		LONG refs = 1;
	};

	class LabelStream final : public Unknown<IDWriteFontFileStream>
	{
		HRESULT STDMETHODCALLTYPE ReadFileFragment(const void** start, const UINT64 offset, const UINT64 size, void** context) override
		{
			*context = nullptr;
			if (offset > g_label_bytes.size || size > g_label_bytes.size - offset)
			{
				*start = nullptr;
				return E_FAIL;
			}
			*start = static_cast<const BYTE*>(g_label_bytes.data) + offset;
			return S_OK;
		}
		void STDMETHODCALLTYPE ReleaseFileFragment(void*) override {}
		HRESULT STDMETHODCALLTYPE GetFileSize(UINT64* size) override { *size = g_label_bytes.size; return S_OK; }
		HRESULT STDMETHODCALLTYPE GetLastWriteTime(UINT64* time) override { *time = 0; return E_NOTIMPL; }
	};

	class LabelFileLoader final : public Unknown<IDWriteFontFileLoader>
	{
		HRESULT STDMETHODCALLTYPE CreateStreamFromKey(const void*, UINT32, IDWriteFontFileStream** stream) override
		{
			*stream = new LabelStream;
			return S_OK;
		}
	};

	class LabelFiles final : public Unknown<IDWriteFontFileEnumerator>
	{
	public:
		LabelFiles(IDWriteFactory* f, IDWriteFontFileLoader* l) : factory(f), loader(l) {}
	private:
		IDWriteFactory* factory;
		IDWriteFontFileLoader* loader;
		int at = -1;
		HRESULT STDMETHODCALLTYPE MoveNext(BOOL* has) override { *has = ++at == 0; return S_OK; }
		HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile** file) override
		{
			return at == 0 ? factory->CreateCustomFontFileReference("label", 5, loader, file) : E_FAIL;
		}
	};

	class LabelCollectionLoader final : public Unknown<IDWriteFontCollectionLoader>
	{
	public:
		explicit LabelCollectionLoader(IDWriteFontFileLoader* l) : loader(l) {}
	private:
		IDWriteFontFileLoader* loader;
		HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory* factory, const void*, UINT32, IDWriteFontFileEnumerator** files) override
		{
			*files = new LabelFiles(factory, loader);
			return S_OK;
		}
	};

	// ---- the fonts ----

	struct FaceInfo
	{
		std::wstring family;
		DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
		DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
		bool label = false;
		float baseline = 1.0791f, line = 1.33008f; // of a font of size 1
	};

	// a text in one font and size
	struct Line
	{
		std::vector<std::pair<int, std::unique_ptr<Mask>>> masks; // by the place between two pixels (in eighths)
		std::wstring_view text; // the key's own
		Face face = kUI;
		float size = 0.0f;
		bool italic = false;
	};

	struct Key
	{
		int style; // face, italic, size in 1/64 pixels
		std::wstring text;
	};
	struct KeyView
	{
		int style;
		std::wstring_view text;
	};
	struct KeyHash
	{
		using is_transparent = void;
		size_t operator()(const Key& k) const { return std::hash<std::wstring_view>()(k.text) ^ static_cast<size_t>(k.style) * 0x9E3779B97F4A7C15ull; }
		size_t operator()(const KeyView& k) const { return std::hash<std::wstring_view>()(k.text) ^ static_cast<size_t>(k.style) * 0x9E3779B97F4A7C15ull; }
	};
	struct KeySame
	{
		using is_transparent = void;
		template <class A, class B> bool operator()(const A& a, const B& b) const
		{
			return a.style == b.style && std::wstring_view(a.text) == std::wstring_view(b.text);
		}
	};

	struct State
	{
		IDWriteFactory* factory = nullptr;
		IDWriteRenderingParams* rendering = nullptr;
		LabelFileLoader* files = nullptr;
		LabelCollectionLoader* loader = nullptr;
		IDWriteFontCollection* label = nullptr;
		FaceInfo faces[kFaces];
		const wchar_t* dot = L"\xF09F"; // the dot of a list, in kSymbols
		std::unordered_map<int, IDWriteTextFormat*> formats;
		std::unordered_map<Key, std::unique_ptr<Line>, KeyHash, KeySame> lines;
		std::unordered_map<Key, float, KeyHash, KeySame> widths;
		size_t bytes = 0; // of all masks
	};
	inline State g_state;

	inline void FreeCache()
	{
		g_state.lines.clear();
		g_state.widths.clear();
		g_state.bytes = 0;
	}

	inline void Stop()
	{
		FreeCache();
		for (auto& f : g_state.formats)
		{
			f.second->Release();
		}
		g_state.formats.clear();
		Release(g_state.label);
		Release(g_state.rendering);
		if (g_state.factory)
		{
			if (g_state.loader)
			{
				g_state.factory->UnregisterFontCollectionLoader(g_state.loader);
			}
			if (g_state.files)
			{
				g_state.factory->UnregisterFontFileLoader(g_state.files);
			}
		}
		Release(g_state.loader);
		Release(g_state.files);
		Release(g_state.factory);
	}

	// takes the first font of a family that fits; false: the family isn't there
	inline bool UseFont(FaceInfo& face, IDWriteFontCollection* from, const UINT32 index, const DWRITE_FONT_WEIGHT weight, const bool label)
	{
		IDWriteFontFamily* family = nullptr;
		IDWriteFont* font = nullptr;
		IDWriteLocalizedStrings* names = nullptr;
		bool ok = false;
		if (SUCCEEDED(from->GetFontFamily(index, &family)) && SUCCEEDED(family->GetFamilyNames(&names))
			&& SUCCEEDED(family->GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)))
		{
			UINT32 length = 0;
			names->GetStringLength(0, &length);
			face.family.resize(length + 1);
			names->GetString(0, face.family.data(), length + 1);
			face.family.resize(length);
			// the font's own weight: asked for another one, DirectWrite thickens it
			face.weight = label ? font->GetWeight() : weight;
			face.stretch = font->GetStretch();
			face.label = label;
			DWRITE_FONT_METRICS m = {};
			font->GetMetrics(&m);
			if (m.designUnitsPerEm)
			{
				face.baseline = static_cast<float>(m.ascent) / m.designUnitsPerEm;
				face.line = static_cast<float>(m.ascent + m.descent + m.lineGap) / m.designUnitsPerEm;
			}
			ok = true;
		}
		Release(names);
		Release(font);
		Release(family);
		return ok;
	}

	inline bool Start(const void* label_font, const size_t label_size)
	{
		State& s = g_state;
		if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&s.factory))))
		{
			return false;
		}
		s.factory->CreateRenderingParams(&s.rendering);
		IDWriteFontCollection* system = nullptr;
		if (FAILED(s.factory->GetSystemFontCollection(&system)))
		{
			return false;
		}
		const auto pick = [&](FaceInfo& face, std::initializer_list<const wchar_t*> names, const DWRITE_FONT_WEIGHT weight)
			{
				for (const wchar_t* name : names)
				{
					UINT32 index = 0;
					BOOL found = FALSE;
					if (SUCCEEDED(system->FindFamilyName(name, &index, &found)) && found && UseFont(face, system, index, weight, false))
					{
						return true;
					}
				}
				UseFont(face, system, 0, weight, false);
				return false;
			};
		pick(s.faces[kUI], { L"Segoe UI", L"Tahoma", L"Arial" }, DWRITE_FONT_WEIGHT_NORMAL);
		pick(s.faces[kSemi], { L"Segoe UI", L"Tahoma", L"Arial" }, DWRITE_FONT_WEIGHT_SEMI_BOLD);
		pick(s.faces[kBold], { L"Segoe UI", L"Tahoma", L"Arial" }, DWRITE_FONT_WEIGHT_BOLD);
		// WPF takes the dot of a list from Wingdings
		if (!pick(s.faces[kSymbols], { L"Wingdings" }, DWRITE_FONT_WEIGHT_NORMAL))
		{
			s.faces[kSymbols] = s.faces[kUI];
			s.dot = L"\x2022";
		}
		bool label = false;
		if (label_font)
		{
			g_label_bytes = { label_font, static_cast<UINT32>(label_size) };
			s.files = new LabelFileLoader;
			s.loader = new LabelCollectionLoader(s.files);
			label = SUCCEEDED(s.factory->RegisterFontFileLoader(s.files)) && SUCCEEDED(s.factory->RegisterFontCollectionLoader(s.loader))
				&& SUCCEEDED(s.factory->CreateCustomFontCollection(s.loader, "label", 5, &s.label)) && s.label->GetFontFamilyCount() > 0
				&& UseFont(s.faces[kLabel], s.label, 0, DWRITE_FONT_WEIGHT_BOLD, true);
		}
		if (!label)
		{
			pick(s.faces[kLabel], { L"Palatino Linotype", L"Georgia", L"Times New Roman" }, DWRITE_FONT_WEIGHT_BOLD);
		}
		Release(system);
		return true;
	}

	// ---- rasterising ----

	// WPF's grey text: the middle third of each pixel, a little stronger in the half tones
	inline BYTE Contrast(const BYTE a)
	{
		static const std::vector<BYTE> table = []()
			{
				std::vector<BYTE> t(256);
				for (int i = 0; i < 256; i++)
				{
					const float k = 0.4f, v = i / 255.0f;
					t[i] = static_cast<BYTE>(255.0f * v * (1.0f + k) / (1.0f + k * v) + 0.5f);
				}
				return t;
			}();
		return table[a];
	}

	// collects the glyphs of a layout into a mask
	class Collector final : public Unknown<IDWriteTextRenderer>
	{
	public:
		Mask* mask = nullptr;
		float shift = 0.0f;
	private:
		HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void*, BOOL* disabled) override { *disabled = TRUE; return S_OK; }
		HRESULT STDMETHODCALLTYPE GetCurrentTransform(void*, DWRITE_MATRIX* m) override { *m = { 1, 0, 0, 1, 0, 0 }; return S_OK; }
		HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void*, FLOAT* p) override { *p = 1.0f; return S_OK; }
		HRESULT STDMETHODCALLTYPE DrawUnderline(void*, FLOAT, FLOAT, const DWRITE_UNDERLINE*, IUnknown*) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE DrawStrikethrough(void*, FLOAT, FLOAT, const DWRITE_STRIKETHROUGH*, IUnknown*) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE DrawInlineObject(void*, FLOAT, FLOAT, IDWriteInlineObject*, BOOL, BOOL, IUnknown*) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE DrawGlyphRun(void*, const FLOAT x, FLOAT, DWRITE_MEASURING_MODE, const DWRITE_GLYPH_RUN* run,
			const DWRITE_GLYPH_RUN_DESCRIPTION*, IUnknown*) override
		{
			IDWriteGlyphRunAnalysis* analysis = nullptr;
			// some fonts ask for no smoothing along the height at small sizes
			DWRITE_RENDERING_MODE mode = DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL_SYMMETRIC;
			if (g_state.rendering && SUCCEEDED(run->fontFace->GetRecommendedRenderingMode(run->fontEmSize, 1.0f, DWRITE_MEASURING_MODE_NATURAL, g_state.rendering, &mode))
				&& mode != DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL)
			{
				mode = DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL_SYMMETRIC;
			}
			if (FAILED(g_state.factory->CreateGlyphRunAnalysis(run, 1.0f, nullptr, mode,
				DWRITE_MEASURING_MODE_NATURAL, x + shift, 0.0f, &analysis)))
			{
				return S_OK;
			}
			RECT b = {};
			if (SUCCEEDED(analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_CLEARTYPE_3x1, &b)) && b.right > b.left && b.bottom > b.top)
			{
				const int w = b.right - b.left, h = b.bottom - b.top;
				std::vector<BYTE> thirds(static_cast<size_t>(w) * h * 3);
				if (SUCCEEDED(analysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1, &b, thirds.data(), static_cast<UINT32>(thirds.size()))))
				{
					Grow(b);
					for (int y = 0; y < h; y++)
					{
						const BYTE* from = thirds.data() + static_cast<size_t>(y) * w * 3;
						BYTE* to = mask->a.data() + static_cast<size_t>(b.top + y - mask->y) * mask->w + (b.left - mask->x);
						for (int i = 0; i < w; i++, from += 3)
						{
							to[i] = (std::max)(to[i], Contrast(from[1]));
						}
					}
				}
			}
			mdtext::Release(analysis);
			return S_OK;
		}

		void Grow(const RECT& b) const
		{
			if (mask->a.empty())
			{
				mask->x = b.left;
				mask->y = b.top;
				mask->w = b.right - b.left;
				mask->h = b.bottom - b.top;
				mask->a.assign(static_cast<size_t>(mask->w) * mask->h, 0);
				return;
			}
			const int x0 = (std::min)(mask->x, static_cast<int>(b.left)), y0 = (std::min)(mask->y, static_cast<int>(b.top));
			const int x1 = (std::max)(mask->x + mask->w, static_cast<int>(b.right)), y1 = (std::max)(mask->y + mask->h, static_cast<int>(b.bottom));
			if (x0 == mask->x && y0 == mask->y && x1 == mask->x + mask->w && y1 == mask->y + mask->h)
			{
				return;
			}
			std::vector<BYTE> bigger(static_cast<size_t>(x1 - x0) * (y1 - y0), 0);
			for (int y = 0; y < mask->h; y++)
			{
				memcpy(bigger.data() + static_cast<size_t>(mask->y + y - y0) * (x1 - x0) + (mask->x - x0),
					mask->a.data() + static_cast<size_t>(y) * mask->w, mask->w);
			}
			mask->x = x0;
			mask->y = y0;
			mask->w = x1 - x0;
			mask->h = y1 - y0;
			mask->a.swap(bigger);
		}
	};

	inline int StyleOf(const Face face, const float size, const bool italic)
	{
		return static_cast<int>(size * 64.0f + 0.5f) * 16 + face * 2 + (italic ? 1 : 0);
	}

	inline IDWriteTextFormat* Format(const Face face, const float size, const bool italic)
	{
		IDWriteTextFormat*& format = g_state.formats[StyleOf(face, size, italic)];
		if (!format && g_state.factory)
		{
			const FaceInfo& f = g_state.faces[face];
			if (SUCCEEDED(g_state.factory->CreateTextFormat(f.family.c_str(), f.label ? g_state.label : nullptr, f.weight,
				italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, f.stretch, size, L"en-us", &format)))
			{
				format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
			}
		}
		return format;
	}

	// the text set in one line; the caller releases it
	inline IDWriteTextLayout* SetText(const std::wstring_view text, const Face face, const float size, const bool italic)
	{
		IDWriteTextLayout* layout = nullptr;
		IDWriteTextFormat* format = text.empty() ? nullptr : Format(face, size, italic);
		if (format)
		{
			g_state.factory->CreateTextLayout(text.data(), static_cast<UINT32>(text.size()), format, 100000.0f, 1000.0f, &layout);
		}
		return layout;
	}

	inline Line& GetLine(const std::wstring_view text, const Face face, const float size, const bool italic)
	{
		State& s = g_state;
		const int style = StyleOf(face, size, italic);
		const auto found = s.lines.find(KeyView{ style, text });
		if (found != s.lines.end())
		{
			return *found->second;
		}
		if (s.lines.size() > 6000 || s.bytes > 12u << 20)
		{
			FreeCache();
		}
		const auto added = s.lines.emplace(Key{ style, std::wstring(text) }, std::make_unique<Line>()).first;
		Line& line = *added->second;
		line.text = added->first.text;
		line.face = face;
		line.size = size;
		line.italic = italic;
		return line;
	}

	// with its trailing spaces
	inline float Width(const std::wstring_view text, const Face face, const float size, const bool italic = false)
	{
		if (text.empty())
		{
			return 0.0f;
		}
		State& s = g_state;
		const int style = StyleOf(face, size, italic);
		const auto found = s.widths.find(KeyView{ style, text });
		if (found != s.widths.end())
		{
			return found->second;
		}
		if (s.widths.size() > 6000)
		{
			s.widths.clear();
		}
		float width = 0.0f;
		if (IDWriteTextLayout* layout = SetText(text, face, size, italic))
		{
			DWRITE_TEXT_METRICS m = {};
			layout->GetMetrics(&m);
			width = m.widthIncludingTrailingWhitespace;
			layout->Release();
		}
		s.widths.emplace(Key{ style, std::wstring(text) }, width);
		return width;
	}

	// where every letter of a text starts (one more: where the text ends): the text is set only once
	inline std::vector<float> Places(const std::wstring_view text, const Face face, const float size, const bool italic)
	{
		std::vector<float> places(text.size() + 1, 0.0f);
		IDWriteTextLayout* layout = SetText(text, face, size, italic);
		if (!layout)
		{
			return places;
		}
		UINT32 count = 0;
		layout->GetClusterMetrics(nullptr, 0, &count);
		std::vector<DWRITE_CLUSTER_METRICS> clusters(count);
		if (count && SUCCEEDED(layout->GetClusterMetrics(clusters.data(), count, &count)))
		{
			size_t at = 0;
			float x = 0.0f;
			for (const DWRITE_CLUSTER_METRICS& c : clusters)
			{
				x += c.width;
				for (UINT32 i = 0; i < c.length && at < text.size(); i++)
				{
					places[++at] = x;
				}
			}
		}
		layout->Release();
		return places;
	}

	// the mask of a text that starts fraction (0..1) of a pixel to the right
	inline const Mask& GetMask(Line& line, const float fraction)
	{
		const int eighth = (std::min)(7, static_cast<int>(fraction * 8.0f + 0.5f));
		for (const auto& m : line.masks)
		{
			if (m.first == eighth)
			{
				return *m.second;
			}
		}
		std::unique_ptr<Mask> mask = std::make_unique<Mask>();
		if (IDWriteTextLayout* layout = SetText(line.text, line.face, line.size, line.italic))
		{
			Collector collector;
			collector.mask = mask.get();
			collector.shift = eighth / 8.0f;
			layout->Draw(nullptr, &collector, 0.0f, 0.0f);
			layout->Release();
		}
		g_state.bytes += mask->a.size();
		line.masks.emplace_back(eighth, std::move(mask));
		return *line.masks.back().second;
	}
}
