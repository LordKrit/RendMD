/*
===========================================================================
MovieDuels: which animation style a model plays (Update 9, 2026-11-22)
===========================================================================

Every model.glm names the humanoid animation set it was made for (e.g. models/players/_humanoid_ani/_humanoid).
All those sets' animations are in the Master _humanoid set as NAME_SET (BOTH_RUN2_ANI...), and each animation style
plays its set's versions. So a model's style follows from the set its model.glm names: a model made for
_humanoid_ani plays CS_ANAKIN, whatever its NPC file says, and it keeps doing so when the per-character set folders
are gone (the name in model.glm stays). Models on the plain _humanoid set (or anything else) get 0 here and keep the
style their NPC file / model table gives them.

C and C++ (SP game, MP game / cgame). Style numbers: SP Animationstyles_t (teams.h) = MP animStyle_t (bg_public.h).
*/

#ifndef MD_ANIMSTYLE_SETS_H
#define MD_ANIMSTYLE_SETS_H

typedef struct mdAnimSetStyle_s
{
	const char* folder; // models/players/<folder>/
	int style;          // CS_* / ANIMSTYLE_*
} mdAnimSetStyle_t;

static const mdAnimSetStyle_t md_animSetStyles[] =
{
	{ "_humanoid_ani", 1 },      // CS_ANAKIN
	{ "_humanoid_bdroid", 2 },   // CS_BATTLEDROID
	{ "_humanoid_ben", 3 },      // CS_BENKENOBI
	{ "_humanoid_cal", 4 },      // CS_CAL_KESTIS
	{ "_humanoid_clo", 5 },      // CS_CLONETROOPER
	{ "_humanoid_df2", 6 },      // CS_DARKFORCES2
	{ "_humanoid_dooku", 7 },    // CS_COUNT_DOOKU
	{ "_humanoid_galen", 8 },    // CS_GALEN_MAREK
	{ "_humanoid_gon", 9 },      // CS_QUI_GON_JINN
	{ "_humanoid_grievous", 10 },// CS_GRIEVOUS
	{ "_humanoid_jango", 11 },   // CS_JANGO
	{ "_humanoid_kotor", 12 },   // CS_KOTOR
	{ "_humanoid_luke", 13 },    // CS_LUKE_SKYWALKER
	{ "_humanoid_mace", 14 },    // CS_MACE_WINDU
	{ "_humanoid_maul", 15 },    // CS_MAUL
	{ "_humanoid_md", 16 },      // CS_MOVIEDUELS
	{ "_humanoid_obi", 17 },     // CS_OBIWAN
	{ "_humanoid_obi3", 18 },    // CS_OBIWAN_EP3
	{ "_humanoid_pal", 19 },     // CS_PALPATINE
	{ "_humanoid_reb", 20 },     // CS_REBELS
	{ "_humanoid_ren", 21 },     // CS_KYLO_REN
	{ "_humanoid_rey", 22 },     // CS_REY
	{ "_humanoid_vader", 23 },   // CS_VADER
	{ "_humanoid_yoda", 24 },    // CS_YODA
	{ "_humanoid_ahsoka", 25 },  // CS_AHSOKA
	{ "_humanoid_grievous_fa", 10 }, // CS_GRIEVOUS on his own skeleton, see MD_IsFourArmSet
};

// Models whose model.glm names another set than the one they play (2026-12-26): Ahsoka's name Starkiller's or the plain
// one, she has a set of her own now; the new versions of Plo Koon and Eeth Koth name the plain set, they were made for
// _humanoid_md
static const mdAnimSetStyle_t md_modelStyles[] =
{
	{ "ahsoka", 25 },            // CS_AHSOKA
	{ "ahsoka_rebels", 25 },     // CS_AHSOKA
	{ "ahsoka_s7", 25 },         // CS_AHSOKA
	{ "ahsoka_tm", 25 },         // CS_AHSOKA
	{ "eeth_koth", 16 },         // CS_MOVIEDUELS
	{ "plo_koon", 16 },          // CS_MOVIEDUELS
	{ "plo_tcw", 16 },           // CS_MOVIEDUELS
};

// The style a table has for the folder in a path ("models/players/_humanoid_ani/_humanoid", "plo_koon/default"), 0 when
// it is not listed. Whole folder names only ("_humanoid_obi" is not "_humanoid_obi3").
static inline int MD_StyleForFolder(const mdAnimSetStyle_t* table, const int count, const char* path)
{
	const char* folder;
	const char* end;
	int len;
	int i;

	if (!path || !path[0])
	{
		return 0;
	}
	folder = path;
	if (!Q_stricmpn(folder, "models/players/", 15))
	{
		folder += 15;
	}
	end = folder;
	while (*end && *end != '/' && *end != '\\')
	{
		end++;
	}
	len = (int)(end - folder);
	for (i = 0; i < count; i++)
	{
		if ((int)strlen(table[i].folder) == len && !Q_stricmpn(folder, table[i].folder, len))
		{
			return table[i].style;
		}
	}
	return 0;
}

// General Grievous' own skeleton (2026-12-26): the Master set's 53 bones, a second pair of arms (lclavical_b ...
// rhand_b, bolts *r_hand_b / *l_hand_b), shoulder plates and cape bones. It is no copy of the Master set: his own table
// has two copies, two arms (CS_GRIEVOUS: NAME_GRIEV in the base anims' place) and four arms (CS_GRIEVOUS4: NAME_GRIEV4
// over them). path: a set folder, a path under models/players/ or a copy's name in SP ("..._fa@GRIEV4").
#define MD_FOUR_ARM_SET "_humanoid_grievous_fa"
static inline int MD_IsFourArmSet(const char* path)
{
	const int len = (int)(sizeof MD_FOUR_ARM_SET - 1);

	if (!path || !path[0])
	{
		return 0;
	}
	if (!Q_stricmpn(path, "models/players/", 15))
	{
		path += 15;
	}
	return !Q_stricmpn(path, MD_FOUR_ARM_SET, len)
		&& (!path[len] || path[len] == '/' || path[len] == '\\' || path[len] == '@') ? 1 : 0;
}

// His model on the Master set's skeleton: a scene's figure for the player. The scenes of Jedi Academy and Jedi Outcast play
// the maps' own cutscene clips (_humanoid_<map>), his skeleton has none of them. skin: the one his own model wears - the
// default has the cape there, the older model has it as a skin.
#define MD_FOUR_ARM_SCENE_MODEL "grievous"
static inline const char* MD_FourArmSceneSkin(const char* skin)
{
	return !skin || !skin[0] || !Q_stricmp(skin, "default") ? "cape" : "default";
}

// How far his sabers hang below the hip tags (5 for the others: his hips are flat plates, the long hilts stood up over them)
// and, with all four on his belt, how far the rear hands' ones from the tags at the back of the hips (*hip_br / *hip_bl):
// out to the side, back
#define MD_FOUR_ARM_BELT_DOWN 10.0f
#define MD_FOUR_ARM_BELT_OUT 1.5f
#define MD_FOUR_ARM_BELT_BACK 2.0f

// The surface of his second pair of arms behind this one of the first, NULL: none (a cut limb takes both, two arms)
static inline const char* MD_RearLimb(const char* limb)
{
	static const char* const front[4] = { "l_arm", "r_arm", "l_hand", "r_hand" };
	static const char* const rear[4] = { "l_arm_b", "r_arm_b", "l_hand_b", "r_hand_b" };
	int i;

	for (i = 0; limb && i < 4; i++)
	{
		if (!Q_stricmp(limb, front[i]))
		{
			return rear[i];
		}
	}
	return 0;
}

// The style of the set in an animation set path (model.glm animName): 0 when it is no character set
static inline int MD_StyleForAnimSet(const char* gla_name)
{
	return MD_StyleForFolder(md_animSetStyles, (int)(sizeof md_animSetStyles / sizeof md_animSetStyles[0]), gla_name);
}

// The style of a model ("folder", "folder/skin" or a path under models/players/): its own line in md_modelStyles, else
// the one of the set its model.glm names (gla_name)
static inline int MD_StyleForModel(const char* model, const char* gla_name)
{
	const int own = MD_StyleForFolder(md_modelStyles, (int)(sizeof md_modelStyles / sizeof md_modelStyles[0]), model);

	return own ? own : MD_StyleForAnimSet(gla_name);
}

// The animation set a model.glm names: its header holds animName[64] at byte 72 (ident, version, name[64]).
// buf = the first 136 (or more) bytes of the file, len = how many were read.
static inline void MD_GlmAnimName(const char* buf, const int len, char* out, const int out_size)
{
	int i;

	out[0] = 0;
	if (len < 136 || buf[0] != '2' || buf[1] != 'L' || buf[2] != 'G' || buf[3] != 'M')
	{
		return;
	}
	for (i = 0; i < 64 && i < out_size - 1 && buf[72 + i]; i++)
	{
		out[i] = buf[72 + i];
	}
	out[i] = 0;
}
#endif // MD_ANIMSTYLE_SETS_H
