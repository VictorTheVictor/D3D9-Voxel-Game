unsigned int seed;

static unsigned int hash2(int ix, int iy)
{
	unsigned int h = (unsigned int)ix * 374761393u + (unsigned int)iy * 668265263u + seed;
	h = (h ^ (h >> 13)) * 1274126177u;
	h ^= h >> 16;
	return h;
}

static float gradDot(int ix, int iy, float dx, float dy)
{
	static const float G[8][2] =
	{
		{ 1, 0}, {-1, 0}, { 0, 1}, { 0,-1},
		{ 0.7071f, 0.7071f}, {-0.7071f, 0.7071f},
		{ 0.7071f,-0.7071f}, {-0.7071f,-0.7071f}
	};
	const float* g = G[hash2(ix, iy) & 7];
	return g[0] * dx + g[1] * dy;
}

static float noiseFade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
static float noiseLerp(float a, float b, float t) { return a + t * (b - a); }

static float perlin(float x, float y)
{
	int X = (int)floorf(x);
	int Y = (int)floorf(y);
	float dx = x - X;
	float dy = y - Y;

	float n00 = gradDot(X,     Y,     dx,     dy);
	float n10 = gradDot(X + 1, Y,     dx - 1, dy);
	float n01 = gradDot(X,     Y + 1, dx,     dy - 1);
	float n11 = gradDot(X + 1, Y + 1, dx - 1, dy - 1);

	float u = noiseFade(dx);
	float v = noiseFade(dy);
	return noiseLerp(noiseLerp(n00, n10, u), noiseLerp(n01, n11, u), v);
}

static float fbm(float x, float y, int octaves)
{
	float sum = 0, amp = 1, freq = 1, norm = 0;
	for (int o = 0; o < octaves; o++)
	{
		sum  += amp * perlin(x * freq, y * freq);
		norm += amp;
		amp  *= 0.5f;
		freq *= 2.0f;
	}
	return sum / norm;
}