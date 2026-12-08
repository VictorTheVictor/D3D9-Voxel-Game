#ifndef GLOBAL_VARIABLES_
#define GLOBAL_VARIABLES_

#include <Windows.h>
#include <d3dx9.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "USE_DEGREES.h"

#define RENDER_DISTANCE 3
#define CHUNKS_ACROSS (2*RENDER_DISTANCE+3)

#define D3DFVF_CUSTOMVERTEX (D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX1)

LPDIRECT3D9             g_pD3D = NULL;
LPDIRECT3DDEVICE9       g_pd3dDevice = NULL;
LPD3DXFONT              g_pFont = NULL;
LPDIRECT3DTEXTURE9      g_pTexture = NULL;

struct CUSTOMVERTEX
{
	FLOAT X, Y, Z;        // The 3D position for the vertex
	D3DXVECTOR3 normal;   // The surface normal for the vertex
	FLOAT U, V;
	CUSTOMVERTEX()
	{
		X = Y = Z = normal.x = normal.y = normal.z = U = V = 0.0f;
	}
	CUSTOMVERTEX(FLOAT _X, FLOAT _Y, FLOAT _Z, D3DXVECTOR3 _NORMAL, FLOAT _U, FLOAT _V) : X(_X), Y(_Y), Z(_Z), normal(_NORMAL), U(_U), V(_V) {}
};

#include "Perlin.h"

struct Block
{
	char id;
	char damage;
	Block() : id(0), damage(0) {}
};

typedef Block ChunkBlocks[16][256][16];   // [x][y][z]

// ---------------------------------------------------------------------------
// The six faces of a block. A block at (i, k, j) fills the unit cube from
// (i, k, j) to (i+1, k+1, j+1). Each row: direction it faces, its 4 corners
// (0 or 1 added to i, k, j), and which edge of the texture tile each corner uses.
// ---------------------------------------------------------------------------
struct FaceDef { int n[3]; int c[4][3]; int uv[4][2]; };

static const FaceDef FACES[6] =
{
	//  normal          corners (x, y, z)                                      UV (0 = low edge, 1 = high edge)
	{ { 1, 0, 0}, { {1,0,0}, {1,1,0}, {1,0,1}, {1,1,1} }, { {0,1}, {0,0}, {1,1}, {1,0} } },  // +x
	{ {-1, 0, 0}, { {0,0,0}, {0,0,1}, {0,1,0}, {0,1,1} }, { {0,1}, {1,1}, {0,0}, {1,0} } },  // -x
	{ { 0, 0, 1}, { {0,0,1}, {1,0,1}, {0,1,1}, {1,1,1} }, { {1,1}, {0,1}, {1,0}, {0,0} } },  // +z
	{ { 0, 0,-1}, { {0,0,0}, {0,1,0}, {1,0,0}, {1,1,0} }, { {1,1}, {1,0}, {0,1}, {0,0} } },  // -z
	{ { 0, 1, 0}, { {0,1,0}, {0,1,1}, {1,1,0}, {1,1,1} }, { {0,0}, {0,1}, {1,0}, {1,1} } },  // +y (top)
	{ { 0,-1, 0}, { {0,0,0}, {1,0,0}, {0,0,1}, {1,0,1} }, { {0,0}, {1,0}, {0,1}, {1,1} } },  // -y (bottom)
};

// The chunk's own blocks plus its four neighbours, named by direction.
struct Neighbourhood
{
	ChunkBlocks* self;
	ChunkBlocks* xNeg;   // chunk at x - 1
	ChunkBlocks* xPos;   // chunk at x + 1
	ChunkBlocks* zNeg;   // chunk at z - 1
	ChunkBlocks* zPos;   // chunk at z + 1

	// Is (i, k, j) air? One step outside this chunk looks in the neighbour.
	bool IsAir(int i, int k, int j) const
	{
		if (k < 0 || k > 255) return true;
		if (i < 0)  return (*xNeg)[15][k][j].id == 0;
		if (i > 15) return (*xPos)[0][k][j].id == 0;
		if (j < 0)  return (*zNeg)[i][k][15].id == 0;
		if (j > 15) return (*zPos)[i][k][0].id == 0;
		return (*self)[i][k][j].id == 0;
	}
};

struct Mesh
{
	CUSTOMVERTEX* vertices;
	int vertexCount;
	DWORD* indices;
	int indexCount;
	LPDIRECT3DVERTEXBUFFER9 vb;
	LPDIRECT3DINDEXBUFFER9  ib;

	Mesh(const Neighbourhood& n) : vertices(NULL), vertexCount(0), indices(NULL), indexCount(0), vb(NULL), ib(NULL)
	{
		ChunkBlocks& blocks = *n.self;

		// Pass 1: count visible faces so the arrays are exactly the right size.
		int faceCount = 0;
		for (int i = 0; i < 16; i++)
		for (int k = 0; k < 256; k++)
		for (int j = 0; j < 16; j++)
		{
			if (blocks[i][k][j].id == 0) continue;
			for (int f = 0; f < 6; f++)
				if (n.IsAir(i + FACES[f].n[0], k + FACES[f].n[1], j + FACES[f].n[2]))
					faceCount++;
		}

		vertexCount = faceCount * 4;
		indexCount  = faceCount * 6;
		if (faceCount == 0) return;
		vertices = new CUSTOMVERTEX[vertexCount];
		indices  = new DWORD[indexCount];

		// Pass 2: the same test, this time writing the faces.
		int face = 0;
		for (int i = 0; i < 16; i++)
		for (int k = 0; k < 256; k++)
		for (int j = 0; j < 16; j++)
		{
			int id = blocks[i][k][j].id;
			if (id == 0) continue;

			int tile = id - 1;                                   // tile 0 = top-left of the 16x16 atlas
			float u[2] = { (tile % 16) / 16.0f, (tile % 16 + 1) / 16.0f };
			float v[2] = { (tile / 16) / 16.0f, (tile / 16 + 1) / 16.0f };

			for (int f = 0; f < 6; f++)
			{
				const FaceDef& F = FACES[f];
				if (!n.IsAir(i + F.n[0], k + F.n[1], j + F.n[2])) continue;

				D3DXVECTOR3 normal((float)F.n[0], (float)F.n[1], (float)F.n[2]);
				for (int c = 0; c < 4; c++)
					vertices[face*4 + c] = CUSTOMVERTEX((float)(i + F.c[c][0]), (float)(k + F.c[c][1]), (float)(j + F.c[c][2]),
					                                    normal, u[F.uv[c][0]], v[F.uv[c][1]]);

				DWORD b = face * 4;
				DWORD* idx = &indices[face * 6];
				idx[0] = b;     idx[1] = b + 1; idx[2] = b + 2;
				idx[3] = b + 2; idx[4] = b + 1; idx[5] = b + 3;
				face++;
			}
		}
	}

	// Copy the mesh to the GPU once. Returns false if there is nothing to draw.
	bool Upload()
	{
		if (vb) return true;
		if (vertexCount == 0) return false;

		void* p;
		if (FAILED(g_pd3dDevice->CreateVertexBuffer(vertexCount * sizeof(CUSTOMVERTEX), D3DUSAGE_WRITEONLY, D3DFVF_CUSTOMVERTEX, D3DPOOL_MANAGED, &vb, NULL)))
			return false;
		vb->Lock(0, 0, &p, 0);
		memcpy(p, vertices, vertexCount * sizeof(CUSTOMVERTEX));
		vb->Unlock();

		if (FAILED(g_pd3dDevice->CreateIndexBuffer(indexCount * sizeof(DWORD), D3DUSAGE_WRITEONLY, D3DFMT_INDEX32, D3DPOOL_MANAGED, &ib, NULL)))
		{
			vb->Release(); vb = NULL;
			return false;
		}
		ib->Lock(0, 0, &p, 0);
		memcpy(p, indices, indexCount * sizeof(DWORD));
		ib->Unlock();
		return true;
	}

	~Mesh()
	{
		if (vb) vb->Release();
		if (ib) ib->Release();
		delete[] vertices;
		delete[] indices;
	}
};

struct Chunk
{
	int x, z;
	ChunkBlocks blockArray;
	Mesh* mesh;

	Chunk(int _x, int _z) : x(_x), z(_z), mesh(NULL)
	{
		const float wavelength = 40.0f;
		const float amplitude  = 24.0f;

		for (int i = 0; i < 16; i++)
		{
			for (int j = 0; j < 16; j++)
			{
				int height = 60 + (int)floorf(fbm((x*16 + i) / wavelength, (z*16 + j) / wavelength, 8) * amplitude);
				if (height < 2)   height = 2;
				if (height > 255) height = 255;

				blockArray[i][height][j].id = 4;          // surface
				for (int k = height - 1; k > height - 10 && k > 0; k--)
					blockArray[i][k][j].id = 3;           // 9 layers below the surface
				for (int k = height - 10; k > 0; k--)
					blockArray[i][k][j].id = 2;           // everything deeper
				blockArray[i][0][j].id = 18;              // bottom layer
			}
		}
	}

	~Chunk() { delete mesh; }
};

struct ChunkManagementSystem
{
	// chunkArray[a][b]: a runs along x, b along z.
	Chunk* chunkArray[CHUNKS_ACROSS][CHUNKS_ACROSS];

	ChunkManagementSystem()
	{
		rand_s(&seed);

		// 1. Generate terrain for every chunk first, so all neighbours exist.
		for (int a = 0; a < CHUNKS_ACROSS; a++)
			for (int b = 0; b < CHUNKS_ACROSS; b++)
				chunkArray[a][b] = new Chunk(a - (RENDER_DISTANCE + 1), b - (RENDER_DISTANCE + 1));   // centre chunk is (0, 0)

		// 2. Then build meshes for every chunk that has all four neighbours.
		for (int a = 1; a < CHUNKS_ACROSS - 1; a++)
		{
			for (int b = 1; b < CHUNKS_ACROSS - 1; b++)
			{
				Neighbourhood n;
				n.self = &chunkArray[a][b]->blockArray;
				n.xNeg = &chunkArray[a - 1][b]->blockArray;
				n.xPos = &chunkArray[a + 1][b]->blockArray;
				n.zNeg = &chunkArray[a][b - 1]->blockArray;
				n.zPos = &chunkArray[a][b + 1]->blockArray;
				chunkArray[a][b]->mesh = new Mesh(n);
			}
		}
	}

	void Release()
	{
		for (int a = 0; a < CHUNKS_ACROSS; a++)
			for (int b = 0; b < CHUNKS_ACROSS; b++)
			{
				Mesh* m = chunkArray[a][b]->mesh;
				if (!m) continue;
				if (m->vb) { m->vb->Release(); m->vb = NULL; }
				if (m->ib) { m->ib->Release(); m->ib = NULL; }
			}
	}

	void Render()
	{
		g_pd3dDevice->SetFVF(D3DFVF_CUSTOMVERTEX);
		g_pd3dDevice->SetTexture(0, g_pTexture);

		for (int a = 1; a < CHUNKS_ACROSS - 1; a++)
		{
			for (int b = 1; b < CHUNKS_ACROSS - 1; b++)
			{
				Chunk* c = chunkArray[a][b];
				if (!c->mesh || !c->mesh->Upload()) continue;   // uploads once, the first time it is drawn

				D3DXMATRIX world;
				D3DXMatrixTranslation(&world, c->x * 16.0f, 0.0f, c->z * 16.0f);
				g_pd3dDevice->SetTransform(D3DTS_WORLD, &world);

				g_pd3dDevice->SetStreamSource(0, c->mesh->vb, 0, sizeof(CUSTOMVERTEX));
				g_pd3dDevice->SetIndices(c->mesh->ib);
				g_pd3dDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, c->mesh->vertexCount, 0, c->mesh->indexCount / 3);
			}
		}

		D3DXMATRIX identity;
		D3DXMatrixIdentity(&identity);
		g_pd3dDevice->SetTransform(D3DTS_WORLD, &identity);
	}

	~ChunkManagementSystem()
	{
		for (int a = 0; a < CHUNKS_ACROSS; a++)
			for (int b = 0; b < CHUNKS_ACROSS; b++)
				delete chunkArray[a][b];
	}
};

#endif
