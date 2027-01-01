// rmd_filmTimes 1: what each step of a frame costs the graphics card, in the console every two seconds. Part of tr_aaa.cpp
#include <chrono>
static struct
{
	cvar_t* on; GLuint q[4][64]; const char* name[4][64]; int n[4]; bool made; int frame; int slot;
	std::vector<std::pair<const char*, double>> sum; int frames; int last; double whole; double cpu;	// the processor's part: which lamps, what people get of them
} s_times;
struct timesCpu_t { std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now(); ~timesCpu_t() { s_times.cpu += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); } };
static void TimesRead(const int k)
{
	const int n = s_times.n[k]; if (n < 2) return;
	GLint done = 0; qglGetQueryObjectiv(s_times.q[k][n - 1], GL_QUERY_RESULT_AVAILABLE, &done); if (!done) return;	// never wait for the card
	GLuint64 was = 0, first = 0;
	for (int i = 0; i < n; i++)
	{
		GLuint64 t = 0; qglGetQueryObjectui64v(s_times.q[k][i], GL_QUERY_RESULT, &t); if (!i) first = t;
		if (i && s_times.name[k][i - 1])
		{
			const double ms = (t - was) * 1e-6; bool in = false;
			for (auto& s : s_times.sum) if (!strcmp(s.first, s_times.name[k][i - 1])) { s.second += ms; in = true; }
			if (!in) s_times.sum.push_back({ s_times.name[k][i - 1], ms });
		}
		was = t;
	}
	s_times.whole += (was - first) * 1e-6; s_times.frames++;
}
// what follows from here on belongs to this step. nullptr: to none
void R_FILM_Mark(const char* name)
{
	if (!s_times.on || !s_times.on->integer || !glRefConfig.timerQuery) return;
	if (!s_times.made) { for (auto& f : s_times.q) qglGenQueries(64, f); s_times.made = true; s_times.frame = -1; }
	if (s_times.frame != backEndData->realFrameNumber)
	{
		s_times.frame = backEndData->realFrameNumber; s_times.slot = (s_times.slot + 1) % 4; TimesRead(s_times.slot); s_times.n[s_times.slot] = 0;
		const int now = ri.Milliseconds();
		if (now - s_times.last > 2000 && s_times.frames > 2)
		{
			std::string s = va("^5%.2f ms^7 of the card in a frame:", s_times.whole / s_times.frames); for (const auto& q : s_times.sum) s += va("  %s ^3 %.2f^7", q.first, q.second / s_times.frames);
			ri.Printf(PRINT_ALL, "%s, processor ^3 %.2f^7\n", s.c_str(), s_times.cpu / s_times.frames); s_times.cpu = 0.0; s_times.sum.clear(); s_times.frames = 0; s_times.whole = 0.0; s_times.last = now;
		}
	}
	int& n = s_times.n[s_times.slot]; if (n >= 64) return;
	if (n && s_times.name[s_times.slot][n - 1] == name) return;
	s_times.name[s_times.slot][n] = name; qglQueryCounter(s_times.q[s_times.slot][n++], GL_TIMESTAMP);
}
static void TimesDrop(const bool contextLost) { if (s_times.made && !contextLost) for (auto& f : s_times.q) qglDeleteQueries(64, f); s_times.made = false; for (int& n : s_times.n) n = 0; }
