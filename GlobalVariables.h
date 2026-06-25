#ifndef GLOBAL_VARIABLES_
#define GLOBAL_VARIABLES_

#include <Windows.h>
#include <d3dx9.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "USE_DEGREES.h"

#define RENDER_DISTANCE 3

#define D3DFVF_CUSTOMVERTEX (D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX1)

LPDIRECT3D9             g_pD3D = NULL;
LPDIRECT3DDEVICE9       g_pd3dDevice = NULL;
LPDIRECT3DVERTEXBUFFER9 g_pVB = NULL;
LPDIRECT3DINDEXBUFFER9	g_pIB = NULL;
LPD3DXFONT				g_pFont = NULL;
LPDIRECT3DTEXTURE9		g_pTexture = NULL;

struct CUSTOMVERTEX
{
    FLOAT X, Y, Z; // The 3D position for the vertex
    D3DXVECTOR3 normal;   // The surface normal for the vertex
	FLOAT U, V;
	CUSTOMVERTEX()
	{
		X = Y = Z = normal.x = normal.y = normal.z = U = V = 0.0f;
	}
	CUSTOMVERTEX(FLOAT _X, FLOAT _Y, FLOAT _Z, D3DXVECTOR3 _NORMAL, FLOAT _U, FLOAT _V) : X(_X), Y(_Y), Z(_Z), normal(_NORMAL), U(_U), V(_V) {}
};

HWND hWnd;

struct
{
	bool isFocused;
} mainWindow;

template<typename T>
T clamp(T value, T minValue, T maxValue) {return (value < minValue) ? minValue : (value > maxValue) ? maxValue : value;}

float lerp(float a, float b, float t)
{
    return a + t * (b - a);
}

float perlin(float x, float y, unsigned int seed) {
    // Integer coordinates of the lattice points
    int X = (int)floor(x);
    int Y = (int)floor(y);

    // Fractional part of coordinates
    float dx = x - X;
    float dy = y - Y;

    // Random gradient vectors at each lattice point
    float grad00 = 2 * (rand() / (float)RAND_MAX) - 1;
    float grad01 = 2 * (rand() / (float)RAND_MAX) - 1;
    float grad10 = 2 * (rand() / (float)RAND_MAX) - 1;
    float grad11 = 2 * (rand() / (float)RAND_MAX) - 1;

    // Dot products between gradient vectors and distance vectors
    float dot00 = grad00 * dx + grad01 * dy;
    float dot10 = grad10 * (dx - 1) + grad11 * dy;
    float dot01 = grad00 * dx + grad01 * (dy - 1);
    float dot11 = grad10 * (dx - 1) + grad11 * (dy - 1);

    // Interpolate along x-axis
    float d0 = lerp(dot00, dot10, dx);
    float d1 = lerp(dot01, dot11, dx);

    // Interpolate along y-axis
    return lerp(d0, d1, dy);
}

class Camera
{
public:
	FLOAT fov;
	FLOAT fovD;
	Camera()
	{
		fovD = 0.0f;
		fov = 70.0f;
	}
	void Tick()
	{
		fov += fovD;
		fov = clamp(fov, 1.0f, 179.0f);
	}
};

class Entity
{
public:
    D3DXVECTOR3 position;
	D3DXVECTOR3 rotation;
    D3DXVECTOR3 dPosition;
	D3DXVECTOR3 dRotation;
    D3DXVECTOR3 ddPosition;
	D3DXVECTOR3 ddRotation;

	Camera *entityCamera;

	Entity(const D3DXVECTOR3& initialPosition, const D3DXVECTOR3& initialRotation)
    {
		position = initialPosition;
		rotation = initialRotation;
		entityCamera = nullptr;
		dPosition = dRotation = ddPosition = ddRotation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }

	~Entity()
	{
		delete entityCamera;
	}

	void Tick()
	{
		dPosition += ddPosition;
		dRotation += ddRotation;
		position += dPosition;
		rotation += dRotation;
		if(entityCamera != nullptr)
			entityCamera->Tick();
	}
};

class LightEntity : public Entity
{
public:
	LightEntity(const D3DXVECTOR3 initialPosition, const D3DXVECTOR3 initialRotation) : Entity(initialPosition, initialRotation)
	{

	}
	
	~LightEntity()
	{

	}
};

class BoxEntity : public Entity
{
public:
	BoxEntity(const D3DXVECTOR3 initialPosition, const D3DXVECTOR3 initialRotation) : Entity(initialPosition, initialRotation)
	{

	}
	
	~BoxEntity()
	{

	}
};

class Player : public Entity
{
public:
	bool g_bMouseInitialized;
	bool flashOn;
	POINT g_LastMousePos;

	Player(const D3DXVECTOR3 initialPosition, const D3DXVECTOR3 initialRotation) : Entity(initialPosition, initialRotation)
    {
		entityCamera = new Camera;
        g_bMouseInitialized = false;
		flashOn = true;
    }

	~Player()
	{

	}

	D3DXVECTOR3 lookAtCoordinates()
	{
		return D3DXVECTOR3( sin(rotation.x) - sin(rotation.x)*sin(abs(rotation.y)), 
							sin(rotation.y), 
							cos(rotation.x) - cos(rotation.x)*sin(abs(rotation.y)));
	}

	void HandleMouseInput()
	{
		if (!g_bMouseInitialized)
		{
			RECT rc;
			GetClientRect(hWnd, &rc);
			g_LastMousePos.x = (rc.right - rc.left) / 2;
			g_LastMousePos.y = (rc.bottom - rc.top) / 2;
			ClientToScreen(hWnd, &g_LastMousePos);
			g_bMouseInitialized = true;
		}

		POINT currentMousePos;
		GetCursorPos(&currentMousePos);

		// Calculate the change in mouse position
		LONG deltaX = currentMousePos.x - g_LastMousePos.x;
		LONG deltaY = currentMousePos.y - g_LastMousePos.y;
		rotation.x += deltaX/10.0f;
		rotation.x = fmod(rotation.x, 360.0f);
		if(rotation.x < 0.0f)
			rotation.x += 360.0f;
		rotation.y -= deltaY/10.0f;
		rotation.y = clamp(rotation.y, -89.95f, 89.95f);
		// Reset the mouse position for the next frame
		SetCursorPos(g_LastMousePos.x, g_LastMousePos.y);
	}

	void HandleKeyboardInput()
	{
		float speed;

		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			speed = 0.25f;
		else
			speed = 0.1f;

		if (GetAsyncKeyState('F') & 0x8000)
		{
			flashOn = !flashOn;
		}

		if (GetAsyncKeyState('W') & 0x8000)
		{
			dPosition.z = speed*cos(rotation.x);
			dPosition.x = speed*sin(rotation.x);
		}
		else if (GetAsyncKeyState('S') & 0x8000)
		{
			dPosition.z = -speed*cos(rotation.x);
			dPosition.x = -speed*sin(rotation.x);
		}
		else if(!((GetAsyncKeyState('A') & 0x8000)||(GetAsyncKeyState('D') & 0x8000)))
		{
			dPosition.z = 0.0f;
			dPosition.x = 0.0f;
		}
	
		if (GetAsyncKeyState('A') & 0x8000)
		{
			dPosition.z = speed*sin(rotation.x);
			dPosition.x = -speed*cos(rotation.x);
		}
		else if (GetAsyncKeyState('D') & 0x8000)
		{
			dPosition.z = -speed*sin(rotation.x);
			dPosition.x = speed*cos(rotation.x);
		}
		else if(!((GetAsyncKeyState('W') & 0x8000)||(GetAsyncKeyState('S') & 0x8000)))
		{
			dPosition.z = 0.0f;
			dPosition.x = 0.0f;
		}
	
		if(GetAsyncKeyState(VK_ESCAPE)&0x8000)
			if(mainWindow.isFocused)
			{
				::ShowCursor(TRUE);
				mainWindow.isFocused = false;
			}

		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			dPosition.y = speed;
		else if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			dPosition.y = -speed;
		else
			dPosition.y = 0.0f;
	
		if (GetAsyncKeyState(VK_UP) & 0x8000)
			entityCamera->fovD = 1.0f;
		else if (GetAsyncKeyState(VK_DOWN) & 0x8000)
			entityCamera->fovD = -1.0f;
		else
			entityCamera->fovD = 0.0f;
	}
};

class Block
{
public:
	char id;
	char damage;
	Block()
	{
		id = 0;
		damage = 0;
	}
};

class Chunk
{
public:
	int chunkX, chunkZ;
	Block blockArray[16][256][16];
	CUSTOMVERTEX *vertices;
	int vertexCount;
	int *indices;
	int indexCount;
	int blockFaceIndex;
	Chunk *leftChunk, *rightChunk, *forwardChunk, *backChunk;

	Chunk(int _chunkX, int _chunkZ) : chunkX(_chunkX), chunkZ(_chunkZ)
	{
		vertexCount = 0;
		indexCount = 0;
		vertices = NULL;
		indices = NULL;

		for(int i = 0; i < 16; i++)
		{
			for(int j = 0; j < 16; j++)
			{
				int heightOffset = 15*perlin((chunkX+i/16.0f)/5.0f, (chunkZ+j/16.0f)/5.0f, 10000);
				blockArray[i][60+heightOffset][j].id = 4;
				for(int k = 59+heightOffset; k > 50+heightOffset; k--)
					blockArray[i][k][j].id = 3;
				for(int k = 50+heightOffset; k >= 0; k--)
					blockArray[i][k][j].id = 2;
				blockArray[i][0][j].id = 18;
			}
		}

		blockArray[rand() % 15][rand() % 50][rand() % 15].id = 0;
	};

	void CreateChunkMesh(Chunk *_leftChunk, Chunk *_rightChunk, Chunk *_forwardChunk, Chunk *_backChunk)
	{
		leftChunk = _leftChunk;
		rightChunk = _rightChunk;
		forwardChunk = _forwardChunk;
		backChunk = _backChunk;

		for(int i = 0; i < 16; i++)
		{
			for(int j = 0; j < 16; j++)
			{
				for(int k = 255; k >= 0; k--)
				{
					if(blockArray[i][k][j].id > 0)
					{
						if(i > 0 && blockArray[i-1][k][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
						else if(i == 0 && leftChunk->blockArray[15][k][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}

						if(k == 0 || blockArray[i][k-1][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}

						if(j > 0 && blockArray[i][k][j-1].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
						else if(j == 0 && forwardChunk->blockArray[i][k][15].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}

						if(i < 15 && blockArray[i+1][k][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
						else if(i == 15 && rightChunk->blockArray[0][k][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}

						if(k == 255 || blockArray[i][k+1][j].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
						if(j < 15 && blockArray[i][k][j+1].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
						else if(j == 15 && backChunk->blockArray[i][k][0].id == 0)
						{
							vertexCount += 4;
							indexCount += 6;
						}
					}
				}
			}
		}

		vertices = new CUSTOMVERTEX[vertexCount];
		indices = new int[indexCount];

		blockFaceIndex = 0;
		for(int i = 0; i < 16; i++)
		{
			for(int j = 0; j < 16; j++)
			{
				for(int k = 255; k >= 0; k--)
				{
					if(blockArray[i][k][j].id > 0)
					{
						if(i > 0 && blockArray[i-1][k][j].id == 0)
						{
							vertices[blockFaceIndex*4 + 0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //left
							vertices[blockFaceIndex*4 + 1] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f);
							vertices[blockFaceIndex*4 + 2] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);
							vertices[blockFaceIndex*4 + 3] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}
						else if(i == 0 && leftChunk->blockArray[15][k][j].id == 0)
						{
							vertices[blockFaceIndex*4 + 0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //left
							vertices[blockFaceIndex*4 + 1] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f);
							vertices[blockFaceIndex*4 + 2] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);
							vertices[blockFaceIndex*4 + 3] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(-1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}

						if(k == 0 || blockArray[i][k-1][j].id == 0)
						{
							vertices[blockFaceIndex*4 + 0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, -1.0f, 0.0f), (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f, (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f); //bottom
							vertices[blockFaceIndex*4 + 1] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, -1.0f, 0.0f), FLOAT(blockArray[i][k][j].id-1) / 16.0f, (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f);
							vertices[blockFaceIndex*4 + 2] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, -1.0f, 0.0f), (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f, FLOAT(blockArray[i][k][j].id-1) / 16.0f);
							vertices[blockFaceIndex*4 + 3] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, -1.0f, 0.0f), FLOAT(blockArray[i][k][j].id-1) / 16.0f, FLOAT(blockArray[i][k][j].id-1) / 16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}

						if(j > 0 && blockArray[i][k][j-1].id == 0)
						{
							vertices[blockFaceIndex*4 +  0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //front
							vertices[blockFaceIndex*4 +  1] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);
							vertices[blockFaceIndex*4 +  2] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f);
							vertices[blockFaceIndex*4 +  3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}
						else if(j == 0 && forwardChunk->blockArray[i][k][15].id == 0)
						{
							vertices[blockFaceIndex*4 +  0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //front
							vertices[blockFaceIndex*4 +  1] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);
							vertices[blockFaceIndex*4 +  2] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f);
							vertices[blockFaceIndex*4 +  3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 0.0f, -1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}

						if(i < 15 && blockArray[i+1][k][j].id == 0)
						{
							vertices[blockFaceIndex*4 + 0] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom left //right
							vertices[blockFaceIndex*4 + 1] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top left
							vertices[blockFaceIndex*4 + 2] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom right
							vertices[blockFaceIndex*4 + 3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top right

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}
						else if(i == 15 && rightChunk->blockArray[0][k][j].id == 0)
						{
							vertices[blockFaceIndex*4 + 0] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j - 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom left //right
							vertices[blockFaceIndex*4 + 1] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top left
							vertices[blockFaceIndex*4 + 2] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom right
							vertices[blockFaceIndex*4 + 3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(1.0f, 0.0f, 0.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top right

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}

						if(k == 255 || blockArray[i][k+1][j].id == 0)
						{
							vertices[blockFaceIndex*4 +  0] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 1.0f, 0.0f), (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f, (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f); //top
							vertices[blockFaceIndex*4 +  1] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 1.0f, 0.0f), (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f, FLOAT(blockArray[i][k][j].id-1) / 16.0f);
							vertices[blockFaceIndex*4 +  2] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j - 1.0f, D3DXVECTOR3(0.0f, 1.0f, 0.0f), FLOAT(blockArray[i][k][j].id-1) / 16.0f, (FLOAT(blockArray[i][k][j].id-1) - 1.0f) / 16.0f);
							vertices[blockFaceIndex*4 +  3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 1.0f, 0.0f), FLOAT(blockArray[i][k][j].id-1) / 16.0f, FLOAT(blockArray[i][k][j].id-1) / 16.0f);

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}

						if(j < 15 && blockArray[i][k][j+1].id == 0)
						{
							vertices[blockFaceIndex*4 +  0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom right //back
							vertices[blockFaceIndex*4 +  1] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom left
							vertices[blockFaceIndex*4 +  2] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top right
							vertices[blockFaceIndex*4 +  3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top left

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}
						else if(j == 15 && backChunk->blockArray[i][k][0].id == 0)
						{
							vertices[blockFaceIndex*4 +  0] = CUSTOMVERTEX(2*i - 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom right //back
							vertices[blockFaceIndex*4 +  1] = CUSTOMVERTEX(2*i + 1.0f, 2*k - 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , (1+floor(FLOAT(blockArray[i][k][j].id-1)/16.0f))/16.0f); //bottom left
							vertices[blockFaceIndex*4 +  2] = CUSTOMVERTEX(2*i - 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod(((FLOAT(blockArray[i][k][j].id-1)+1.0f)/16.0f),16.0f), floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top right
							vertices[blockFaceIndex*4 +  3] = CUSTOMVERTEX(2*i + 1.0f, 2*k + 1.0f, 2*j + 1.0f, D3DXVECTOR3(0.0f, 0.0f, 1.0f), fmod((FLOAT(blockArray[i][k][j].id-1)/16.0f),16.0f)       , floor(FLOAT(blockArray[i][k][j].id-1)/16.0f)/16.0f); //top left

							indices[blockFaceIndex * 6 + 0] = 0 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 1] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 2] = 2 + blockFaceIndex * 4;

							indices[blockFaceIndex * 6 + 3] = 2 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 4] = 1 + blockFaceIndex * 4;
							indices[blockFaceIndex * 6 + 5] = 3 + blockFaceIndex * 4;

							blockFaceIndex++;
						}
					}
				}
			}
		}
	}

	void renderMesh()
	{
		
	}

	~Chunk()
	{
		if(vertices != NULL) delete[] vertices;
		if(indices != NULL) delete[] indices;
	}
};

class ChunkContainer
{
public:
	Chunk* chunkArray[RENDER_DISTANCE][RENDER_DISTANCE];

	ChunkContainer()
	{
		for(int i = 0; i < RENDER_DISTANCE+2; i++)
		{
			for(int j = 0; j < RENDER_DISTANCE+2; j++)
			{
				chunkArray[i][j] = new Chunk(i-RENDER_DISTANCE/2, j-RENDER_DISTANCE/2);
			}
		}
		
		for(int i = 1; i < RENDER_DISTANCE+1; i++)
		{
			for(int j = 1; j < RENDER_DISTANCE+1; j++)
			{
				chunkArray[i][j]->CreateChunkMesh(chunkArray[i-1][j], chunkArray[i+1][j], chunkArray[i][j+1], chunkArray[i][j-1]);
			}
		}
	}

	void renderChunks()
	{
		for(int i = 1; i < RENDER_DISTANCE+1; i++)
		{
			for(int j = 1; j < RENDER_DISTANCE+1; j++)
			{
				chunkArray[i][j]->renderMesh();
			}
		}
	}

	~ChunkContainer()
	{
		for(int i = 0; i < RENDER_DISTANCE+2; i++)
		{
			for(int j = 0; j < RENDER_DISTANCE+2; j++)
			{
				 if(chunkArray[i][j] != NULL ) delete chunkArray[i][j];
			}
		}
	}
};
#endif