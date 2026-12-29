/*
===========================================================================
cg_face.cpp -- Face9: mouths that speak, expressions, blinks, eyes and heads that live

Face9 is made by LordKrit, https://github.com/LordKrit/Face9, GNU General Public License version 2, like this code. Here it
is one file for single player and multiplayer.

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================

cg_face9 0 (the default): the faces of before, Raven's blinks and FACE_ clips. cg_face9 1: Face9. It can be switched in the game.

Whose face: ext_data/faces/<folder of the model>.face, for a model with a face rig of its own. Everybody else on the game's
normal skeleton takes ext_data/faces/_humanoid.face, but droids don't. Such a file lists the bones of the face with their base
pose and a number of poses, each a small turn (axis * angle, radians) and shift of some of the bones:

	face 1
	bone <name> <12 numbers: its base pose, 3 rows of 4>
	pose <name>
	<bone> <turn: x y z> <shift: x y z>
	end

The shapes of the mouth have the letters of Rhubarb Lip Sync: A (M B P), B (most consonants), C (E), D (A), E (O), F (OO W),
G (F V), H (L), X (rest). The other poses are expressions, and "blink".

How somebody behaves: ext_data/faces/profiles.txt, by the folder of the model or "default".

A voice line: <sound>.lip beside the sound says when the mouth has which shape (lines "<seconds> <shape>", what Rhubarb writes),
and <sound>.dir directs brows, head and eyes through the line. Without a .lip file the mouth goes with the loudness.

On the console and in cfg files (docs of Face9 on GitHub; "who" see FindWho):

	faceinfo [who]
	faceexpr <who> <pose|none> [weight] [seconds, 0: until told otherwise] [milliseconds to blend]
	faceidle <who> on|off|<profile>
	facelook <who> <who2|off>
	facelip <who> <sound>
	cineaudio play <sound> [who], cineaudio stop [who]

What is different from LordKrit's: one code for both games; the pose file for the normal skeleton; without a .lip file more
shapes and heads that nod with the voice; faces that are far away or not in the picture cost nothing; the eyes and faces a
script sets come first (SET_FACEEYESCLOSED, SET_FACESMILE ...); springs are solved exactly, the same at every frame rate. The part for
the Cinematic Studio is left out.
*/

#include "game/shr_names.h"
#include "cgame/cgi_names.h"

// (the standard library first: MP's headers have to be in extern "C", and it must not)
#include <algorithm>
#include <cassert>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#ifdef SP_GAME
#include "cgame/cg_headers.h"
#include "cgame/cg_media.h"
#include "cgame/cg_camera.h"
#include "game/ghoul2_shared.h"
#include "game/anims.h"
#include "game/g_vehicles.h"
#include "game/wp_saber.h"
#include "rd-common/tr_types.h"
#else
extern "C"
{
#include "cgame/cg_local.h"
#include "ghoul2/G2.h"
#include "game/anims.h"
#include "rd-common/tr_types.h"
}
#endif
#include "game/md_forcecrush.h" // the droids that are known by their model only
#include "cgame/cg_face.h"

#ifdef SP_GAME
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
#else
extern "C" float CG_LookTargetSpeed(const centity_t* cent); // cg_players.c: how fast he looks there, faster to an enemy
extern "C" qboolean in_camera; // cg_camera.c
#endif

namespace
{
	constexpr float FACE_RANGE = 700.0f; // units, with a field of view of 90 degrees: further away nobody sees a face move

	// ---------------------------------------------------------------------------------------------------------------------
	// What is read from the files
	// ---------------------------------------------------------------------------------------------------------------------

	// the shapes of the mouth
	enum : int
	{
		SHAPE_A,
		SHAPE_B,
		SHAPE_C,
		SHAPE_D,
		SHAPE_E,
		SHAPE_F,
		SHAPE_G,
		SHAPE_H,
		SHAPE_X,
		SHAPES
	};
	const char* const s_shapeNames[SHAPES] = { "A", "B", "C", "D", "E", "F", "G", "H", "X" };
	// how far the jaw is open in each, the widest is about half
	constexpr float s_shapeOpen[SHAPES] = { 0.0f, 0.0698f, 0.2446f, 0.5348f, 0.3199f, 0.1144f, 0.0167f, 0.2027f, 0.0f };

	struct Key // what a pose does to one bone
	{
		int bone = 0;
		float v[6] = {}; // the turn (axis * angle) and the shift
	};
	using Pose = std::vector<Key>;

	struct Bone
	{
		std::string name;
		float base[3][4] = {};
		float inverse[3][4] = {};
		bool lip = false; // in a shape of the mouth it rides the lips' spring, any other bone the jaw's
		bool mouth = false; // belongs to the words while he talks
		int gaze = 0; // 1 the left eye, 2 the right one: each turns by itself
		int nostril = 0; // 1 the left one, 2 the right one
	};

	struct Def // a .face file
	{
		std::vector<Bone> bones;
		std::map<std::string, Pose> poses;
		// the ones asked for all the time
		const Pose* shape[SHAPES] = {};
		const Pose* blink = nullptr;
		const Pose* browUp = nullptr;
		const Pose* browIn = nullptr;
		const Pose* lidSoft = nullptr;
		const Pose* sideLeft = nullptr;
		const Pose* sideRight = nullptr;
		const Pose* lookLeft = nullptr;
		const Pose* lookRight = nullptr;
		const Pose* lookUp = nullptr;
		const Pose* lookDown = nullptr;
		const Pose* nasalBreath = nullptr;

		const Pose* Find(const std::string& name) const
		{
			const auto at = poses.find(name);
			return at == poses.end() ? nullptr : &at->second;
		}
	};

	struct Profile // how somebody behaves (profiles.txt). Degrees and seconds, if nothing else is said
	{
		std::vector<std::pair<std::string, float>> moods; // pose and how often it comes ("neutral": none)
		float moodStrength = 0.35f;
		float moodHold[2] = { 4.0f, 10.0f };
		float blinkGap[2] = { 2.0f, 6.0f };
		// A whole blink in ms. High-speed film: 76 ms to close, 58 ms shut, 97 % open again after 299 ms; viewers liked 7 to 9
		// frames at 30 a second best.
		float blinkLength[2] = { 200.0f, 300.0f };
		float doubleBlink = 0.12f; // the chance of it
		float halfBlink = 0.10f;
		float pauseBlink = 0.35f; // ... of a blink in a pause of a line
		float vergence = 1.0f; // how far both eyes turn in to something near: 0 not at all, 1 as real eyes, -1 the other way
		float saccadeGap[2] = { 0.6f, 2.5f };
		float saccadeSize = 3.0f; // the small moves of idle eyes
		float glance = 0.12f; // the chance that one is a glance aside
		float glanceSize = 14.0f;
		float micro = 0.12f; // how much brows and lids drift
		std::string combatPose = "focus";
		float combatMost = 0.6f;
		float combatRise = 0.6f; // a second
		float combatFall = 0.12f;
		float talkEmphasis = 0.5f; // how high the brows go on a stressed syllable
		// The head. Only with visDynamics; headDrift 0 0 0, breath 0 0, nod 0 and headShift 0 0 0: it is still.
		float headDrift[3] = { 0.9f, 1.4f, 0.7f }; // a slow drift: pitch, yaw, roll
		float breath = 0.3f;
		float breathRate = 0.24f; // a second
		float nod = 1.8f; // on a stressed syllable
		float headTalk = 1.5f; // so much more drift while he talks
		float headFollow = 0.3f; // the part of an eye's move the head goes along with
		// Attitudes the head takes and holds (yaw, pitch, roll), at the start of a phrase and on stressed syllables, no sooner than
		// shiftGap after the last. By filmed dialogue close-ups: the head wobbles by about 2.3 degrees of yaw, .8 of pitch and .6
		// of roll while somebody talks.
		float headShift[3] = { 7.0f, 2.2f, 2.4f };
		float shiftGap[2] = { 0.9f, 2.2f };
		float shiftHz = 1.1f; // the spring that takes it there
		float headLead = 0.12f; // the head is so much ahead of the voice
		float mouthAsym = 0.0f; // one corner of the mouth pulls more, it changes with the attitude: how much
		float speechJitter = 0.0f; // the head's quick small moves while he talks, by how open the mouth is
		// The mouth has weight: jaw (with teeth, tongue, cheeks) and lips each ride a spring, so a move speeds up and slows down;
		// lips that meet take the quicker rate. Hz of the jaw, Hz to a contact, Hz of the lips, their damping. 0: a plain blend of
		// 45 ms, and the head is left to the game.
		float mouthSpring[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

		bool MovesHead() const
		{
			return mouthSpring[0] > 0.0f;
		}
	};

	// a number out of a file or from the console. One that is none ("nan", 1e99) counts as 0
	float NumberOf(const char* const text)
	{
		const double number = atof(text);
		return number > -1.0e6 && number < 1.0e6 ? static_cast<float>(number) : 0.0f;
	}

	struct LipKey // .lip: from then on the mouth has this shape
	{
		int ms = 0;
		int shape = SHAPE_X;
	};
	struct LipExpression // .lip: "e <seconds> <pose> [weight] [milliseconds to blend]"
	{
		int ms = 0;
		std::string pose;
		float weight = 1.0f;
		float blend = 300.0f;
	};
	struct Direction // .dir: "<kind> <seconds> ..."
	{
		int ms = 0;
		char kind = 0;
		std::vector<std::string> words;

		float Number(const size_t i, const float otherwise) const
		{
			return i < words.size() ? NumberOf(words[i].c_str()) : otherwise;
		}
	};
	struct Line // what lies beside the sound of a voice line
	{
		std::vector<LipKey> lip;
		std::vector<LipExpression> expressions;
		std::vector<Direction> directions;
		int length = 0; // ms
	};
	struct Sound
	{
		std::string name;
		bool looked = false; // for its files
		std::shared_ptr<const Line> line; // none: it has no files
	};

	struct Model // what is known of the face of a model
	{
		std::string folder;
		const Def* def = nullptr; // none: it has no face to move
		bool general = false; // the def is the one for everybody
		bool eyeballs = false; // it has bones for them ("eyeball_l", "eyeball_r")
		std::vector<char> has; // which bones of the def its skeleton has
	};

	std::map<std::string, std::unique_ptr<Def>> s_defs; // by the name of the file
	std::map<std::string, Profile> s_profiles;
	bool s_profilesRead = false;
	std::map<std::string, Model> s_models; // by the folder
	std::vector<Sound> s_sounds; // by the handle

	std::string Lower(std::string text)
	{
		for (char& c : text)
		{
			c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
		}
		return text;
	}

	bool ReadText(const std::string& path, std::string& text)
	{
		text.clear();
#ifdef SP_GAME
		char* buffer = nullptr;
		const long length = gi.FS_ReadFile(path.c_str(), reinterpret_cast<void**>(&buffer));
		if (buffer)
		{
			if (length > 0)
			{
				text.assign(buffer, static_cast<size_t>(length));
			}
			gi.FS_FreeFile(buffer);
		}
#else
		fileHandle_t file = 0;
		const int length = trap->FS_Open(path.c_str(), &file, FS_READ);
		if (file)
		{
			if (length > 0)
			{
				text.resize(static_cast<size_t>(length));
				trap->FS_Read(&text[0], length, file);
			}
			trap->FS_Close(file);
		}
#endif
		return !text.empty();
	}

	class Words // of a text, line by line
	{
	public:
		explicit Words(const std::string& text) : p(text.c_str())
		{
		}

		// the next one in this line, no: the line is over, or the rest of it is a comment
		bool Next()
		{
			while (*p == ' ' || *p == '\t' || *p == '\r')
			{
				p++;
			}
			const char* const start = p;
			while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
			{
				p++;
			}
			word.assign(start, p);
			if (word[0] == '#' || word.compare(0, 2, "//") == 0)
			{
				word.clear();
				p = start;
			}
			return !word.empty();
		}

		float Number(const float otherwise = 0.0f)
		{
			return Next() ? NumberOf(word.c_str()) : otherwise;
		}

		void Numbers(float* to, const int count)
		{
			for (int i = 0; i < count; i++)
			{
				to[i] = Number();
			}
		}

		// no: the text is over
		bool NextLine()
		{
			while (*p && *p != '\n')
			{
				p++;
			}
			if (!*p)
			{
				return false;
			}
			p++;
			return true;
		}

		std::string word;

	private:
		const char* p;
	};

	// false: there is none (a number is missing in the file)
	bool Invert(const float m[3][4], float out[3][4])
	{
		// (a general inverse: a base pose can be scaled)
		const float a = m[0][0], b = m[0][1], c = m[0][2];
		const float d = m[1][0], e = m[1][1], f = m[1][2];
		const float g = m[2][0], h = m[2][1], i = m[2][2];
		const float x = e * i - f * h, y = f * g - d * i, z = d * h - e * g;
		const float det = a * x + b * y + c * z;
		const float size = std::sqrt((a * a + b * b + c * c) * (d * d + e * e + f * f) * (g * g + h * h + i * i));
		if (std::fabs(det) <= 1e-6f * size)
		{
			return false;
		}
		const float r[3][3] = {
			{ x / det, (c * h - b * i) / det, (b * f - c * e) / det },
			{ y / det, (a * i - c * g) / det, (c * d - a * f) / det },
			{ z / det, (b * g - a * h) / det, (a * e - b * d) / det }
		};
		for (int row = 0; row < 3; row++)
		{
			for (int col = 0; col < 3; col++)
			{
				out[row][col] = r[row][col];
			}
			out[row][3] = -(r[row][0] * m[0][3] + r[row][1] * m[1][3] + r[row][2] * m[2][3]);
		}
		return true;
	}

	void Multiply(const float a[3][4], const float b[3][4], float out[3][4])
	{
		for (int row = 0; row < 3; row++)
		{
			for (int col = 0; col < 4; col++)
			{
				out[row][col] = a[row][0] * b[0][col] + a[row][1] * b[1][col] + a[row][2] * b[2][col] + (col == 3 ? a[row][3] : 0.0f);
			}
		}
	}

	bool Holds(const std::string& name, const char* const part)
	{
		return name.find(part) != std::string::npos;
	}

	// ext_data/faces/<name>.face, read once in a map. None: there is no such file
	const Def* DefOf(const std::string& name)
	{
		const auto known = s_defs.find(name);
		if (known != s_defs.end())
		{
			return known->second.get();
		}
		std::unique_ptr<Def>& made = s_defs[name];
		std::string text;
		if (!ReadText("ext_data/faces/" + name + ".face", text))
		{
			return nullptr;
		}
		std::unique_ptr<Def> def = std::make_unique<Def>();
		std::map<std::string, int> byName;
		Pose* pose = nullptr;
		Words in(text);
		do
		{
			if (!in.Next())
			{
				continue;
			}
			if (in.word == "bone")
			{
				Bone bone;
				in.Next();
				bone.name = in.word;
				for (float (&row)[4] : bone.base)
				{
					in.Numbers(row, 4);
				}
				if (!Invert(bone.base, bone.inverse))
				{
					Com_Printf("face: the bone %s in ext_data/faces/%s.face has no base pose\n", bone.name.c_str(), name.c_str());
					continue;
				}
				const std::string lower = Lower(bone.name);
				bone.lip = Holds(lower, "lip") || lower.compare(0, 6, "corner") == 0;
				bone.mouth = Holds(lower, "lip") || Holds(lower, "jaw") || Holds(lower, "chin") || Holds(lower, "tongue")
					|| Holds(lower, "mouth") || Holds(lower, "teeth");
				bone.gaze = lower == "gaze_l" ? 1 : lower == "gaze_r" ? 2 : 0;
				bone.nostril = lower == "alar_l" ? 1 : lower == "alar_r" ? 2 : 0;
				byName[bone.name] = static_cast<int>(def->bones.size());
				def->bones.push_back(bone);
			}
			else if (in.word == "pose")
			{
				in.Next();
				pose = &def->poses[in.word];
			}
			else if (in.word == "end")
			{
				pose = nullptr;
			}
			else if (pose)
			{
				const auto bone = byName.find(in.word);
				if (bone != byName.end())
				{
					Key key;
					key.bone = bone->second;
					in.Numbers(key.v, 6);
					pose->push_back(key);
				}
			}
		} while (in.NextLine());

		if (def->bones.empty())
		{
			Com_Printf("face: no bones in ext_data/faces/%s.face\n", name.c_str());
			return nullptr;
		}
		for (int i = 0; i < SHAPES; i++)
		{
			def->shape[i] = def->Find(s_shapeNames[i]);
		}
		def->blink = def->Find("blink");
		def->browUp = def->Find("brow_up");
		def->browIn = def->Find("brow_in");
		def->lidSoft = def->Find("lid_soft");
		def->sideLeft = def->Find("side_l");
		def->sideRight = def->Find("side_r");
		def->lookLeft = def->Find("look_left");
		def->lookRight = def->Find("look_right");
		def->lookUp = def->Find("look_up");
		def->lookDown = def->Find("look_down");
		def->nasalBreath = def->Find("nasal_breath");
		made = std::move(def);
		return made.get();
	}

	/*
	ext_data/faces/profiles.txt, read once in a map:

		profile <folder of the model, or default>
		mood <pose|neutral> <how often>        ... as many as wanted, they replace the ones of the code
		moodStrength <0..1>                    moodHold <least s> <most s>
		blink <least s> <most s>               blinkLen <least ms> <most ms>
		doubleBlink <chance>                   halfBlink <chance>        pauseBlink <chance>
		saccade <least s> <most s> <degrees>   glance <chance> <degrees>
		vergence <scale>                       micro <amount>
		combat <pose> <most weight> [rise a second, fall a second]
		talkEmphasis <amount>                  mouthAsym <weight>
		headDrift <pitch> <yaw> <roll>         breath <degrees> <times a second>
		nod <degrees>                          headTalk <times>          headFollow <part>
		headShift <yaw> <pitch> <roll>         shiftGap <least s> <most s>
		shiftHz <hz>                           headLead <s>              speechJitter <degrees>
		visDynamics <jaw hz> <contact hz> <lip hz> <lip damping>
		end
	*/
	void ReadProfiles()
	{
		if (s_profilesRead)
		{
			return;
		}
		s_profilesRead = true;
		s_profiles["default"].moods = { { "neutral", 4.0f }, { "thoughtful", 1.0f }, { "lid_soft", 1.0f } };
		std::string text;
		if (!ReadText("ext_data/faces/profiles.txt", text))
		{
			return;
		}
		Profile* to = nullptr;
		bool ownMoods = false;
		Words in(text);
		do
		{
			if (!in.Next())
			{
				continue;
			}
			const std::string what = in.word;
			if (what == "profile")
			{
				in.Next();
				to = &s_profiles[Lower(in.word)];
				ownMoods = false;
			}
			else if (what == "end" || !to)
			{
				to = nullptr;
			}
			else if (what == "mood")
			{
				if (!ownMoods)
				{
					to->moods.clear();
					ownMoods = true;
				}
				in.Next();
				const std::string pose = in.word;
				to->moods.emplace_back(pose, in.Number());
			}
			else if (what == "combat")
			{
				in.Next();
				to->combatPose = in.word;
				to->combatMost = in.Number();
				to->combatRise = in.Number(to->combatRise);
				to->combatFall = in.Number(to->combatFall);
			}
			else if (what == "saccade")
			{
				in.Numbers(to->saccadeGap, 2);
				to->saccadeSize = in.Number();
			}
			else if (what == "glance")
			{
				to->glance = in.Number();
				to->glanceSize = in.Number();
			}
			else if (what == "breath")
			{
				to->breath = in.Number();
				to->breathRate = in.Number();
			}
			else
			{
				const struct
				{
					const char* name;
					float* value;
					int count;
				} numbers[] = {
					{ "moodStrength", &to->moodStrength, 1 }, { "moodHold", to->moodHold, 2 }, { "blink", to->blinkGap, 2 },
					{ "blinkLen", to->blinkLength, 2 }, { "doubleBlink", &to->doubleBlink, 1 }, { "halfBlink", &to->halfBlink, 1 },
					{ "pauseBlink", &to->pauseBlink, 1 }, { "vergence", &to->vergence, 1 }, { "micro", &to->micro, 1 },
					{ "talkEmphasis", &to->talkEmphasis, 1 }, { "headDrift", to->headDrift, 3 }, { "nod", &to->nod, 1 },
					{ "headTalk", &to->headTalk, 1 }, { "headFollow", &to->headFollow, 1 }, { "headShift", to->headShift, 3 },
					{ "shiftGap", to->shiftGap, 2 }, { "shiftHz", &to->shiftHz, 1 }, { "headLead", &to->headLead, 1 },
					{ "mouthAsym", &to->mouthAsym, 1 }, { "speechJitter", &to->speechJitter, 1 }, { "visDynamics", to->mouthSpring, 4 },
				};
				for (const auto& number : numbers)
				{
					if (what == number.name)
					{
						in.Numbers(number.value, number.count);
						break;
					}
				}
			}
		} while (in.NextLine());
	}

	const Profile& ProfileOf(const std::string& name)
	{
		ReadProfiles();
		const auto at = s_profiles.find(Lower(name));
		return at == s_profiles.end() ? s_profiles["default"] : at->second;
	}

	int ShapeOf(const std::string& letter)
	{
		for (int i = 0; i < SHAPES; i++)
		{
			if (letter[0] == s_shapeNames[i][0])
			{
				return i;
			}
		}
		return SHAPE_X;
	}

	int Milliseconds(const float seconds) // (a day at most)
	{
		return static_cast<int>(std::min(std::max(seconds, -86400.0f), 86400.0f) * 1000.0f);
	}

	// the .lip and .dir files beside a sound. None: it has neither
	std::shared_ptr<const Line> ReadLine(const std::string& sound)
	{
		const size_t slash = sound.find_last_of('/');
		const size_t dot = sound.find_last_of('.');
		const bool ending = dot != std::string::npos && (slash == std::string::npos || dot > slash);
		const std::string base = sound.substr(0, ending ? dot : std::string::npos);
		const std::shared_ptr<Line> line = std::make_shared<Line>();
		std::string text;

		if (ReadText(base + ".lip", text))
		{
			Words in(text);
			do
			{
				if (!in.Next())
				{
					continue;
				}
				if (in.word == "e")
				{
					LipExpression e;
					e.ms = Milliseconds(in.Number());
					in.Next();
					e.pose = in.word;
					e.weight = in.Number(1.0f);
					e.blend = in.Number(300.0f);
					line->expressions.push_back(e);
				}
				else
				{
					LipKey key;
					key.ms = Milliseconds(NumberOf(in.word.c_str()));
					in.Next();
					key.shape = ShapeOf(in.word);
					line->lip.push_back(key);
				}
			} while (in.NextLine());
		}
		if (ReadText(base + ".dir", text))
		{
			Words in(text);
			do
			{
				if (!in.Next() || in.word.size() != 1 || !strchr("lhgkb", in.word[0]))
				{
					continue;
				}
				Direction d;
				d.kind = in.word[0];
				d.ms = Milliseconds(in.Number());
				while (in.Next())
				{
					d.words.push_back(in.word);
				}
				line->directions.push_back(d);
			} while (in.NextLine());
		}
		if (line->lip.empty() && line->directions.empty())
		{
			return nullptr;
		}
		const auto earlier = [](const auto& a, const auto& b) { return a.ms < b.ms; };
		std::stable_sort(line->lip.begin(), line->lip.end(), earlier);
		std::stable_sort(line->expressions.begin(), line->expressions.end(), earlier);
		std::stable_sort(line->directions.begin(), line->directions.end(), earlier);
		line->length = (line->lip.empty() ? line->directions.back().ms : line->lip.back().ms) + 100;
		return line;
	}

	// ---------------------------------------------------------------------------------------------------------------------
	// What the two games keep in different places
	// ---------------------------------------------------------------------------------------------------------------------

	struct Figure
	{
		int num = 0;
		centity_t* cent = nullptr;
#ifdef SP_GAME
		gentity_t* gent = nullptr;
		CGhoul2Info* body = nullptr;
#endif
	};

	// no: nobody with a model of bones
	bool FigureOf(centity_t* cent, Figure& f)
	{
#ifdef SP_GAME
		gentity_t* gent = cent->gent;
		if (!gent || !gent->client || gent->playerModel < 0 || gent->ghoul2.size() <= gent->playerModel)
		{
			return false;
		}
		f.gent = gent;
		f.body = &gent->ghoul2[gent->playerModel];
		f.num = gent->s.number;
#else
		f.num = cent->currentState.number;
		if (!cent->ghoul2 || (cent->currentState.eType == ET_PLAYER && f.num < MAX_CLIENTS && cgs.clientinfo[f.num].deferred))
		{
			return false; // (nobody, or a player who has somebody else's body until his own is loaded)
		}
#endif
		f.cent = cent;
		return f.num >= 0 && f.num < MAX_GENTITIES;
	}

	// ... by the number of the entity
	bool FigureOf(const int num, Figure& f)
	{
		if (num < 0 || num >= MAX_GENTITIES)
		{
			return false;
		}
#ifdef SP_GAME
		if (!g_entities[num].inuse)
		{
			return false;
		}
#else
		const int type = cg_entities[num].currentState.eType;
		if (type != ET_PLAYER && type != ET_NPC)
		{
			return false;
		}
#endif
		return FigureOf(&cg_entities[num], f);
	}

	const char* ModelPath(const Figure& f)
	{
#ifdef SP_GAME
		return f.body->mFileName;
#else
		const entityState_t& es = f.cent->currentState;
		return es.eType == ET_NPC ? CG_ConfigString(CS_MODELS + es.modelIndex)
			: f.num < MAX_CLIENTS ? cgs.clientinfo[f.num].modelName : "";
#endif
	}

	// "kyle" of "models/players/kyle/model.glm*skin" and of "kyle"
	std::string FolderOf(const std::string& path)
	{
		const std::string file = Lower(path.substr(0, path.find('*')));
		const size_t end = file.find_last_of('/');
		if (end == std::string::npos || end == 0)
		{
			return file;
		}
		const size_t before = file.find_last_of('/', end - 1);
		const size_t start = before == std::string::npos ? 0 : before + 1;
		return file.substr(start, end - start);
	}

	// turns and shifts a bone, on top of what his animation does with it
	void SetBone(const Figure& f, const char* const bone, const float turn[3][4])
	{
#ifdef SP_GAME
		mdxaBone_t matrix;
		memcpy(matrix.matrix, turn, sizeof matrix.matrix);
		gi.G2API_SetBoneAnglesMatrix(f.body, bone, matrix, BONE_ANGLES_POSTMULT, nullptr, 0, cg.time);
#else
		// (as cg_joltrag.c: the twelve numbers row by row in the first four vectors)
		sharedSetBoneIKStateParams_t how = {};
		float* const to[4] = { how.pcjMins, how.pcjMaxs, how.origin, how.angles };
		for (int i = 0; i < 12; i++)
		{
			to[i / 3][i % 3] = turn[i / 4][i % 4];
		}
		how.pcjOverrides = BONE_ANGLES_POSTMULT;
		trap->G2API_SetBoneIKState(f.cent->ghoul2, cg.time, bone, IKS_BONE_MATRIX, &how);
#endif
	}

	void StopBone(const Figure& f, const char* const bone)
	{
		static const float none[3][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } };
		SetBone(f, bone, none); // (only one that is set can be stopped, a debug build stops the game otherwise)
#ifdef SP_GAME
		gi.G2API_StopBoneAngles(f.body, bone);
#else
		sharedSetBoneIKStateParams_t how = {};
		trap->G2API_SetBoneIKState(f.cent->ghoul2, cg.time, bone, IKS_BONE_MATRIX, &how);
#endif
	}

	void TurnBone(const Figure& f, const char* const bone, const vec3_t angles)
	{
#ifdef SP_GAME
		gi.G2API_SetBoneAngles(f.body, bone, angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, cg.time);
#else
		trap->G2API_SetBoneAngles(f.cent->ghoul2, 0, bone, angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			nullptr, 0, cg.time);
#endif
	}

	// (asked only when a model is seen for the first time, and never of a ragdoll, that one takes no calls)
	bool HasBone(const Figure& f, const char* const bone)
	{
#ifdef SP_GAME
		return gi.G2API_GetBoneIndex(f.body, bone, qtrue) != -1;
#else
		// G2API_DoesBoneExist always says no: it looks for the skeleton in the file of the mesh. A turn by nothing is taken only by a
		// bone that is there
		if (!trap->G2API_SetBoneAngles(f.cent->ghoul2, 0, bone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			nullptr, 0, cg.time))
		{
			return false;
		}
		StopBone(f, bone);
		return true;
#endif
	}

	// The face of the game's people. Every skeleton that has these bones has them in the same place: _humanoid and all its copies,
	// Jedi Outcast's, Galak's in his mech
	bool NormalFace(const Figure& f)
	{
		return HasBone(f, "jaw") && HasBone(f, "leye") && HasBone(f, "ceyebrow") && HasBone(f, "ltlip2");
	}

	bool IsDroid(const Figure& f)
	{
#ifdef SP_GAME
		const int npcClass = f.gent->client->NPC_class;
#else
		const entityState_t& es = f.cent->currentState;
		if (es.eType == ET_PLAYER)
		{
			switch (es.botclass)
			{
			case BCLASS_ASSASSIN_DROID:
			case BCLASS_BATTLEDROID:
			case BCLASS_DROIDEKA:
			case BCLASS_PROTOCOL:
			case BCLASS_SABER_DROID:
			case BCLASS_SBD:
				return true;
			default:
				break;
			}
		}
		const int npcClass = es.eType == ET_NPC ? es.NPC_class : CLASS_NONE;
#endif
		switch (npcClass)
		{
		case CLASS_ASSASSIN_DROID:
		case CLASS_BATTLEDROID:
		case CLASS_DROIDEKA:
		case CLASS_PROTOCOL:
		case CLASS_SABER_DROID:
		case CLASS_SBD:
			return true;
		default:
			return ForceCrush_DroidModel(ModelPath(f)) != qfalse;
		}
	}

	bool IsDead(const Figure& f)
	{
#ifdef SP_GAME
		return f.gent->health <= 0;
#else
		return (f.cent->currentState.eFlags & (EF_DEAD | EF_RAG)) != 0 || f.cent->isRagging;
#endif
	}

	bool Rides(const Figure& f)
	{
#ifdef SP_GAME
		return G_IsRidingVehicle(f.gent) != nullptr;
#else
		return f.cent->currentState.m_iVehicleNum != 0;
#endif
	}

	// the one this game is seen through the eyes of
	bool IsView(const int num)
	{
		return cg.snap && num == cg.snap->ps.clientNum && !cg.renderingThirdPerson && !in_camera;
	}

	// How loud his voice is: 1 to 4, 0 he doesn't speak, -1 he does, but there is a gap in the line just now
	int VoiceOf(const int num)
	{
#ifdef SP_GAME
		return gi.VoiceVolume[num];
#else
		return trap->S_GetVoiceVolume(num);
#endif
	}

	// where somebody has his eyes, or where a thing is
	void EyePoint(const int num, vec3_t point)
	{
		if (IsView(num))
		{
			VectorCopy(cg.refdef.vieworg, point);
			return;
		}
#ifdef SP_GAME
		const gentity_t* const e = &g_entities[num];
		if (e->client)
		{
			VectorCopy(e->client->renderInfo.eyePoint, point);
		}
		else
		{
			VectorCopy(e->currentOrigin, point);
		}
#else
		centity_t* const e = &cg_entities[num];
		if (e->currentState.eType != ET_PLAYER && e->currentState.eType != ET_NPC)
		{
			VectorCopy(e->lerpOrigin, point);
			return;
		}
		e->eyeWantedTime = cg.time + 1000; // (CG_KeepEyes keeps them then)
		if (e->eyeTime && e->eyeTime <= cg.time && cg.time - e->eyeTime <= 200)
		{
			VectorCopy(e->eyePoint, point);
		}
		else
		{
			VectorCopy(e->lerpOrigin, point);
			point[2] += DEFAULT_VIEWHEIGHT;
		}
#endif
	}

	// where the head points as it was drawn last. No: not known
	bool EyeAngles(const Figure& f, vec3_t angles)
	{
#ifdef SP_GAME
		VectorCopy(f.gent->client->renderInfo.eyeAngles, angles);
		return true;
#else
		f.cent->eyeWantedTime = cg.time + 1000;
		VectorCopy(f.cent->eyeAngles, angles);
		return f.cent->eyeTime && f.cent->eyeTime <= cg.time && cg.time - f.cent->eyeTime <= 200;
#endif
	}

	bool IsThere(const int num)
	{
		if (num < 0 || num >= ENTITYNUM_WORLD)
		{
			return false;
		}
#ifdef SP_GAME
		return g_entities[num].inuse != qfalse;
#else
		return cg_entities[num].currentValid || (cg.snap && num == cg.snap->ps.clientNum);
#endif
	}

	// whom or what he looks at, -1: nothing
	int LookTarget(const Figure& f)
	{
#ifdef SP_GAME
		const renderInfo_t& eyes = f.gent->client->renderInfo;
		const int target = eyes.lookMode == LM_ENT ? eyes.lookTarget : -1;
		return target != f.num && IsThere(target) ? target : -1;
#else
		// (as CG_KnowsLookTarget: somebody out of sight too, where he was last)
		const entityState_t& es = f.cent->currentState;
		if (!es.hasLookTarget || es.lookTarget == f.num || es.lookTarget < 0 || es.lookTarget >= ENTITYNUM_WORLD)
		{
			return -1;
		}
		const centity_t& look = cg_entities[es.lookTarget];
		const bool known = look.currentValid || look.currentState.eType == ET_NPC || look.currentState.eType == ET_PLAYER;
		return known && !VectorCompare(look.lerpOrigin, vec3_origin) ? es.lookTarget : -1;
#endif
	}

	// ... and if at nothing, his enemy (MP doesn't tell its clients who that is, only whom somebody looks at)
	int LookTargetOrEnemy(const Figure& f)
	{
		const int target = LookTarget(f);
#ifdef SP_GAME
		if (target < 0 && f.gent->enemy && f.gent->enemy->client && f.gent->enemy->health > 0)
		{
			return f.gent->enemy->s.number;
		}
#endif
		return target;
	}

	bool InCombat(const Figure& f)
	{
#ifdef SP_GAME
		const playerState_t& ps = f.gent->client->ps;
		if (ps.weaponTime > 0 || ps.saberMove > LS_READY || ps.saberBlocked || f.gent->painDebounceTime > level.time - 1500)
		{
			return true;
		}
		const gentity_t* const enemy = f.gent->enemy;
		return enemy && enemy->health > 0 && enemy->client
			&& DistanceSquared(enemy->currentOrigin, f.gent->currentOrigin) < 300.0f * 300.0f;
#else
		const entityState_t& es = f.cent->currentState;
		if (es.saberMove > LS_READY || (f.cent->muzzleFlashTime && cg.time - f.cent->muzzleFlashTime < 1500)
			|| (f.cent->pe.painTime && cg.time - f.cent->pe.painTime < 1500))
		{
			return true;
		}
		const int target = LookTarget(f);
		return target >= 0 && CG_LookTargetSpeed(f.cent) > 0.2f
			&& DistanceSquared(cg_entities[target].lerpOrigin, f.cent->lerpOrigin) < 300.0f * 300.0f;
#endif
	}

	enum class Lids // what a script says about his eyes
	{
		Free,
		Open, // no blink for a while
		Shut
	};

	Lids ScriptLids(const Figure& f)
	{
#ifdef SP_GAME
		const float value = f.gent->client->facial_blink;
#else
		const clientInfo_t* const ci = f.num < MAX_CLIENTS ? &cgs.clientinfo[f.num] : f.cent->npcClient;
		const float value = ci ? ci->facial_blink : 0.0f;
#endif
		// (as CG_G2PlayerHeadAnims has it: 1 shut from now on, which it turns into a blink that lasts a day; less than 0: until
		// that time)
		const float left = -value - static_cast<float>(cg.time);
		return value == 1.0f || left > 5.0e7f ? Lids::Shut : value < 0.0f && left > 0.0f ? Lids::Open : Lids::Free;
	}

	// the clip a script gave his face, -1: none
	int ScriptClip(const Figure& f)
	{
#ifdef SP_GAME
		const gclient_t* const client = f.gent->client;
		return client->facial_timer < 0.0f && -client->facial_timer >= static_cast<float>(cg.time) ? client->facial_anim : -1;
#else
		const scriptFace_t& script = cg_scriptFace[f.num];
		return script.faceUntil > cg.time ? script.face : -1;
#endif
	}

	bool Talkative() // "developer 1"
	{
#ifdef SP_GAME
		return cg_developer.integer != 0;
#else
		char value[16] = {};
		trap->Cvar_VariableStringBuffer("developer", value, sizeof value);
		return atoi(value) != 0;
#endif
	}

	float GameSpeed()
	{
#ifdef SP_GAME
		return std::max(0.01f, cg_timescale.value);
#else
		return std::max(0.01f, timescale.value);
#endif
	}

	enum class Seen
	{
		Far, // too far away for a face
		Aside, // not in the picture
		Yes
	};

	Seen SeenAs(const Figure& f, const bool wasNear)
	{
		constexpr float HALF_DEGREE = 0.00872664626f;
		vec3_t way = {};
		VectorSubtract(f.cent->lerpOrigin, cg.refdef.vieworg, way);
		way[2] += 30.0f;
		const float wide = std::tan(std::min(std::max(cg.refdef.fov_x, 1.0f), 170.0f) * HALF_DEGREE);
		const float high = std::tan(std::min(std::max(cg.refdef.fov_y, 1.0f), 170.0f) * HALF_DEGREE);
		const float reach = FACE_RANGE * (wasNear ? 1.1f : 1.0f) / wide; // (a scope brings him nearer)
		const float away = VectorLengthSquared(way);
		if (away > reach * reach)
		{
			return Seen::Far;
		}
		const float ahead = DotProduct(way, cg.refdef.viewaxis[0]);
		const float aside = std::max(ahead, 0.0f) * std::sqrt(wide * wide + high * high) + 80.0f;
		return ahead < -80.0f || away - ahead * ahead > aside * aside ? Seen::Aside : Seen::Yes;
	}

	// ---------------------------------------------------------------------------------------------------------------------
	// The state of a face
	// ---------------------------------------------------------------------------------------------------------------------

	struct Blend // a pose that fades in and out, and the one before it on its way out
	{
		const Pose* pose = nullptr;
		const Pose* old = nullptr;
		float weight = 0.0f;
		float oldWeight = 0.0f;
		float goal = 0.0f;
		float rate = 4.0f; // a second

		void To(const Pose* const next, const float strength, const float ms)
		{
			rate = 1000.0f / std::max(1.0f, ms);
			if (!next)
			{
				goal = 0.0f;
				return;
			}
			if (next != pose)
			{
				if (weight > oldWeight)
				{
					old = pose;
					oldWeight = weight;
				}
				pose = next;
				weight = 0.0f;
			}
			goal = strength;
		}

		void Run(const float dt)
		{
			const float step = rate * dt;
			weight = weight < goal ? std::min(goal, weight + step) : std::max(goal, weight - step);
			oldWeight = std::max(0.0f, oldWeight - step);
		}
	};

	struct State
	{
		// his model
		std::string path;
		const Model* model = nullptr;
		std::string wantedProfile; // faceidle; empty: his model's
		const Profile* profile = nullptr;
		std::vector<std::pair<const Pose*, float>> moods; // the profile's, as poses of his model (none: neutral)
		float moodsTotal = 0.0f;
		const Pose* combatPose = nullptr;

		unsigned random = 1;
		int lastTime = 0; // cg.time of the last calculation
		float clock = 0.0f; // seconds, for everything that swings
		bool isNear = false;
		bool bonesSet = false; // bones of his are turned by us
		int allBonesAt = 0; // from then on every bone is set again, before that only the ones that move
		std::vector<float> held; // what each bone is set to, six numbers each
		bool movesHead = false;
		bool idleOff = false; // faceidle off

		// the voice line
		std::shared_ptr<const Line> line;
		bool linePriority = false;
		float lineAt = 0.0f; // ms from its start
		int lineTime = 0; // cg.time then
		int heard = 0; // the sound of his last line, for faceinfo
		size_t nextExpression = 0;
		size_t nextDirection = 0;

		// the mouth
		float jaw[SHAPES] = {};
		float jawSpeed[SHAPES] = {};
		float lips[SHAPES] = {};
		float lipsSpeed[SHAPES] = {};
		int flap = SHAPE_X; // without a .lip file: the shape just now
		int flapUntil = 0;
		int flapVoice = 0;
		float nostril[2][3] = {};

		// expressions: the console's and the line's; the .dir file's for eyes and brows; a script's clip
		Blend expression;
		int expressionUntil = 0; // cg.time, 0: no end
		bool expressionOfLine = false;
		Blend layer;
		Blend script;
		int scriptClip = -1;

		// blinks
		int nextBlink = 0;
		int blinkStart = -1000;
		int blinkLength = 150;
		float blinkDepth = 1.0f;
		int secondBlink = 0;
		int lastBlink = -100000;
		float shut = 0.0f; // a script's shut eyes

		// moods
		const Pose* mood = nullptr;
		const Pose* oldMood = nullptr;
		float moodWeight = 0.0f;
		float oldMoodWeight = 0.0f;
		float moodGoal = 0.0f;
		int moodUntil = 0;
		float phase[4] = {};
		float tension = 0.0f;

		// the eyes (pitch, yaw)
		float eyes[2] = {};
		float eyesGoal[2] = {};
		float eyesTau = 0.012f;
		int nextSaccade = 0;
		int glanceUntil = 0;
		float vergence = 0.0f;
		float eyeballs[2] = {}; // for models with bones for them: to what he looks at
		int eyeballsTime = 0;

		// talking
		bool talking = false; // a line runs
		int talkingSince = 0;
		bool sounding = false; // and he isn't in a pause of it
		int quietSince = 0;
		bool pauseBlinked = false;
		int lastShape = SHAPE_X;
		int lastShapeAhead = SHAPE_X;
		int lastVoice = 0;
		int lastStress = 0;
		float emphasis = 0.0f;
		float energy = 0.0f;

		// the head (pitch, yaw, roll): the drift, the nods and the attitudes each on a spring of their own
		float headPhase[8] = {};
		float drift[3] = {};
		float driftSpeed[3] = {};
		float beat[3] = {};
		float beatSpeed[3] = {};
		float beatGoal[3] = {};
		int beatUntil = 0;
		float shift[3] = {};
		float shiftSpeed[3] = {};
		float shiftGoal[3] = {};
		int nextShift = 0;
		int lastShift = 0;
		float jitter[3] = {};
		float chin = 0.0f;
		float corner = 0.0f; // which corner of the mouth pulls: 0 the right one, 1 the left one
		float cornerGoal = 0.0f;

		// directed by a .dir file: the head, the eyes, a look at somebody
		float headBase[3] = {};
		float headGoal[3] = {};
		float head[3] = {};
		float headSpeed[3] = {};
		float headRate = 6.0f;
		float headFree = 1.0f; // the part of the attitudes that is left while it is directed
		bool gazeOn = false;
		float gazeGoal[2] = {};
		float gaze[2] = {};
		float gazeLook[2] = {}; // the part of it that comes from a look at somebody
		float gazeTau = 0.05f;
		int lookAt = -1;

		int lookOverride = -1; // the console's facelook (MP)

		// the eased turn of the head to what he looks at (CG_FaceEaseLook)
		float lookSpeed[3] = {};
		int lookTime = 0;

		bool Tracked() const // a .lip file runs
		{
			return line && !line->lip.empty() && lineAt < static_cast<float>(line->length);
		}
	};

	std::unique_ptr<State> s_faces[MAX_GENTITIES];
	bool s_on = false;
#ifndef SP_GAME
	int s_levelStart = 0;
#endif

	State* FaceOf(const int num)
	{
		return num >= 0 && num < MAX_GENTITIES ? s_faces[num].get() : nullptr;
	}

	State& MakeFace(const int num)
	{
		std::unique_ptr<State>& face = s_faces[num];
		if (!face)
		{
			face = std::make_unique<State>();
			face->random = 0x9E3779B9u ^ static_cast<unsigned>(num) * 2654435761u ^ static_cast<unsigned>(cg.time);
			if (!face->random)
			{
				face->random = 1;
			}
		}
		return *face;
	}

	float Random01(State& st)
	{
		unsigned& s = st.random;
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s & 0xffffff) / 16777216.0f;
	}

	float RandomSide(State& st) // -1 to 1
	{
		return Random01(st) * 2.0f - 1.0f;
	}

	float RandomOf(State& st, const float range[2])
	{
		return range[0] + (range[1] - range[0]) * Random01(st);
	}

	// the part of the way something goes in this time that takes tau seconds for about two thirds of it
	float Ease(const float dt, const float tau)
	{
		return 1.0f - std::exp(-dt / tau);
	}

	float Clamped(const float value, const float least, const float most)
	{
		return value < least ? least : value > most ? most : value;
	}

	// One frame of a damped spring, solved exactly: the same at every frame rate, and it can't blow up
	class Spring
	{
	public:
		Spring(const float hz, const float damping, const float dt)
		{
			const float w = 6.2831853f * hz;
			if (damping >= 1.0f)
			{
				// (critically damped, more isn't needed)
				const float e = std::exp(-w * dt);
				placeOfPlace = (1.0f + w * dt) * e;
				placeOfSpeed = dt * e;
				speedOfPlace = -w * w * dt * e;
				speedOfSpeed = (1.0f - w * dt) * e;
			}
			else
			{
				const float swing = w * std::sqrt(1.0f - damping * damping);
				const float e = std::exp(-damping * w * dt), c = e * std::cos(swing * dt), s = e * std::sin(swing * dt) / swing;
				placeOfPlace = c + damping * w * s;
				placeOfSpeed = s;
				speedOfPlace = -w * w * s;
				speedOfSpeed = c - damping * w * s;
			}
		}

		void Run(float& place, float& speed, const float goal) const
		{
			const float off = place - goal, was = speed;
			place = goal + placeOfPlace * off + placeOfSpeed * was;
			speed = speedOfPlace * off + speedOfSpeed * was;
		}

		void Run3(float* place, float* speed, const float* goal) const
		{
			for (int i = 0; i < 3; i++)
			{
				Run(place[i], speed[i], goal[i]);
			}
		}

	private:
		float placeOfPlace = 0.0f;
		float placeOfSpeed = 0.0f;
		float speedOfPlace = 0.0f;
		float speedOfSpeed = 0.0f;
	};

	const Model& ModelOf(const Figure& f, const std::string& path)
	{
		const std::string folder = FolderOf(path);
		const auto known = s_models.find(folder);
		if (known != s_models.end())
		{
			return known->second;
		}
		Model& model = s_models[folder];
		model.folder = folder;
		model.eyeballs = HasBone(f, "eyeball_l") && HasBone(f, "eyeball_r");
		model.def = DefOf(folder);
		if (!model.def && NormalFace(f))
		{
			model.def = DefOf("_humanoid");
			model.general = true;
		}
		if (model.def)
		{
			for (const Bone& bone : model.def->bones)
			{
				model.has.push_back(HasBone(f, bone.name.c_str()) ? 1 : 0);
			}
		}
		return model;
	}

	void TakeProfile(State& st, const std::string& wanted)
	{
		st.wantedProfile = wanted;
		if (!st.model || !st.model->def)
		{
			return;
		}
		st.profile = &ProfileOf(wanted.empty() ? st.model->folder : wanted);
		st.moods.clear();
		st.moodsTotal = 0.0f;
		for (const auto& mood : st.profile->moods)
		{
			// (a pose his model doesn't have is left out, but its share of the time stays: neutral then)
			st.moods.emplace_back(st.model->def->Find(mood.first), mood.second);
			st.moodsTotal += mood.second;
		}
		st.combatPose = st.model->def->Find(st.profile->combatPose);
		st.moodUntil = 0;
	}

	// What of his face can be moved. Again when his model has changed
	void TakeModel(const Figure& f, State& st)
	{
		const char* const path = ModelPath(f);
		if (st.model && st.path == path)
		{
			return;
		}
		const std::string wanted = st.wantedProfile;
		const std::shared_ptr<const Line> line = st.line;
		const bool idleOff = st.idleOff, linePriority = st.linePriority;
		const float lineAt = st.lineAt;
		const int lineTime = st.lineTime, lookOverride = st.lookOverride, heard = st.heard;
		const unsigned random = st.random;

		st = State();
		st.random = random;
		st.idleOff = idleOff;
		st.lookOverride = lookOverride;
		st.line = line;
		st.linePriority = linePriority;
		st.lineAt = lineAt;
		st.lineTime = lineTime;
		st.heard = heard;
		st.path = path;
		st.model = &ModelOf(f, st.path);
		if (!st.model->def)
		{
			return;
		}
		st.held.assign(st.model->def->bones.size() * 6, 0.0f);
		st.jaw[SHAPE_X] = st.lips[SHAPE_X] = 1.0f;
		TakeProfile(st, wanted);
		for (float& phase : st.phase)
		{
			phase = Random01(st) * 100.0f;
		}
		for (float& phase : st.headPhase)
		{
			phase = Random01(st) * 100.0f;
		}
	}

	// his bones go back to his animations
	void Release(const Figure& f, State& st)
	{
		st.movesHead = false;
		if (!st.bonesSet)
		{
			return;
		}
		st.bonesSet = false;
		if (!st.model || st.path != ModelPath(f))
		{
			return; // (another body by now)
		}
		if (st.model->def)
		{
			for (size_t i = 0; i < st.model->has.size(); i++)
			{
				if (st.model->has[i])
				{
					StopBone(f, st.model->def->bones[i].name.c_str());
				}
			}
		}
		if (st.model->eyeballs)
		{
			StopBone(f, "eyeball_l");
			StopBone(f, "eyeball_r");
		}
	}

	void ReleaseAll()
	{
		for (int i = 0; i < MAX_GENTITIES; i++)
		{
			Figure f;
			if (s_faces[i] && s_faces[i]->bonesSet && FigureOf(i, f))
			{
				Release(f, *s_faces[i]);
			}
		}
	}

	// ---------------------------------------------------------------------------------------------------------------------
	// How it moves
	// ---------------------------------------------------------------------------------------------------------------------

	struct Frame
	{
		int now = 0;
		float dt = 0.0f; // seconds
		int voice = 0; // VoiceOf
		bool tracked = false; // a .lip file runs
		bool talking = false; // a voice line runs, or one of its pauses
		int shape = SHAPE_X; // of the mouth
		bool awake = false; // moods, looks, blinks and the life of the head
		Lids lids = Lids::Free;
	};

	int ShapeAt(const Line& line, const float ms)
	{
		const auto next = std::upper_bound(line.lip.begin(), line.lip.end(), ms,
			[](const float at, const LipKey& key) { return at < static_cast<float>(key.ms); });
		return next == line.lip.begin() ? next->shape : (next - 1)->shape;
	}

	// The shape of the mouth without a .lip file: one that fits the loudness, another one with every syllable or so. The sound
	// system gives the loudness in four steps, about 28 times a second
	int ShapeByVoice(State& st, const int voice, const int now)
	{
		static const int shapes[4][6] = {
			{ SHAPE_B, SHAPE_F, SHAPE_B, SHAPE_C, SHAPE_G, SHAPE_H },
			{ SHAPE_C, SHAPE_B, SHAPE_E, SHAPE_C, SHAPE_H, SHAPE_F },
			{ SHAPE_C, SHAPE_D, SHAPE_E, SHAPE_C, SHAPE_D, SHAPE_H },
			{ SHAPE_D, SHAPE_E, SHAPE_D, SHAPE_C, SHAPE_D, SHAPE_E }
		};
		const int loud = voice < 1 ? 0 : voice > 4 ? 4 : voice;
		if (!loud)
		{
			st.flap = SHAPE_X;
		}
		else if (!st.flapVoice || loud - st.flapVoice > 1 || now >= st.flapUntil)
		{
			const int* const fitting = shapes[loud - 1];
			int i = static_cast<int>(Random01(st) * 6.0f);
			while (fitting[i] == st.flap)
			{
				i = (i + 1) % 6;
			}
			st.flap = fitting[i];
			st.flapUntil = now + 90 + static_cast<int>(Random01(st) * 80.0f);
		}
		st.flapVoice = loud;
		return st.flap;
	}

	void MoveMouth(State& st, const Profile& pr, Frame& fr)
	{
		float want[SHAPES] = {};
		if (fr.tracked)
		{
			fr.shape = ShapeAt(*st.line, st.lineAt);
			want[fr.shape] = 1.0f;
		}
		else
		{
			static const float byVoice[5] = { 1.0f, 0.5f, 0.7f, 0.85f, 1.0f };
			fr.shape = ShapeByVoice(st, fr.voice, fr.now);
			want[fr.shape] = byVoice[st.flapVoice];
			want[SHAPE_X] += 1.0f - byVoice[st.flapVoice];
		}
		if (pr.MovesHead())
		{
			const float* const hz = pr.mouthSpring;
			const bool contact = want[SHAPE_A] > 0.5f || want[SHAPE_G] > 0.5f || want[SHAPE_X] > 0.5f
				|| st.jaw[SHAPE_A] + st.jaw[SHAPE_G] > 0.45f;
			const float quicker = contact && hz[1] > 0.0f ? hz[1] / hz[0] : 1.0f;
			const Spring jaw(hz[0] * quicker, 1.0f, fr.dt);
			const Spring lips((hz[2] > 0.0f ? hz[2] : hz[0]) * quicker, hz[3] > 0.0f ? hz[3] : 1.0f, fr.dt);
			for (int i = 0; i < SHAPES; i++)
			{
				jaw.Run(st.jaw[i], st.jawSpeed[i], want[i]);
				lips.Run(st.lips[i], st.lipsSpeed[i], want[i]);
			}
		}
		else
		{
			const float part = Ease(fr.dt, 0.045f);
			for (int i = 0; i < SHAPES; i++)
			{
				st.jaw[i] += (want[i] - st.jaw[i]) * part;
				st.lips[i] = st.jaw[i];
				st.jawSpeed[i] = st.lipsSpeed[i] = 0.0f;
			}
		}
	}

	// irregular blinks, sometimes two or half of one, fewer in a fight. How far shut the lids are
	float MoveLids(State& st, const Profile& pr, const Frame& fr)
	{
		const int now = fr.now;
		if (now >= st.nextBlink && fr.awake && fr.lids == Lids::Free)
		{
			st.blinkStart = st.lastBlink = now;
			st.blinkLength = std::max(60, static_cast<int>(RandomOf(st, pr.blinkLength)));
			st.blinkDepth = Random01(st) < pr.halfBlink ? 0.55f + 0.2f * Random01(st) : 1.0f;
			float gap = RandomOf(st, pr.blinkGap) * (1.0f + st.tension * 0.8f);
			if (Random01(st) < 0.15f)
			{
				gap *= 0.4f; // (they come in clusters)
			}
			st.nextBlink = now + Milliseconds(gap);
			st.secondBlink = Random01(st) < pr.doubleBlink ? now + st.blinkLength + 70 + static_cast<int>(Random01(st) * 80.0f) : 0;
		}
		if (st.secondBlink && now >= st.secondBlink)
		{
			st.blinkStart = now;
			st.blinkDepth = 1.0f;
			st.secondBlink = 0;
		}
		st.shut += ((fr.lids == Lids::Shut ? 1.0f : 0.0f) - st.shut) * Ease(fr.dt, 0.04f);

		// the lid speeds up and lands shut, opens quickly and slows down at the end
		const float at = static_cast<float>(now - st.blinkStart) / static_cast<float>(st.blinkLength);
		float blink = 0.0f;
		if (at >= 0.0f && at < 0.35f)
		{
			const float u = at / 0.35f;
			blink = st.blinkDepth * u * u * (3.0f - 2.0f * u);
		}
		else if (at >= 0.35f && at < 1.0f)
		{
			const float u = 1.0f - (at - 0.35f) / 0.65f;
			blink = st.blinkDepth * u * u;
		}
		return std::max(blink, st.shut);
	}

	// A move of the eyes takes about 25 ms and 2.4 ms more for each degree (Lee, Badler and Badler, Eyes Alive). It eases in, and
	// is there but for a twentieth after three times tau
	float SaccadeTau(const float degrees)
	{
		return (0.025f + 0.0024f * std::fabs(degrees)) / 3.0f;
	}

	float SaccadeTau(const float* from, const float* to)
	{
		return SaccadeTau(std::max(std::fabs(to[0] - from[0]), std::fabs(to[1] - from[1])));
	}

	// Small moves of the eyes and now and then a glance aside; tiny ones only while he looks at somebody
	void MoveEyes(State& st, const Profile& pr, const Frame& fr, const bool looksAt)
	{
		const int now = fr.now;
		if (now >= st.nextSaccade)
		{
			const bool glance = !looksAt && st.tension < 0.3f && Random01(st) < pr.glance;
			const float size = glance ? pr.glanceSize : pr.saccadeSize * (looksAt ? 0.35f : 1.0f) * (1.0f - st.tension * 0.6f);
			if (glance)
			{
				st.glanceUntil = now + 400 + static_cast<int>(Random01(st) * 900.0f);
			}
			// Right, left, up and down are about twice as common as the four between them (the same source): right first, then every
			// 45 degrees over up. Up and down go half as far. A move that would leave the range goes the other way. A glance starts
			// from straight ahead
			static const float common[8] = { 15.54f, 6.46f, 17.69f, 7.44f, 16.80f, 7.89f, 20.38f, 7.79f };
			float r = Random01(st) * 99.99f;
			int k = 0;
			while (k < 7 && r >= common[k])
			{
				r -= common[k++];
			}
			const float angle = static_cast<float>(k) * 0.78539816f;
			const float reach = size * (0.4f + (glance ? 0.6f : 0.8f) * Random01(st));
			const float move[2] = { -std::sin(angle) * reach * 0.5f, -std::cos(angle) * reach };
			const float range[2] = { size * 0.5f, size };
			for (int i = 0; i < 2; i++)
			{
				const float from = glance ? 0.0f : Clamped(st.eyesGoal[i], -range[i], range[i]);
				const float to = std::fabs(from + move[i]) > range[i] ? from - move[i] : from + move[i];
				st.eyesGoal[i] = Clamped(to, -range[i], range[i]);
			}
			st.eyesTau = SaccadeTau(st.eyes, st.eyesGoal);
			st.nextSaccade = glance ? st.glanceUntil : now + Milliseconds(RandomOf(st, pr.saccadeGap));
			if (glance && !st.secondBlink && Random01(st) < 0.5f)
			{
				st.nextBlink = now + 60; // (many blink with a big move of the eyes)
			}
		}
		else if (st.glanceUntil && now >= st.glanceUntil)
		{
			st.glanceUntil = 0;
			st.eyesGoal[0] *= 0.15f;
			st.eyesGoal[1] *= 0.15f;
			st.eyesTau = SaccadeTau(st.eyes, st.eyesGoal);
		}
		const float part = Ease(fr.dt, st.eyesTau), much = st.gazeOn ? 0.25f : 1.0f;
		for (int i = 0; i < 2; i++)
		{
			st.eyes[i] += (st.eyesGoal[i] * much - st.eyes[i]) * part;
		}
	}

	// the expressions of his profile, one after the other
	void MoveMood(State& st, const Profile& pr, const Frame& fr)
	{
		if (fr.awake && fr.now >= st.moodUntil && !st.moods.empty())
		{
			const Pose* next = st.moods.back().first;
			float r = Random01(st) * st.moodsTotal;
			for (const auto& mood : st.moods)
			{
				if (r < mood.second)
				{
					next = mood.first;
					break;
				}
				r -= mood.second;
			}
			if (next != st.mood)
			{
				st.oldMood = st.mood;
				st.oldMoodWeight = st.moodWeight;
				st.mood = next;
				st.moodWeight = 0.0f;
			}
			st.moodGoal = pr.moodStrength * (0.6f + 0.4f * Random01(st));
			st.moodUntil = fr.now + Milliseconds(RandomOf(st, pr.moodHold));
		}
		const float part = Ease(fr.dt, 1.2f);
		st.moodWeight += ((fr.awake ? st.moodGoal : 0.0f) - st.moodWeight) * part;
		st.oldMoodWeight -= st.oldMoodWeight * part;
	}

	// another attitude of the head: more often back over the middle than further out, so it stays around it
	void ShiftHead(State& st, const Profile& pr, const int now)
	{
		float side = st.shiftGoal[1] > 0.0f ? -1.0f : 1.0f;
		if (Random01(st) < 0.3f)
		{
			side = -side;
		}
		st.shiftGoal[0] = pr.headShift[1] * RandomSide(st);
		st.shiftGoal[1] = pr.headShift[0] * side * (0.35f + 0.65f * Random01(st));
		st.shiftGoal[2] = pr.headShift[2] * RandomSide(st);
		st.cornerGoal = Random01(st);
		st.lastShift = now;
		st.nextShift = now + Milliseconds(RandomOf(st, pr.shiftGap));
	}

	bool Opens(const int before, const int shape)
	{
		return (shape == SHAPE_D || shape == SHAPE_C) && (before == SHAPE_A || before == SHAPE_X || before == SHAPE_B);
	}

	// What goes with the words: brows and nods on stressed syllables, another attitude of the head with a new phrase, blinks in
	// the pauses
	void MoveWithWords(State& st, const Profile& pr, const Frame& fr)
	{
		const int now = fr.now;
		bool stress = false, headStress = false;
		float energy = 0.0f;
		if (fr.tracked)
		{
			// (the head goes ahead of the voice)
			const int ahead = ShapeAt(*st.line, st.lineAt + pr.headLead * 1000.0f);
			stress = Opens(st.lastShape, fr.shape);
			headStress = Opens(st.lastShapeAhead, ahead);
			energy = std::min(1.0f, s_shapeOpen[ahead] / 0.3f);
			st.lastShapeAhead = ahead;
		}
		else
		{
			// a jump of the loudness
			const int voice = std::max(0, fr.voice);
			if (voice - st.lastVoice > 1 && voice > 2 && now - st.lastStress > 450)
			{
				st.lastStress = now;
				stress = headStress = true;
			}
			st.lastVoice = voice;
			energy = std::min(1.0f, static_cast<float>(voice) / 4.0f);
		}
		st.lastShape = fr.shape;
		if (!fr.awake)
		{
			stress = headStress = false;
		}
		if (stress && Random01(st) < 0.6f)
		{
			st.emphasis = 0.6f + 0.4f * Random01(st);
		}
		else
		{
			st.emphasis *= std::exp(-fr.dt / 0.35f);
		}
		st.energy += (energy - st.energy) * Ease(fr.dt, 0.12f);
		if (headStress && Random01(st) < 0.6f)
		{
			if (now >= st.nextShift)
			{
				ShiftHead(st, pr, now);
			}
			if (now >= st.beatUntil)
			{
				// a small nod, a little to the side so they aren't all alike
				st.beatGoal[0] = pr.nod * (0.82f + 0.18f * Random01(st));
				st.beatGoal[1] = pr.nod * 0.35f * RandomSide(st);
				st.beatGoal[2] = pr.nod * 0.25f * RandomSide(st);
				st.beatUntil = now + 90 + static_cast<int>(Random01(st) * 60.0f);
			}
		}

		const bool sounding = fr.talking && (fr.tracked ? fr.shape != SHAPE_X : fr.voice > 0);
		if (sounding && !st.sounding && fr.awake && now - st.quietSince > 300 && now - st.lastShift > 700)
		{
			ShiftHead(st, pr, now); // a new phrase
		}
		if (!sounding && st.sounding)
		{
			st.quietSince = now;
			st.pauseBlinked = false;
		}
		st.sounding = sounding;
		if (fr.talking && !sounding && !st.pauseBlinked && now - st.quietSince >= 150)
		{
			st.pauseBlinked = true;
			if (now - st.lastBlink > 900 && Random01(st) < pr.pauseBlink)
			{
				st.nextBlink = std::min(st.nextBlink, now);
			}
		}

		if (fr.talking != st.talking)
		{
			st.talking = fr.talking;
			if (fr.talking)
			{
				st.talkingSince = now;
			}
			else if (fr.awake && now - st.talkingSince > 800)
			{
				// the head settles at the end of a line
				st.beatGoal[0] = pr.nod * 0.6f;
				st.beatGoal[1] = st.beatGoal[2] = 0.0f;
				st.beatUntil = now + 260;
			}
		}
		if (!fr.talking || !fr.awake)
		{
			const float left = std::exp(-fr.dt / 2.0f);
			for (float& goal : st.shiftGoal)
			{
				goal *= left;
			}
		}
		st.corner += (st.cornerGoal - st.corner) * Ease(fr.dt, 0.5f);
	}

	// The head is never quite still: it drifts, breathes, goes along with the eyes, nods with the words and takes attitudes
	void MoveHead(State& st, const Profile& pr, const Frame& fr)
	{
		constexpr float TURN = 6.2831853f;
		const float t = st.clock;
		float goal[3] = {};
		if (fr.awake)
		{
			static const float slow[3] = { 0.071f, 0.053f, 0.061f }, quick[3] = { 0.19f, 0.137f, 0.163f };
			const float much = (fr.talking ? pr.headTalk : 1.0f) * (1.0f - 0.5f * st.tension);
			for (int i = 0; i < 3; i++)
			{
				goal[i] = pr.headDrift[i] * much * (0.62f * std::sin(TURN * slow[i] * t + st.headPhase[i])
					+ 0.38f * std::sin(TURN * quick[i] * t + st.headPhase[i + 3]));
			}
			goal[0] += pr.headFollow * st.eyesGoal[0];
			goal[1] += pr.headFollow * st.eyesGoal[1];
		}
		goal[0] += pr.breath * std::sin(TURN * pr.breathRate * t + st.headPhase[6]);
		// talking lifts the chin a little
		st.chin += ((fr.talking && fr.awake ? -0.7f : 0.0f) - st.chin) * Ease(fr.dt, 0.6f);
		goal[0] += st.chin;

		static const float rates[3][3] = { { 1.7f, 2.3f, 3.1f }, { 1.9f, 2.6f, 3.4f }, { 1.5f, 2.1f, 2.9f } };
		static const float axis[3] = { 1.0f, 1.3f, 0.7f };
		for (int i = 0; i < 3; i++)
		{
			st.jitter[i] = pr.speechJitter * st.energy * axis[i] * (0.5f * std::sin(TURN * rates[i][0] * t + st.headPhase[i] * 1.3f)
				+ 0.3f * std::sin(TURN * rates[i][1] * t + st.headPhase[i + 3] * 1.7f)
				+ 0.2f * std::sin(TURN * rates[i][2] * t + st.headPhase[7] + static_cast<float>(i)));
		}
		if (st.beatUntil && fr.now >= st.beatUntil)
		{
			st.beatGoal[0] = st.beatGoal[1] = st.beatGoal[2] = 0.0f;
			st.beatUntil = 0;
		}
		Spring(1.1f, 1.0f, fr.dt).Run3(st.drift, st.driftSpeed, goal);
		Spring(3.0f, 1.0f, fr.dt).Run3(st.beat, st.beatSpeed, st.beatGoal);
		Spring(std::max(0.1f, pr.shiftHz), 1.0f, fr.dt).Run3(st.shift, st.shiftSpeed, st.shiftGoal);
	}

	int FindWho(const char* who);

	// The .dir file of the line: "l <s> <pose|none> [weight] [ms]" a pose for brows and eyes, "h <s> <pitch> <yaw> <roll> [ms]" the
	// head, "g <s> <pitch> <yaw>|off [ms]" the eyes, "k <s> <who>|off [ms]" looks at somebody, "b <s>" blinks
	void Direct(const Figure& f, State& st, const Def& def, const Frame& fr)
	{
		if (st.line)
		{
			const std::vector<Direction>& directions = st.line->directions;
			while (st.nextDirection < directions.size() && static_cast<float>(directions[st.nextDirection].ms) <= st.lineAt)
			{
				const Direction& d = directions[st.nextDirection++];
				const bool off = !d.words.empty() && (d.words[0] == "off" || d.words[0] == "none");
				// the milliseconds come last and can be left out: the usual time then, and eyes jump as eyes do
				const size_t others = d.kind == 'h' ? 3 : d.kind == 'k' || (d.kind == 'g' && off) ? 1 : 2;
				const bool timed = d.words.size() > others;
				const float ms = timed ? std::max(1.0f, d.Number(others, 0.0f)) : d.kind == 'l' ? 300.0f : 600.0f;
				if (d.kind == 'b')
				{
					if (fr.now - st.lastBlink > 250)
					{
						st.nextBlink = fr.now;
					}
				}
				else if (d.kind == 'l' && !d.words.empty())
				{
					st.layer.To(off ? nullptr : def.Find(d.words[0]), d.Number(1, 0.6f), ms);
				}
				else if (d.kind == 'h')
				{
					for (int i = 0; i < 3; i++)
					{
						st.headBase[i] = st.headGoal[i] = d.Number(static_cast<size_t>(i), 0.0f);
					}
					st.headRate = 3900.0f / ms; // (nine tenths of the way after so many ms, eased at both ends)
				}
				else if (d.kind == 'g' && !d.words.empty())
				{
					st.gazeOn = !off;
					st.gazeGoal[0] = off ? 0.0f : d.Number(0, 0.0f);
					st.gazeGoal[1] = off ? 0.0f : d.Number(1, 0.0f);
					st.gazeTau = timed ? ms / 3000.0f : SaccadeTau(st.gaze, st.gazeGoal);
				}
				else if (d.kind == 'k' && off)
				{
					st.lookAt = -1;
					st.gazeOn = false;
					st.gazeTau = SaccadeTau(std::max(std::fabs(st.gaze[0]), std::fabs(st.gaze[1])));
					VectorCopy(st.headBase, st.headGoal);
				}
				else if (d.kind == 'k' && !d.words.empty())
				{
					st.lookAt = FindWho(d.words[0].c_str());
					st.headRate = 3900.0f / ms;
					st.gazeTau = SaccadeTau(0.0f); // (by the size of the jump, below)
					if (st.lookAt < 0 && Talkative())
					{
						Com_Printf("face: nobody called %s to look at\n", d.words[0].c_str());
					}
				}
			}
			// after the line everything goes back slowly
			if (!directions.empty() && st.nextDirection >= directions.size() && st.lineAt > static_cast<float>(st.line->length + 1100))
			{
				if (st.lookAt >= 0)
				{
					st.gazeTau = 0.06f;
				}
				st.lookAt = -1;
				st.gazeOn = false;
				st.layer.To(nullptr, 0.0f, 900.0f);
				VectorClear(st.headBase);
				VectorClear(st.headGoal);
				st.headRate = 3.9f / 1.1f;
				st.line.reset();
			}
		}
		// Looks at somebody: the head takes about two thirds of the turn, eased. The eyes jump there at once, as far as they reach,
		// and turn back while the head follows, so he keeps looking at the same place
		vec3_t eyes = {}, points = {};
		if (st.lookAt >= 0 && !IsThere(st.lookAt))
		{
			st.lookAt = -1;
			st.gazeOn = false;
		}
		if (st.lookAt >= 0 && EyeAngles(f, points))
		{
			vec3_t there = {}, way = {}, angles = {};
			EyePoint(st.lookAt, there);
			EyePoint(f.num, eyes);
			VectorSubtract(there, eyes, way);
			vectoangles(way, angles);
			const float yaw = Clamped(AngleNormalize180(angles[YAW] - f.cent->lerpAngles[YAW]), -70.0f, 70.0f);
			const float pitch = Clamped(AngleNormalize180(angles[PITCH]), -35.0f, 35.0f);
			st.headGoal[0] = st.headBase[0] + pitch * 0.6f;
			st.headGoal[1] = st.headBase[1] + yaw * 0.65f;
			st.headGoal[2] = st.headBase[2] - yaw * 0.05f;
			st.gazeOn = true;
			st.gazeGoal[0] = Clamped(AngleNormalize180(angles[PITCH] - points[PITCH]), -18.0f, 18.0f);
			st.gazeGoal[1] = Clamped(AngleNormalize180(angles[YAW] - points[YAW]), -22.0f, 22.0f);
			const float miss = std::max(std::fabs(st.gazeGoal[0] - st.gaze[0]), std::fabs(st.gazeGoal[1] - st.gaze[1]));
			if (miss > 6.0f)
			{
				st.gazeTau = std::max(st.gazeTau, SaccadeTau(miss));
			}
			else if (miss < 1.5f)
			{
				st.gazeTau = SaccadeTau(0.0f); // (there: they hold on tightly)
			}
		}
		st.layer.Run(fr.dt);
		Spring(st.headRate / 6.2831853f, 1.0f, fr.dt).Run3(st.head, st.headSpeed, st.headGoal);
		const float part = Ease(fr.dt, std::max(0.008f, st.gazeTau));
		for (int i = 0; i < 2; i++)
		{
			st.gaze[i] += ((st.gazeOn ? st.gazeGoal[i] : 0.0f) - st.gaze[i]) * part;
			st.gazeLook[i] += ((st.gazeOn && st.lookAt >= 0 ? st.gazeGoal[i] : 0.0f) - st.gazeLook[i]) * part;
		}
		const bool directed = st.lookAt >= 0 || std::fabs(st.headGoal[0]) > 0.5f || std::fabs(st.headGoal[1]) > 0.5f
			|| std::fabs(st.headGoal[2]) > 0.5f;
		st.headFree += ((directed ? 0.35f : 1.0f) - st.headFree) * Ease(fr.dt, 0.4f);
	}

	// how far each eye turns in to something so near: half the distance of the eyes is about 1.1 units
	float VergenceAt(const float distance)
	{
		return distance > 1.0f ? std::min(6.0f, 57.29578f * std::atan(1.1f / distance)) : 0.0f;
	}

	const Pose* ScriptPose(const Def& def, const int clip)
	{
		switch (clip)
		{
		case FACE_TALK1:
			return def.shape[SHAPE_B];
		case FACE_TALK2:
			return def.shape[SHAPE_C];
		case FACE_TALK3:
		case FACE_TALK4:
			return def.shape[SHAPE_D];
		case FACE_ALERT:
			return def.Find("alert");
		case FACE_SMILE:
			return def.Find("smile");
		case FACE_FROWN:
			return def.Find("frown");
		default:
			return nullptr;
		}
	}

	void MoveExpressions(const Figure& f, State& st, const Def& def, const Frame& fr)
	{
		if (st.line)
		{
			const std::vector<LipExpression>& expressions = st.line->expressions;
			while (st.nextExpression < expressions.size() && static_cast<float>(expressions[st.nextExpression].ms) <= st.lineAt)
			{
				const LipExpression& e = expressions[st.nextExpression++];
				st.expression.To(e.pose == "none" ? nullptr : def.Find(e.pose), e.weight, e.blend);
				st.expressionUntil = 0;
				st.expressionOfLine = true;
			}
			if (st.expressionOfLine && st.lineAt > static_cast<float>(st.line->length + 500))
			{
				st.expressionOfLine = false;
				st.expression.goal = 0.0f;
			}
		}
		if (st.expressionUntil && fr.now > st.expressionUntil)
		{
			st.expressionUntil = 0;
			st.expression.goal = 0.0f;
		}
		st.expression.Run(fr.dt);

		const int clip = fr.talking ? -1 : ScriptClip(f);
		if (clip != st.scriptClip)
		{
			st.scriptClip = clip;
			st.script.To(ScriptPose(def, clip), 1.0f, 150.0f);
		}
		st.script.Run(fr.dt);
	}

	// ---------------------------------------------------------------------------------------------------------------------
	// From poses to bones
	// ---------------------------------------------------------------------------------------------------------------------

	std::vector<float> s_sum; // of all poses, six numbers for each bone

	void AddKey(const Key& key, const float weight)
	{
		float* const to = &s_sum[static_cast<size_t>(key.bone) * 6];
		for (int i = 0; i < 6; i++)
		{
			to[i] += weight * key.v[i];
		}
	}

	void AddPose(const Pose* const pose, const float weight)
	{
		if (pose && weight > 0.001f)
		{
			for (const Key& key : *pose)
			{
				AddKey(key, weight);
			}
		}
	}

	void AddBlend(const Blend& blend)
	{
		AddPose(blend.pose, blend.weight);
		AddPose(blend.old, blend.oldWeight);
	}

	void AddShapes(const State& st, const Def& def)
	{
		for (int i = 0; i < SHAPES; i++)
		{
			const float jaw = Clamped(st.jaw[i], 0.0f, 1.0f), lips = Clamped(st.lips[i], 0.0f, 1.0f);
			if (!def.shape[i] || (jaw <= 0.001f && lips <= 0.001f))
			{
				continue;
			}
			for (const Key& key : *def.shape[i])
			{
				AddKey(key, def.bones[static_cast<size_t>(key.bone)].lip ? lips : jaw);
			}
		}
	}

	// moods and what moves by itself: the words own the mouth while he talks
	void AddIdle(const Def& def, const Pose* const pose, const float weight, const bool talking)
	{
		if (pose && weight > 0.001f)
		{
			for (const Key& key : *pose)
			{
				AddKey(key, talking && def.bones[static_cast<size_t>(key.bone)].mouth ? weight * 0.15f : weight);
			}
		}
	}

	// a pose for a look: each eye has a share of its own
	void AddLook(const Def& def, const Pose* const pose, const float weight, const float left, const float right)
	{
		if (pose)
		{
			for (const Key& key : *pose)
			{
				const int gaze = def.bones[static_cast<size_t>(key.bone)].gaze;
				AddKey(key, std::max(0.0f, gaze == 1 ? left : gaze == 2 ? right : weight));
			}
		}
	}

	// rigs whose eyes are bones of the face look with poses, ten degrees each
	void AddLooks(const Figure& f, State& st, const Def& def, const Profile& pr, const Frame& fr)
	{
		const float pitch = Clamped(st.eyes[0] + st.gaze[0], -18.0f, 18.0f) / 10.0f;
		const float yaw = Clamped(st.eyes[1] + st.gaze[1], -22.0f, 22.0f) / 10.0f;
		const int target = st.lookAt >= 0 ? st.lookAt : LookTargetOrEnemy(f);
		float want = 0.0f;
		if (target >= 0)
		{
			vec3_t eyes = {}, there = {};
			EyePoint(f.num, eyes);
			EyePoint(target, there);
			want = VergenceAt(Distance(eyes, there)) * pr.vergence;
		}
		st.vergence += (want - st.vergence) * Ease(fr.dt, 0.1f);
		const float in = st.vergence / 10.0f;
		AddLook(def, def.lookLeft, yaw, yaw - in, yaw + in);
		AddLook(def, def.lookRight, -yaw, in - yaw, -yaw - in);
		AddPose(def.lookDown, pitch);
		AddPose(def.lookUp, -pitch);
	}

	// a turn around an axis (Rodrigues) and a shift, as a matrix
	void TurnMatrix(const float* v, float m[3][4])
	{
		const float angle = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		const float s = std::sin(angle), c = std::cos(angle), d = 1.0f - c;
		const float by = angle > 1e-7f ? 1.0f / angle : 0.0f;
		const float x = v[0] * by, y = v[1] * by, z = v[2] * by;
		const float turn[3][3] = {
			{ c + x * x * d, x * y * d - z * s, x * z * d + y * s },
			{ y * x * d + z * s, c + y * y * d, y * z * d - x * s },
			{ z * x * d - y * s, z * y * d + x * s, c + z * z * d }
		};
		for (int row = 0; row < 3; row++)
		{
			for (int col = 0; col < 3; col++)
			{
				m[row][col] = turn[row][col];
			}
			m[row][3] = v[3 + row];
		}
	}

	bool Same(const float* const a, const float* const b)
	{
		for (int i = 0; i < 6; i++)
		{
			if (std::fabs(a[i] - b[i]) > (i < 3 ? 0.0006f : 0.002f))
			{
				return false;
			}
		}
		return true;
	}

	// Sets the bones. One that hasn't moved is left as it is, but for four times a second: the model can be a new one
	void SetBones(const Figure& f, State& st, const Def& def, const Frame& fr)
	{
		const bool all = !st.bonesSet || fr.now >= st.allBonesAt;
		if (all)
		{
			st.allBonesAt = fr.now + 250;
		}
		st.bonesSet = true;
		for (size_t i = 0; i < def.bones.size(); i++)
		{
			const Bone& bone = def.bones[i];
			float* const want = &s_sum[i * 6];
			if (!st.model->has[i])
			{
				continue;
			}
			if (bone.nostril)
			{
				// they lift quickly and sink slowly
				float* const now = st.nostril[bone.nostril - 1];
				for (int k = 0; k < 3; k++)
				{
					now[k] += (want[3 + k] - now[k]) * Ease(fr.dt, std::fabs(want[3 + k]) > std::fabs(now[k]) ? 0.047f : 0.102f);
					want[3 + k] = now[k];
				}
			}
			float* const held = &st.held[i * 6];
			if (!all && Same(want, held))
			{
				continue;
			}
			for (int k = 0; k < 6; k++)
			{
				held[k] = want[k];
			}
			// on top of his animation, in the bone's own place: base * turn * base^-1
			float turn[3][4], half[3][4], whole[3][4];
			TurnMatrix(want, turn);
			Multiply(turn, bone.inverse, half);
			Multiply(bone.base, half, whole);
			SetBone(f, bone.name.c_str(), whole);
		}
	}

	// Models with bones for the eyeballs: they turn to what he looks at - or where the player aims - by what the head hasn't turned,
	// as far as eyes can, and the small moves come on top
	void TurnEyeballs(const Figure& f, State& st, const Profile* const pr)
	{
		vec3_t eyes = {}, points = {}, way = {};
		float distance = 0.0f; // 0: at nothing, both eyes straight
		float want[2] = {};
		EyePoint(f.num, eyes);
		if (EyeAngles(f, points))
		{
			const int target = st.lookAt >= 0 ? st.lookAt : LookTargetOrEnemy(f);
			bool looks = false;
			if (target >= 0)
			{
				vec3_t there = {};
				EyePoint(target, there);
				VectorSubtract(there, eyes, way);
				distance = VectorLength(way);
				looks = distance > 1.0f;
			}
			if (!looks && f.num < MAX_CLIENTS)
			{
				distance = 0.0f;
				AngleVectors(f.cent->lerpAngles, way, nullptr, nullptr);
				looks = true;
			}
			if (looks)
			{
				vec3_t angles = {};
				vectoangles(way, angles);
				const float pitch = AngleNormalize180(angles[PITCH] - points[PITCH]), yaw = AngleNormalize180(angles[YAW] - points[YAW]);
				if (std::fabs(yaw) > 60.0f || std::fabs(pitch) > 45.0f)
				{
					distance = 0.0f; // past what eyes can reach: straight ahead, not into the skull
				}
				else
				{
					want[0] = Clamped(pitch, -18.0f, 18.0f);
					want[1] = Clamped(yaw, -30.0f, 30.0f);
				}
			}
		}
		const int since = cg.time - st.eyeballsTime;
		const float part = since < 0 || since > 500 ? 1.0f : Ease(static_cast<float>(since) * 0.001f, 0.045f);
		st.eyeballsTime = cg.time;
		float at[2] = {};
		for (int i = 0; i < 2; i++)
		{
			st.eyeballs[i] += (want[i] - st.eyeballs[i]) * part;
			// (a look at somebody is in it already)
			at[i] = st.eyeballs[i] + (st.idleOff ? 0.0f : st.eyes[i] + st.gaze[i] - st.gazeLook[i]);
		}
		const float pitch = Clamped(at[0], -20.0f, 20.0f), yaw = Clamped(at[1], -32.0f, 32.0f);
		const float in = pr ? VergenceAt(distance) * pr->vergence : 0.0f;
		const vec3_t left = { pitch, yaw - in, 0.0f }, right = { pitch, yaw + in, 0.0f };
		TurnBone(f, "eyeball_l", left);
		TurnBone(f, "eyeball_r", right);
		st.bonesSet = true;
	}

	void MoveFace(const Figure& f, State& st, const int since)
	{
		const Def& def = *st.model->def;
		const Profile& pr = *st.profile;
		Frame fr;
		fr.now = cg.time;
		// (after a gap no jump: the springs go on where they were)
		fr.dt = since > 250 ? 0.016f : static_cast<float>(since) * 0.001f;
		st.clock = std::fmod(st.clock + fr.dt, 4096.0f);
		if (since > 1000)
		{
			// new, or not seen for a while: he goes on at a time of his own, so not everybody blinks at once
			st.nextBlink = fr.now + Milliseconds(Random01(st) * pr.blinkGap[1]);
			st.secondBlink = 0;
			st.nextSaccade = fr.now + static_cast<int>(Random01(st) * 1500.0f);
			st.glanceUntil = 0;
			st.moodUntil = fr.now + Milliseconds(Random01(st) * pr.moodHold[1]);
		}

		// where the line is: a sound plays at its own speed, also while the game runs slower
		if (st.line)
		{
			st.lineAt += static_cast<float>(fr.now - st.lineTime) / GameSpeed();
			st.lineTime = fr.now;
		}
		fr.voice = VoiceOf(f.num);
		fr.tracked = st.Tracked();
		fr.talking = fr.tracked || fr.voice != 0;
		fr.lids = ScriptLids(f);
		fr.awake = !st.idleOff && fr.lids != Lids::Shut;

		// the tension of a fight builds up and fades
		st.tension += fr.awake && InCombat(f) ? pr.combatRise * fr.dt : -pr.combatFall * fr.dt;
		st.tension = Clamped(st.tension, 0.0f, 1.0f);

		MoveMouth(st, pr, fr);
		MoveExpressions(f, st, def, fr);
		MoveWithWords(st, pr, fr);
		if (fr.awake)
		{
			MoveEyes(st, pr, fr, LookTarget(f) >= 0);
		}
		MoveMood(st, pr, fr);
		Direct(f, st, def, fr);
		const float blink = MoveLids(st, pr, fr);
		st.movesHead = pr.MovesHead() && !st.idleOff && !Rides(f) && !IsView(f.num);
		if (st.movesHead)
		{
			MoveHead(st, pr, fr);
		}

		s_sum.assign(def.bones.size() * 6, 0.0f);
		AddShapes(st, def);
		AddBlend(st.expression);
		AddBlend(st.layer);
		AddBlend(st.script);
		AddPose(def.blink, blink);
		if (fr.awake && def.lookLeft)
		{
			AddLooks(f, st, def, pr, fr);
		}
		// an expression somebody asked for comes before the moods
		const float idle = fr.awake ? 1.0f - std::min(1.0f, st.expression.weight + st.script.weight) : 0.0f;
		if (idle > 0.0f)
		{
			const float calm = idle * (1.0f - st.tension);
			AddIdle(def, st.mood, st.moodWeight * calm, fr.talking);
			AddIdle(def, st.oldMood, st.oldMoodWeight * calm, fr.talking);
			AddIdle(def, st.combatPose, st.tension * pr.combatMost * idle, fr.talking);
			// brows and lids drift slowly, so the face is never frozen
			const float t = st.clock;
			const float one = 0.5f + 0.5f * std::sin(t * 0.37f + st.phase[0]) * std::sin(t * 0.91f + st.phase[1]);
			const float two = 0.5f + 0.5f * std::sin(t * 0.53f + st.phase[2]) * std::sin(t * 1.27f + st.phase[3]);
			AddIdle(def, def.browUp, (one * pr.micro + st.emphasis * pr.talkEmphasis) * idle, fr.talking);
			AddIdle(def, def.browIn, two * pr.micro * 0.7f * idle, fr.talking);
			AddIdle(def, def.lidSoft, (1.0f - one) * pr.micro * idle, fr.talking);
		}
		if (fr.awake && pr.mouthAsym > 0.0f)
		{
			// one corner of the mouth pulls more: small, so half of it stays under an expression
			const float much = pr.mouthAsym * (1.0f - 0.5f * std::min(1.0f, st.expression.weight));
			AddPose(def.sideLeft, (st.corner - 0.5f) * 2.0f * much);
			AddPose(def.sideRight, (0.5f - st.corner) * 2.0f * much);
		}
		if (fr.awake && def.nasalBreath)
		{
			const float in = 0.5f + 0.5f * std::sin(6.2831853f * pr.breathRate * st.clock + st.headPhase[6]);
			AddPose(def.nasalBreath, in * in * (0.34f + 0.66f * st.jaw[SHAPE_X]));
		}
		SetBones(f, st, def, fr);
	}

	// ---------------------------------------------------------------------------------------------------------------------
	// Switched on and off, voices, names
	// ---------------------------------------------------------------------------------------------------------------------

	void ForgetFaces()
	{
		for (std::unique_ptr<State>& face : s_faces)
		{
			face.reset();
		}
#ifndef SP_GAME
		s_levelStart = cgs.levelStartTime;
#endif
	}

	void Forget()
	{
		ForgetFaces();
		s_models.clear();
		s_defs.clear();
		s_profiles.clear();
		s_profilesRead = false;
		for (Sound& sound : s_sounds)
		{
			sound.looked = false;
			sound.line.reset();
		}
		s_on = cg_face9.integer != 0;
		if (s_on)
		{
			ReadProfiles();
			DefOf("_humanoid"); // (now, not in the first frame that shows somebody)
		}
	}

	// Is it switched on? Every face goes back to the game when it is switched off, every file is read anew when it is switched on
	bool On()
	{
		if (s_on != (cg_face9.integer != 0))
		{
			ReleaseAll();
			Forget();
		}
#ifndef SP_GAME
		if (s_on && s_levelStart != cgs.levelStartTime)
		{
			ReleaseAll(); // map_restart: other people under the same numbers
			ForgetFaces();
		}
#endif
		return s_on;
	}

	// what a .dir file had him do ends
	void LetGo(State& st, const float ms)
	{
		if (st.lookAt >= 0)
		{
			st.gazeTau = 0.06f;
		}
		st.lookAt = -1;
		st.gazeOn = false;
		st.layer.To(nullptr, 0.0f, ms);
		VectorClear(st.headBase);
		VectorClear(st.headGoal);
		st.headRate = 3.9f / 1.1f;
	}

	Sound* SoundOf(const int handle)
	{
		return handle > 0 && static_cast<size_t>(handle) < s_sounds.size() ? &s_sounds[static_cast<size_t>(handle)] : nullptr;
	}

	std::shared_ptr<const Line> LineOf(const int handle)
	{
		Sound* const sound = SoundOf(handle);
		if (!sound || sound->name.empty())
		{
			return nullptr;
		}
		if (!sound->looked)
		{
			sound->looked = true;
			sound->line = ReadLine(sound->name);
		}
		return sound->line;
	}

	bool SameName(const char* const a, const char* const b)
	{
		return a && a[0] && !Q_stricmp(a, b);
	}

#ifndef SP_GAME
	std::string WithoutColors(const char* name)
	{
		std::string plain;
		for (; *name; name++)
		{
			if (name[0] == '^' && name[1])
			{
				name++;
			}
			else
			{
				plain += *name;
			}
		}
		return plain;
	}
#endif

	// How near he is to the middle of the picture. The line of sight goes through him: 2 and more, the nearest one the most.
	// It doesn't: the angle, up to 0.2, and 0 or less is too far aside
	float InPicture(const Figure& f)
	{
		float best = 0.0f;
		for (int height = -18; height < 40; height += 14) // (the origin is 24 above his feet)
		{
			vec3_t way = {};
			VectorSubtract(f.cent->lerpOrigin, cg.refdef.vieworg, way);
			way[2] += static_cast<float>(height);
			const float ahead = DotProduct(way, cg.refdef.viewaxis[0]);
			const float away = VectorLength(way);
			if (ahead <= 0.0f || away <= 0.0f)
			{
				continue;
			}
			const bool through = away * away - ahead * ahead < 14.0f * 14.0f;
			best = std::max(best, through ? 2.0f + 1.0f / (1.0f + ahead) : ahead / away - 0.8f);
		}
		return best;
	}

	/*
	"player", "aim" (whoever is in the middle of the picture or nearest to it), the number of an entity, a name (in single player
	the targetname, NPC_targetname or script_targetname, in multiplayer a player's name), or the folder of a model: the nearest one
	who has it. The dead only if there is nobody else. -1: nobody
	*/
	int FindWho(const char* const who)
	{
		if (!Q_stricmp(who, "player"))
		{
			return cg.snap ? cg.snap->ps.clientNum : 0;
		}
		if (who[0] && strspn(who, "0123456789") == strlen(who))
		{
			const int num = atoi(who);
			return IsThere(num) ? num : -1;
		}
		// (his own back is always in front of the player's camera: "aim" means whoever is behind it. In a cutscene he is one of the actors)
		const bool aim = !Q_stricmp(who, "aim");
		const int own = cg.snap && !in_camera ? cg.snap->ps.clientNum : -1;
		int best = -1;
		float bestBy = 0.0f;
		for (int i = 0; i < ENTITYNUM_WORLD; i++)
		{
			if (!IsThere(i))
			{
				continue;
			}
#ifdef SP_GAME
			const gentity_t* const e = &g_entities[i];
			if (SameName(e->targetname, who) || SameName(e->NPC_targetname, who) || SameName(e->script_targetname, who))
			{
				return i;
			}
#else
			if (i < MAX_CLIENTS && cgs.clientinfo[i].infoValid && SameName(WithoutColors(cgs.clientinfo[i].name).c_str(), who))
			{
				return i;
			}
#endif
			Figure f;
			if (!FigureOf(i, f) || IsView(i) || (aim ? i == own : FolderOf(ModelPath(f)) != Lower(who)))
			{
				continue;
			}
			float by = aim ? InPicture(f) : 1.0f / (1.0f + Distance(f.cent->lerpOrigin, cg.refdef.vieworg));
			if (IsDead(f))
			{
				by *= 0.0001f;
			}
			if (by > bestBy)
			{
				best = i;
				bestBy = by;
			}
		}
		return best;
	}

	std::string Argument(const int i)
	{
		return CG_Argv(i); // (it has one buffer for all)
	}

	// the face of somebody for a console command. None: there is nobody or no face, and the console says so
	State* Somebody(const char* const command, const std::string& who, Figure& f)
	{
		if (!On())
		{
			Com_Printf("%s: Face9 is switched off (cg_face9 0)\n", command);
			return nullptr;
		}
		if (!FigureOf(FindWho(who.c_str()), f))
		{
			Com_Printf("%s: nobody called %s\n", command, who.c_str());
			return nullptr;
		}
		if (IsDead(f))
		{
			Com_Printf("%s: %s (entity %d) is dead\n", command, FolderOf(ModelPath(f)).c_str(), f.num);
			return nullptr;
		}
		State& st = MakeFace(f.num);
		TakeModel(f, st);
		if (!st.model->def || (st.model->general && IsDroid(f)))
		{
			Com_Printf("%s: %s (entity %d) has no face to move\n", command, st.model->folder.c_str(), f.num);
			return nullptr;
		}
		return &st;
	}

	const char* NameOf(const Def& def, const Pose* const pose)
	{
		for (const auto& known : def.poses)
		{
			if (&known.second == pose)
			{
				return known.first.c_str();
			}
		}
		return "none";
	}

	void PlayLine(const int num, const std::string& name, const int channel, const char* const command)
	{
		const sfxHandle_t handle = cgi_S_RegisterSound(name.c_str());
		if (!handle)
		{
			Com_Printf("%s: can't load %s\n", command, name.c_str());
			return;
		}
		if (Sound* const sound = SoundOf(handle))
		{
			sound->looked = false; // (its files can have been changed since)
		}
		cgi_S_StartSound(nullptr, num, channel, handle);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// What the rest of the client game calls (cg_face.h)
// ---------------------------------------------------------------------------------------------------------------------

void CG_FaceInit(void)
{
	Forget();
}

int CG_FaceUpdate(const centity_t* const cent)
{
	Figure f;
	if (!On() || !FigureOf(&cg_entities[cent->currentState.number], f))
	{
		return 0;
	}
	State& st = MakeFace(f.num);
	if (cg.time < st.lastTime)
	{
		Release(f, st); // the time began anew
		st = State();
	}
	if (IsDead(f))
	{
		if (st.model)
		{
			Release(f, st);
			st = State(); // (whoever comes next under this number begins anew)
		}
		return 0;
	}
	TakeModel(f, st);
	if (!st.model->def && !st.model->eyeballs)
	{
		return 0;
	}
	const Seen seen = SeenAs(f, st.isNear);
	st.isNear = seen != Seen::Far;
	if (!st.isNear || IsView(f.num) || (st.model->general && IsDroid(f)))
	{
		Release(f, st);
		return 0;
	}
	if (seen == Seen::Yes && cg.time != st.lastTime)
	{
		if (st.model->def)
		{
			MoveFace(f, st, st.lastTime ? cg.time - st.lastTime : INT_MAX);
		}
		if (st.model->eyeballs)
		{
			TurnEyeballs(f, st, st.profile);
		}
		st.lastTime = cg.time;
	}
	return st.model->def ? 1 : 0;
}

int CG_FaceDrivesHead(const int entityNum)
{
	const State* const st = FaceOf(entityNum);
	return st && st->movesHead ? 1 : 0;
}

// The only place where Face9 turns a head: on top of what the game does with it, for the skeleton at the neck, so everything on
// the head goes along
void CG_FaceHeadOffset(const int entityNum, vec3_t neckAngles)
{
	const State* const st = FaceOf(entityNum);
	if (!st || !st->movesHead)
	{
		return;
	}
	for (int i = 0; i < 3; i++)
	{
		neckAngles[i] += st->drift[i] + st->beat[i] + st->shift[i] * st->headFree + st->jitter[i] + st->head[i];
	}
}

// The way of a head to what somebody looks at. CG_UpdateLookAngles and BG_UpdateLookAngles go a part of the way with every frame,
// which starts with a jerk. Here it is on a spring, eased at both ends. 1: done, 0: not one of ours, or he looks at nothing
int CG_FaceEaseLook(const int entityNum, const int lookTime, vec3_t lastHeadAngles, vec3_t lookAngles, const float lookSpeed)
{
	static const float most[3] = { 50.0f, 70.0f, 30.0f }; // (as they have it, too)
	State* const st = FaceOf(entityNum);
	if (!st || !st->movesHead || lookTime <= cg.time)
	{
		return 0;
	}
	int since = cg.time - st->lookTime;
	if (since < 0 || since > 500)
	{
		VectorClear(st->lookSpeed);
		since = cg.frametime;
	}
	st->lookTime = cg.time;
	const Spring spring(1.2f + 6.0f * Clamped(lookSpeed, 0.05f, 0.6f), 1.0f, static_cast<float>(since) * 0.001f);
	for (int i = 0; i < 3; i++)
	{
		float place = AngleNormalize180(lastHeadAngles[i]);
		spring.Run(place, st->lookSpeed[i], Clamped(AngleNormalize180(lookAngles[i]), -most[i], most[i]));
		lookAngles[i] = lastHeadAngles[i] = place;
	}
	return 1;
}

// every sound the client game registers: only the handle is known when one plays
void CG_FaceRememberSound(const int handle, const char* const name)
{
	if (handle <= 0 || handle > 0xffff || !name)
	{
		return;
	}
	const size_t at = static_cast<size_t>(handle);
	if (at >= s_sounds.size())
	{
		s_sounds.resize(at + 1);
	}
	Sound& sound = s_sounds[at];
	if (sound.name != name)
	{
		sound.name = name;
		sound.looked = false;
		sound.line.reset();
	}
}

// a sound starts at somebody
void CG_FaceOnVoice(const int entityNum, const int channel, const int handle)
{
	const int plain = channel & ~CHAN_PRIORITY;
	const bool voice = plain == CHAN_VOICE || plain == CHAN_VOICE_ATTEN || plain == CHAN_VOICE_GLOBAL;
	if (!voice || entityNum < 0 || entityNum >= MAX_GENTITIES || !On())
	{
		return;
	}
	const bool priority = (channel & CHAN_PRIORITY) != 0;
	State* st = FaceOf(entityNum);
	if (st && st->line && st->linePriority && !priority && VoiceOf(entityNum) != 0)
	{
		return; // (the line of a script runs on, the sound system doesn't play this one)
	}
	const std::shared_ptr<const Line> line = LineOf(handle);
	if (line && Talkative())
	{
		Com_Printf("face: entity %d speaks %s\n", entityNum, SoundOf(handle)->name.c_str());
	}
	if (!st)
	{
		if (!line)
		{
			return;
		}
		st = &MakeFace(entityNum);
	}
	if (st->line && !st->line->directions.empty())
	{
		LetGo(*st, 600.0f);
	}
	if (st->expressionOfLine)
	{
		st->expressionOfLine = false;
		st->expression.goal = 0.0f;
	}
	st->heard = handle;
	st->line = line;
	st->linePriority = priority;
	st->lineAt = 0.0f;
	st->lineTime = cg.time;
	st->nextExpression = st->nextDirection = 0;
}

#ifdef SP_GAME
// A saved game holds the bones as they are set, and it can be loaded with cg_face9 0
void CG_FaceBeforeSave(void)
{
	ReleaseAll();
}
#else
namespace
{
	sfxHandle_t (*s_registerSound)(const char* sample);
	void (*s_startSound)(const vec3_t origin, int entityNum, int channel, sfxHandle_t handle);

	sfxHandle_t RegisterSound(const char* const sample)
	{
		const sfxHandle_t handle = s_registerSound(sample);
		CG_FaceRememberSound(handle, sample);
		return handle;
	}

	void StartSound(const vec3_t origin, const int entityNum, const int channel, const sfxHandle_t handle)
	{
		s_startSound(origin, entityNum, channel, handle);
		CG_FaceOnVoice(entityNum, channel, handle);
	}
}

void CG_FaceHookSounds(cgameImport_t* const table)
{
	s_registerSound = table->S_RegisterSound;
	s_startSound = table->S_StartSound;
	table->S_RegisterSound = RegisterSound;
	table->S_StartSound = StartSound;
}

void CG_FaceLookOverride(centity_t* const cent)
{
	const State* const st = FaceOf(cent->currentState.number);
	if (st && st->lookOverride >= 0)
	{
		cent->currentState.hasLookTarget = qtrue;
		cent->currentState.lookTarget = st->lookOverride;
	}
}
#endif

// ---------------------------------------------------------------------------------------------------------------------
// The console
// ---------------------------------------------------------------------------------------------------------------------

void CG_FaceExpr_f(void)
{
	if (cgi_Argc() < 3)
	{
		Com_Printf("usage: faceexpr <who> <pose|none> [weight 1] [seconds, 0: until told otherwise] [milliseconds to blend 250]\n");
		return;
	}
	Figure f;
	State* const st = Somebody("faceexpr", Argument(1), f);
	if (!st)
	{
		return;
	}
	const std::string name = Argument(2);
	const float weight = cgi_Argc() > 3 ? NumberOf(CG_Argv(3)) : 1.0f;
	const float seconds = cgi_Argc() > 4 ? NumberOf(CG_Argv(4)) : 0.0f;
	const float blend = cgi_Argc() > 5 ? NumberOf(CG_Argv(5)) : 250.0f;
	const Pose* const pose = !Q_stricmp(name.c_str(), "none") ? nullptr : st->model->def->Find(name);
	if (!pose && Q_stricmp(name.c_str(), "none"))
	{
		Com_Printf("faceexpr: %s has no pose %s. It has:\n", st->model->folder.c_str(), name.c_str());
		std::string row;
		for (const auto& known : st->model->def->poses)
		{
			if (row.size() + known.first.size() > 100)
			{
				Com_Printf(" %s\n", row.c_str());
				row.clear();
			}
			row += " " + known.first;
		}
		Com_Printf(" %s\n", row.c_str());
		return;
	}
	st->expression.To(pose, weight, blend);
	st->expressionOfLine = false;
	st->expressionUntil = pose && seconds > 0.0f ? cg.time + Milliseconds(seconds) : 0;
}

void CG_FaceIdle_f(void)
{
	if (cgi_Argc() < 3)
	{
		Com_Printf("usage: faceidle <who> on|off|<profile>\n");
		return;
	}
	Figure f;
	State* const st = Somebody("faceidle", Argument(1), f);
	if (!st)
	{
		return;
	}
	const std::string what = Lower(Argument(2));
	st->idleOff = what == "off";
	if (what == "on")
	{
		TakeProfile(*st, "");
	}
	else if (!st->idleOff)
	{
		TakeProfile(*st, what);
		if (!s_profiles.count(what))
		{
			Com_Printf("faceidle: there is no profile %s, he takes the default one\n", what.c_str());
		}
	}
}

void CG_FaceInfo_f(void)
{
	Figure f;
	std::string who = cgi_Argc() > 1 ? Argument(1) : "aim";
	if (cgi_Argc() < 2 && FindWho("aim") < 0)
	{
		who = "player";
	}
	const State* const st = Somebody("faceinfo", who, f);
	if (!st)
	{
		return;
	}
	const Def& def = *st->model->def;
	Com_Printf("faceinfo: entity %d, model %s, ext_data/faces/%s.face with %d poses and %d bones, he has %d of them\n", f.num,
		st->model->folder.c_str(), st->model->general ? "_humanoid" : st->model->folder.c_str(), static_cast<int>(def.poses.size()),
		static_cast<int>(def.bones.size()), static_cast<int>(std::count(st->model->has.begin(), st->model->has.end(), 1)));
	Com_Printf("  profile %s%s, he %s, last moved %d ms ago, the head %s\n",
		st->wantedProfile.empty() ? st->model->folder.c_str() : st->wantedProfile.c_str(),
		s_profiles.count(Lower(st->wantedProfile.empty() ? st->model->folder : st->wantedProfile)) ? "" : " (default)",
		IsView(f.num) ? "is seen from inside" : st->isNear ? "is near enough" : "is too far away",
		cg.time - st->lastTime, st->movesHead ? "moves too" : "doesn't move");
	Com_Printf("  expression %s %.2f, mood %s %.2f, tension %.2f, looks at %d, voice %d, .lip file %s\n",
		NameOf(def, st->expression.pose), st->expression.weight, NameOf(def, st->mood), st->moodWeight, st->tension,
		LookTargetOrEnemy(f), VoiceOf(f.num), st->Tracked() ? "runs" : "doesn't run");
	vec3_t points = {}, by = {};
	EyeAngles(f, points);
	CG_FaceHeadOffset(f.num, by);
	Com_Printf("  mouth %s, he faces yaw %.0f, his head pitch %.0f yaw %.0f: turned by %.1f %.1f %.1f by Face9\n", s_shapeNames[st->lastShape],
		f.cent->lerpAngles[YAW], points[PITCH], points[YAW], by[PITCH], by[YAW], by[ROLL]);
	if (const Sound* const sound = SoundOf(st->heard))
	{
		Com_Printf("  last line %s, with%s .lip file%s\n", sound->name.c_str(), sound->line && !sound->line->lip.empty() ? " a" : "out a",
			st->line ? va(", at %.2f s", st->lineAt * 0.001f) : "");
	}
}

void CG_FaceLip_f(void)
{
	if (cgi_Argc() < 3)
	{
		Com_Printf("usage: facelip <who> <sound>\n");
		return;
	}
	Figure f;
	if (Somebody("facelip", Argument(1), f))
	{
		PlayLine(f.num, Argument(2), CHAN_VOICE, "facelip");
	}
}

void CG_FaceLook_f(void)
{
	if (cgi_Argc() < 3)
	{
		Com_Printf("usage: facelook <who> <who2|off>\n");
		return;
	}
	Figure f;
	State* const st = Somebody("facelook", Argument(1), f);
	if (!st)
	{
		return;
	}
	const std::string at = Argument(2);
	const bool off = !Q_stricmp(at.c_str(), "off");
	const int target = off ? -1 : FindWho(at.c_str());
	if (!off && target < 0)
	{
		Com_Printf("facelook: nobody called %s\n", at.c_str());
		return;
	}
#ifdef SP_GAME
	renderInfo_t& eyes = f.gent->client->renderInfo;
	eyes.lookMode = LM_ENT;
	eyes.lookTarget = off ? ENTITYNUM_NONE : target;
	eyes.lookTargetClearTime = 0;
#else
	st->lookOverride = target;
#endif
}

void CG_CineAudio_f(void)
{
	const std::string what = cgi_Argc() > 1 ? Argument(1) : "";
	const bool play = !Q_stricmp(what.c_str(), "play"), stop = !Q_stricmp(what.c_str(), "stop");
	if (!stop && !(play && cgi_Argc() > 2))
	{
		Com_Printf("usage: cineaudio play <sound, without a folder: one in sound/cine> [who], cineaudio stop [who]\n");
		return;
	}
	const int whoAt = play ? 3 : 2;
	Figure f;
	State* const st = Somebody("cineaudio", cgi_Argc() > whoAt ? Argument(whoAt) : "player", f);
	if (!st)
	{
		return;
	}
	if (stop)
	{
		// (the sound itself plays on)
		if (st->line && !st->line->directions.empty())
		{
			LetGo(*st, 300.0f);
		}
		st->line.reset();
		return;
	}
	const std::string name = Argument(2);
	PlayLine(f.num, name.find('/') == std::string::npos ? "sound/cine/" + name : name, CHAN_VOICE_GLOBAL, "cineaudio");
}
