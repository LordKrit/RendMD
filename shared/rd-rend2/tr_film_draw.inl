// the film mode's part of a frame, see tr_film.inl
static void FilmUniforms(const prog_t* p, const bool air)
{
	vec4_t a[10][FILM_LAMPS] = {};
	for (int i = 0; i < s_film.lits; i++)
	{
		const lit_t& q = s_film.lit[i];
		VectorSet4(a[0][i], q.at[0], q.at[1], q.at[2], q.size); VectorSet4(a[1][i], q.ax[1][0], q.ax[1][1], q.ax[1][2], q.square ? 1.0f : 0.0f); VectorSet4(a[2][i], q.ax[0][0], q.ax[0][1], q.ax[0][2], q.co);
		VectorSet4(a[3][i], q.color[0] * q.power, q.color[1] * q.power, q.color[2] * q.power, q.ci); VectorSet4(a[4][i], static_cast<float>(q.layer), q.tanh, q.haze, q.reach);
		VectorSet4(a[5][i], q.fx[1][0], q.fx[1][1], q.fx[1][2], static_cast<float>(q.fig)); VectorSet4(a[6][i], q.fx[0][0], q.fx[0][1], q.fx[0][2], q.ftan); a[7][i][0] = q.freach; a[7][i][1] = q.own ? 1.0f : 0.0f; a[7][i][2] = q.hidden ? -Com_Clamp(48.0f, 340.0f, q.size * 4.5f) : q.size * 1.4f + 10.0f; a[7][i][3] = 1.0f / Q_max(0.05f, q.dim);
		CrossProduct(q.ax[0], q.ax[1], a[8][i]); CrossProduct(q.fx[0], q.fx[1], a[9][i]);
	}
	static const char* const names[10] = { "la", "lu", "lf", "lk", "lz", "fu", "ff", "fz", "lv", "fv" };
	if (s_film.lits) for (int k = 0; k < 10; k++) { const GLint l = Loc(p, names[k]); if (l >= 0) qglUniform4fv(l, s_film.lits, a[k][0]); }
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); const GLint m1 = Loc(p, "m1"); if (m1 >= 0) qglUniformMatrix4fv(m1, 1, GL_FALSE, s_curVP);
	const float* eye = backEnd.viewParms.ori.origin; U(p->p[0], eye[0], eye[1], eye[2], static_cast<float>(s_film.lits)); U(p->p[4], static_cast<float>(s_film.size));
	GL_BindToTMU(tr.hdrDepthImage, 0); GL_SelectTexture(9); qglBindTexture(GL_TEXTURE_2D_ARRAY, s_film.shadow); if (air) { GL_SelectTexture(8); qglBindTexture(GL_TEXTURE_3D, s_film.noise); }
}
static void FilmMask(const bool on) { for (int i = 1; i < 6; i++) qglColorMaski(i, on ? GL_TRUE : GL_FALSE, on ? GL_TRUE : GL_FALSE, on ? GL_TRUE : GL_FALSE, on ? GL_TRUE : GL_FALSE); }
static float FilmSampleIndex() { return static_cast<float>(s_film.rec ? s_film.sample % 4096 : backEndData->realFrameNumber % 64); }

// the lamps on everything that was drawn, then the air. srcFbo: the scene in linear light
static void FilmScene(FBO_t* srcFbo)
{
	const look_t* l = FilmLook(); const int q = Com_Clampi(1, 3, s_film.quality->integer); const float ix = 1.0f / s_width, iy = 1.0f / s_height; const int dbg = static_cast<int>(V(V_DEBUG));
	R_FILM_Mark("rays"); const GLuint pic = srcFbo->colorImage[0]->texnum; const bool rays = dbg < 7 && RaysTrace();
	R_FILM_Mark("lamps");
	{
		Target(pic, 0, s_width, s_height); GL_State(dbg >= 7 ? GLS_DEPTHTEST_DISABLE : GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA);
		const prog_t* p = Use(P_FLIGHT); FilmUniforms(p, false); U(p->p[1], ix, iy, FilmSampleIndex(), static_cast<float>(s_film.rec ? 2 : q));
		U(p->p[2], backEnd.viewParms.projectionMatrix[14], backEnd.viewParms.projectionMatrix[10]); U(p->p[3], static_cast<float>(dbg), rays && s_film.rec && !s_film.map ? 1.0f : 0.0f, s_film.map ? 1.0f : 0.0f); U(Loc(p, "p6"), s_film.around, l->shades); if (rays && s_film.rec) { Tex(5, s_rays.tex[2]); Tex(6, s_rays.tex[3]); } Tex(1, s_film.a); Tex(2, s_film.b); if (s_film.lits || dbg >= 7) Draw();
	}
	if (rays) { R_FILM_Mark("rays"); RaysAdd(pic); }
	R_FILM_Mark("beams");
	if (l->haze[0] > 0.0f && (!s_film.map || s_film.lits) && dbg != 3 && dbg < 7)
	{
		GL_State(GLS_DEPTHTEST_DISABLE); Target(s_film.haze, 0, (s_width + 1) / 2, (s_height + 1) / 2);
		const prog_t* p = Use(P_FHAZE); FilmUniforms(p, true); U(p->p[1], ix, iy, FilmSampleIndex(), 5000.0f); U(p->p[2], s_film.rec ? 32.0f : q == 1 ? 8.0f : q == 2 ? 12.0f : 32.0f, Com_Clamp(-0.5f, 0.92f, l->haze[3]), l->clouds, (backEnd.refdef.time % 3600000) * 0.001f);
		vec4_t a[12], b[12], c[12]; int n = 0; const float sc = s_film.map ? 0.0f : Q_max(0.0f, V(V_SCATTER)) * 2.0f;	// with the map's light its own haze has them already
		for (int i = 0; i < backEnd.refdef.num_dlights && n < 12 && sc > 0.0f; i++)
		{
			const dlight_t* d = backEnd.refdef.dlights + i; VectorSet4(c[n], d->color[0], d->color[1], d->color[2], 0.0f);
			if (d->blade) { const blade_t& s = s_blade[d->blade - 1]; vec3_t tip; VectorMA(s.base, s.len, s.dir, tip); VectorSet4(a[n], s.base[0], s.base[1], s.base[2], sc * 260.0f * (s.dark ? 0.2f : 1.0f) * s.power * Com_Clamp(0.0f, 1.0f, s.len / 30.0f)); VectorSet4(b[n], tip[0], tip[1], tip[2], Q_max(d->radius, 1.0f)); }
			else { VectorSet4(a[n], d->origin[0], d->origin[1], d->origin[2], sc * d->radius * 0.55f); VectorSet4(b[n], d->origin[0], d->origin[1], d->origin[2] + 1.0f, Q_max(d->radius, 1.0f)); }
			n++;
		}
		if (n) { qglUniform4fv(p->lp, n, a[0]); qglUniform4fv(p->lc, n, b[0]); qglUniform4fv(p->lb, n, c[0]); }
		if (s_film.map) U(p->p[3], l->haze[0] / 0.00025f * Com_Clamp(0.00003f, 0.00014f, s_scene.haze[3] > 0.0f ? 4.0f * s_scene.haze[3] : 0.0001f), s_film.target[2] - 24.0f, 0.0006f, 0.0f); else U(p->p[3], l->haze[0], l->haze[1], l->haze[2], static_cast<float>(n));
		if (s_film.map) U(Loc(p, "p5"), 0.0f, 0.0f, 0.0f); else U(Loc(p, "p5"), l->glow[0], l->glow[1], l->glow[2]); U(Loc(p, "p6"), -l->wind[0], -l->wind[1], -l->wind[2]); Draw();
		R_FILM_Mark("beams to full size");
		for (const bool small_ : { true, false })
		{
			if (small_) Target(s_film.haze2, 0, (s_width + 1) / 2, (s_height + 1) / 2); else { Target(pic, 0, s_width, s_height); GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA); }
			const prog_t* f = Use(P_FAIR); U(f->p[0], ix, iy, backEnd.viewParms.projectionMatrix[14], backEnd.viewParms.projectionMatrix[10]); U(f->p[1], small_ ? 1.0f : 0.0f); GL_BindToTMU(tr.hdrDepthImage, 0); Tex(1, small_ ? s_film.haze : s_film.haze2); Draw();
		}
	}
	R_FILM_Mark("smoothing and glow");
	if (s_bladeDrawn && R_AAA_BladeLayer() && dbg < 7)
	{	// flat blades: as light in the scene, so that haze, glow and streaks take them along
		Target(pic, 0, s_width, s_height); GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE); const prog_t* p = Use(P_BLADE); U(p->p[0], 5.0f / powf(2.0f, l->stops)); GL_BindToTMU(tr.bladeImage, 0); Draw();
	}
	GL_State(GLS_DEPTHTEST_DISABLE);
	const float want = l->focus > 0.0f ? l->focus : LensTarget(); if (want > 0.0f) s_film.dist = s_film.dist <= 0.0f || s_history < 2 || s_film.rec == 2 ? want : s_film.dist + (want - s_film.dist) * (s_film.rec ? 0.006f : 0.15f); else if (s_film.dist <= 0.0f) s_film.dist = 200.0f;
}
// recording: this sample goes to the others, cur becomes their mean. true: the picture is complete
static void FilmGather(image_t* cur)
{
	const look_t* l = FilmLook(); const int now = backEnd.refdef.time; double w = 1.0; s_film.closed = s_film.saveNow = false;
	if (s_film.t0 < 0.0) s_film.t0 = now;
	if (s_film.rec == 1)
	{
		const double T = 1000.0 / s_film.fps, a = (now - s_film.t0) / T; const int pic = static_cast<int>(floor(a)); const double phase = a - pic, next = (now + 1 - s_film.t0) / T;
		if (now == s_film.lastTime) w = 0.0; else if (phase * 360.0 >= s_film.shutter && s_film.weight > 0.0) w = 0.0;
		s_film.saveNow = now != s_film.lastTime && static_cast<int>(floor(next)) > pic;
	}
	else s_film.saveNow = s_film.sample + 1 >= s_film.samples;
	s_film.lastTime = now;
	if (w > 0.0)
	{
		Target(s_film.acc, 0, s_width, s_height); if (s_film.weight <= 0.0) { const vec4_t none = {}; qglClearBufferfv(GL_COLOR, 0, none); }
		GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE); const prog_t* p = Use(P_FCLAMP); U(p->p[0], static_cast<float>(w), 60.0f / powf(2.0f, l->stops)); GL_BindToTMU(cur, 0); Draw(); s_film.weight += w; s_film.sample++;
	}
	GL_State(GLS_DEPTHTEST_DISABLE);
	for (const GLuint t : { cur->texnum, s_texDown }) { Target(t, 0, s_width, s_height); const prog_t* p = Use(P_FRESOLVE); U(p->p[0], static_cast<float>(1.0 / Q_max(s_film.weight, 1e-6))); Tex(0, s_film.acc); Draw(); }
}
static void FilmSave()
{
	s_film.saveNow = false; const int stride = PAD(s_width * 3, 4); std::vector<byte> px(static_cast<size_t>(stride) * s_height); GLint pack = 4; qglGetIntegerv(GL_PACK_ALIGNMENT, &pack); qglPixelStorei(GL_PACK_ALIGNMENT, 4); qglReadPixels(0, 0, s_width, s_height, GL_RGB, GL_UNSIGNED_BYTE, px.data()); qglPixelStorei(GL_PACK_ALIGNMENT, pack);
	s_film.frames++; RE_SavePNG(s_film.rec == 2 ? va("films/%s.png", s_film.dir) : va("films/%s/%05i.png", s_film.dir, s_film.frames), px.data(), s_width, s_height, 3, stride);
	s_film.weight = 0.0; if (s_film.rec == 2) FilmStop("done"); else if (s_film.len > 0.0 && s_film.frames >= s_film.len * s_film.fps - 0.01) FilmStop("done"); else if (s_film.frames % 24 == 0) ri.Printf(PRINT_ALL, "film: %i pictures\n", s_film.frames);
}
static void FilmGrade(const GLuint shown, const vec4i_t box, const bool autoExp)
{
	const look_t* l = FilmLook(); const float stops = powf(2.0f, l->stops + V(V_EXPOSURE) + (s_film.map ? MapStops() + (autoExp ? 0.0f : 1.0f) : 0.0f)), ix = 1.0f / s_width; const int w4 = s_width / 4, h4 = s_height / 4; const int dbg = static_cast<int>(V(V_DEBUG));
	if (l->streak > 0.0f)
	{
		for (int i = 0; i < 3; i++)
		{
			Target(s_film.streak[i & 1], 0, w4, h4); const prog_t* p = Use(P_FSTREAK); U(p->p[0], ix * 4.0f * (i == 0 ? 1.0f : i == 1 ? 4.0f : 14.0f), i == 0 ? 1.0f : 0.0f, 1.8f / stops, i == 0 ? 2.0f : 0.0f); Tex(0, i == 0 ? s_texDown : s_film.streak[(i & 1) ^ 1]); Draw();
		}
	}
	R_FILM_Mark("print"); FBO_Bind(nullptr); GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]);
	const prog_t* p = Use(P_FGRADE); U(p->p[0], stops, autoExp ? s_film.map ? 1.0f : l->autoExp : 0.0f, l->contrast * V(V_CONTRAST) / 1.08f, l->saturation * V(V_SATURATION) / 1.04f); U(p->p[1], l->shadow[0], l->shadow[1], l->shadow[2], l->grain); U(p->p[2], l->light[0], l->light[1], l->light[2], l->vignette);
	U(p->p[3], l->bloom, l->halation, l->streak * 0.12f, l->fringe); const int pic = s_film.rec ? s_film.frames : backEnd.refdef.time / 42; U(p->p[4], static_cast<float>(s_width) / s_height, s_film.bars->value > 1.05f ? s_film.bars->value : s_film.bars->value > 0.0f ? l->bars > 0.0f ? l->bars : 2.39f : 0.0f, (pic % 5000) * 0.0417f, s_darkDrawn ? 1.0f : 0.0f); U(p->p[5], s_film.map ? AdaptMin() : 0.5f, dbg >= 7 ? 1.0f : 0.0f, s_film.rec ? 0.15f : 0.5f, s_film.map ? AdaptMax() : 5.0f);	// lit by the map: as bright as the map was made
	Tex(0, shown); Tex(1, s_texUp); GL_BindToTMU(autoExp ? tr.calcLevelsImage : tr.fixedLevelsImage, 2); Tex(3, s_texDown); Tex(4, s_film.streak[0]); if (s_darkDrawn) GL_BindToTMU(tr.bladeImage, 5); Draw();
	R_FILM_Mark(nullptr); if (s_film.rec && s_film.saveNow) FilmSave();
}
