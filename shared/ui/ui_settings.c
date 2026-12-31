// The settings pages: drawing and input. One file for SP (built as C++) and MP (built as C). See ui_settings.h.
//
// A page is drawn into a list that is kept while nothing changes. While drawing, every place one can click is noted down (AddHit). The mouse looks
// at that list. So there is no second description of the layout that could disagree with the picture.
//
// Sizes: places come from the menu file (640 x 480, as in every menu). Letters, switches and corners have a size in pixels of a
// 1920 x 1080 screen (PX, PY). They keep their shape on every screen.

#ifdef SP_GAME
#include "server/exe_headers.h"
#include "ui/ui_local.h"
#include "ui/ui_shared.h"
#include "ui/menudef.h"
#include "ui/ui_settings.h"
#include "qcommon/stringed_ingame.h"
#else
#include "ui/ui_local.h"
#include "ui/ui_shared.h"
#include "ui/menudef.h"
#include "ui/ui_settings.h"
extern displayContextDef_t* DC;
#endif

void Item_RunScript(itemDef_t* item, const char* s);
#ifndef SP_GAME
void* UI_Alloc(int size);
#else
void* UI_Alloc(int size);
void Menus_CloseAll();
#endif

#ifdef SP_GAME
#define MULTI(item)	(static_cast<multiDef_t*>((item)->typeData))
#define EDIT(item)	(static_cast<editFieldDef_t*>((item)->typeData))
#define SET(item)	((item)->setting)
#else
#define MULTI(item)	((item)->typeData.multi)
#define EDIT(item)	((item)->typeData.edit)
#define SET(item)	((item)->setting)
#endif

#define FOLDER "gfx/menus/settings/"

typedef float col_t[4];

static const col_t cInk = { .933f, .945f, .957f, 1 };
static const col_t cInk2 = { .765f, .796f, .831f, 1 };
static const col_t cInk3 = { .592f, .639f, .690f, 1 };
static const col_t cGold = { .937f, .698f, .369f, 1 };
static const col_t cGold2 = { 1, .835f, .588f, 1 };
static const col_t cOn = { .098f, .067f, .024f, 1 };
static const col_t cHead = { .969f, .918f, .824f, 1 };
static const col_t cLine = { .231f, .271f, .322f, 1 };
static const col_t cBox = { .031f, .043f, .059f, .78f };
static const col_t cBlue = { .561f, .761f, 1, 1 };
static const col_t cWarnBox = { .2f, .137f, .114f, 1 };
static const col_t cWarnInk = { 1, .851f, .804f, 1 };
static const col_t cWarn = { 1, .624f, .525f, 1 };
static const col_t cWhite = { 1, 1, 1, 1 };
static const col_t cThumb = { 1, .953f, .875f, 1 };

/* ---------------------------------------------------------------- state */

enum
{
	HIT_ROW = 1, HIT_CHOICE, HIT_STEP, HIT_TOGGLE, HIT_PICK, HIT_SLIDER, HIT_NUM, HIT_BIND, HIT_MORE, HIT_PRESET, HIT_BUTTON,
	HIT_FIELD, HIT_FIX, HIT_RESETONE, HIT_ZOOM, HIT_SCROLL, HIT_DROP, HIT_CLOSE, HIT_KEEP, HIT_BACKOUT, HIT_LEAVE, HIT_STAY, HIT_NOTE
};

typedef struct hit_s
{
	float x0, y0, x1, y1;
	int kind, param;
	itemDef_t* item;
} hit_t;

enum { ROW_HEAD = 1, ROW_SET, ROW_PRESET, ROW_CARDS, ROW_MORE, ROW_BIND, ROW_TABS, ROW_PICTURE, ROW_NOTE, ROW_TEXT };

typedef struct row_s
{
	int kind;
	itemDef_t* item;
	const char* text;
	menuDef_t* from;		// the page it comes from (search, "Changed by you")
	float y, h;
} row_t;

#define MAX_HITS	512
#define MAX_ROWS	400
#define MAX_PENDING	64
#define MAX_HISTORY	256
#define MAX_PICS	512

typedef struct change_s
{
	char cvar[48];
	char value[80];
	int group;
} change_t;

static struct
{
	hit_t	hits[MAX_HITS];
	int		numHits;
	row_t	rows[MAX_ROWS];
	int		numRows;
	float	listHeight;

	change_t pending[MAX_PENDING];		// waits for the video restart
	int		numPending;
	change_t history[MAX_HISTORY];		// for Undo: the value before
	int		numHistory, group;

	int		hover;						// index into hits, -1 = none
	int		hoverKind, hoverParam;
	itemDef_t* hoverItem;
	int		hoverTime;					// when it came there
	itemDef_t* peek;					// the mouse rests on a choice: show its picture
	int		peekChoice;

	qboolean keys;						// the last input was a key, not the mouse
	qboolean nav;						// the keys are in the list of pages
	int		navSel;
	int		column;						// second key field of a control

	itemDef_t* edit;					// number or search field
	char	buf[64];
	int		len;
	qboolean all;						// everything is marked: the next letter replaces it
	char	search[64];

	itemDef_t* bind;					// waits for a key
	int		bindSlot;

	itemDef_t* drop;					// open list of choices
	int		dropSel, dropTop;
	float	dropX, dropY, dropW, dropBottom;

	itemDef_t* drag;					// slider
	qboolean dragScroll;
	float	dragGrab;
	char	dragOld[80];

	qboolean zoom;
	qboolean leave;						// "changes wait" question
	char	leaveTo[64];
	int		keepUntil;					// "Keep this picture?"
	int		restartTime;				// the video restart was asked for
	int		askTime;
	int		ran;						// ms the UI has run since it was loaded

	float	infoScroll, infoMax;
	itemDef_t* infoItem;

	int		changed, changedTime;

	char	lastPage[64];
	menuDef_t* menu;					// the one being painted
	qboolean sideBySide;				// a button was painted before in this frame
} st;

/* ---------------------------------------------------------------- small helpers */

static const char* Get(const char* cvar);
static const char* GetOr(const char* cvar);
static const char* Value(const itemDef_t* item);
static itemDef_t* FindSetting(const char* cvar);

// numbers count as the same number however they are written, everything else by its letters
static qboolean IsNumber(const char* s, float* out)
{
	char* end = NULL;
	if (!s || !*s)
	{
		return qfalse;
	}
	*out = (float)strtod(s, &end);
	return end && !*end ? qtrue : qfalse;
}

static qboolean Same(const char* a, const char* b)
{
	float x, y;
	if (IsNumber(a, &x) && IsNumber(b, &y))
	{
		return fabsf(x - y) < 0.0005f ? qtrue : qfalse;
	}
	return a && b && !Q_stricmp(a, b) ? qtrue : qfalse;
}

// is the value one of the words in the list?
static qboolean OneOf(const char* value, const char* list)
{
	char word[80];
	while (list && *list)
	{
		int n = 0;
		while (*list == ' ')
		{
			list++;
		}
		while (*list && *list != ' ')
		{
			if (n < (int)sizeof word - 1)
			{
				word[n++] = *list;
			}
			list++;
		}
		word[n] = 0;
		if (n && Same(value, word))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean wide;		// two bytes for each letter

// a text of the menu in the language of the player. The old menus write "Name:", here it stands without the colon
static const char* Tr(const char* s)
{
	static char ring[32][1024];
	static int at = 0;
	char* out;
	size_t n;

	if (!s || *s != '@')
	{
		return s ? s : "";
	}
#ifdef SP_GAME
	s = SE_GetString(s + 1);
	n = strlen(s);
	if (!n || s[n - 1] != ':' && !(wide && n > 1 && s[n - 2] == '\xa3' && s[n - 1] == '\xba'))
	{
		return s;
	}
	out = ring[at++ & 31];
	Q_strncpyz(out, s, sizeof ring[0]);
#else
	out = ring[at++ & 31];
	out[0] = 0;
	trap->SE_GetStringTextString(s + 1, out, sizeof ring[0]);
#endif
	n = strlen(out);
	if (wide && n > 1 && out[n - 2] == '\xa3' && out[n - 1] == '\xba') // the wide colon of the Chinese texts
	{
		out[n -= 2] = 0;
	}
	while (n && (out[n - 1] == ':' || out[n - 1] == ' '))
	{
		out[--n] = 0;
	}
	return out;
}

#define TR(ref) Tr("@MD_SETTINGS_" ref)

// %1 in a text
static const char* Fill(const char* text, const char* with)
{
	static char ring[8][1024];
	static int at = 0;
	char* out = ring[at++ & 7];
	const char* p = strstr(text, "%1");
	if (!p)
	{
		return text;
	}
	Com_sprintf(out, sizeof ring[0], "%.*s%s%s", (int)(p - text), text, with, p + 2);
	return out;
}

/* ---------------------------------------------------------------- pictures and boxes */

static float PXx, PXy;				// one pixel of a 1920 x 1080 screen in menu units
static float pixel = 1;				// the same in pixels of the screen
static int numSizes;				// letters drawn ahead for this screen, see Sized
static qboolean dry;				// only measure
static qboolean clipping;
static float clipTop, clipBottom;

#define PX(n) ((n) * PXx)
#define PY(n) ((n) * PXy)

static struct
{
	char name[64];
	qhandle_t shader;
} pics[MAX_PICS];
static int numPics;
static int picBudget;				// new pictures that may still be loaded in this frame

static void SetUnits(void)
{
	const float w = DC->glconfig.vidWidth > 0 ? (float)DC->glconfig.vidWidth : 1920.0f;
	const float h = DC->glconfig.vidHeight > 0 ? (float)DC->glconfig.vidHeight : 1080.0f;
	const float u = w / 1920.0f < h / 1080.0f ? w / 1920.0f : h / 1080.0f;
	PXx = u * SCREEN_WIDTH / w;
	PXy = u * SCREEN_HEIGHT / h;
	if (fabsf(pixel - u) > .0001f)
	{
		pixel = u;
		numSizes = 0;
	}
}

static void Until(const int time); // a new picture of the page is due at that time

static qhandle_t Pic(const char* name, const qboolean wait)
{
	int i;
	for (i = 0; i < numPics; i++)
	{
		if (!strcmp(pics[i].name, name))
		{
			return pics[i].shader;
		}
	}
	if (wait && picBudget <= 0)
	{
		Until(DC->realTime);
		return 0; // the next frame
	}
	if (numPics == MAX_PICS)
	{
		return DC->registerShaderNoMip(name);
	}
	picBudget--;
	Q_strncpyz(pics[numPics].name, name, sizeof pics[0].name);
	pics[numPics].shader = DC->registerShaderNoMip(name);
	return pics[numPics++].shader;
}

/* ---------------------------------------------------------------- the finished picture

   A page is worked out only when something changes: the mouse, a key, a value, the next picture of a clip, and five times
   a second for what other parts of the game change. The frames between only send the finished quads again. */

#define MAX_QUADS	3000
#define MAX_COLORS	600
#define REC_TEXT	6000

typedef struct
{
	float		x, y, w, h, s1, t1, s2, t2;
	qhandle_t	shader;			// -1: text of the renderer (Chinese ...): s1 = scale, s2 = shadow, text = where it starts
	short		color, text;
} quad_t;

static struct
{
	quad_t	quads[MAX_QUADS];
	vec4_t	colors[MAX_COLORS];
	char	text[REC_TEXT];
	int		numQuads, numColors, numText;
	qboolean	parts;			// it did not fit and was sent in parts
	const menuDef_t*	menu;
	int		time, until;	// good from ... to
	int		cursorx, cursory;
	qboolean	dirty;
	int		engine;			// the font of the renderer
} rec;

static void Until(const int time)
{
	if (time < rec.until)
	{
		rec.until = time;
	}
}

static void Play(void)
{
	const quad_t* q = rec.quads;
	const quad_t* end = q + rec.numQuads;
	int color = -1;
	for (; q < end; q++)
	{
		if (q->color != color)
		{
			color = q->color;
			DC->setColor(rec.colors[color]);
		}
		if (q->shader == -1)
		{
#ifdef SP_GAME
			DC->drawText(q->x, q->y, q->s1, rec.colors[color], rec.text + q->text, 0, q->s2 > 0 ? ITEM_TEXTSTYLE_SHADOWED : 0, rec.engine);
#else
			trap->R_Font_DrawString((int)q->x, (int)q->y, rec.text + q->text, rec.colors[color], rec.engine | (q->s2 > 0 ? (int)STYLE_DROPSHADOW : 0), -1, q->s1);
#endif
			color = -1;
			continue;
		}
#ifdef SP_GAME
		ui.R_DrawStretchPic(q->x, q->y, q->w, q->h, q->s1, q->t1, q->s2, q->t2, q->shader);
#else
		trap->R_DrawStretchPic(q->x, q->y, q->w, q->h, q->s1, q->t1, q->s2, q->t2, q->shader);
#endif
	}
	DC->setColor(NULL);
}

// room for one more
static void Room(const int text)
{
	if (rec.numQuads == MAX_QUADS || rec.numColors == MAX_COLORS || rec.numText + text > REC_TEXT)
	{
		vec4_t now;
		memcpy(now, rec.colors[rec.numColors ? rec.numColors - 1 : 0], sizeof now);
		Play();
		rec.parts = qtrue;
		rec.numQuads = rec.numText = 0;
		rec.numColors = 1;
		memcpy(rec.colors[0], now, sizeof now);
	}
}

static void Quad(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const qhandle_t shader)
{
	if (dry || !shader || w <= 0 || h <= 0)
	{
		return;
	}
	if (clipping)
	{
		if (y >= clipBottom || y + h <= clipTop)
		{
			return;
		}
		if (y < clipTop)
		{
			const float cut = (clipTop - y) / h;
			t1 += (t2 - t1) * cut;
			h -= clipTop - y;
			y = clipTop;
		}
		if (y + h > clipBottom)
		{
			const float cut = (y + h - clipBottom) / h;
			t2 -= (t2 - t1) * cut;
			h = clipBottom - y;
		}
	}
	Room(0);
	{
		quad_t* q = &rec.quads[rec.numQuads++];
		q->x = x;
		q->y = y;
		q->w = w;
		q->h = h;
		q->s1 = s1;
		q->t1 = t1;
		q->s2 = s2;
		q->t2 = t2;
		q->shader = shader;
		q->color = (short)(rec.numColors - 1);
	}
}

static void Color(const float* c, const float alpha)
{
	vec4_t v;
	if (dry)
	{
		return;
	}
	v[0] = c[0];
	v[1] = c[1];
	v[2] = c[2];
	v[3] = c[3] * alpha;
	if (!rec.numColors || memcmp(v, rec.colors[rec.numColors - 1], sizeof v))
	{
		Room(0);
		memcpy(rec.colors[rec.numColors++], v, sizeof v);
	}
}

static void Picture(const float x, const float y, const float w, const float h, const char* name, const float* c, const float alpha)
{
	Color(c, alpha);
	Quad(x, y, w, h, 0, 0, 1, 1, Pic(name, qfalse));
}

// a plain bar
static void Bar(const float x, const float y, const float w, const float h, const float* c, const float alpha)
{
	Color(c, alpha);
	Quad(x, y, w, h, .5f, .5f, .5f, .5f, Pic(FOLDER "box_s", qfalse));
}

// A box with round corners out of one small picture. The corner takes 1/4 of the picture (box_s, line_s) or 3/8 (box_l, line_l).
static void Slices(const float x, const float y, const float w, const float h, float r, const int mask, const char* name,
	const float part, const float* c, const float alpha)
{
	float xs[4], ys[4];
	const float ts[4] = { 0, part, 1 - part, 1 };
	const qhandle_t shader = Pic(name, qfalse);
	float rx = PX(r), ry = PY(r);
	int i, k;

	if (rx > w * .5f)
	{
		rx = w * .5f;
	}
	if (ry > h * .5f)
	{
		ry = h * .5f;
	}
	xs[0] = x; xs[1] = x + rx; xs[2] = x + w - rx; xs[3] = x + w;
	ys[0] = y; ys[1] = y + ry; ys[2] = y + h - ry; ys[3] = y + h;
	Color(c, alpha);
	for (k = 0; k < 3; k++)
	{
		for (i = 0; i < 3; i++)
		{
			const int corner = k == 0 && i == 0 ? 1 : k == 0 && i == 2 ? 2 : k == 2 && i == 2 ? 4 : k == 2 && i == 0 ? 8 : 0;
			if (corner && !(mask & corner))
			{
				Quad(xs[i], ys[k], xs[i + 1] - xs[i], ys[k + 1] - ys[k], .5f, .5f, .5f, .5f, shader); // a square one
				continue;
			}
			Quad(xs[i], ys[k], xs[i + 1] - xs[i], ys[k + 1] - ys[k], ts[i], ts[k], ts[i + 1], ts[k + 1], shader);
		}
	}
}

static void Box(const float x, const float y, const float w, const float h, const float r, const int mask, const float* c, const float alpha)
{
	Slices(x, y, w, h, r, mask, r > 13 ? FOLDER "box_l" : FOLDER "box_s", r > 13 ? .375f : .25f, c, alpha);
}

static void Frame(const float x, const float y, const float w, const float h, const float r, const float* c, const float alpha)
{
	Slices(x, y, w, h, r, 15, r > 13 ? FOLDER "line_l" : FOLDER "line_s", r > 13 ? .375f : .25f, c, alpha);
}

static void Dot(const float xc, const float yc, const float size, const float* c, const float alpha)
{
	Picture(xc - PX(size) * .5f, yc - PY(size) * .5f, PX(size), PY(size), FOLDER "dot", c, alpha);
}

/* ---------------------------------------------------------------- text

The letters come from the font of the menus (fonts/albertus_bold), straight from its picture: the renderer's own text function
makes them a third wider on a 16:9 screen and only starts them at whole menu units. Languages with their own letters (Chinese,
Russian, ...) still go through the renderer. */

typedef struct letter_s
{
	short width, height, horizAdvance, horizOffset;
	int baseline;
	float s, t, s2, t2;
} letter_t;

typedef struct fontFile_s
{
	letter_t letters[256];
	short pointSize, height, ascender, descender, hack;
} fontFile_t;

static struct
{
	qboolean tried, ok;
	fontFile_t f;
	qhandle_t shader;
	int engine;
	float cap;				// height of a capital letter
} font;
/* The same letters drawn ahead for one size, pixel for pixel (gfx/menus/settings/font/<size>.tga and .dat, made by schrift.c from
the outlines of the font). The big picture above is much larger than the text on the screen and gets soft when it is made smaller.
Each letter is there up to four times, moved by a part of a pixel, so the spaces stay even. */
typedef struct sized_s
{
	int size, phases, width, height;
	struct
	{
		unsigned short x, y;
		short left, top;		// from the pen, above the base line
		unsigned short w, h;
	} letters[4][256];
	qhandle_t shader;			// 0: there is no such file
} sized_t;
#define MAX_SIZES 24
static sized_t sizes[MAX_SIZES];
static qboolean foreign;	// this language goes through the renderer

// the picture letters are made for a 4:3 screen that is pulled to 16:9; they keep that width on every screen
#define FONT_EM		88.0f
#define FX(px) (Em(px) * PXx / pixel * (4.0f / 3.0f) / FONT_EM)
#define FY(px) (Em(px) * PXy / pixel / FONT_EM)

// the sizes there are: every pixel, then every second and every fourth
static int SizeOf(const float px)
{
	const float n = px * pixel;
	const int size = n < 40 ? (int)(n + .5f) : n < 64 ? (int)(n * .5f + .5f) * 2 : (int)(n * .25f + .5f) * 4;
	return size < 12 || size > 96 ? 0 : size;
}

static const sized_t* Sized(const float px)
{
	const int size = SizeOf(px);
	sized_t* f = NULL;
	int i;

	if (!size)
	{
		return NULL;
	}
	for (i = 0; i < numSizes; i++)
	{
		if (sizes[i].size == size)
		{
			return sizes[i].shader ? &sizes[i] : NULL;
		}
	}
	if (numSizes == MAX_SIZES)
	{
		return NULL; // the big picture then
	}
	f = &sizes[numSizes++];
	memset(f, 0, sizeof *f);
	{
		const char* name = va("gfx/menus/settings/font/%d.dat", size);
#ifdef SP_GAME
		void* file = nullptr;
		const int len = static_cast<int>(ui.FS_ReadFile(name, &file));
		if (file)
		{
			if (len >= 16 && len <= static_cast<int>(offsetof(sized_t, shader)))
			{
				memcpy(f, file, len);
			}
			ui.FS_FreeFile(file);
		}
#else
		fileHandle_t file = 0;
		const int len = trap->FS_Open(name, &file, FS_READ);
		if (file)
		{
			if (len >= 16 && len <= (int)offsetof(sized_t, shader))
			{
				trap->FS_Read(f, len, file);
			}
			trap->FS_Close(file);
		}
#endif
	}
	if (f->size == size && f->phases >= 1 && f->phases <= 4 && f->width > 0 && f->height > 0)
	{
		f->shader = DC->registerShaderNoMip(va("gfx/menus/settings/font/%d", size));
	}
	f->size = size;
	return f->shader ? f : NULL;
}

// the size of a text in pixels of the screen
static float Em(const float px)
{
	const sized_t* f = font.ok ? Sized(px) : NULL;
	return f ? (float)f->size : px * pixel;
}

#define TX_LEFT		0
#define TX_CENTER	1
#define TX_RIGHT	2
#define TX_SHADOW	4
#define TX_UPPER	8

static void LoadFont(void)
{
	char lang[32];

	DC->getCVarString("se_language", lang, sizeof lang);
	wide = !Q_stricmp(lang, "chinese") || !Q_stricmp(lang, "japanese") || !Q_stricmp(lang, "korean") || !Q_stricmp(lang, "taiwanese") ? qtrue : qfalse;
	foreign = wide || !Q_stricmp(lang, "thai") || !Q_stricmp(lang, "russian") || !Q_stricmp(lang, "polish") ? qtrue : qfalse;

	if (font.tried)
	{
		return;
	}
	font.tried = qtrue;
	font.ok = qfalse;
#ifdef SP_GAME
	{
		void* file = nullptr;
		font.engine = ui.R_RegisterFont("albertus_bold");
		if (ui.FS_ReadFile("fonts/albertus_bold.fontdat", &file) >= static_cast<long>(sizeof(font.f) - 2) && file)
		{
			memcpy(&font.f, file, sizeof(letter_t) * 256 + 10);
			font.ok = qtrue;
		}
		if (file)
		{
			ui.FS_FreeFile(file);
		}
	}
#else
	{
		fileHandle_t f = 0;
		const int len = trap->FS_Open("fonts/albertus_bold.fontdat", &f, FS_READ);
		font.engine = trap->R_RegisterFont("albertus_bold");
		if (f)
		{
			if (len >= (int)sizeof(letter_t) * 256 + 10)
			{
				trap->FS_Read(&font.f, (int)sizeof(letter_t) * 256 + 10, f);
				font.ok = qtrue;
			}
			trap->FS_Close(f);
		}
	}
#endif
	rec.engine = font.engine;
	font.shader = DC->registerShaderNoMip("fonts/albertus_bold");
	if (font.f.pointSize <= 0 || !font.shader)
	{
		font.ok = qfalse;
	}
	font.cap = font.ok ? (float)font.f.letters['H'].baseline : 1;
}

// the first n letters need the font of the renderer
static qboolean Engine(const char* s, int n)
{
	if (!font.ok)
	{
		return qtrue;
	}
	if (foreign)
	{
		for (; *s && n > 0; s++, n--)
		{
			if (*s & 0x80)
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

static float EngineScale(const float px)
{
	return PY(px) * (wide ? .92f : 1) / (font.ok ? (float)font.f.pointSize : 72.0f);
}

static int Letter(const char* s, const int flags)
{
	int c = (unsigned char)*s;
	if (flags & TX_UPPER && (c >= 'a' && c <= 'z' || c >= 0xe0 && c <= 0xfe && c != 0xf7))
	{
		c -= 32;
	}
	return c;
}

// Chinese and the others: how many bytes from here on are all two byte letters or all single ones. The single ones use the menu's own font
static int Run(const char* s, const int n)
{
	int i = 0;
	if (*s & 0x80)
	{
		while (i + 1 < n && s[i] & 0x80 && s[i + 1])
		{
			i += 2;
		}
		return i ? i : 1;
	}
	while (i < n && s[i] && !(s[i] & 0x80))
	{
		i++;
	}
	return i;
}

static float TextWidthN(const char* s, int n, const float px, const int flags)
{
	float w = 0;
	if (Engine(s, n))
	{
		char part[1024];
		int run;
		if (wide && font.ok && (run = Run(s, n)) < n && s[run])
		{
			for (; n > 0 && *s; s += run, n -= run)
			{
				run = Run(s, n);
				w += TextWidthN(s, run, px, flags);
			}
			return w;
		}
		Q_strncpyz(part, s, n + 1 < (int)sizeof part ? n + 1 : (int)sizeof part);
#ifdef SP_GAME
		return (float)DC->textWidth(part, EngineScale(px), font.engine);
#else
		return trap->ext.R_Font_StrLenPixels(part, font.engine, EngineScale(px)); // textWidth takes the number of a menu font here
#endif
	}
	for (; *s && n > 0; s++, n--)
	{
		if (*s == '^' && n > 1 && s[1] >= '0' && s[1] <= '9')
		{
			s++;
			n--;
			continue;
		}
		w += font.f.letters[Letter(s, flags)].horizAdvance;
	}
	return w * FX(px);
}

static float TextWidth(const char* s, const float px, const int flags)
{
	return TextWidthN(s, 4096, px, flags);
}

// yc: middle of the capital letters
static void TextN(float x, const float yc, const float px, const float* c, const float alpha, const char* s, int n, const int flags)
{
	const float sx = FX(px), sy = FY(px);
	float base;

	if (dry || !*s || n <= 0)
	{
		return;
	}
	if (flags & 3)
	{
		const float w = TextWidthN(s, n, px, flags);
		x -= (flags & 3) == TX_CENTER ? w * .5f : w;
	}
	if (Engine(s, n))
	{
		char part[1024];
		const float top = yc - PY(px) * (wide ? .42f : .62f);
		int run;
		if (wide && font.ok && (run = Run(s, n)) < n && s[run])
		{
			for (; n > 0 && *s; s += run, n -= run)
			{
				run = Run(s, n);
				TextN(x, yc, px, c, alpha, s, run, flags & ~3);
				x += TextWidthN(s, run, px, flags);
			}
			return;
		}
		if (clipping && (yc - PY(px) * .45f < clipTop || yc + PY(px) * .45f > clipBottom))
		{
			return;
		}
		Q_strncpyz(part, s, n + 1 < (int)sizeof part ? n + 1 : (int)sizeof part);
		Color(c, alpha);
		Room((int)strlen(part) + 1);
		{
			quad_t* q = &rec.quads[rec.numQuads++];
			q->x = x;
			q->y = top;
			q->s1 = EngineScale(px);
			q->s2 = flags & TX_SHADOW ? 1.0f : 0;
			q->shader = -1;
			q->color = (short)(rec.numColors - 1);
			q->text = (short)rec.numText;
			strcpy(rec.text + rec.numText, part);
			rec.numText += (int)strlen(part) + 1;
		}
		return;
	}
	if (flags & TX_SHADOW)
	{
		static const col_t black = { 0, 0, 0, .65f };
		TextN(x + PX(px) * .07f, yc + PY(px) * .1f, px, black, alpha, s, n, flags & ~(TX_SHADOW | 3));
	}
	Color(c, alpha);
	base = yc + font.cap * sy * .5f;
	{
		const sized_t* f = Sized(px);
		if (f)
		{
			const float ux = PXx / pixel, uy = PXy / pixel, step = (float)f->phases, adv = f->size * (4.0f / 3.0f) / FONT_EM;
			const float line = floorf(base / uy + .5f);
			float pen = x / ux;
			for (; *s && n > 0; s++, n--)
			{
				int c1, at, part;
				if (*s == '^' && n > 1 && s[1] >= '0' && s[1] <= '9')
				{
					s++;
					n--;
					continue;
				}
				c1 = Letter(s, flags);
				at = (int)floorf(pen * step + .5f);
				part = at % f->phases;
				if (part < 0)
				{
					part += f->phases;
				}
				at = (at - part) / f->phases;
				if (f->letters[part][c1].w)
				{
					const int lx = f->letters[part][c1].x, ly = f->letters[part][c1].y, w = f->letters[part][c1].w, h = f->letters[part][c1].h;
					Quad((at + f->letters[part][c1].left) * ux, (line - f->letters[part][c1].top) * uy, w * ux, h * uy,
						(float)lx / f->width, (float)ly / f->height, (float)(lx + w) / f->width, (float)(ly + h) / f->height, f->shader);
				}
				pen += font.f.letters[c1].horizAdvance * adv;
			}
			return;
		}
	}
	for (; *s && n > 0; s++, n--)
	{
		const letter_t* l;
		if (*s == '^' && n > 1 && s[1] >= '0' && s[1] <= '9')
		{
			s++;
			n--;
			continue;
		}
		l = &font.f.letters[Letter(s, flags)];
		if (l->width)
		{
			Quad(x + l->horizOffset * sx, base - l->baseline * sy, l->width * sx, l->height * sy, l->s, l->t, l->s2, l->t2, font.shader);
		}
		x += l->horizAdvance * sx;
	}
}

static void Text(const float x, const float yc, const float px, const float* c, const float alpha, const char* s, const int flags)
{
	TextN(x, yc, px, c, alpha, s, 4096, flags);
}

// smaller when there is not enough room
static float FitSize(const char* s, const float px, const float room, const int flags)
{
	const float w = TextWidth(s, px, flags);
	return w > room && w > 0 ? (px * room / w > px * .6f ? px * room / w : px * .6f) : px;
}

static void TextFit(const float x, const float yc, const float px, const float room, const float* c, const float alpha, const char* s, const int flags)
{
	Text(x, yc, FitSize(s, px, room, flags), c, alpha, s, flags);
}

// text in several lines. Returns its height. y: top edge
static float Wrapped(const float x, const float y, const float room, const float px, const float line, const float* c, const float alpha, const char* s, const int flags)
{
	float top = y;
	const float lh = PY(px * line);

	while (*s)
	{
		int n = 0, good = 0, i = 0;
		const float unit = wide && Engine(s, 4096) ? TextWidthN(s, 2, px, flags) : 0;
		float w = 0;
		while (s[i] && s[i] != '\n')
		{
			int len = 1;
			if (wide && s[i] & 0x80 && s[i + 1])
			{
				len = 2;
				w += unit > 0 ? unit : PX(px);
			}
			else if (font.ok)
			{
				w += font.f.letters[(unsigned char)s[i]].horizAdvance * FX(px);
			}
			else
			{
				w += PX(px) * .5f;
			}
			if (w > room && good > 0)
			{
				break;
			}
			i += len;
			if (s[i] == ' ' || !s[i] || s[i] == '\n' || len == 2 || wide && s[i] & 0x80)
			{
				good = i;
			}
		}
		n = !s[i] || s[i] == '\n' ? i : good > 0 ? good : i;
		if (n < 1)
		{
			n = 1;
		}
		TextN(flags & TX_CENTER ? x + room * .5f : x, top + lh * .5f, px, c, alpha, s, n, flags);
		top += lh;
		s += n;
		while (*s == ' ' || *s == '\n')
		{
			s++;
		}
	}
	return top - y;
}

/* ---------------------------------------------------------------- places one can click */

static void AddHit(const float x, float y, const float w, float h, const int kind, itemDef_t* item, const int param)
{
	hit_t* hit;
	if (dry || st.numHits == MAX_HITS)
	{
		return;
	}
	if (clipping)
	{
		if (y < clipTop)
		{
			h -= clipTop - y;
			y = clipTop;
		}
		if (y + h > clipBottom)
		{
			h = clipBottom - y;
		}
		if (h <= 0)
		{
			return;
		}
	}
	hit = &st.hits[st.numHits++];
	hit->x0 = x;
	hit->y0 = y;
	hit->x1 = x + w;
	hit->y1 = y + h;
	hit->kind = kind;
	hit->item = item;
	hit->param = param;
}

static const hit_t* HitAt(const float x, const float y)
{
	int i;
	for (i = st.numHits - 1; i >= 0; i--)
	{
		if (x >= st.hits[i].x0 && x < st.hits[i].x1 && y >= st.hits[i].y0 && y < st.hits[i].y1)
		{
			return &st.hits[i];
		}
	}
	return NULL;
}

static qboolean Over(const int kind, const itemDef_t* item, const int param)
{
	return !st.keys && st.hoverKind == kind && st.hoverItem == item && st.hoverParam == param ? qtrue : qfalse;
}

/* ---------------------------------------------------------------- settings: values */

// the value a setting has or will have after the video restart
static const char* Get(const char* cvar)
{
	static char ring[16][256];
	static int at = 0;
	char* out;
	int i;

	for (i = 0; i < st.numPending; i++)
	{
		if (!Q_stricmp(st.pending[i].cvar, cvar))
		{
			return st.pending[i].value;
		}
	}
	out = ring[at++ & 15];
	out[0] = 0;
	// names that are not cvars
	if (!Q_stricmpn(cvar, "settings_", 9))
	{
		Com_sprintf(out, sizeof ring[0], "%d", !Q_stricmp(cvar, "settings_undo") ? st.numHistory > 0
			: !Q_stricmp(cvar, "settings_pending") ? st.numPending > 0 : !Q_stricmp(cvar, "settings_search") ? st.search[0] != 0 : 0);
		return out;
	}
	DC->getCVarString(cvar, out, sizeof ring[0]);
	return out;
}

// the value of a setting. The game makes some cvars only with its first level (or never with this renderer): then its default counts
static const char* Value(const itemDef_t* item)
{
	const char* v = Get(item->cvar);
	return *v || !SET(item) || !SET(item)->defval ? v : SET(item)->defval;
}

static const char* GetOr(const char* cvar)
{
	const char* v = Get(cvar);
	const itemDef_t* item = *v ? NULL : FindSetting(cvar);
	return item && SET(item)->defval ? SET(item)->defval : v;
}

static int Renderer(void)
{
	const char* r = Get("cl_renderer");
	return strstr(r, "rend2") ? 2 : strstr(r, "RendMD") ? 3 : 1;
}

static int Choices(const itemDef_t* item)
{
	return item->type == ITEM_TYPE_YESNO ? 2 : item->type == ITEM_TYPE_MULTI && MULTI(item) ? MULTI(item)->count : 0;
}

static const char* ChoiceValue(const itemDef_t* item, const int i)
{
	static char ring[8][32];
	static int at = 0;
	char* out;
	if (item->type == ITEM_TYPE_YESNO)
	{
		return (i != 0) != (item->invertYesNo != 0) ? "1" : "0";
	}
	if (MULTI(item)->strDef)
	{
		return MULTI(item)->cvarStr[i];
	}
	out = ring[at++ & 7];
	Com_sprintf(out, sizeof ring[0], "%g", MULTI(item)->cvarValue[i]);
	return out;
}

static const char* ChoiceName(const itemDef_t* item, const int i)
{
	if (item->type == ITEM_TYPE_YESNO)
	{
		return Tr(i ? "@MENUS_YES_ON" : "@MENUS_NO_OFF");
	}
	return Tr(MULTI(item)->cvarList[i]);
}

static qboolean IsSwitch(const itemDef_t* item)
{
	return item->type == ITEM_TYPE_YESNO || item->type == ITEM_TYPE_MULTI && SET(item) && SET(item)->toggle && Choices(item) == 2 ? qtrue : qfalse;
}

static const char* SwitchName(const itemDef_t* item, const int i)
{
	return item->type == ITEM_TYPE_YESNO ? (i ? TR("ON") : TR("OFF")) : ChoiceName(item, i);
}

static int ChoiceOf(const itemDef_t* item, const char* value)
{
	int i;
	const int n = Choices(item);
	for (i = 0; i < n; i++)
	{
		if (Same(ChoiceValue(item, i), value))
		{
			return i;
		}
	}
	return -1;
}

static qboolean IsSlider(const itemDef_t* item)
{
	return item->type == ITEM_TYPE_SLIDER ? qtrue : qfalse;
}

static qboolean IsNumberField(const itemDef_t* item)
{
	return item->type == ITEM_TYPE_NUMERICFIELD ? qtrue : qfalse;
}

static qboolean IsSetting(const itemDef_t* item)
{
	return item->cvar && SET(item) && (item->type == ITEM_TYPE_YESNO || item->type == ITEM_TYPE_MULTI || IsSlider(item) || IsNumberField(item)) ? qtrue : qfalse;
}

static float Step(const itemDef_t* item)
{
	return SET(item)->step > 0 ? SET(item)->step : 1;
}

// the number as the player sees it
static const char* Shown(const itemDef_t* item, const char* value)
{
	static char ring[8][64];
	static int at = 0;
	char* out = ring[at++ & 7];
	const float factor = SET(item)->factor > 0 ? SET(item)->factor : 1;
	const float step = Step(item) * factor;
	const float v = (float)atof(value) * factor;
	const int digits = step >= .999f ? 0 : step >= .0999f ? 1 : step >= .00999f ? 2 : 3;
	char* dot;

	Com_sprintf(out, sizeof ring[0], "%.*f", digits, v);
	dot = strchr(out, '.');
	if (dot)
	{
		char* end = out + strlen(out) - 1; // 0.50 -> 0.5
		while (end > dot && *end == '0')
		{
			*end-- = 0;
		}
		if (end == dot)
		{
			*end = 0;
		}
	}
	if (!strcmp(out, "-0"))
	{
		strcpy(out, "0");
	}
	return out;
}

static const char* ValueName(const itemDef_t* item, const char* value)
{
	if (IsSlider(item) || IsNumberField(item))
	{
		static char ring[4][64];
		static int at = 0;
		char* out = ring[at++ & 3];
		const char* unit = SET(item)->unit ? SET(item)->unit : "";
		Com_sprintf(out, sizeof ring[0], "%s%s%s", Shown(item, value), *unit && *unit != '%' && *unit != 'x' ? " " : "", unit);
		return out;
	}
	{
		const int i = ChoiceOf(item, value);
		return i < 0 ? value : IsSwitch(item) ? SwitchName(item, i) : ChoiceName(item, i);
	}
}

static const char* Default(const itemDef_t* item)
{
	return SET(item)->defval;
}

static qboolean Changed(const itemDef_t* item)
{
	const char* d = Default(item);
	return d && !Same(Value(item), d) ? qtrue : qfalse;
}

typedef struct block_s
{
	const char* text;
	const char* cvar;
	char value[64];
} block_t;

// why a setting does nothing now
static qboolean Blocked(const itemDef_t* item, block_t* why)
{
	static const char* const names[4] = { "", "Vanilla", "Rend2", "RendMD" };
	const settingDef_t* s = SET(item);

	if (!s)
	{
		return qfalse;
	}
	if (s->renderer && s->renderer != Renderer())
	{
		if (why)
		{
			why->text = Fill(TR("ONLY_RENDERER"), names[s->renderer]);
			why->cvar = NULL;
		}
		return qtrue;
	}
	if (s->needCvar && !OneOf(GetOr(s->needCvar), s->needVals))
	{
		if (why)
		{
			int n = 0;
			why->text = Tr(s->needText);
			why->cvar = s->needCvar;
			while (s->needVals[n] && s->needVals[n] != ' ' && n < (int)sizeof why->value - 1)
			{
				why->value[n] = s->needVals[n];
				n++;
			}
			why->value[n] = 0;
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean ShownNow(const itemDef_t* item)
{
	const settingDef_t* s = SET(item);
	if (!(item->window.flags & WINDOW_VISIBLE) && !(s && s->row))
	{
		return qfalse;
	}
	return !s || !s->showCvar || OneOf(GetOr(s->showCvar), s->showVals) ? qtrue : qfalse;
}

static itemDef_t* FindSetting(const char* cvar)
{
	int m, i;
	for (m = 0; m < menuCount; m++)
	{
		if (!Menus[m].settings)
		{
			continue;
		}
		for (i = 0; i < Menus[m].itemCount; i++)
		{
			itemDef_t* item = Menus[m].items[i];
			if (item->cvar && SET(item) && SET(item)->row && IsSetting(item) && !Q_stricmp(item->cvar, cvar))
			{
				return item;
			}
		}
	}
	return NULL;
}

static void Sound(const qboolean click)
{
	static sfxHandle_t sfx = 0;
	if (click)
	{
#ifdef SP_GAME
		sfx = DC->registerSound("sound/interface/button1.wav", qfalse);
#else
		sfx = DC->registerSound("sound/interface/button1.wav");
#endif
		DC->startLocalSound(sfx, CHAN_LOCAL_SOUND);
	}
	else if (DC->Assets.itemFocusSound)
	{
		DC->startLocalSound(DC->Assets.itemFocusSound, CHAN_LOCAL_SOUND);
	}
}

// what else has to happen when a setting changes
static void SideEffects(itemDef_t* item, const char* value)
{
	const settingDef_t* s = SET(item);
	const int choice = ChoiceOf(item, value);
	if (choice >= 0 && choice < s->numExec && s->exec[choice][0])
	{
		char command[256];
		Com_sprintf(command, sizeof command, "%s\n", s->exec[choice]);
		DC->executeText(EXEC_APPEND, command);
	}
	if (item->action)
	{
		Item_RunScript(item, item->action);
	}
}

// write a value. group: changes with the same number are undone together, 0 = not for Undo
static void Put(const char* cvar, const char* value, const int group)
{
	itemDef_t* item = FindSetting(cvar);
	char old[256];
	int i;

	if (!Q_stricmpn(cvar, "ui_settings", 11)) // the tabs
	{
		DC->setCVar(cvar, value);
		return;
	}

	Q_strncpyz(old, GetOr(cvar), sizeof old);
	if (Same(old, value))
	{
		return;
	}
	if (group)
	{
		if (st.numHistory == MAX_HISTORY)
		{
			memmove(st.history, st.history + 1, sizeof st.history - sizeof st.history[0]);
			st.numHistory--;
		}
		Q_strncpyz(st.history[st.numHistory].cvar, cvar, sizeof st.history[0].cvar);
		Q_strncpyz(st.history[st.numHistory].value, old, sizeof st.history[0].value);
		st.history[st.numHistory++].group = group;
	}
	st.changedTime = 0;

	if (item && SET(item)->restart)
	{
		char now[256];
		for (i = 0; i < st.numPending; i++)
		{
			if (!Q_stricmp(st.pending[i].cvar, cvar))
			{
				break;
			}
		}
		DC->getCVarString(cvar, now, sizeof now);
		if (Same(now, value)) // as it was: nothing waits any more
		{
			if (i < st.numPending)
			{
				st.pending[i] = st.pending[--st.numPending];
			}
			return;
		}
		if (i == st.numPending)
		{
			if (st.numPending == MAX_PENDING)
			{
				return;
			}
			Q_strncpyz(st.pending[i].cvar, cvar, sizeof st.pending[0].cvar);
			st.numPending++;
		}
		Q_strncpyz(st.pending[i].value, value, sizeof st.pending[0].value);
		return;
	}

	DC->setCVar(cvar, value);
	if (item)
	{
		SideEffects(item, value);
	}
}

static void PutItem(const itemDef_t* item, const char* value)
{
	if (!Blocked(item, NULL))
	{
		Put(item->cvar, value, ++st.group);
	}
}

static const char* Clamped(const itemDef_t* item, float v)
{
	static char out[32];
	const editFieldDef_t* e = EDIT(item);
	if (v < e->minVal)
	{
		v = e->minVal;
	}
	if (v > e->maxVal)
	{
		v = e->maxVal;
	}
	v = floorf(v * 100000.0f + .5f) / 100000.0f;
	Com_sprintf(out, sizeof out, "%g", v);
	return out;
}

static void StepBy(const itemDef_t* item, const int dir)
{
	if (Blocked(item, NULL))
	{
		return;
	}
	if (IsSlider(item) || IsNumberField(item))
	{
		const float step = Step(item);
		const float v = (float)atof(Value(item)) + dir * step;
		PutItem(item, Clamped(item, floorf(v / step + .5f) * step));
	}
	else
	{
		const int n = Choices(item);
		int i = ChoiceOf(item, Value(item));
		if (IsSwitch(item))
		{
			i = i == 1 ? 0 : 1;
		}
		else
		{
			i = i < 0 ? 0 : i + dir;
			i = i < 0 ? 0 : i >= n ? n - 1 : i;
		}
		if (n)
		{
			PutItem(item, ChoiceValue(item, i));
		}
	}
}

static void Undo(void)
{
	int group;
	if (!st.numHistory)
	{
		return;
	}
	group = st.history[st.numHistory - 1].group;
	while (st.numHistory && st.history[st.numHistory - 1].group == group)
	{
		const change_t c = st.history[--st.numHistory];
		Put(c.cvar, c.value, 0);
	}
}

static void ResetMenu(const menuDef_t* menu)
{
	int i;
	const qboolean everything = menu->settings->changedPage;
	int m;
	const int group = ++st.group;
	for (m = 0; m < menuCount; m++)
	{
		if (!Menus[m].settings || !everything && &Menus[m] != menu)
		{
			continue;
		}
		for (i = 0; i < Menus[m].itemCount; i++)
		{
			const itemDef_t* item = Menus[m].items[i];
			if (!IsSetting(item) || !SET(item)->row || !SET(item)->defval || SET(item)->cards || !everything && SET(item)->renderer && SET(item)->renderer != Renderer())
			{
				continue;
			}
			if (Changed(item))
			{
				Put(item->cvar, Default(item), group);
			}
		}
	}
}

/* ---------------------------------------------------------------- presets */

// goes through "cvar value cvar value". write: set them. Returns whether all of them have the value
static qboolean Preset(const char* list, const qboolean write, const int group)
{
	char word[2][80];
	int k = 0;
	qboolean same = qtrue;
	while (*list)
	{
		int n = 0;
		while (*list == ' ')
		{
			list++;
		}
		while (*list && *list != ' ')
		{
			if (n < 79)
			{
				word[k][n++] = *list;
			}
			list++;
		}
		word[k][n] = 0;
		if (!n)
		{
			break;
		}
		k ^= 1;
		if (!k)
		{
			if (write)
			{
				Put(word[0], word[1], group);
			}
			else if (!Same(GetOr(word[0]), word[1]))
			{
				same = qfalse;
				break;
			}
		}
	}
	return same;
}

/* ---------------------------------------------------------------- video restart */

static void RunScript(const char* script)
{
	static itemDef_t* item = NULL;
	(void)item;
#ifdef SP_GAME
	itemDef_t it;
	it.parent = st.menu;
	it.window.flags = 0;
#else
	itemDef_t it = { 0 };
	it.parent = st.menu;
#endif
	Item_RunScript(&it, script);
}

static qboolean InGame(void)
{
	int i;
	for (i = 0; i < menuCount; i++)
	{
		if (Menus[i].window.name && !Q_stricmp(Menus[i].window.name, "main2Menu"))
		{
			return qfalse;
		}
	}
	return qtrue;
}

static void Apply(void)
{
	static const char* const screen[] = { "ui_r_mode", "r_customWidth", "r_customHeight", "ui_r_fullscreen", "cl_renderer", "ui_r_colorbits" };
	char old[900];
	char value[256];
	int i;
	size_t k;

	// what decides whether there is a picture at all: ask afterwards, and go back without an answer
	old[0] = 0;
	for (i = 0; i < st.numPending; i++)
	{
		for (k = 0; k < sizeof screen / sizeof screen[0]; k++)
		{
			if (!Q_stricmp(st.pending[i].cvar, screen[k]))
			{
				DC->getCVarString(screen[k], value, sizeof value);
				Q_strcat(old, sizeof old, va("%s %s ", !Q_stricmpn(screen[k], "ui_", 3) ? screen[k] + 3 : screen[k], value));
			}
		}
	}
	DC->setCVar("ui_settingsKeep", old);
	DC->setCVar("ui_settingsReturn", st.menu && st.menu->window.name ? st.menu->window.name : "");

	for (i = 0; i < st.numPending; i++)
	{
		itemDef_t* item = FindSetting(st.pending[i].cvar);
		DC->setCVar(st.pending[i].cvar, st.pending[i].value);
		if (item)
		{
			SideEffects(item, st.pending[i].value);
		}
	}
	st.restartTime = DC->realTime + 1;
	st.numPending = 0;
	st.numHistory = 0;

	// "updatevideosetup" writes all ui_ copies back: two of them have a page where the cvar itself is set
	DC->getCVarString("cg_shadows", value, sizeof value);
	DC->setCVar("ui_cg_shadows", value);
	DC->getCVarString("r_fastSky", value, sizeof value);
	DC->setCVar("ui_r_fastSky", value);
	RunScript("uiScript updatevideosetup");
}

// the old picture again
static void GoBack(void)
{
	char list[900], word[2][80];
	const char* p = list;
	int k = 0;

	st.keepUntil = 0;
	DC->getCVarString("ui_settingsKeep", list, sizeof list);
	DC->setCVar("ui_settingsKeep", "");
	while (*p)
	{
		int n = 0;
		while (*p == ' ')
		{
			p++;
		}
		while (*p && *p != ' ')
		{
			if (n < 79)
			{
				word[k][n++] = *p;
			}
			p++;
		}
		word[k][n] = 0;
		if (!n)
		{
			break;
		}
		k ^= 1;
		if (!k)
		{
			DC->setCVar(word[0], word[1]);
		}
	}
	DC->setCVar("ui_settingsReturn", st.lastPage);
	st.restartTime = DC->realTime + 1;
	DC->executeText(EXEC_APPEND, "vid_restart\n");
}

static void Leave(void)
{
	static const char* const pause[] = { "ingameMainMenu", "ingame", "ingameMenu" };
	const char* to = "main2Menu";
	size_t i;

	st.nav = qfalse;
	st.search[0] = 0;
	if (InGame())
	{
		int m;
		for (i = 0; i < sizeof pause / sizeof pause[0]; i++)
		{
			for (m = 0; m < menuCount; m++)
			{
				if (Menus[m].window.name && !Q_stricmp(Menus[m].window.name, pause[i]))
				{
					to = pause[i];
					i = sizeof pause / sizeof pause[0] - 1;
					break;
				}
			}
		}
	}
	DC->setCVar("ui_settingsReturn", "");
	RunScript("play \"sound/interface/esc.wav\"");
	RunScript(va("close all ; open %s", to));
}

/* ---------------------------------------------------------------- keys */

#define NUM_KEYS 512
static char keyCommand[NUM_KEYS][64];
static qboolean keysRead;

static void ReadKeys(void)
{
	int k;
	if (keysRead)
	{
		return;
	}
	keysRead = qtrue;
	for (k = 0; k < NUM_KEYS; k++)
	{
		keyCommand[k][0] = 0;
		if (k < MAX_KEYS)
		{
			char b[256];
			b[0] = 0;
			DC->getBindingBuf(k, b, sizeof b);
			Q_strncpyz(keyCommand[k], b, sizeof keyCommand[0]);
		}
	}
}

static qboolean IsPadKey(const int k)
{
	return k >= A_PAD0_A && k <= A_PAD0_RIGHTTRIGGER || k >= A_JOY0 && k <= A_JOY31 ? qtrue : qfalse;
}

// the n-th key of a command, -1 = none
static int KeyOf(const char* command, int slot, const qboolean pad)
{
	int k;
	ReadKeys();
	for (k = 0; k < NUM_KEYS; k++)
	{
		if (keyCommand[k][0] && !Q_stricmp(keyCommand[k], command) && IsPadKey(k) == pad && slot-- == 0)
		{
			return k;
		}
	}
	return -1;
}

static const char* KeyName(const int k)
{
	static char ring[8][64];
	static int at = 0;
	static const char* const nice[][2] = { { "MWHEELUP", "Wheel Up" }, { "MWHEELDOWN", "Wheel Down" }, { "CTRL", "Ctrl" }, { "SHIFT", "Shift" },
		{ "ALT", "Alt" }, { "SPACE", "Space" }, { "ENTER", "Enter" }, { "TAB", "Tab" }, { "PGUP", "Page Up" }, { "PGDN", "Page Down" }, { "END", "End" },
		{ "HOME", "Home" }, { "INS", "Insert" }, { "DEL", "Delete" }, { "UPARROW", "Up" }, { "DOWNARROW", "Down" }, { "LEFTARROW", "Left" },
		{ "RIGHTARROW", "Right" }, { "BACKSPACE", "Back" }, { "ESCAPE", "Esc" }, { "MOUSE1", "Mouse 1" }, { "MOUSE2", "Mouse 2" }, { "MOUSE3", "Mouse 3" },
		{ "MOUSE4", "Mouse 4" }, { "MOUSE5", "Mouse 5" } };
	char* out = ring[at++ & 7];
	size_t i;
	out[0] = 0;
	DC->keynumToStringBuf(k, out, sizeof ring[0]);
	for (i = 0; i < sizeof nice / sizeof nice[0]; i++)
	{
		if (!Q_stricmp(nice[i][0], out))
		{
			Q_strncpyz(out, nice[i][1], sizeof ring[0]);
			return out;
		}
	}
	if (out[0] && !out[1] && out[0] >= 'a' && out[0] <= 'z')
	{
		out[0] -= 32;
	}
	return out;
}

static void BindKey(const itemDef_t* item, const int slot, const int key)
{
	const qboolean pad = SET(item) && SET(item)->pad ? qtrue : qfalse;
	const int old = KeyOf(item->cvar, slot, pad);
	if (old >= 0)
	{
		DC->setBinding(old, "");
	}
	if (key >= 0)
	{
		DC->setBinding(key, item->cvar); // what this key did before is gone, as in the old menu
	}
	keysRead = qfalse;
#ifdef SP_GAME
	Controls_GetConfig();
#else
	Controls_GetConfig();
#endif
}

/* ---------------------------------------------------------------- the rows of the list */

static qboolean Contains(const char* text, const char* word)
{
	const size_t n = strlen(word);
	for (; *text; text++)
	{
		if (!Q_stricmpn(text, word, (int)n))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean Found(const itemDef_t* item, const menuDef_t* menu)
{
	char words[64];
	char* w = words;
	Q_strncpyz(words, st.search, sizeof words);
	while (*w)
	{
		char* end = strchr(w, ' ');
		if (end)
		{
			*end = 0;
		}
		if (*w)
		{
			qboolean hit = Contains(Tr(item->text), w) || Contains(Tr(item->descText), w) || Contains(item->cvar, w) || Contains(Tr(menu->settings->title), w) ? qtrue : qfalse;
			int i;
			for (i = 0; !hit && item->type == ITEM_TYPE_MULTI && i < Choices(item); i++)
			{
				hit = Contains(ChoiceName(item, i), w);
			}
			if (!hit)
			{
				return qfalse;
			}
		}
		if (!end)
		{
			break;
		}
		w = end + 1;
	}
	return qtrue;
}

static row_t* AddRow(const int kind, itemDef_t* item, const char* text, const float h, menuDef_t* from)
{
	row_t* r;
	if (st.numRows == MAX_ROWS)
	{
		return NULL;
	}
	r = &st.rows[st.numRows++];
	r->kind = kind;
	r->item = item;
	r->text = text;
	r->from = from;
	r->h = h;
	r->y = 0;
	return r;
}

static int RowKind(const itemDef_t* item)
{
	const settingDef_t* s = SET(item);
	const char* name = item->window.name ? item->window.name : "";
	if (s->numPresets)
	{
		return ROW_PRESET;
	}
	if (!Q_stricmp(name, "tabs"))
	{
		return ROW_TABS;
	}
	if (!Q_stricmp(name, "controller"))
	{
		return ROW_PICTURE;
	}
	if (!Q_stricmp(name, "keynote"))
	{
		return ROW_NOTE;
	}
	if (s->cards)
	{
		return ROW_CARDS;
	}
	if (item->type == ITEM_TYPE_BIND)
	{
		return ROW_BIND;
	}
	if (IsSetting(item))
	{
		return ROW_SET;
	}
	return ROW_HEAD;
}

static float PresetHeight(const itemDef_t* item, const float w)
{
	const qboolean was = dry;
	float h;
	dry = qtrue;
	h = PY(17 + 52 + 10 + 12) + (item->descText ? Wrapped(0, 0, w - PX(38), 19.2f, 1.4f, cInk3, 1, Tr(item->descText), 0) : 0);
	dry = was;
	return h;
}

static const char* KeyNote(const menuDef_t* menu, const itemDef_t* item, itemDef_t** first);

static void BuildRows(menuDef_t* menu)
{
	const float setH = PY(60.6f);
	const float w = menu->settings->list.w;
	int i, m;
	row_t* head = NULL;
	float y = 0;

	st.numRows = 0;

	if (st.search[0] || menu->settings->changedPage)
	{
		for (m = 0; m < menuCount; m++)
		{
			if (!Menus[m].settings || Menus[m].settings->changedPage)
			{
				continue;
			}
			head = NULL;
			for (i = 0; i < Menus[m].itemCount; i++)
			{
				itemDef_t* item = Menus[m].items[i];
				const settingDef_t* s = SET(item);
				if (!s || !s->row || !item->cvar || !Q_stricmpn(item->cvar, "ui_settings", 11) || !IsSetting(item) && !(st.search[0] && item->type == ITEM_TYPE_BIND && !s->pad))
				{
					continue;
				}
				if (st.search[0] ? !Found(item, &Menus[m]) : !Changed(item))
				{
					continue;
				}
				if (s->showCvar && Q_stricmpn(s->showCvar, "ui_settings", 11) && !OneOf(GetOr(s->showCvar), s->showVals))
				{
					continue;
				}
				if (!head)
				{
					head = AddRow(ROW_HEAD, NULL, Menus[m].settings->title, PY(st.numRows ? 56 : 39), &Menus[m]);
				}
				AddRow(item->type == ITEM_TYPE_BIND ? ROW_BIND : ROW_SET, item, NULL, setH, &Menus[m]);
			}
		}
		if (!st.numRows)
		{
			AddRow(ROW_TEXT, NULL, st.search[0] ? "@MD_SETTINGS_NOTHING" : "@MD_SETTINGS_ALL_DEFAULT", PY(80), menu);
		}
	}
	else
	{
		int hidden = 0;
		for (i = 0; i < menu->itemCount; i++)
		{
			itemDef_t* item = menu->items[i];
			const settingDef_t* s = SET(item);
			int kind;
			if (!s || !s->row || !ShownNow(item) || s->renderer && s->renderer != Renderer())
			{
				continue;
			}
			if (s->advanced)
			{
				hidden++;
				if (!menu->settings->advanced)
				{
					continue;
				}
			}
			kind = RowKind(item);
			if (kind == ROW_HEAD)
			{
				// a headline without anything below it goes away
				if (st.numRows && st.rows[st.numRows - 1].kind == ROW_HEAD)
				{
					st.numRows--;
				}
				AddRow(kind, item, item->text, PY(st.numRows ? 56 : 39), menu);
				continue;
			}
			if (kind == ROW_NOTE && !KeyNote(menu, item, NULL))
			{
				continue;
			}
			AddRow(kind, item, NULL, kind == ROW_SET || kind == ROW_BIND ? setH : kind == ROW_PRESET ? PresetHeight(item, w) + PY(12)
				: kind == ROW_CARDS ? PY(194) : kind == ROW_NOTE ? PY(92) : kind == ROW_TABS ? PY(63) : PY(303), menu);
		}
		if (st.numRows && st.rows[st.numRows - 1].kind == ROW_HEAD)
		{
			st.numRows--;
		}
		if (hidden)
		{
			AddRow(ROW_MORE, NULL, NULL, PY(96), menu)->from = menu;
		}
	}
	for (i = 0; i < st.numRows; i++)
	{
		st.rows[i].y = y;
		y += st.rows[i].h;
	}
	st.listHeight = y + PY(23);
}

static qboolean Selectable(const row_t* r)
{
	return r->kind == ROW_SET || r->kind == ROW_CARDS || r->kind == ROW_BIND || r->kind == ROW_TABS || r->kind == ROW_PICTURE ? qtrue : qfalse;
}

static int RowOf(const itemDef_t* item)
{
	int i;
	for (i = 0; i < st.numRows; i++)
	{
		if (st.rows[i].item == item && item)
		{
			return i;
		}
	}
	return -1;
}

static void ShowRow(const menuDef_t* menu, const int i)
{
	settingsMenu_t* s = menu->settings;
	const float view = s->list.h;
	float top = st.rows[i].y, bottom = st.rows[i].y + st.rows[i].h + PY(10);
	if (i > 0 && st.rows[i - 1].kind == ROW_HEAD)
	{
		top = st.rows[i - 1].y;
	}
	if (i <= 1)
	{
		top = 0;
	}
	if (st.numPending)
	{
		bottom += PY(100); // the bar with "Restart video now"
	}
	if (top < s->scrollTo)
	{
		s->scrollTo = top;
	}
	else if (bottom > s->scrollTo + view)
	{
		s->scrollTo = bottom - view;
	}
}

static void Select(const menuDef_t* menu, itemDef_t* item, const qboolean show)
{
	settingsMenu_t* s = menu->settings;
	if (item && s->sel != item)
	{
		s->sel = item;
		st.infoScroll = 0;
		st.column = 0;
	}
	if (show)
	{
		const int i = RowOf(item);
		if (i >= 0)
		{
			ShowRow(menu, i);
		}
	}
}

static void MoveSel(const menuDef_t* menu, const int dir)
{
	int i = RowOf(menu->settings->sel);
	int k = i;
	do
	{
		k += dir;
	} while (k >= 0 && k < st.numRows && !Selectable(&st.rows[k]));
	if (k < 0 || k >= st.numRows)
	{
		if (dir < 0)
		{
			menu->settings->scrollTo = 0;
		}
		else
		{
			menu->settings->scrollTo = 99999;
		}
		return;
	}
	Select(menu, st.rows[k].item, qtrue);
	Sound(qfalse);
}

/* ---------------------------------------------------------------- controls */

// a small box one can press
static float Button(const float xRight, const float yc, const float h, const char* text, const qboolean gold, const int kind, itemDef_t* item, const int param, const float alpha)
{
	const float w = TextWidth(text, 19.2f, 0) + PX(42);
	const float x = xRight - w, y = yc - PY(h) * .5f;
	const qboolean over = Over(kind, item, param);
	if (gold)
	{
		Box(x, y, w, PY(h), 7.7f, 15, over ? cGold2 : cGold, alpha);
	}
	else
	{
		Frame(x, y, w, PY(h), 7.7f, over ? cGold : cLine, alpha);
	}
	Text(x + w * .5f, yc, 19.2f, gold ? cOn : over ? cGold2 : cInk2, alpha, text, TX_CENTER);
	AddHit(x, y, w, PY(h), kind, item, param);
	return w;
}

// buttons side by side. Returns the width. extra: one more that cannot be pressed ("Custom")
static float Segments(const float xRight, const float yc, const float h, const float pad, const char** names, const int n, const int on, const int kind, itemDef_t* item, const float alpha, const qboolean lastDead, const float room)
{
	float w[16], total = 0, x, px = 19.2f;
	const float y = yc - PY(h) * .5f;
	int i;
	const float gap = PX(pad * 2);

	for (i = 0; i < n && i < 16; i++)
	{
		total += w[i] = TextWidth(names[i], px, 0) + gap;
	}
	if (room > 0 && total > room)
	{
		const float k = (room - n * gap) / (total - n * gap);
		px *= k > .6f ? k : .6f;
		total = 0;
		for (i = 0; i < n && i < 16; i++)
		{
			total += w[i] = TextWidth(names[i], px, 0) + gap;
		}
	}
	x = xRight - total;
	Box(x, y, total, PY(h), 7.7f, 15, cBox, alpha);
	for (i = 0; i < n && i < 16; i++)
	{
		const qboolean dead = lastDead && i == n - 1 ? qtrue : qfalse;
		const qboolean over = !dead && Over(kind, item, i) ? qtrue : qfalse;
		const int mask = (i ? 0 : 9) | (i == n - 1 ? 6 : 0);
		if (i == on)
		{
			Box(x, y, w[i], PY(h), 7.7f, mask, cGold, alpha);
		}
		else if (over)
		{
			static const col_t c = { .11f, .141f, .176f, 1 };
			Box(x, y, w[i], PY(h), 7.7f, mask, c, alpha);
		}
		Text(x + w[i] * .5f, yc, px, i == on ? cOn : over ? cInk : cInk2, alpha, names[i], TX_CENTER);
		if (!dead)
		{
			AddHit(x, y, w[i], PY(h), kind, item, i);
		}
		x += w[i];
	}
	Frame(xRight - total, y, total, PY(h), 7.7f, cLine, alpha);
	return total;
}

// number or search field with the cursor
static void FieldText(const float xLeft, const float xRight, const float yc, const float px, const char* text, const qboolean right)
{
	const float w = TextWidth(text, px, 0);
	const float x = right ? xRight - w : xLeft;
	if (st.all && st.len)
	{
		static const col_t mark = { .937f, .698f, .369f, .45f };
		Bar(x - PX(2), yc - PY(px * .62f), w + PX(4), PY(px * 1.24f), mark, 1);
	}
	Text(x, yc, px, cInk, 1, text, 0);
	Until((DC->realTime / 400 + 1) * 400); // the cursor blinks
	if (DC->realTime / 400 & 1 && !st.all)
	{
		Bar(x + w + PX(1), yc - PY(px * .55f), PX(2), PY(px * 1.1f), cGold2, 1);
	}
}

// the control at the right end of a row. Returns its width
static float Control(itemDef_t* item, const float xRight, const float yc, const qboolean off)
{
	const char* v = Value(item);
	const float alpha = off ? .42f : 1;
	const float pickW = PX(384), h = PY(46);

	if (IsSwitch(item))
	{
		static const col_t dark = { .165f, .2f, .243f, 1 }, knob = { .667f, .71f, .757f, 1 };
		const qboolean on = ChoiceOf(item, v) == 1 ? qtrue : qfalse;
		const char* name = SwitchName(item, on ? 1 : 0);
		const float w = PX(67), x = xRight - w, y = yc - PY(34.5f) * .5f;
		Box(x, y, w, PY(34.5f), 17.25f, 15, on ? cGold : dark, alpha);
		if (!on)
		{
			Frame(x, y, w, PY(34.5f), 17.25f, cLine, alpha);
		}
		Dot(on ? xRight - PX(17.5f) : x + PX(17.5f), yc, 25, on ? cOn : knob, alpha);
		Text(x - PX(13.5f), yc, 19.2f, on ? cGold2 : cInk2, alpha, name, TX_RIGHT);
		if (!off)
		{
			AddHit(x - PX(20) - TextWidth(name, 19.2f, 0), yc - PY(24), xRight - x + PX(20) + TextWidth(name, 19.2f, 0), PY(48), HIT_TOGGLE, item, 0);
		}
		return w + PX(13.5f) + TextWidth(name, 19.2f, 0);
	}

	if (IsSlider(item) || IsNumberField(item))
	{
		const editFieldDef_t* e = EDIT(item);
		const float numW = PX(IsSlider(item) ? 123 : 154), nx = xRight - numW, ny = yc - PY(23);
		const qboolean editing = st.edit == item ? qtrue : qfalse;
		const char* unit = SET(item)->unit ? SET(item)->unit : "";
		const float ux = xRight - PX(12), unitW = *unit ? TextWidth(unit, 19.2f, 0) + PX(5) : 0;
		qboolean bad = qfalse;

		if (editing)
		{
			float n;
			const float f = SET(item)->factor > 0 ? SET(item)->factor : 1;
			bad = !IsNumber(st.buf, &n) || n / f < e->minVal - .0001f || n / f > e->maxVal + .0001f ? qtrue : qfalse;
		}
		Box(nx, ny, numW, h, 7.7f, 15, cBox, alpha);
		Frame(nx, ny, numW, h, 7.7f, bad ? cWarn : editing || Over(HIT_NUM, item, 0) ? cGold : cLine, alpha);
		if (*unit)
		{
			Text(ux, yc, 19.2f, cInk3, alpha, unit, TX_RIGHT);
		}
		if (editing)
		{
			FieldText(nx, ux - unitW, yc, 19.2f, st.buf, qtrue);
		}
		else
		{
			Text(ux - unitW, yc, 19.2f, cInk, alpha, Shown(item, v), TX_RIGHT);
		}
		if (!off)
		{
			AddHit(nx, ny, numW, h, HIT_NUM, item, 0);
		}
		if (IsSlider(item))
		{
			const float tw = pickW - numW - PX(15.4f), x = xRight - pickW;
			float part = e->maxVal > e->minVal ? ((float)atof(v) - e->minVal) / (e->maxVal - e->minVal) : 0;
			static const col_t track = { .196f, .235f, .282f, 1 };
			part = part < 0 ? 0 : part > 1 ? 1 : part;
			Box(x, yc - PY(3.85f), tw, PY(7.7f), 3.85f, 15, track, alpha);
			Box(x, yc - PY(3.85f), PX(11.5f) + (tw - PX(23)) * part, PY(7.7f), 3.85f, 15, cGold, alpha);
			Dot(x + PX(11.5f) + (tw - PX(23)) * part, yc, 23, cThumb, alpha);
			if (!off)
			{
				AddHit(x - PX(8), yc - PY(24), tw + PX(12), PY(48), HIT_SLIDER, item, 0);
			}
			return pickW;
		}
		return numW;
	}

	{
		const int n = Choices(item), on = ChoiceOf(item, v);
		int i;
		const char* names[3] = { 0 };
		float w = 0;

		for (i = 0; i < n && i < 3; i++)
		{
			names[i] = ChoiceName(item, i);
			w += TextWidth(names[i], 19.2f, 0) + PX(31);
		}
		if (n < 4 && w < pickW)
		{
			if (off)
			{
				const int old = st.numHits;
				w = Segments(xRight, yc, 46, 15.4f, names, n, on, HIT_CHOICE, item, alpha, qfalse, 0);
				st.numHits = old;
				return w;
			}
			return Segments(xRight, yc, 46, 15.4f, names, n, on, HIT_CHOICE, item, alpha, qfalse, 0);
		}
		// arrows left and right, a list in the middle
		{
			const float x = xRight - pickW, y = yc - PY(23), aw = PX(46);
			const char* name = on < 0 ? v : ChoiceName(item, on);
			Box(x, y, pickW, h, 7.7f, 15, cBox, alpha);
			Frame(x, y, pickW, h, 7.7f, st.drop == item || Over(HIT_PICK, item, 0) ? cGold : cLine, alpha);
			Picture(x + aw * .5f - PX(13), yc - PY(13), PX(26), PY(26), FOLDER "icon_left", Over(HIT_STEP, item, -1) ? cGold2 : cInk2, alpha * (on > 0 ? 1 : .35f));
			Picture(xRight - aw * .5f - PX(13), yc - PY(13), PX(26), PY(26), FOLDER "icon_right", Over(HIT_STEP, item, 1) ? cGold2 : cInk2, alpha * (on < n - 1 ? 1 : .35f));
			TextFit(x + pickW * .5f, yc, 19.2f, pickW - aw * 2, cInk, alpha, name, TX_CENTER);
			if (!off)
			{
				AddHit(x, y, aw, h, HIT_STEP, item, -1);
				AddHit(x + aw, y, pickW - aw * 2, h, HIT_PICK, item, 0);
				AddHit(xRight - aw, y, aw, h, HIT_STEP, item, 1);
			}
			return pickW;
		}
	}
}

/* ---------------------------------------------------------------- pictures of a setting */

static int PicOf(const itemDef_t* item, const char* value)
{
	const settingDef_t* s = SET(item);
	int i, best = -1;
	if (!s->numPics)
	{
		return -1;
	}
	if (IsSlider(item))
	{
		const float v = (float)atof(value);
		for (i = 0; i < s->numPics; i++)
		{
			if (best < 0 || fabsf(s->picVals[i] - v) < fabsf(s->picVals[best] - v))
			{
				best = i;
			}
		}
		return best;
	}
	i = ChoiceOf(item, value);
	return i >= 0 && i < s->numPics && s->pics[i][0] ? i : -1;
}

static void DrawPic(const itemDef_t* item, const int i, float x, float y, float w, float h, const float alpha, const qboolean move)
{
	const settingDef_t* s = SET(item);
	const qhandle_t shader = Pic(s->pics[i], qtrue);
	if (!shader)
	{
		return; // comes in the next frame
	}
	Color(cWhite, alpha);
	if (s->fit)
	{
		const float side = h * .62f, sw = side / PXy * PXx;
		Quad(x + (w - sw) * .5f, y + (h - side) * .5f, sw, side, 0, 0, 1, 1, shader);
		return;
	}
	if (s->picFps && s->picFps[i] > 0)
	{
		const int f = move ? (int)(DC->realTime * .001f * s->picFps[i]) % 40 : 12;
		const float e = .5f / 2048;
		if (move)
		{
			Until((int)(((int)(DC->realTime * .001f * s->picFps[i]) + 1) * 1000.0f / s->picFps[i]) + 1);
		}
		Quad(x, y, w, h, (f % 5) * .2f + e, (f / 5) * .125f + e, (f % 5 + 1) * .2f - e, (f / 5 + 1) * .125f - e, shader);
		return;
	}
	Quad(x, y, w, h, 0, 0, 1, 1, shader);
}

static void Caption(const float x, const float y, const char* text, const int side)
{
	static const col_t c = { .024f, .031f, .043f, .82f };
	const float w = TextWidth(text, 19.2f, 0) + PX(25), h = PY(34);
	const float left = side ? x - w : x;
	Box(left, y - h, w, h, 5.8f, 15, c, 1);
	Text(left + w * .5f, y - h * .5f, 19.2f, cInk, 1, text, TX_CENTER);
}

// a cutscene with the real subtitle font, as it will look
static void LiveSubtitle(const itemDef_t* item, const float x, const float y, const float w, const float h)
{
	const qboolean isBars = !Q_stricmpn(item->cvar, "cg_drawwidescreenmode", 21) ? qtrue : qfalse;
	const qboolean isSubs = strstr(item->cvar, "ubtitles") ? qtrue : qfalse;
	const char* bars = Get(isBars ? item->cvar : FindSetting("cg_drawwidescreenmodemp") ? "cg_drawwidescreenmodemp" : "cg_drawwidescreenmode");
	const float size = (float)atof(Get("cg_textprintscale"));
	static const col_t white = { 1, 1, 1, 1 };

	Color(cWhite, 1);
	Quad(x, y, w, h, 0, 0, 1, 1, Pic(atoi(bars) == 0 ? FOLDER "duel-1" : FOLDER "duel-0", qtrue));
	if (!isSubs || atoi(Value(item)))
	{
		const float px = 30.0f * (size > 0 ? size : .56f) / .56f * (h / PY(1080)) * 1.35f;
		Text(x + w * .5f, y + h * .905f, px, white, 1, TR("SAMPLE1"), TX_CENTER | TX_SHADOW);
		Text(x + w * .5f, y + h * .905f + PY(px * 1.2f), px, white, 1, TR("SAMPLE2"), TX_CENTER | TX_SHADOW);
	}
}

static qboolean HasPicture(const itemDef_t* item)
{
	return SET(item)->numPics || SET(item)->live ? qtrue : qfalse;
}

/* ---------------------------------------------------------------- keyboard picture */

static float Keyboard(const itemDef_t* item, const float x, const float y, const float w)
{
	// name|key|width. _ = gap
	static const char* const board[] = {
		"Esc|27 _ F1|F1 F2|F2 F3|F3 F4|F4 F5|F5 F6|F6 F7|F7 F8|F8 F9|F9 F10|F10 F11|F11 F12|F12",
		"`|` 1|1 2|2 3|3 4|4 5|5 6|6 7|7 8|8 9|9 0|0 -|- =|= Back|BACKSPACE|2",
		"Tab|TAB|1.5 Q|q W|w E|e R|r T|t Y|y U|u I|i O|o P|p [|[ ]|] \\|\\|1.5",
		"Caps|CAPSLOCK|1.8 A|a S|s D|d F|f G|g H|h J|j K|k L|l ;|; '|' Enter|ENTER|2.2",
		"Shift|SHIFT|2.4 Z|z X|x C|c V|v B|b N|n M|m ,|, .|. /|/ Shift|SHIFT|2.6",
		"Ctrl|CTRL|1.5 _ Alt|ALT|1.4 Space|SPACE|6 Alt|ALT|1.4 _ <|LEFTARROW ^|UPARROW v|DOWNARROW >|RIGHTARROW",
		"_||3 M1|MOUSE1|2.4 M3|MOUSE3|2.4 M2|MOUSE2|2.4 _||0.4 Wheel+|MWHEELUP|2.6 Wheel-|MWHEELDOWN|2.6 _||3"
	};
	static const col_t back = { .059f, .078f, .098f, 1 }, plain = { .106f, .137f, .173f, 1 }, used = { .173f, .216f, .263f, 1 }, dim = { .49f, .537f, .588f, 1 };
	const float h = PY(354), gapX = PX(6), rowH = PY(42);
	float top = y + (h - rowH * 7 - PY(7) * 6) * .5f;
	int r, k;

	if (dry)
	{
		return h;
	}
	Box(x, y, w, h, 9.6f, 15, back, 1);
	ReadKeys();
	for (r = 0; r < 7; r++)
	{
		const char* p = board[r];
		float units = 0, left = x + PX(19);
		int pass, count = 0;
		float unit = 0;
		for (pass = 0; pass < 2; pass++)
		{
			p = board[r];
			while (*p)
			{
				char part[3][24];
				int n = 0, f = 0;
				float kw;
				part[0][0] = part[1][0] = part[2][0] = 0;
				while (*p && *p != ' ')
				{
					if (*p == '|' && n > 0 && f < 2 || *p == '|' && f == 1 && n == 0)
					{
						part[f++][n] = 0;
						n = 0;
					}
					else if (n < 23)
					{
						part[f][n++] = *p;
					}
					p++;
				}
				part[f][n] = 0;
				while (*p == ' ')
				{
					p++;
				}
				kw = part[2][0] ? (float)atof(part[2]) : 1;
				if (!pass)
				{
					units += kw;
					count++;
					continue;
				}
				if (part[0][0] != '_' || part[1][0])
				{
					int state = 0;
					char name[64];
					for (k = 0; k < NUM_KEYS && k < MAX_KEYS; k++)
					{
						if (!keyCommand[k][0] || IsPadKey(k))
						{
							continue;
						}
						Q_strncpyz(name, KeyName(k), sizeof name);
						// compare with the name shown, except for the few that are written differently here
						if (!Q_stricmp(name, part[0]) || !Q_stricmp(part[1], "MOUSE1") && k == A_MOUSE1 || !Q_stricmp(part[1], "MOUSE2") && k == A_MOUSE2
							|| !Q_stricmp(part[1], "MOUSE3") && k == A_MOUSE3 || !Q_stricmp(part[1], "MWHEELUP") && k == A_MWHEELUP
							|| !Q_stricmp(part[1], "MWHEELDOWN") && k == A_MWHEELDOWN || !Q_stricmp(part[1], "LEFTARROW") && k == A_CURSOR_LEFT
							|| !Q_stricmp(part[1], "RIGHTARROW") && k == A_CURSOR_RIGHT || !Q_stricmp(part[1], "UPARROW") && k == A_CURSOR_UP
							|| !Q_stricmp(part[1], "DOWNARROW") && k == A_CURSOR_DOWN)
						{
							state = !Q_stricmp(keyCommand[k], item->cvar) ? 2 : state ? state : 1;
						}
					}
					Box(left, top, kw * unit, rowH, 4.8f, 15, state == 2 ? cGold : state ? used : plain, 1);
					TextFit(left + kw * unit * .5f, top + rowH * .5f, 16, kw * unit - PX(6), state == 2 ? cOn : state ? cInk : dim, 1, part[0], TX_CENTER);
				}
				left += kw * unit + gapX;
			}
			unit = (w - PX(38) - (count - 1) * gapX) / units;
		}
		top += rowH + PY(7);
	}
	return h;
}

/* ---------------------------------------------------------------- the panel on the right */

static float Line(const float x, const float y, const float w, const char* name, const char* value, const float* color, itemDef_t* reset)
{
	const float h = PY(43.4f), yc = y + h * .5f;
	float right = x + w;
	Bar(x, y, w, PY(1), cLine, 1);
	Text(x, yc, 19.2f, cInk3, 1, name, 0);
	if (reset)
	{
		right -= Button(right, yc, 34, TR("RESET"), qfalse, HIT_RESETONE, reset, 0, 1) + PX(12);
	}
	TextFit(right, yc, 19.2f, right - x - TextWidth(name, 19.2f, 0) - PX(20), color, 1, value, TX_RIGHT);
	return h;
}

static float InfoSetting(itemDef_t* item, const float x, const float y0, const float w)
{
	const settingDef_t* s = SET(item);
	const char* v = Value(item);
	const char* look = v;
	float y = y0;
	block_t why;
	const qboolean blocked = Blocked(item, &why);
	const int n = Choices(item);
	int i, pic;
	qboolean table = qfalse;

	if (st.peek == item && st.peekChoice >= 0 && st.peekChoice < n)
	{
		look = ChoiceValue(item, st.peekChoice);
	}
	pic = PicOf(item, look);

	if (HasPicture(item) && (pic >= 0 || s->live))
	{
		static const col_t black = { .027f, .035f, .047f, 1 };
		const float h = PY(354);
		Bar(x, y, w, h, black, 1);
		if (s->live)
		{
			LiveSubtitle(item, x, y, w, h);
		}
		else
		{
			DrawPic(item, pic, x, y, w, h, 1, qtrue);
		}
		Caption(x + w - PX(11.5f), y + h - PY(11.5f), IsSlider(item) && !s->live ? ValueName(item, va("%g", s->picVals[pic])) : ValueName(item, look), 1);
		{
			static const col_t c = { .024f, .031f, .043f, .7f };
			const float side = PX(46);
			Box(x + w - PX(11.5f) - side, y + PY(11.5f), side, PY(46), 6.7f, 15, c, 1);
			Picture(x + w - PX(11.5f) - side + PX(10), y + PY(21.5f), PX(26), PY(26), FOLDER "icon_big", Over(HIT_ZOOM, item, 0) ? cGold2 : cInk, 1);
			AddHit(x + w - PX(11.5f) - side, y + PY(11.5f), side, PY(46), HIT_ZOOM, item, 0);
		}
		y += h;

		// small pictures of all choices
		if (!s->live && s->numPics > 1 && s->numPics < 12 && !(s->picFps && s->numExplain) && !s->cards)
		{
			const int perRow = s->numPics < 6 ? (s->numPics < 4 ? 4 : s->numPics) : 6;
			const float gap = PX(9.6f), tw = (w - gap * (perRow - 1)) / perRow, th = s->picFps ? 0 : tw / PXx * 9 / 16 * PXy;
			const float cell = th + PY(34);
			const int now = PicOf(item, v);
			y += PY(13);
			for (i = 0; i < s->numPics; i++)
			{
				static const col_t c = { .082f, .106f, .133f, 1 };
				const float cx = x + (i % perRow) * (tw + gap), cy = y + (i / perRow) * (cell + PY(9));
				const char* name = IsSlider(item) ? ValueName(item, va("%g", s->picVals[i])) : ChoiceName(item, i);
				if (!s->pics[i][0])
				{
					continue;
				}
				if (item->type == ITEM_TYPE_YESNO)
				{
					name = SwitchName(item, i);
				}
				Box(cx, cy, tw, cell, 6.7f, 15, c, 1);
				if (th > 0)
				{
					DrawPic(item, i, cx, cy, tw, th, 1, qfalse);
				}
				TextFit(cx + tw * .5f, cy + th + PY(16), 18.2f, tw - PX(10), i == now ? cGold2 : Over(HIT_CHOICE, item, i) ? cInk : cInk2, 1, name, TX_CENTER);
				if (i == now)
				{
					Frame(cx - PX(2), cy - PY(2), tw + PX(4), cell + PY(4), 7.7f, cGold, 1);
				}
				if (!blocked)
				{
					AddHit(cx, cy, tw, cell, HIT_CHOICE, item, i);
				}
			}
			y += ((s->numPics - 1) / perRow + 1) * (cell + PY(9)) - PY(9);
		}
		y += PY(19);
	}

	TextFit(x, y + PY(17), 29.8f, w, cHead, 1, Tr(item->text), TX_UPPER | TX_SHADOW);
	y += PY(34);
	if (item->descText)
	{
		y += PY(6) + Wrapped(x, y + PY(6), w, 21.9f, 1.45f, cInk2, 1, Tr(item->descText), 0);
	}
	if (s->more)
	{
		y += PY(6) + Wrapped(x, y + PY(6), w, 20.2f, 1.45f, cInk3, 1, Tr(s->more), 0);
	}
	y += PY(10);

	// what each choice does
	for (i = 0; i < s->numExplain && i < 32; i++)
	{
		static const col_t c = { .078f, .102f, .129f, .72f }, on = { .165f, .129f, .098f, 1 }, over = { .106f, .137f, .173f, 1 };
		const float nameW = PX(165), tx = x + PX(14.4f) + nameW + PX(15.4f), tw = x + w - PX(14.4f) - tx;
		const qboolean slider = IsSlider(item) ? qtrue : qfalse;
		const char* name;
		float h, hn;
		qboolean now, wasDry = dry;
		if (!s->explain[i][0] || !slider && i >= n)
		{
			continue;
		}
		table = qtrue;
		name = slider ? ValueName(item, va("%g", s->explainVals[i])) : IsSwitch(item) ? SwitchName(item, i) : ChoiceName(item, i);
		now = slider ? Same(va("%g", s->explainVals[i]), v) : ChoiceOf(item, v) == i ? qtrue : qfalse;
		dry = qtrue;
		h = Wrapped(tx, 0, tw, 19.6f, 1.35f, cInk2, 1, Tr(s->explain[i]), 0);
		hn = Wrapped(x, 0, nameW, 19.6f, 1.35f, cInk2, 1, name, 0);
		dry = wasDry;
		h = (h > hn ? h : hn) + PY(17.4f);
		Box(x, y, w, h, 6.7f, 15, now ? on : Over(HIT_CHOICE, item, i) ? over : c, 1);
		if (now)
		{
			Bar(x, y + PY(4), PX(3), h - PY(8), cGold, 1);
		}
		Wrapped(x + PX(17.3f), y + PY(8.7f), nameW, 19.6f, 1.35f, now ? cGold2 : cInk, 1, name, 0);
		Wrapped(tx, y + PY(8.7f), tw, 19.6f, 1.35f, cInk2, 1, Tr(s->explain[i]), 0);
		if (!blocked && !slider)
		{
			AddHit(x, y, w, h, HIT_CHOICE, item, i);
		}
		y += h + PY(5.8f);
	}
	if (table)
	{
		y += PY(12);
	}

	if (blocked)
	{
		const float bw = TextWidth(TR("SET_IT"), 19.2f, 0) + PX(42);
		const qboolean wasDry = dry;
		float h;
		dry = qtrue;
		h = Wrapped(0, 0, w - PX(46) - bw, 19.2f, 1.45f, cWarnInk, 1, why.text, 0);
		dry = wasDry;
		h = h + PY(23) > PY(62) ? h + PY(23) : PY(62);
		Box(x, y, w, h, 7.7f, 15, cWarnBox, 1);
		{
			float th;
			dry = qtrue;
			th = Wrapped(0, 0, w - PX(46) - bw, 19.2f, 1.45f, cWarnInk, 1, why.text, 0);
			dry = wasDry;
			Wrapped(x + PX(15.4f), y + (h - th) * .5f, w - PX(46) - bw, 19.2f, 1.45f, cWarnInk, 1, why.text, 0);
		}
		Button(x + w - PX(15.4f), y + h * .5f, 44, TR("SET_IT"), qfalse, HIT_FIX, item, 0, 1);
		y += h + PY(10);
	}
	if (s->warnCvar && OneOf(GetOr(s->warnCvar), s->warnVals) && !Same(v, "0"))
	{
		const qboolean wasDry = dry;
		float h;
		dry = qtrue;
		h = Wrapped(0, 0, w - PX(31), 19.2f, 1.45f, cWarnInk, 1, Tr(s->warnText), 0) + PY(23);
		dry = wasDry;
		Box(x, y, w, h, 7.7f, 15, cWarnBox, 1);
		Wrapped(x + PX(15.4f), y + PY(11.5f), w - PX(31), 19.2f, 1.45f, cWarnInk, 1, Tr(s->warnText), 0);
		y += h + PY(10);
	}

	if (Default(item))
	{
		y += Line(x, y, w, TR("DEFAULT"), ValueName(item, Default(item)), cInk, Changed(item) ? item : NULL);
	}
	y += Line(x, y, w, TR("TAKES_EFFECT"), s->restart ? TR("AFTER_RESTART") : TR("AT_ONCE"), cInk, NULL);
	y += Line(x, y, w, TR("CVAR"), va("%s %s", item->cvar, v), cBlue, NULL);
	return y - y0;
}

static float InfoBind(itemDef_t* item, const float x, const float y0, const float w)
{
	const qboolean pad = SET(item)->pad ? qtrue : qfalse;
	const int k1 = KeyOf(item->cvar, 0, pad), k2 = KeyOf(item->cvar, 1, pad);
	float y = y0;
	if (!pad)
	{
		y += Keyboard(item, x, y, w) + PY(19);
	}
	TextFit(x, y + PY(17), 29.8f, w, cHead, 1, Tr(item->text), TX_UPPER | TX_SHADOW);
	y += PY(40);
	if (k1 >= 0)
	{
		char both[140];
		Com_sprintf(both, sizeof both, k2 >= 0 ? "%s, %s" : "%s", KeyName(k1), k2 >= 0 ? KeyName(k2) : "");
		y += Wrapped(x, y, w, 21.9f, 1.45f, cInk2, 1, Fill(TR("KEY_USES"), both), 0);
	}
	else
	{
		y += Wrapped(x, y, w, 21.9f, 1.45f, cInk2, 1, TR("KEY_NONE"), 0);
	}
	y += Wrapped(x, y, w, 21.9f, 1.45f, cInk2, 1, TR("KEY_HOW"), 0) + PY(12);
	y += Line(x, y, w, TR("COMMAND"), item->cvar, cBlue, NULL);
	return y - y0;
}

static float InfoPad(itemDef_t* item, const float x, const float y0, const float w)
{
	float y = y0;
	TextFit(x, y + PY(17), 29.8f, w, cHead, 1, Tr(item->text), TX_UPPER | TX_SHADOW);
	y += PY(40);
	if (item->descText)
	{
		y += Wrapped(x, y, w, 21.9f, 1.45f, cInk2, 1, Tr(item->descText), 0);
	}
	return y - y0;
}

static float InfoAll(itemDef_t* item, const float x, const float y, const float w)
{
	return item->type == ITEM_TYPE_BIND ? InfoBind(item, x, y, w) : IsSetting(item) && Q_stricmpn(item->cvar, "ui_settings", 11) ? InfoSetting(item, x, y, w) : InfoPad(item, x, y, w);
}

static const float* PanelLine(void)
{
	static const col_t c = { .49f, .522f, .553f, 1 };
	return c;
}

static void PaintInfo(const menuDef_t* menu)
{
	const settingsMenu_t* s = menu->settings;
	const rectDef_t* r = &s->info;
	const float pad = PX(23.5f), padY = PY(23.5f);
	static const col_t back = { .039f, .051f, .067f, .78f };
	float h, view;

	if (!s->sel || r->w <= 0)
	{
		return;
	}
	dry = qtrue;
	h = InfoAll(s->sel, r->x + pad, 0, r->w - pad * 2) + padY * 2;
	dry = qfalse;
	view = h < r->h ? h : r->h;
	st.infoMax = h - view;
	if (st.infoScroll > st.infoMax)
	{
		st.infoScroll = st.infoMax;
	}
	Box(r->x, r->y, r->w, view, 21, 15, back, 1);
	Frame(r->x, r->y, r->w, view, 21, PanelLine(), 1);
	if (st.infoMax > .5f)
	{
		static const col_t bar = { .231f, .271f, .322f, 1 };
		Box(r->x + r->w - PX(14), r->y + padY + st.infoScroll / h * (view - padY * 2), PX(6), view / h * (view - padY * 2), 3, 15, bar, 1);
	}
	clipping = qtrue;
	clipTop = r->y + PY(8);
	clipBottom = r->y + view - PY(8);
	InfoAll(s->sel, r->x + pad, r->y + padY - st.infoScroll, r->w - pad * 2);
	clipping = qfalse;
}

/* ---------------------------------------------------------------- the list */

// keys that are missing or do two things
static const char* KeyNote(const menuDef_t* menu, const itemDef_t* note, itemDef_t** first)
{
	static char out[512];
	int i;
	(void)note;
	out[0] = 0;
	for (i = 0; i < menu->itemCount; i++)
	{
		itemDef_t* item = menu->items[i];
		if (item->type != ITEM_TYPE_BIND || !SET(item) || !SET(item)->important || SET(item)->pad)
		{
			continue;
		}
		if (KeyOf(item->cvar, 0, qfalse) < 0)
		{
			Q_strcat(out, sizeof out, out[0] ? ", " : "");
			Q_strcat(out, sizeof out, Tr(item->text));
			if (first && !*first)
			{
				*first = item;
			}
		}
	}
	return out[0] ? Fill(TR("KEY_MISSING"), out) : NULL;
}

static void PaintHead(const row_t* r, const float x, const float y)
{
	Text(x, y + r->h - PY(20), 20.7f, cGold, 1, Tr(r->text), 0);
}

static void PaintRow(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	itemDef_t* item = r->item;
	const settingDef_t* s = SET(item);
	const float h = r->h - PY(1), yc = y + h * .5f;
	const qboolean sel = menu->settings->sel == item && !st.nav ? qtrue : qfalse;
	const qboolean off = r->kind == ROW_SET ? Blocked(item, NULL) : qfalse;
	float room = w, tx = x + PX(17.3f), px;
	const char* name = Tr(item->text);

	if (menu->settings->sel == item)
	{
		static const col_t c = { .937f, .698f, .369f, .13f };
		Box(x, y, w, h, 7.7f, 15, c, sel ? 1.25f : .7f);
		Bar(x, y + PY(5), PX(3), h - PY(10), cGold, sel ? 1 : .6f);
	}
	else
	{
		static const col_t c = { 1, 1, 1, .035f };
		if (!st.keys && st.hoverItem == item && st.hoverKind)
		{
			Box(x, y, w, h, 7.7f, 15, c, 1);
		}
		Bar(x, y + h, w, PY(1), cLine, .35f);
	}
	AddHit(x, y, w, h, r->kind == ROW_SET && IsSwitch(item) && !off ? HIT_TOGGLE : HIT_ROW, item, 0); // a click on the name turns a switch, too

	if (r->kind == ROW_SET)
	{
		room -= Control(item, x + w - PX(9.6f), yc, off) + PX(9.6f);
	}
	else if (r->kind == ROW_BIND)
	{
		const qboolean pad = s && s->pad ? qtrue : qfalse;
		const float kw = PX(165), kh = PY(46);
		int i;
		for (i = 0; i < (pad ? 1 : 2); i++)
		{
			const float kx = x + w - PX(9.6f) - kw * ((pad ? 1 : 2) - i) - PX(11.5f) * ((pad ? 0 : 1) - i);
			const int key = KeyOf(item->cvar, i, pad);
			const qboolean wait = st.bind == item && st.bindSlot == i ? qtrue : qfalse;
			const qboolean over = Over(HIT_BIND, item, i) || st.keys && sel && st.column == i ? qtrue : qfalse;
			static const col_t c = { .102f, .133f, .169f, 1 };
			if (wait)
			{
				Box(kx, yc - kh * .5f, kw, kh, 6.7f, 15, cGold, 1);
			}
			else if (key >= 0)
			{
				Box(kx, yc - kh * .5f, kw, kh, 6.7f, 15, c, 1);
			}
			if (!wait)
			{
				Frame(kx, yc - kh * .5f, kw, kh, 6.7f, over ? cGold : cLine, 1);
			}
			TextFit(kx + kw * .5f, yc, 19.2f, kw - PX(16), wait ? cOn : key >= 0 ? cInk : cInk3, 1, wait ? TR("PRESS_KEY") : key >= 0 ? KeyName(key) : i ? TR("ADD") : TR("NOT_SET"), TX_CENTER);
			AddHit(kx, yc - kh * .5f, kw, kh, HIT_BIND, item, i);
		}
		room -= (kw + PX(11.5f)) * (pad ? 1 : 2) + PX(9.6f);
	}

	// name, a dot when it is not on its default, the renderer it belongs to, the page it is on
	room -= PX(17.3f + 14);
	{
		static const char* const names[4] = { "", "Vanilla", "Rend2", "RendMD" };
		const qboolean dot = r->kind == ROW_SET && Changed(item) ? qtrue : qfalse;
		const qboolean tag = r->kind == ROW_SET && s->renderer ? qtrue : qfalse;
		const char* page = st.search[0] && r->from ? Tr(r->from->settings->title) : NULL;
		float extra = (dot ? PX(20) : 0) + (tag ? TextWidth(names[s->renderer], 16.5f, 0) + PX(31) : 0);
		if (page && !(TextWidth(name, 21.9f, 0) + extra + TextWidth(page, 18.2f, 0) + PX(12) < room))
		{
			page = NULL;
		}
		px = FitSize(name, 21.9f, room - extra, 0);
		Text(tx, yc, px, cInk, off ? .42f : 1, name, 0);
		tx += TextWidth(name, px, 0);
		if (dot)
		{
			Dot(tx + PX(14.8f), yc, 8.6f, cGold, 1);
			tx += PX(20);
		}
		if (tag)
		{
			static const col_t c = { .165f, .192f, .227f, 1 };
			const float tw = TextWidth(names[s->renderer], 16.5f, 0) + PX(19);
			Box(tx + PX(12), yc - PY(14), tw, PY(28), 4.8f, 15, c, 1);
			Text(tx + PX(12) + tw * .5f, yc, 16.5f, cInk2, 1, names[s->renderer], TX_CENTER);
			tx += tw + PX(12);
		}
		if (page)
		{
			Text(tx + PX(12), yc, 18.2f, cInk3, 1, page, 0);
		}
	}
}

static void PaintPreset(const row_t* r, const float x, const float y, const float w)
{
	itemDef_t* item = r->item;
	const settingDef_t* s = SET(item);
	static const col_t c = { .11f, .137f, .173f, .72f };
	const char* names[9];
	int i, on = -1, n = s->numPresets < 8 ? s->numPresets : 8;
	float sw;

	Box(x, y, w, r->h - PY(12), 9.6f, 15, c, 1);
	for (i = 0; i < n; i++)
	{
		names[i] = Tr(s->presets[i * 2]);
		if (Preset(s->presets[i * 2 + 1], qfalse, 0))
		{
			on = i;
		}
	}
	names[n] = TR("CUSTOM");
	sw = Segments(x + w - PX(19), y + PY(43), 52, 19.2f, names, n + 1, on < 0 ? n : on, HIT_PRESET, item, 1, qtrue, w * .72f);
	TextFit(x + PX(19), y + PY(43), 19.2f, w - sw - PX(50), cInk, 1, Tr(item->text), 0);
	if (item->descText)
	{
		Wrapped(x + PX(19), y + PY(79), w - PX(38), 19.2f, 1.4f, cInk3, 1, Tr(item->descText), 0);
	}
}

static void PaintCards(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	itemDef_t* item = r->item;
	const settingDef_t* s = SET(item);
	static const col_t c = { .082f, .106f, .133f, 1 }, on = { .165f, .133f, .086f, 1 }, back = { .937f, .698f, .369f, .13f };
	const int n = Choices(item), now = Renderer() - 1;
	const float h = r->h - PY(12), pad = PX(13.4f), cw = (w - pad * 2 - PX(12) * (n - 1)) / (n ? n : 1);
	int i;

	if (menu->settings->sel == item)
	{
		Box(x, y, w, h, 7.7f, 15, back, 1);
		Bar(x, y + PY(5), PX(3), h - PY(10), cGold, 1);
	}
	AddHit(x, y, w, h, HIT_ROW, item, 0);
	for (i = 0; i < n; i++)
	{
		const float cx = x + pad + i * (cw + PX(12)), cy = y + PY(13), ch = h - PY(26), ih = PY(103);
		const qboolean over = Over(HIT_CHOICE, item, i);
		float nw;
		Box(cx, cy, cw, ch, 8.6f, 15, i == now ? on : c, 1);
		if (i < s->numPics)
		{
			// 16:9 picture, cut to the shape of the card
			const qhandle_t shader = Pic(s->pics[i], qtrue);
			Color(cWhite, i == now || over ? 1 : .7f);
			Quad(cx, cy, cw, ih, 0, .12f, 1, .88f, shader);
		}
		Text(cx + PX(15.4f), cy + (ih + ch) * .5f, 23, i == now ? cGold2 : cInk, 1, ChoiceName(item, i), 0);
		nw = TextWidth(ChoiceName(item, i), 23, 0);
		if (i < s->numExplain)
		{
			TextFit(cx + PX(15.4f) + nw + PX(11), cy + (ih + ch) * .5f + PY(1), 17.7f, cw - PX(37) - nw, cInk3, 1, Tr(s->explain[i]), 0);
		}
		if (i == now)
		{
			Frame(cx - PX(2), cy - PY(2), cw + PX(4), ch + PY(4), 9.6f, cGold, 1);
		}
		AddHit(cx, cy, cw, ch, HIT_CHOICE, item, i);
	}
}

static void PaintMore(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	char names[1024];
	int i, n = 0;
	const qboolean over = Over(HIT_MORE, NULL, 0);
	const char* text;

	names[0] = 0;
	for (i = 0; i < menu->itemCount; i++)
	{
		const itemDef_t* item = menu->items[i];
		const settingDef_t* s = SET(item);
		if (s && s->row && s->advanced && ShownNow(item) && !(s->renderer && s->renderer != Renderer()))
		{
			if (n++)
			{
				Q_strcat(names, sizeof names, ", ");
			}
			Q_strcat(names, sizeof names, Tr(item->text));
		}
	}
	text = menu->settings->advanced ? TR("ADVANCED_HIDE") : Fill(TR("ADVANCED_SHOW"), va("%d", n));
	Frame(x, y + PY(13), w, r->h - PY(13), 7.7f, over ? cGold : cLine, 1);
	Text(x + w * .5f, y + PY(41), 19.2f, over ? cGold2 : cInk2, 1, text, TX_CENTER);
	{
		// as many names as fit into the line
		const float room = w - PX(40);
		size_t len = strlen(names);
		if (TextWidth(names, 18.2f, 0) > room)
		{
			while (len > 4 && TextWidthN(names, (int)len, 18.2f, 0) > room - PX(20))
			{
				len--;
				while (len > 4 && names[len] != ',')
				{
					len--;
				}
			}
			names[len] = 0;
			Q_strcat(names, sizeof names, " ...");
		}
		Text(x + w * .5f, y + PY(70), 18.2f, cInk3, 1, names, TX_CENTER);
	}
	AddHit(x, y + PY(13), w, r->h - PY(13), HIT_MORE, NULL, 0);
}

static void PaintNote(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	const char* text = KeyNote(menu, r->item, NULL);
	const float h = r->h - PY(12);
	const float bw = TextWidth(TR("SHOW"), 19.2f, 0) + PX(42);
	Box(x, y, w, h, 9.6f, 15, cWarnBox, 1);
	if (text)
	{
		const float px = 19.2f;
		TextFit(x + PX(19), y + h * .5f, px, w - bw - PX(58), cWarnInk, 1, text, 0);
	}
	Button(x + w - PX(19), y + h * .5f, 50, TR("SHOW"), qfalse, HIT_NOTE, r->item, 0, 1);
}

// the tabs of the controls page
static void PaintTabs(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	itemDef_t* item = r->item;
	const char* names[16];
	const int n = Choices(item) < 16 ? Choices(item) : 16, on = ChoiceOf(item, Value(item));
	float all = 0;
	int i;
	for (i = 0; i < n; i++)
	{
		names[i] = ChoiceName(item, i);
		all += TextWidth(names[i], 19.2f, 0) + PX(33);
	}
	all = all < w ? all : w;
	Segments(x + all, y + PY(25.5f), 51, 16.5f, names, n, on < 0 ? 0 : on, HIT_CHOICE, item, 1, qfalse, w);
	if (menu->settings->sel == item && st.keys && !st.nav)
	{
		Frame(x - PX(3), y - PY(3), all + PX(6), PY(57), 7.7f, cGold, 1);
	}
}

// The controller in use with what its buttons do now. A ring shows the button of the chosen row
static void PaintPicture(const menuDef_t* menu, const row_t* r, const float x, const float y, const float w)
{
	// places in the picture, 900 x 330
	static const struct { int key; float x, y, sx, sy; } spots[16] = {
		{ A_PAD0_LEFTTRIGGER, 340, 26, 340, 26 }, { A_PAD0_LEFTSHOULDER, 340, 53, 340, 53 }, { A_PAD0_LEFTSTICK_CLICK, 350, 147, 400, 227 },
		{ A_PAD0_DPAD_UP, 400, 192, 345, 134 }, { A_PAD0_DPAD_LEFT, 382, 210, 327, 152 }, { A_PAD0_DPAD_RIGHT, 418, 210, 363, 152 },
		{ A_PAD0_DPAD_DOWN, 400, 228, 345, 170 }, { A_PAD0_BACK, 420, 140, 372, 104 },
		{ A_PAD0_RIGHTTRIGGER, 560, 26, 560, 26 }, { A_PAD0_RIGHTSHOULDER, 560, 53, 560, 53 }, { A_PAD0_Y, 555, 119, 555, 124 },
		{ A_PAD0_X, 527, 147, 527, 152 }, { A_PAD0_B, 583, 147, 583, 152 }, { A_PAD0_A, 555, 175, 555, 180 },
		{ A_PAD0_RIGHTSTICK_CLICK, 505, 222, 500, 227 }, { A_PAD0_START, 480, 140, 528, 104 } };
	static const col_t back = { .071f, .09f, .114f, .8f };
	const float h = r->h - PY(12), pw = w - PX(13), k = pw / 900, ky = (h - PY(13)) / 330;
	const float px = x + PX(6.5f), py = y + PY(6.5f);
	const itemDef_t* sel = menu->settings->sel;
	char type[32];
	qboolean sony, nintendo;
	int i, m;

	DC->getCVarString("in_controllerType", type, sizeof type);
	sony = !Q_stricmp(type, "ps5") || !Q_stricmp(type, "playstation") ? qtrue : qfalse;
	nintendo = !Q_stricmp(type, "switch") ? qtrue : qfalse;
	Box(x, y, w, h, 7.7f, 15, back, 1);
	if (sel == r->item && st.keys && !st.nav)
	{
		Frame(x, y, w, h, 7.7f, cGold, 1);
	}
	Picture(px, py, pw, h - PY(13), sony ? FOLDER "pad_ps" : nintendo ? FOLDER "pad_switch" : !Q_stricmp(type, "generic") ? FOLDER "pad_generic" : FOLDER "pad_xbox", cWhite, 1);

	ReadKeys();
	for (i = 0; i < 16; i++)
	{
		const char* text = NULL;
		int key = spots[i].key;
		char both[256];
		const float ty = py + (30 + (i & 7) * 36) * ky;
		if (nintendo) // SDL names these buttons by their letters, and Nintendo has them the other way round
		{
			key = key == A_PAD0_A ? A_PAD0_B : key == A_PAD0_B ? A_PAD0_A : key == A_PAD0_X ? A_PAD0_Y : key == A_PAD0_Y ? A_PAD0_X : key;
		}
		for (m = 0; m < menu->itemCount && keyCommand[key][0]; m++)
		{
			const itemDef_t* item = menu->items[m];
			if (item->type == ITEM_TYPE_BIND && item->cvar && !Q_stricmp(item->cvar, keyCommand[key]))
			{
				text = Tr(item->text);
				if (item == sel)
				{
					break;
				}
			}
		}
		if (key == A_PAD0_LEFTSTICK_CLICK || key == A_PAD0_RIGHTSTICK_CLICK)
		{
			Com_sprintf(both, sizeof both, text ? "%s / %s" : "%s", key == A_PAD0_LEFTSTICK_CLICK ? TR("PAD_MOVE") : TR("PAD_LOOK"), text ? text : "");
			text = both;
		}
		TextFit(px + (i < 8 ? 196 : 704) * k, ty, 13, 190 * k, text ? cInk : cInk3, 1, text ? text : TR("NOT_SET"), i < 8 ? TX_RIGHT : TX_LEFT);
		if (sel && sel->type == ITEM_TYPE_BIND && keyCommand[key][0] && !Q_stricmp(sel->cvar, keyCommand[key]))
		{
			const float size = i == 2 || i == 14 ? 66 : 40;
			Frame(px + (sony ? spots[i].sx : spots[i].x) * k - PX(size) * .5f, py + (sony ? spots[i].sy : spots[i].y) * ky - PY(size) * .5f, PX(size), PY(size), size * .5f, cGold, 1);
		}
	}
}

static void PaintList(menuDef_t* menu)
{
	settingsMenu_t* s = menu->settings;
	const rectDef_t* v = &s->list;
	const float w = v->w;
	float max;
	int i;

	// the chosen row may be gone
	i = RowOf(s->sel);
	if (i < 0 || !Selectable(&st.rows[i]))
	{
		s->sel = NULL;
		for (i = 0; i < st.numRows; i++)
		{
			if (Selectable(&st.rows[i]) && st.rows[i].kind != ROW_TABS && st.rows[i].kind != ROW_PICTURE)
			{
				s->sel = st.rows[i].item;
				break;
			}
		}
	}

	max = st.listHeight - v->h;
	if (max < 0)
	{
		max = 0;
	}
	if (s->scrollTo > max)
	{
		s->scrollTo = max;
	}
	if (s->scrollTo < 0)
	{
		s->scrollTo = 0;
	}
	{
		const float part = DC->frameTime * .018f;
		s->scroll += (s->scrollTo - s->scroll) * (part > 1 ? 1 : part);
		if (fabsf(s->scrollTo - s->scroll) < .15f)
		{
			s->scroll = s->scrollTo;
		}
		else
		{
			Until(DC->realTime);
		}
	}

	clipping = qtrue;
	clipTop = v->y;
	clipBottom = v->y + v->h;
	for (i = 0; i < st.numRows; i++)
	{
		const row_t* r = &st.rows[i];
		const float y = v->y + r->y - s->scroll;
		if (y + r->h < clipTop || y > clipBottom)
		{
			continue;
		}
		switch (r->kind)
		{
		case ROW_HEAD: PaintHead(r, v->x, y); break;
		case ROW_PRESET: PaintPreset(r, v->x, y, w); break;
		case ROW_CARDS: PaintCards(menu, r, v->x, y, w); break;
		case ROW_MORE: PaintMore(menu, r, v->x, y, w); break;
		case ROW_NOTE: PaintNote(menu, r, v->x, y, w); break;
		case ROW_TABS: PaintTabs(menu, r, v->x, y, w); break;
		case ROW_PICTURE: PaintPicture(menu, r, v->x, y, w); break;
		case ROW_TEXT: Wrapped(v->x, y + PY(10), w, 19.2f, 1.45f, cInk2, 1, Tr(r->text), 0); break;
		default: PaintRow(menu, r, v->x, y, w); break;
		}
	}
	clipping = qfalse;

	if (max > .5f)
	{
		static const col_t bar = { .231f, .271f, .322f, 1 };
		const float all = v->h + max, bh = v->h * v->h / all, by = v->y + s->scroll / all * v->h;
		const float bx = v->x + v->w + PX(12);
		const qboolean over = Over(HIT_SCROLL, NULL, 0);
		Box(bx, by, PX(9), bh - PY(8), 4.5f, 15, over || st.dragScroll ? cGold : bar, 1);
		AddHit(bx - PX(8), v->y, PX(28), v->h, HIT_SCROLL, NULL, 0);
	}
}

/* ---------------------------------------------------------------- the other items of the menu file */

static float TextPx(const itemDef_t* item)
{
	// textscale as in every menu: size of the font * scale = height in menu units
	const float scale = item->textscale > 0 ? item->textscale : .19f;
	return scale * (font.ok ? (float)font.f.pointSize : 72.0f) * 2.25f;
}

static int ChangedCount(void)
{
	if (!st.changedTime || DC->realTime - st.changedTime > 400 || DC->realTime < st.changedTime)
	{
		int m, i;
		st.changed = 0;
		for (m = 0; m < menuCount; m++)
		{
			for (i = 0; Menus[m].settings && i < Menus[m].itemCount; i++)
			{
				const itemDef_t* item = Menus[m].items[i];
				if (SET(item) && SET(item)->row && IsSetting(item) && Changed(item)
					&& (!SET(item)->showCvar || !Q_stricmpn(SET(item)->showCvar, "ui_settings", 11) || OneOf(GetOr(SET(item)->showCvar), SET(item)->showVals)))
				{
					st.changed++;
				}
			}
		}
		st.changedTime = DC->realTime ? DC->realTime : 1;
	}
	return st.changed;
}

static qboolean IsNav(const itemDef_t* item)
{
	return item->window.group && !Q_stricmp(item->window.group, "nav") ? qtrue : qfalse;
}

static void PaintItem(const menuDef_t* menu, itemDef_t* item, const int index)
{
	const settingDef_t* s = SET(item);
	const rectDef_t* r = &item->window.rect;
	const float yc = r->y + r->h * .5f + item->textaligny;
	const float px = TextPx(item);
	const int flags = (s && s->upper ? TX_UPPER : 0) | (item->textStyle ? TX_SHADOW : 0);
	const char* text;
	float x;

	if (!ShownNow(item))
	{
		return;
	}

	// background: a picture, a box or both
	if (item->window.style == WINDOW_STYLE_SHADER && item->window.background)
	{
		const float* c = item->window.foreColor[3] > 0 ? item->window.foreColor : cWhite;
		Color(c, 1);
		Quad(r->x, r->y, r->w, r->h, 0, 0, 1, 1, item->window.background);
	}

	if (IsNav(item))
	{
		const qboolean here = !st.search[0] && item->window.name && menu->window.name && !Q_stricmp(item->window.name, menu->window.name) ? qtrue : qfalse;
		const qboolean over = Over(HIT_BUTTON, item, 0) || st.nav && st.navSel == index ? qtrue : qfalse;
		const float* c = here ? cGold2 : over ? cInk : cInk2;
		if (here)
		{
			static const col_t g = { .937f, .698f, .369f, .27f };
			Picture(r->x, r->y, r->w, r->h, FOLDER "fade", g, 1);
			Bar(r->x, r->y + PY(4), PX(3), r->h - PY(8), cGold, 1);
		}
		else if (over)
		{
			static const col_t g = { .102f, .129f, .165f, 1 };
			Box(r->x, r->y, r->w, r->h, 7.7f, 15, g, 1);
		}
		if (st.nav && st.navSel == index)
		{
			Frame(r->x, r->y, r->w, r->h, 7.7f, cGold, 1);
		}
		if (item->asset)
		{
			Color(c, 1);
			Quad(r->x + PX(14), yc - PY(13), PX(26), PY(26), 0, 0, 1, 1, item->asset);
		}
		text = Tr(item->text);
		x = r->x + PX(53);
		if (!Q_stricmp(item->window.name, "settingsChanged"))
		{
			const int n = ChangedCount();
			if (n)
			{
				Text(r->x + r->w - PX(10), yc, 18.2f, cInk3, 1, va("%d", n), TX_RIGHT);
			}
			TextFit(x, yc, px, r->w - PX(n ? 96 : 60), c, 1, text, flags);
		}
		else
		{
			TextFit(x, yc, px, r->w - PX(60), c, 1, text, flags);
		}
		AddHit(r->x, r->y, r->w, r->h, HIT_BUTTON, item, 0);
		return;
	}

	if (item->type == ITEM_TYPE_BUTTON)
	{
		const qboolean over = Over(HIT_BUTTON, item, 0);
		const qboolean gold = item->window.backColor[3] > 0 && item->window.backColor[0] > .5f ? qtrue : qfalse;
		float w = r->w, left = r->x;
		text = Tr(item->text);
		if (s && s->corner > 0) // as wide as its text, held at the right edge
		{
			static float lastLeft, lastY;
			float right = r->x + r->w;
			w = TextWidth(text, px, flags) + PX(42);
			if (fabsf(lastY - r->y) < .5f && right > lastLeft - PX(11) && right <= lastLeft + r->w + PX(400) && st.sideBySide)
			{
				right = lastLeft - PX(11);
			}
			left = right - w;
			lastLeft = left;
			lastY = r->y;
			st.sideBySide = qtrue;
			if (gold)
			{
				Box(left, r->y, w, r->h, s->corner, 15, over ? cGold2 : cGold, 1);
			}
			else
			{
				if (item->window.backColor[3] > 0)
				{
					Box(left, r->y, w, r->h, s->corner, 15, item->window.backColor, 1);
				}
				Frame(left, r->y, w, r->h, s->corner, over ? cGold : cLine, 1);
			}
		}
		else if (over)
		{
			static const col_t g = { .165f, .133f, .086f, .9f };
			Box(r->x, r->y, r->w, r->h, 21, s ? s->cornerMask : 0, g, 1);
		}
		TextFit(left + w * .5f, yc, px, w - PX(10), gold ? cOn : over ? cGold2 : item->window.foreColor, 1, text, TX_CENTER | flags);
		AddHit(left, r->y, w, r->h, HIT_BUTTON, item, 0);
		return;
	}

	if (s && s->corner > 0)
	{
		if (item->window.backColor[3] > 0)
		{
			AddHit(r->x, r->y, r->w, r->h, 0, NULL, 0); // nothing below it is clicked
			Box(r->x, r->y, r->w, r->h, s->corner, s->cornerMask ? s->cornerMask : 15, item->window.backColor, 1);
		}
		if (item->window.border)
		{
			Frame(r->x, r->y, r->w, r->h, s->corner, item->window.borderColor, 1);
		}
	}
	else if (item->window.style == WINDOW_STYLE_FILLED)
	{
		Bar(r->x, r->y, r->w, r->h, item->window.backColor, 1);
	}

	if (item->type == ITEM_TYPE_EDITFIELD) // search
	{
		const qboolean editing = st.edit == item ? qtrue : qfalse;
		Box(r->x, r->y, r->w, r->h, 7.7f, 15, cBox, 1);
		Frame(r->x, r->y, r->w, r->h, 7.7f, editing || Over(HIT_FIELD, item, 0) ? cGold : PanelLine(), 1);
		Picture(r->x + PX(14), yc - PY(13), PX(26), PY(26), FOLDER "icon_search", cInk3, 1);
		if (editing)
		{
			FieldText(r->x + PX(50), 0, yc, px, st.buf, qfalse);
		}
		else
		{
			TextFit(r->x + PX(50), yc, px, r->w - PX(62), st.search[0] ? cInk : cInk3, 1, st.search[0] ? st.search : Tr(item->text), 0);
		}
		AddHit(r->x, r->y, r->w, r->h, HIT_FIELD, item, 0);
		return;
	}

	if (item->type == ITEM_TYPE_MULTI && item->cvar) // tabs
	{
		const char* names[16];
		const int n = Choices(item) < 16 ? Choices(item) : 16;
		int i;
		for (i = 0; i < n; i++)
		{
			names[i] = ChoiceName(item, i);
		}
		if (item->textalignment == ITEM_ALIGN_RIGHT)
		{
			Segments(r->x + r->w, yc, r->h / PXy, 19.2f, names, n, ChoiceOf(item, Value(item)) < 0 ? 0 : ChoiceOf(item, Value(item)), HIT_CHOICE, item, 1, qfalse, r->w);
		}
		else
		{
			float w = 0;
			for (i = 0; i < n; i++)
			{
				w += TextWidth(names[i], 19.2f, 0) + PX(33);
			}
			Segments(r->x + (w < r->w ? w : r->w), yc, r->h / PXy, 16.5f, names, n, ChoiceOf(item, Value(item)) < 0 ? 0 : ChoiceOf(item, Value(item)), HIT_CHOICE, item, 1, qfalse, r->w);
		}
		return;
	}

	if (!item->text || !item->text[0])
	{
		return;
	}
	text = Tr(item->text);
	if (st.search[0] && item->window.name) // the title of the page says what is in the list
	{
		if (!Q_stricmp(item->window.name, "title"))
		{
			text = TR("SEARCH");
		}
		else if (!Q_stricmp(item->window.name, "subtitle"))
		{
			text = Fill(TR("SEARCH_FOR"), st.search);
		}
	}
	if (strstr(text, "%1"))
	{
		text = Fill(text, va("%d", st.numPending));
	}
	if (item->window.name && !Q_stricmp(item->window.name, "pending") && st.numPending == 1)
	{
		text = TR("PENDING_ONE");
	}
	x = item->textalignment == ITEM_ALIGN_CENTER ? r->x + r->w * .5f : item->textalignment == ITEM_ALIGN_RIGHT ? r->x + r->w : r->x;
	TextFit(x, yc, px, r->w, item->window.foreColor, 1, text, flags | (item->textalignment == ITEM_ALIGN_CENTER ? TX_CENTER : item->textalignment == ITEM_ALIGN_RIGHT ? TX_RIGHT : 0));
}

/* ---------------------------------------------------------------- on top: list of choices, large picture, questions */

#define DROP_ROWS 12

static void PaintDrop(void)
{
	itemDef_t* item = st.drop;
	const int n = Choices(item), show = n < DROP_ROWS ? n : DROP_ROWS;
	static const col_t back = { .067f, .086f, .11f, .99f }, line = { .42f, .322f, .188f, 1 }, over = { .165f, .133f, .086f, 1 };
	const float rowH = PY(42), w = PX(384), h = rowH * show + PY(12);
	const int now = ChoiceOf(item, Value(item));
	float x = -1, y = 0;
	int i;

	for (i = 0; i < st.numHits; i++)
	{
		if (st.hits[i].kind == HIT_PICK && st.hits[i].item == item)
		{
			x = st.hits[i].x0 - PX(46);
			y = st.hits[i].y1 + PY(4);
			if (y + h > SCREEN_HEIGHT - PY(12))
			{
				y = st.hits[i].y0 - PY(4) - h;
			}
			if (y < PY(12))
			{
				y = PY(12);
			}
			break;
		}
	}
	if (x < 0)
	{
		st.drop = NULL;
		return;
	}
	st.numHits = 0;
	AddHit(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, HIT_CLOSE, NULL, 0);
	Box(x, y, w, h, 7.7f, 15, back, 1);
	Frame(x, y, w, h, 7.7f, line, 1);
	if (st.dropTop > n - show)
	{
		st.dropTop = n - show;
	}
	if (st.dropTop < 0)
	{
		st.dropTop = 0;
	}
	for (i = 0; i < show; i++)
	{
		const int k = st.dropTop + i;
		const float ry = y + PY(6) + i * rowH;
		if (k == st.dropSel)
		{
			Box(x + PX(5), ry, w - PX(10), rowH, 5.8f, 15, over, 1);
		}
		TextFit(x + PX(22), ry + rowH * .5f, 19.2f, w - PX(50), k == now ? cGold2 : cInk, 1, ChoiceName(item, k), 0);
		AddHit(x, ry, w, rowH, HIT_DROP, item, k);
	}
	if (n > show)
	{
		const float all = h - PY(16);
		Box(x + w - PX(12), y + PY(8) + all * st.dropTop / n, PX(6), all * show / n, 3, 15, cLine, 1);
	}
}

static void PaintZoom(const menuDef_t* menu)
{
	const itemDef_t* item = menu->settings->sel;
	static const col_t dark = { .016f, .024f, .031f, .86f };
	const float h = SCREEN_HEIGHT * .86f, w = h / PXy * PXx * 16 / 9;
	const float x = (SCREEN_WIDTH - w) * .5f, y = (SCREEN_HEIGHT - h) * .5f;
	const char* v;
	int pic;

	if (!item || !IsSetting(item) || !HasPicture(item))
	{
		st.zoom = qfalse;
		return;
	}
	v = Value(item);
	pic = PicOf(item, v);
	st.numHits = 0;
	Bar(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dark, 1);
	AddHit(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, HIT_CLOSE, NULL, 0);
	if (SET(item)->live)
	{
		LiveSubtitle(item, x, y, w, h);
	}
	else if (pic >= 0)
	{
		DrawPic(item, pic, x, y, w, h, 1, qtrue);
	}
	Frame(x - PX(2), y - PY(2), w + PX(4), h + PY(4), 4, PanelLine(), 1);
	Caption(x + w - PX(16), y + h - PY(16), va("%s: %s", Tr(item->text), ValueName(item, v)), 1);
}

static void PaintQuestion(const char* title, const char* text, const char* no, const int noKind, const char* yes, const int yesKind, const float part)
{
	static const col_t dark = { .016f, .024f, .031f, .75f }, back = { .067f, .086f, .11f, 1 }, line = { .42f, .322f, .188f, 1 }, track = { .165f, .2f, .243f, 1 };
	const float w = PX(883), x = (SCREEN_WIDTH - w) * .5f, pad = PX(35);
	float h, th, y, bw;

	dry = qtrue;
	th = Wrapped(0, 0, w - pad * 2, 21, 1.45f, cInk2, 1, text, 0);
	dry = qfalse;
	h = PY(31 + 40 + 14 + 34 + 52 + 31) + th + (part >= 0 ? PY(28) : 0);
	y = (SCREEN_HEIGHT - h) * .5f;
	st.numHits = 0;
	Bar(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dark, 1);
	AddHit(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, NULL, 0);
	Box(x, y, w, h, 13, 15, back, 1);
	Frame(x, y, w, h, 13, line, 1);
	TextFit(x + pad, y + PY(31 + 18), 33.6f, w - pad * 2, cHead, 1, title, TX_UPPER | TX_SHADOW);
	Wrapped(x + pad, y + PY(31 + 40 + 14), w - pad * 2, 21, 1.45f, cInk2, 1, text, 0);
	if (part >= 0)
	{
		const float ty = y + PY(31 + 40 + 14 + 16) + th;
		Box(x + pad, ty, w - pad * 2, PY(7.7f), 3.85f, 15, track, 1);
		Box(x + pad, ty, (w - pad * 2) * part, PY(7.7f), 3.85f, 15, cGold, 1);
	}
	bw = Button(x + w - pad, y + h - PY(31 + 26), 52, yes, qtrue, yesKind, NULL, 0, 1);
	Button(x + w - pad - bw - PX(13), y + h - PY(31 + 26), 52, no, qfalse, noKind, NULL, 0, 1);
}

/* ---------------------------------------------------------------- mouse */

// looks at what was drawn: called for every movement and after every paint (the list may have moved under the mouse)
static void Hover(menuDef_t* menu)
{
	const itemDef_t* peek = st.peek;
	const int peekChoice = st.peekChoice;
	const hit_t* hit = HitAt((float)DC->cursorx, (float)DC->cursory);
	const int kind = hit ? hit->kind : 0, param = hit ? hit->param : 0;
	itemDef_t* item = hit ? hit->item : NULL;

	if (kind != st.hoverKind || item != st.hoverItem || param != st.hoverParam)
	{
		rec.dirty = qtrue;
		st.hoverKind = kind;
		st.hoverItem = item;
		st.hoverParam = param;
		st.hoverTime = DC->realTime;
		if (kind == HIT_BUTTON && !st.keys)
		{
			Sound(qfalse);
		}
	}
	st.peek = NULL;
	if (st.keys)
	{
		if (st.drop)
		{
			st.peek = st.drop;
			st.peekChoice = st.dropSel;
		}
		return;
	}
	if (kind == HIT_DROP)
	{
		st.dropSel = param;
	}
	if (kind == HIT_CHOICE && item == menu->settings->sel || kind == HIT_DROP)
	{
		st.peek = item;
		st.peekChoice = param;
	}
	if (peek != st.peek || st.peek && peekChoice != st.peekChoice)
	{
		rec.dirty = qtrue;
	}
	Until(st.hoverTime + (DC->realTime - st.hoverTime > 90 ? 100000 : 91));
	// resting on a row chooses it. A moment later, so that the way to the picture does not change the choice
	if (item && item != menu->settings->sel && !(item->cvar && !Q_stricmpn(item->cvar, "ui_settings", 11)) && !st.edit && !st.bind && !st.drop && !st.drag && DC->realTime - st.hoverTime > 90 && RowOf(item) >= 0
		&& Selectable(&st.rows[RowOf(item)]))
	{
		Select(menu, item, qfalse);
		rec.dirty = qtrue;
	}
}

static void DragTo(const menuDef_t* menu, const float x, const float y)
{
	if (st.drag)
	{
		const float right = menu->settings->list.x + menu->settings->list.w - PX(9.6f);
		const float left = right - PX(384), tw = PX(384 - 123 - 15.4f - 23);
		const editFieldDef_t* e = EDIT(st.drag);
		float part = (x - left - PX(11.5f)) / tw;
		const float step = Step(st.drag);
		part = part < 0 ? 0 : part > 1 ? 1 : part;
		Put(st.drag->cvar, Clamped(st.drag, part >= 1 ? e->maxVal : e->minVal + floorf((e->maxVal - e->minVal) * part / step + .5f) * step), 0);
	}
	if (st.dragScroll)
	{
		settingsMenu_t* s = menu->settings;
		const float all = st.listHeight;
		s->scrollTo = s->scroll = (y - s->list.y) / s->list.h * all - st.dragGrab;
		if (s->scroll < 0)
		{
			s->scroll = s->scrollTo = 0;
		}
		if (s->scroll > all - s->list.h)
		{
			s->scroll = s->scrollTo = all - s->list.h;
		}
	}
}

void Settings_MouseMove(const menuDef_t* menu, const float x, const float y)
{
	static float lastX = -1, lastY = -1;
	if (!(menu->window.flags & WINDOW_VISIBLE) || x == lastX && y == lastY)
	{
		return;
	}
	lastX = x;
	lastY = y;
	st.keys = qfalse;
	st.nav = qfalse;
	SetUnits();
	if (st.drag || st.dragScroll)
	{
		DragTo(menu, x, y);
	}
}

/* ---------------------------------------------------------------- typing */

static void StartEdit(itemDef_t* item)
{
	if (item->type == ITEM_TYPE_EDITFIELD)
	{
		Q_strncpyz(st.buf, st.search, sizeof st.buf);
	}
	else
	{
		Q_strncpyz(st.buf, Shown(item, Value(item)), sizeof st.buf);
	}
	st.edit = item;
	st.len = (int)strlen(st.buf);
	st.all = st.len > 0 ? qtrue : qfalse;
}

static void EndEdit(const qboolean take)
{
	itemDef_t* item = st.edit;
	st.edit = NULL;
	if (!item || item->type == ITEM_TYPE_EDITFIELD)
	{
		return;
	}
	if (take && strcmp(st.buf, Shown(item, Value(item)))) // untouched: the value may have more digits than the field shows
	{
		float n;
		char* c = strchr(st.buf, ',');
		if (c)
		{
			*c = '.';
		}
		if (IsNumber(st.buf, &n))
		{
			PutItem(item, Clamped(item, n / (SET(item)->factor > 0 ? SET(item)->factor : 1)));
		}
	}
}

static void SearchChanged(menuDef_t* menu)
{
	Q_strncpyz(st.search, st.buf, sizeof st.search);
	menu->settings->scroll = menu->settings->scrollTo = 0;
	menu->settings->sel = NULL;
}

// returns qfalse when the key is not for the field
static qboolean EditKey(menuDef_t* menu, const int key)
{
	const qboolean search = st.edit->type == ITEM_TYPE_EDITFIELD ? qtrue : qfalse;

	if (key & K_CHAR_FLAG)
	{
		const int c = key & ~K_CHAR_FLAG;
		if (c == 8 || c < 32 || c > 255 || c == '"' || c == ';' || c == '`' || c == '~')
		{
			return qtrue;
		}
		if (!search && !(c >= '0' && c <= '9' || c == '.' || c == ',' || c == '-'))
		{
			return qtrue;
		}
		if (st.all)
		{
			st.len = 0;
			st.all = qfalse;
		}
		if (st.len < (search ? 40 : 10))
		{
			st.buf[st.len++] = (char)c;
		}
		st.buf[st.len] = 0;
		if (search)
		{
			SearchChanged(menu);
		}
		return qtrue;
	}
	switch (key)
	{
	case A_BACKSPACE:
	case A_DELETE:
		st.len = st.all || !st.len ? 0 : st.len - 1;
		st.buf[st.len] = 0;
		st.all = qfalse;
		if (search)
		{
			SearchChanged(menu);
		}
		return qtrue;
	case A_ESCAPE:
		if (search)
		{
			st.buf[0] = 0;
			SearchChanged(menu);
		}
		EndEdit(qfalse);
		return qtrue;
	case A_ENTER:
	case A_KP_ENTER:
	case A_TAB:
		EndEdit(qtrue);
		return qtrue;
	case A_CURSOR_UP:
	case A_CURSOR_DOWN:
		if (search)
		{
			EndEdit(qtrue);
			return key == A_CURSOR_UP ? qtrue : qfalse;
		}
		{
			itemDef_t* item = st.edit;
			EndEdit(qtrue);
			StepBy(item, key == A_CURSOR_UP ? 1 : -1);
			StartEdit(item);
		}
		return qtrue;
	case A_MOUSE1:
	case A_MOUSE2:
	case A_MOUSE3:
	case A_MWHEELUP:
	case A_MWHEELDOWN:
		EndEdit(qtrue);
		return qfalse; // and does what it clicks on
	default:
		return qtrue;
	}
}

/* ---------------------------------------------------------------- keys */

static void OpenDrop(itemDef_t* item)
{
	st.drop = item;
	st.dropSel = ChoiceOf(item, Value(item));
	if (st.dropSel < 0)
	{
		st.dropSel = 0;
	}
	st.dropTop = st.dropSel - DROP_ROWS / 2;
}

static void StartBind(itemDef_t* item, const int slot)
{
	st.bind = item;
	st.bindSlot = slot;
	Display_SetKeyBindPending(qtrue);
}

static void EndBind(void)
{
	st.bind = NULL;
	Display_SetKeyBindPending(qfalse);
}

static void Fix(const itemDef_t* item)
{
	block_t why;
	if (!Blocked(item, &why))
	{
		return;
	}
	if (why.cvar)
	{
		Put(why.cvar, why.value, ++st.group);
	}
	else
	{
		itemDef_t* r = FindSetting("cl_renderer");
		if (r && SET(item)->renderer <= Choices(r))
		{
			Put("cl_renderer", ChoiceValue(r, SET(item)->renderer - 1), ++st.group);
		}
	}
}

static void Click(menuDef_t* menu)
{
	const hit_t* found = HitAt((float)DC->cursorx, (float)DC->cursory);
	hit_t hit;
	if (!found)
	{
		return;
	}
	hit = *found;
	if (hit.item && RowOf(hit.item) >= 0 && Selectable(&st.rows[RowOf(hit.item)]) && hit.kind != HIT_DROP
		&& !(hit.item->cvar && !Q_stricmpn(hit.item->cvar, "ui_settings", 11)))
	{
		Select(menu, hit.item, qfalse);
	}
	switch (hit.kind)
	{
	case HIT_CHOICE:
		if (hit.item->type == ITEM_TYPE_SLIDER)
		{
			PutItem(hit.item, va("%g", SET(hit.item)->picVals[hit.param]));
		}
		else
		{
			PutItem(hit.item, ChoiceValue(hit.item, hit.param));
			if (!Q_stricmpn(hit.item->cvar, "ui_settings", 11)) // tabs
			{
				menu->settings->scroll = menu->settings->scrollTo = 0;
				menu->settings->sel = NULL;
			}
		}
		Sound(qtrue);
		break;
	case HIT_STEP:
		StepBy(hit.item, hit.param);
		Sound(qtrue);
		break;
	case HIT_TOGGLE:
		StepBy(hit.item, 1);
		Sound(qtrue);
		break;
	case HIT_PICK:
		OpenDrop(hit.item);
		Sound(qtrue);
		break;
	case HIT_DROP:
		st.drop = NULL;
		PutItem(hit.item, ChoiceValue(hit.item, hit.param));
		Sound(qtrue);
		break;
	case HIT_CLOSE:
		st.drop = NULL;
		st.zoom = qfalse;
		break;
	case HIT_SLIDER:
		st.drag = hit.item;
		Q_strncpyz(st.dragOld, Value(hit.item), sizeof st.dragOld);
		DragTo(menu, (float)DC->cursorx, (float)DC->cursory);
		break;
	case HIT_SCROLL:
	{
		settingsMenu_t* s = menu->settings;
		const float all = st.listHeight;
		const float at = ((float)DC->cursory - s->list.y) / s->list.h * all;
		st.dragScroll = qtrue;
		st.dragGrab = at >= s->scroll && at <= s->scroll + s->list.h ? at - s->scroll : s->list.h * .5f;
		DragTo(menu, (float)DC->cursorx, (float)DC->cursory);
		break;
	}
	case HIT_NUM:
	case HIT_FIELD:
		StartEdit(hit.item);
		break;
	case HIT_BIND:
		StartBind(hit.item, hit.param);
		break;
	case HIT_MORE:
		menu->settings->advanced = menu->settings->advanced ? qfalse : qtrue;
		Sound(qtrue);
		break;
	case HIT_PRESET:
		Preset(SET(hit.item)->presets[hit.param * 2 + 1], qtrue, ++st.group);
		Sound(qtrue);
		break;
	case HIT_FIX:
		Fix(hit.item);
		Sound(qtrue);
		break;
	case HIT_RESETONE:
		Put(hit.item->cvar, Default(hit.item), ++st.group);
		Sound(qtrue);
		break;
	case HIT_ZOOM:
		st.zoom = qtrue;
		break;
	case HIT_NOTE:
	{
		itemDef_t* first = NULL;
		KeyNote(menu, hit.item, &first);
		if (first && SET(first)->showCvar)
		{
			DC->setCVar(SET(first)->showCvar, SET(first)->showVals);
			menu->settings->sel = first;
		}
		break;
	}
	case HIT_KEEP:
		st.keepUntil = 0;
		DC->setCVar("ui_settingsKeep", "");
		break;
	case HIT_BACKOUT:
		GoBack();
		break;
	case HIT_STAY: // throw the waiting changes away and leave
		st.leave = qfalse;
		st.numPending = 0;
		Leave();
		break;
	case HIT_LEAVE:
		st.leave = qfalse;
		Apply();
		break;
	case HIT_BUTTON:
		Sound(qtrue);
		if (hit.item->action)
		{
			Item_RunScript(hit.item, hit.item->action);
		}
		break;
	default:
		break;
	}
}

static void OpenPage(const itemDef_t* item)
{
	if (item && item->action)
	{
#ifdef SP_GAME
		Item_RunScript(const_cast<itemDef_t*>(item), item->action);
#else
		Item_RunScript((itemDef_t*)item, item->action);
#endif
	}
}

static void NavStep(menuDef_t* menu, const int dir)
{
	int i = st.navSel;
	int guard = 0;
	do
	{
		i += dir;
		if (i < 0)
		{
			i = menu->itemCount - 1;
		}
		if (i >= menu->itemCount)
		{
			i = 0;
		}
	} while (!IsNav(menu->items[i]) && ++guard < menu->itemCount);
	st.navSel = i;
	Sound(qfalse);
}

static int NavHere(const menuDef_t* menu)
{
	int i;
	for (i = 0; i < menu->itemCount; i++)
	{
		if (IsNav(menu->items[i]) && menu->items[i]->window.name && !Q_stricmp(menu->items[i]->window.name, menu->window.name))
		{
			return i;
		}
	}
	return 0;
}

static void Back(void)
{
	if (st.numPending)
	{
		st.leave = qtrue;
		return;
	}
	Leave();
}

static void Enter(itemDef_t* item)
{
	if (!item)
	{
		return;
	}
	if (item->type == ITEM_TYPE_BIND)
	{
		StartBind(item, st.column);
		return;
	}
	if (!IsSetting(item))
	{
		return;
	}
	if (Blocked(item, NULL))
	{
		Fix(item);
	}
	else if (IsSlider(item) || IsNumberField(item))
	{
		StartEdit(item);
	}
	else if (IsSwitch(item))
	{
		StepBy(item, 1);
	}
	else if (SET(item)->cards || Choices(item) < 4) // round and round
	{
		const int n = Choices(item);
		PutItem(item, ChoiceValue(item, (ChoiceOf(item, Value(item)) + 1) % (n ? n : 1)));
	}
	else
	{
		OpenDrop(item);
	}
	Sound(qtrue);
}

void Settings_HandleKey(menuDef_t* menu, int key, const qboolean down)
{
	settingsMenu_t* s = menu->settings;

	rec.dirty = qtrue;
	st.menu = menu;
	SetUnits();

	if (!down)
	{
		if (key == A_MOUSE1)
		{
			if (st.drag) // one step for Undo, however far it was
			{
				char now[80];
				Q_strncpyz(now, Value(st.drag), sizeof now);
				if (!Same(now, st.dragOld))
				{
					Put(st.drag->cvar, st.dragOld, 0);
					Put(st.drag->cvar, now, ++st.group);
				}
			}
			st.drag = NULL;
			st.dragScroll = qfalse;
		}
		return;
	}

	if (st.bind)
	{
		if (key & K_CHAR_FLAG || key == '`')
		{
			return;
		}
		if (key == A_BACKSPACE || key == A_DELETE)
		{
			BindKey(st.bind, st.bindSlot, -1);
		}
		else if (key != A_ESCAPE && key != A_PAD0_START)
		{
			if (IsPadKey(key) != (SET(st.bind)->pad ? qtrue : qfalse))
			{
				return; // a controller button on the controller page, a key on the others
			}
			BindKey(st.bind, st.bindSlot, key);
		}
		EndBind();
		return;
	}

	if (st.edit && EditKey(menu, key))
	{
		return;
	}
	if (key & K_CHAR_FLAG)
	{
		return;
	}

	if (key == A_MOUSE1)
	{
		Click(menu);
		return;
	}

	if (st.keepUntil || st.leave)
	{
		if (key == A_ENTER || key == A_KP_ENTER)
		{
			if (st.leave)
			{
				st.leave = qfalse;
				Apply();
			}
			else
			{
				st.keepUntil = 0;
				DC->setCVar("ui_settingsKeep", "");
			}
		}
		else if (key == A_ESCAPE)
		{
			if (st.leave)
			{
				st.leave = qfalse;
			}
			else
			{
				GoBack();
			}
		}
		return;
	}
	if (st.zoom)
	{
		if (key == A_ESCAPE || key == A_ENTER || key == A_MOUSE2)
		{
			st.zoom = qfalse;
		}
		else if (key == A_CURSOR_LEFT || key == A_CURSOR_RIGHT)
		{
			StepBy(s->sel, key == A_CURSOR_RIGHT ? 1 : -1);
		}
		return;
	}
	if (st.drop)
	{
		const int n = Choices(st.drop);
		st.keys = key == A_MWHEELUP || key == A_MWHEELDOWN ? st.keys : qtrue;
		switch (key)
		{
		case A_CURSOR_UP: st.dropSel = st.dropSel > 0 ? st.dropSel - 1 : n - 1; break;
		case A_CURSOR_DOWN: st.dropSel = st.dropSel < n - 1 ? st.dropSel + 1 : 0; break;
		case A_MWHEELUP: st.dropTop -= 2; return;
		case A_MWHEELDOWN: st.dropTop += 2; return;
		case A_ENTER:
		case A_KP_ENTER:
		{
			itemDef_t* item = st.drop;
			st.drop = NULL;
			PutItem(item, ChoiceValue(item, st.dropSel));
			Sound(qtrue);
			return;
		}
		case A_ESCAPE:
		case A_MOUSE2:
			st.drop = NULL;
			return;
		default: return;
		}
		if (st.dropSel < st.dropTop)
		{
			st.dropTop = st.dropSel;
		}
		if (st.dropSel >= st.dropTop + DROP_ROWS)
		{
			st.dropTop = st.dropSel - DROP_ROWS + 1;
		}
		return;
	}

	switch (key)
	{
	case A_MWHEELUP:
	case A_MWHEELDOWN:
	{
		const float way = key == A_MWHEELUP ? -PY(121) : PY(121);
		if ((float)DC->cursorx >= s->info.x && s->info.w > 0 && st.infoMax > .5f)
		{
			st.infoScroll += way;
			st.infoScroll = st.infoScroll < 0 ? 0 : st.infoScroll > st.infoMax ? st.infoMax : st.infoScroll;
			return;
		}
		s->scrollTo += way;
		return;
	}
	case A_PAGE_UP: s->scrollTo -= s->list.h * .9f; return;
	case A_PAGE_DOWN: s->scrollTo += s->list.h * .9f; return;
	case A_HOME: s->scrollTo = 0; return;
	case A_END: s->scrollTo = 99999; return;

	case A_CURSOR_UP:
	case A_KP_8:
	case A_CURSOR_DOWN:
	case A_KP_2:
	{
		const int dir = key == A_CURSOR_UP || key == A_KP_8 ? -1 : 1;
		st.keys = qtrue;
		if (st.nav)
		{
			NavStep(menu, dir);
		}
		else
		{
			MoveSel(menu, dir);
		}
		return;
	}
	case A_CURSOR_LEFT:
	case A_CURSOR_RIGHT:
	{
		const int dir = key == A_CURSOR_LEFT ? -1 : 1;
		st.keys = qtrue;
		if (st.nav)
		{
			if (dir > 0)
			{
				if (st.navSel != NavHere(menu))
				{
					OpenPage(menu->items[st.navSel]);
				}
				st.nav = qfalse;
				Sound(qfalse);
			}
			return;
		}
		if (s->sel && RowOf(s->sel) >= 0 && (st.rows[RowOf(s->sel)].kind == ROW_TABS || st.rows[RowOf(s->sel)].kind == ROW_PICTURE))
		{
			if (st.rows[RowOf(s->sel)].kind == ROW_PICTURE)
			{
				DC->setCVar("ui_settingsTab", dir > 0 ? "mouse" : "othercontrols");
			}
			else if (dir > 0 && ChoiceOf(s->sel, Value(s->sel)) == Choices(s->sel) - 1 || dir < 0 && ChoiceOf(s->sel, Value(s->sel)) <= 0)
			{
				DC->setCVar("ui_settingsTab", "pad");
			}
			else
			{
				StepBy(s->sel, dir);
			}
			BuildRows(menu);
			{
				int k;
				for (k = 0; k < st.numRows && st.rows[k].kind != ROW_TABS && st.rows[k].kind != ROW_PICTURE; k++) {}
				s->sel = k < st.numRows ? st.rows[k].item : NULL;
			}
			s->scrollTo = 0;
			Sound(qtrue);
			return;
		}
		if (s->sel && s->sel->type == ITEM_TYPE_BIND)
		{
			st.column = dir > 0 && !SET(s->sel)->pad ? 1 : 0;
			return;
		}
		if (s->sel && IsSetting(s->sel))
		{
			StepBy(s->sel, dir);
			Sound(qtrue);
		}
		return;
	}
	case A_ENTER:
	case A_KP_ENTER:
		st.keys = qtrue;
		if (st.nav)
		{
			if (st.navSel != NavHere(menu))
			{
				OpenPage(menu->items[st.navSel]);
			}
			st.nav = qfalse;
			Sound(qtrue);
			return;
		}
		Enter(s->sel);
		return;

	case A_TAB: // the list of pages and back
		st.keys = qtrue;
		st.nav = st.nav ? qfalse : qtrue;
		st.navSel = NavHere(menu);
		return;

	case A_PAD0_LEFTSHOULDER:
	case A_PAD0_RIGHTSHOULDER:
		st.keys = qtrue;
		st.navSel = NavHere(menu);
		NavStep(menu, key == A_PAD0_LEFTSHOULDER ? -1 : 1);
		OpenPage(menu->items[st.navSel]);
		return;

	case A_MOUSE2:
	case A_ESCAPE:
		if (key == A_MOUSE2)
		{
			return;
		}
		if (st.search[0])
		{
			st.buf[0] = 0;
			SearchChanged(menu);
			return;
		}
		// with keys and controller first back to the list of pages, then out. With the mouse at once
		if (st.keys && !st.nav)
		{
			st.nav = qtrue;
			st.navSel = NavHere(menu);
			return;
		}
		Back();
		return;
	default:
		return;
	}
}

// A controller in the settings: A chooses the row the D-pad is on (with the stick it clicks as everywhere), the shoulder
// buttons change the page. 0 = as in every menu
int Settings_GamepadKey(const menuDef_t* menu, const int key)
{
	if (!menu || !menu->settings)
	{
		return 0;
	}
	switch (key)
	{
	case A_PAD0_LEFTSHOULDER:
	case A_PAD0_RIGHTSHOULDER: return key;
	case A_PAD0_A: return st.keys ? A_ENTER : 0;
	default: return 0;
	}
}

/* ---------------------------------------------------------------- called by ui_shared.c */

void Settings_Paint(menuDef_t* menu)
{
	qboolean listDone = qfalse;
	int i;

	st.menu = menu;
	if (!rec.dirty && !rec.parts && rec.menu == menu && DC->realTime >= rec.time && DC->realTime < rec.until && !st.drag && !st.dragScroll
		&& (int)DC->cursorx == rec.cursorx && (int)DC->cursory == rec.cursory)
	{
		Play();
		return;
	}
	rec.menu = menu;
	rec.time = DC->realTime;
	rec.until = DC->realTime + 200;
	rec.cursorx = (int)DC->cursorx;
	rec.cursory = (int)DC->cursory;
	rec.dirty = rec.parts = qfalse;
	rec.numQuads = rec.numColors = rec.numText = 0;
	picBudget = 1;
	SetUnits();
	LoadFont();
	dry = qfalse;
	clipping = qfalse;
	st.numHits = 0;
	st.sideBySide = qfalse;
	menu->settings->list.h = menu->settings->listFull - (st.numPending ? PY(95) : 0); // the bar for the video restart stands there
	BuildRows(menu);

	for (i = 0; i < menu->itemCount; i++)
	{
		itemDef_t* item = menu->items[i];
		if (SET(item) && SET(item)->row)
		{
			if (!listDone)
			{
				PaintList(menu);
				listDone = qtrue;
			}
			continue;
		}
		PaintItem(menu, item, i);
	}
	if (!listDone)
	{
		PaintList(menu);
	}
	PaintInfo(menu);

	if (st.zoom)
	{
		PaintZoom(menu);
	}
	if (st.drop)
	{
		PaintDrop();
	}
	if (st.keepUntil)
	{
		const int left = st.keepUntil - DC->realTime;
		Until(DC->realTime);
		if (left <= 0)
		{
			GoBack();
		}
		else
		{
			PaintQuestion(TR("KEEP_TITLE"), Fill(TR("KEEP_TEXT"), va("%d", left / 1000 + 1)), TR("KEEP_NO"), HIT_BACKOUT, TR("KEEP_YES"), HIT_KEEP, left / 15000.0f);
		}
	}
	else if (st.leave)
	{
		PaintQuestion(TR("LEAVE_TITLE"), TR("LEAVE_TEXT"), TR("DISCARD"), HIT_STAY, TR("RESTART_NOW"), HIT_LEAVE, -1);
	}
	Play();
	Hover(menu);
}

void Settings_Opened(menuDef_t* menu)
{
	int i;
	rec.dirty = qtrue;
	st.edit = NULL;
	st.drop = NULL;
	st.drag = NULL;
	st.dragScroll = qfalse;
	st.zoom = qfalse;
	st.leave = qfalse;
	st.search[0] = 0;
	st.infoScroll = 0;
	st.hoverKind = 0;
	st.hoverItem = NULL;
	st.peek = NULL;
	if (st.bind)
	{
		EndBind();
	}
	keysRead = qfalse;
	menu->settings->scroll = menu->settings->scrollTo = 0;
	menu->settings->sel = NULL;
	for (i = 0; i < menuCount; i++) // "uimenu" leaves the page before open
	{
		if (Menus[i].settings && &Menus[i] != menu)
		{
			Menus[i].window.flags &= ~(WINDOW_VISIBLE | WINDOW_HASFOCUS);
		}
	}
	if (menu->window.name)
	{
		Q_strncpyz(st.lastPage, menu->window.name, sizeof st.lastPage);
	}
	{
		char keep[16];
		DC->getCVarString("ui_settingsKeep", keep, sizeof keep);
		if (keep[0] && !st.keepUntil)
		{
			st.keepUntil = DC->realTime + 15000;
		}
	}
	st.menu = menu;
}


// every frame, before the menus are painted: after a video restart in the main menu the page comes back
void Settings_Frame(void)
{
	char name[64];
	int i;


	if (st.restartTime && DC->realTime - st.restartTime < 5000)
	{
		return; // the restart comes with the next frame. It clears this
	}
	DC->getCVarString("ui_settingsReturn", name, sizeof name);
	if (!name[0])
	{
		return;
	}
#ifdef SP_GAME
	if (InGame() && st.ran < 700) // a level needs its first frames unpaused, a page pauses it
	{
		st.ran += DC->frameTime < 1 ? 0 : DC->frameTime < 50 ? DC->frameTime : 50;
		return;
	}
#else
	// here the UI has no frames while the level runs without a menu: the console opens the page a moment after the start
	if (InGame() && !st.ran)
	{
		st.ran = 1;
		st.askTime = DC->realTime;
		DC->executeText(EXEC_APPEND, va("wait 60\nui_openmenu %s\n", name));
		return;
	}
#endif
	for (i = 0; i < menuCount; i++)
	{
		if (Menus[i].settings && Menus[i].window.name && !Q_stricmp(Menus[i].window.name, name))
		{
			if (InGame() && !(Menus[i].window.flags & WINDOW_VISIBLE)) // the level is still loading: the command does nothing until it runs
			{
#ifdef SP_GAME
				if (DC->realTime - st.askTime > 200 || DC->realTime < st.askTime)
				{
					st.askTime = DC->realTime;
					DC->executeText(EXEC_APPEND, va("uimenu %s\n", name));
				}
#endif
				return;
			}
			if (InGame() && DC->realTime - st.askTime < 1000 && DC->realTime >= st.askTime)
			{
				return; // the start of the level may close it again
			}
			DC->setCVar("ui_settingsReturn", "");
			if (Menus[i].window.flags & WINDOW_VISIBLE)
			{
				return;
			}
			Menus_CloseAll();
			Menus_ActivateByName(name);
			return;
		}
	}
}

// the UI starts again: names, pictures and items of before are gone
void Settings_Reset(void)
{
	char page[64];
	Q_strncpyz(page, st.lastPage, sizeof page);
	memset(&st, 0, sizeof st);
	Q_strncpyz(st.lastPage, page, sizeof st.lastPage);
	memset(&font, 0, sizeof font);
	numSizes = 0;
	rec.dirty = qtrue;
	numPics = 0;
	keysRead = qfalse;
}

// "open setupMenu" and the like lead to the page that was open last. Only when the old menu is not loaded
const char* Settings_MenuAlias(const char* name)
{
	int i, first = -1, controls = -1;
	const qboolean setup = !Q_stricmp(name, "setupMenu") || !Q_stricmp(name, "ingamesetupMenu") || !Q_stricmp(name, "ingame_setup") || !Q_stricmp(name, "setup_menu") ? qtrue : qfalse;
	const qboolean keys = !Q_stricmp(name, "controlsMenu") || !Q_stricmp(name, "ingamecontrolsMenu") || !Q_stricmp(name, "ingame_controls") || !Q_stricmp(name, "controls_menu") ? qtrue : qfalse;

	if (!setup && !keys)
	{
		return name;
	}
	for (i = 0; i < menuCount; i++)
	{
		if (!Menus[i].window.name)
		{
			continue;
		}
		if (!Q_stricmp(Menus[i].window.name, name))
		{
			return name;
		}
		if (!Menus[i].settings)
		{
			continue;
		}
		if (first < 0)
		{
			first = i;
		}
		if (!Q_stricmp(Menus[i].window.name, "settingsControls"))
		{
			controls = i;
		}
		if (setup && st.lastPage[0] && !Q_stricmp(Menus[i].window.name, st.lastPage))
		{
			return Menus[i].window.name;
		}
	}
	return keys && controls >= 0 ? Menus[controls].window.name : first >= 0 ? Menus[first].window.name : name;
}

settingDef_t* Settings_ItemData(itemDef_t* item)
{
	if (!SET(item))
	{
#ifdef SP_GAME
		item->setting = static_cast<settingDef_t*>(UI_Alloc(sizeof(settingDef_t)));
#else
		item->setting = (settingDef_t*)UI_Alloc(sizeof(settingDef_t));
#endif
		if (item->setting)
		{
			memset(item->setting, 0, sizeof(settingDef_t));
			item->setting->cornerMask = 15;
		}
	}
	return item->setting;
}

settingsMenu_t* Settings_MenuData(menuDef_t* menu)
{
	if (!menu->settings)
	{
#ifdef SP_GAME
		menu->settings = static_cast<settingsMenu_t*>(UI_Alloc(sizeof(settingsMenu_t)));
#else
		menu->settings = (settingsMenu_t*)UI_Alloc(sizeof(settingsMenu_t));
#endif
		if (menu->settings)
		{
			memset(menu->settings, 0, sizeof(settingsMenu_t));
		}
	}
	return menu->settings;
}

// "settings reset | undo | apply | discard | back" in the scripts of a page
void Settings_Script(const char* what)
{
	rec.dirty = qtrue;
	if (!st.menu || !st.menu->settings)
	{
		return;
	}
	if (!Q_stricmp(what, "reset"))
	{
		ResetMenu(st.menu);
	}
	else if (!Q_stricmp(what, "undo"))
	{
		Undo();
	}
	else if (!Q_stricmp(what, "apply"))
	{
		Apply();
	}
	else if (!Q_stricmp(what, "discard"))
	{
		st.numPending = 0;
	}
	else if (!Q_stricmp(what, "back"))
	{
		Back();
	}
}

/* ---------------------------------------------------------------- the keywords of the menu files */

// the next word or text. Commas and semicolons between the words of a list are skipped
static qboolean Word(const int handle, const char** out)
{
	while (1)
	{
#ifdef SP_GAME
		static char word[MAX_TOKENLENGTH];
		const char* t = PC_ParseExt();
		(void)handle;
		if (!t)
		{
			return qfalse;
		}
		Q_strncpyz(word, t, sizeof word);
#else
		static pc_token_t token;
		const char* word = token.string;
		if (!trap->PC_ReadToken(handle, &token))
		{
			return qfalse;
		}
#endif
		if ((word[0] == ',' || word[0] == ';') && !word[1])
		{
			continue;
		}
		*out = word;
		return qtrue;
	}
}

static const char* OneText(const int handle)
{
	const char* w = "";
	Word(handle, &w);
	return String_Alloc(w);
}

static float OneNumber(const int handle)
{
	const char* w = "0";
	Word(handle, &w);
	return (float)atof(w);
}

// { "a", "b", "c" }. "-" is an empty place
static int List(const int handle, const char*** out)
{
	const char* words[128];
	const char* w;
	int n = 0, guard = 0; // SP gives empty words after the end of the file

	*out = NULL;
	if (!Word(handle, &w) || w[0] != '{')
	{
		return 0;
	}
	while (++guard < 1000 && Word(handle, &w) && !(w[0] == '}' && !w[1]))
	{
		if (n < 128)
		{
			words[n++] = !strcmp(w, "-") ? "" : String_Alloc(w);
		}
	}
	if (n)
	{
#ifdef SP_GAME
		*out = static_cast<const char**>(UI_Alloc(n * static_cast<int>(sizeof(char*))));
#else
		*out = (const char**)UI_Alloc(n * (int)sizeof(char*));
#endif
		if (!*out)
		{
			return 0;
		}
		memcpy(*out, words, n * sizeof(char*));
	}
	return n;
}

static int Numbers(const int handle, float** out)
{
	const char** words;
	const int n = List(handle, &words);
	int i;
	*out = NULL;
	if (n)
	{
#ifdef SP_GAME
		*out = static_cast<float*>(UI_Alloc(n * static_cast<int>(sizeof(float))));
#else
		*out = (float*)UI_Alloc(n * (int)sizeof(float));
#endif
		for (i = 0; *out && i < n; i++)
		{
			(*out)[i] = (float)atof(words[i]);
		}
	}
	return *out ? n : 0;
}

// three texts: { "cvar", "values", "text" }
static void Condition(const int handle, const char** cvar, const char** vals, const char** text)
{
	const char** words;
	const int n = List(handle, &words);
	*cvar = n > 1 ? words[0] : NULL;
	*vals = n > 1 ? words[1] : NULL;
	if (text)
	{
		*text = n > 2 ? words[2] : "";
	}
}

qboolean Settings_ItemKeyword(itemDef_t* item, const char* key, const int handle)
{
	static const char* const flags[] = { "row", "advanced", "restart", "cards", "toggle", "uppercase", "important", "fit" };
	static const char* const others[] = { "renderer", "corner", "corners", "default", "step", "factor", "unit", "showIf", "needIf", "warnIf",
		"moretext", "live", "pad", "pictures", "clips", "pictureValues", "explain", "explainValues", "choiceExec", "presets" };
	settingDef_t* s;
	int f, o;

	for (f = 0; f < 8 && Q_stricmp(key, flags[f]); f++) {}
	for (o = 0; o < 20 && Q_stricmp(key, others[o]); o++) {}
	if (f == 8 && o == 20)
	{
		return qfalse;
	}
	s = Settings_ItemData(item);
	if (!s)
	{
		return qfalse;
	}
	switch (f)
	{
	case 0: s->row = qtrue; return qtrue;
	case 1: s->advanced = qtrue; return qtrue;
	case 2: s->restart = qtrue; return qtrue;
	case 3: s->cards = qtrue; return qtrue;
	case 4: s->toggle = qtrue; return qtrue;
	case 5: s->upper = qtrue; return qtrue;
	case 6: s->important = qtrue; return qtrue;
	case 7: s->fit = qtrue; return qtrue;
	default: break;
	}
	switch (o)
	{
	case 0: s->renderer = (int)OneNumber(handle); break;
	case 1: s->corner = OneNumber(handle); item->window.borderSize = 0; break; // the engine moves an item in by its border
	case 2: s->cornerMask = (int)OneNumber(handle); break;
	case 3: s->defval = OneText(handle); break;
	case 4: s->step = OneNumber(handle); break;
	case 5: s->factor = OneNumber(handle); break;
	case 6: s->unit = OneText(handle); break;
	case 7: Condition(handle, &s->showCvar, &s->showVals, NULL); break;
	case 8: Condition(handle, &s->needCvar, &s->needVals, &s->needText); break;
	case 9: Condition(handle, &s->warnCvar, &s->warnVals, &s->warnText); break;
	case 10: s->more = OneText(handle); break;
	case 11: s->live = OneText(handle); break;
	case 12: s->pad = OneText(handle); break;
	case 13: s->numPics = List(handle, &s->pics); break;
	case 14: if (Numbers(handle, &s->picFps) < s->numPics) { s->picFps = NULL; } break;
	case 15: if (Numbers(handle, &s->picVals) < s->numPics) { s->picVals = NULL; } break;
	case 16: s->numExplain = List(handle, &s->explain); break;
	case 17: if (Numbers(handle, &s->explainVals) < s->numExplain) { s->explainVals = NULL; } break;
	case 18: s->numExec = List(handle, &s->exec); break;
	case 19: s->numPresets = List(handle, &s->presets) / 2; break;
	default: break;
	}
	return qtrue;
}

static void OneRect(const int handle, rectDef_t* r)
{
	r->x = OneNumber(handle);
	r->y = OneNumber(handle);
	r->w = OneNumber(handle);
	r->h = OneNumber(handle);
}

qboolean Settings_MenuKeyword(menuDef_t* menu, const char* key, const int handle)
{
	settingsMenu_t* s;
	if (Q_stricmp(key, "settingsPage") && Q_stricmp(key, "changedPage") && Q_stricmp(key, "listRect") && Q_stricmp(key, "infoRect"))
	{
		return qfalse;
	}
	s = Settings_MenuData(menu);
	if (!s)
	{
		return qfalse;
	}
	if (!Q_stricmp(key, "settingsPage"))
	{
		s->title = OneText(handle);
	}
	else if (!Q_stricmp(key, "changedPage"))
	{
		s->changedPage = qtrue;
	}
	else
	{
		OneRect(handle, !Q_stricmp(key, "listRect") ? &s->list : &s->info);
		s->listFull = s->list.h;
	}
	return qtrue;
}

// a slip in a menu file must not end in a crash: what does not fit together is left out
void Settings_CheckMenu(menuDef_t* menu)
{
	int i;
	if (!menu->settings)
	{
		return;
	}
	if (!menu->settings->title)
	{
		menu->settings->title = "";
	}
	for (i = 0; i < menu->itemCount; i++)
	{
		itemDef_t* item = menu->items[i];
		settingDef_t* s = SET(item);
		if (!s && item->window.group && !Q_stricmp(item->window.group, "nav"))
		{
			continue;
		}
		if (!s)
		{
			continue;
		}
		if (IsSlider(item) && (s->numPics && !s->picVals || s->numExplain && !s->explainVals))
		{
			Com_Printf("settings: %s (%s) needs pictureValues / explainValues\n", item->cvar ? item->cvar : "?", menu->window.name);
			s->numPics = s->picVals ? s->numPics : 0;
			s->numExplain = s->explainVals ? s->numExplain : 0;
		}
		if ((item->type == ITEM_TYPE_BIND || item->type == ITEM_TYPE_SLIDER || item->type == ITEM_TYPE_NUMERICFIELD) && (!item->cvar || !EDIT(item)))
		{
			Com_Printf("settings: a row of %s has no cvar\n", menu->window.name);
			s->row = qfalse;
		}
		if (item->type == ITEM_TYPE_MULTI && (!item->cvar || !MULTI(item) || !MULTI(item)->count))
		{
			Com_Printf("settings: a row of %s has no choices\n", menu->window.name);
			s->row = qfalse;
		}
		if (!item->text)
		{
			item->text = (char*)String_Alloc("");
		}
		if (item->type != ITEM_TYPE_SLIDER && s->numPics > Choices(item))
		{
			s->numPics = Choices(item);
		}
	}
}
