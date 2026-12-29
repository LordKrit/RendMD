/*
===========================================================================
MovieDuels: a character's own version of its preview pose (character menus of SP and MP, 2026-12-23)
===========================================================================

The menu tables give every character a select animation (BOTH_SABERFAST_STANCE_JKA...). Each humanoid set had its own
version of it, so Anakin, Dooku or Vader stood there in their own stance. Since all sets are merged into the Master
_humanoid (game/anims_variants.h: NAME_SET, e.g. BOTH_SABERFAST_STANCE_JKA_ANI) the game plays a character's versions
through his animation style, but the menus played the general animation for everybody.
MD_PreviewOwnAnim gives the menus the same version: the style is the one of the set the model.glm names
(qcommon/md_animstyle_sets.h). C and C++ (SP ui, MP ui).
*/

#ifndef MD_PREVIEWSTANCE_H
#define MD_PREVIEWSTANCE_H

#include "qcommon/md_animstyle_sets.h"

// NAME_<suffix> of each animation style (CS_* / ANIMSTYLE_* order, as NPC_stats.cpp and bg_panimate.c)
static const char* const md_previewStyleSuffix[] =
{
	0, "ANI", "BDROID", "BEN", "CAL", "CLO", "DF2", "DOOKU", "GALEN", "GON", "GRIEV", "JANGO", "KOTOR", "LUKE", "MACE",
	"MAUL", "MD", "OBI", "OBI3", "PAL", "REB", "REN", "REY", "VADER", "YODA", "AHSOKA"
};

// anim, or the style's own version of it when the animation set (animations) has one.
// table: animTable (its index is the animation number)
static inline int MD_PreviewOwnAnim(const int anim, const int style, const animation_t* animations, const stringID_table_t* table)
{
	int i;
	size_t len;

	if (style <= 0 || style >= (int)(sizeof md_previewStyleSuffix / sizeof md_previewStyleSuffix[0])
		|| !animations || anim < 0 || anim >= MAX_ANIMATIONS || !table[anim].name)
	{
		return anim;
	}
	len = strlen(table[anim].name);
	for (i = 0; i < MAX_ANIMATIONS && table[i].name; i++)
	{
		if (!Q_stricmpn(table[i].name, table[anim].name, (int)len) && table[i].name[len] == '_'
			&& !Q_stricmp(table[i].name + len + 1, md_previewStyleSuffix[style]))
		{
			return animations[i].numFrames > 0 ? i : anim;
		}
	}
	return anim;
}
#endif // MD_PREVIEWSTANCE_H
