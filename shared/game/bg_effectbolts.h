// MP: the points of a model that EV_PLAY_EFFECT_BOLTED plays an effect on (G_PlayBoltedEffect, cg_event.c), 2026-12-29.
// The server and every client number the bolts of a model in the order they add them, so a number of the server's means
// another point, or none, on a client (the mutant rancor's breath was not seen). The event carries the place of the name
// in this list instead (s.weapon, 1 = the first), and the client looks its own number up. New names go at the end.
#pragma once

static const char* const bg_effectBolts[] =
{
	"*head_mouth", // EFFECT_BOLT_MOUTH
	"*head_front",
	"*r_hand",
	"*l_hand",
	"*jet1",
	"*jet2",
	"cranium",
	"thoracic",
};

#define NUM_EFFECT_BOLTS ((int)(sizeof bg_effectBolts / sizeof bg_effectBolts[0]))
#define EFFECT_BOLT_MOUTH 1
