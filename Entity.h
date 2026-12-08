#include "USE_DEGREES.h"

HWND hWnd;

struct
{
	bool isFocused;
} mainWindow;

template<typename T>
T clamp(T value, T minValue, T maxValue) {return (value < minValue) ? minValue : (value > maxValue) ? maxValue : value;}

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
				::ShowCursor(true);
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