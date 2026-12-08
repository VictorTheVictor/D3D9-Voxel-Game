#define _CRT_RAND_S
#include <stdlib.h>
#include <Windows.h>
#include <time.h>
#include <mmsystem.h>
#include <d3dx9.h>
#include <iostream>
#include <sstream>
#pragma warning( disable : 4996 ) // disable deprecated warning 
#include <strsafe.h>
#pragma warning( default : 4996 )

#include "Entity.h"
#include "Chunk.h"

Player player1(D3DXVECTOR3(0.0f, 60.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
LightEntity Lightsource(D3DXVECTOR3(1.0f, 1.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

ChunkManagementSystem mainChunkContainer;

void RenderText(const WCHAR* text, int x, int y)
{
	RECT rc = { x, y, 0, 0 };
	g_pFont->DrawText(NULL, text, -1, &rc, DT_LEFT | DT_NOCLIP, D3DCOLOR_XRGB(255, 255, 255));
}

template<typename T>
void DebugValue(const WCHAR* valueName, T value, int x, int y)
{
	std::wstringstream ss;
	ss << value;
	std::wstring wtext = valueName + ss.str();
	RenderText(wtext.c_str(), x, y);
}

void Tick()
{
	player1.HandleKeyboardInput();

	if(mainWindow.isFocused)
		player1.HandleMouseInput();

	player1.Tick();
}

void Render()
{
	Lightsource.position = player1.position;

	g_pd3dDevice->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB( 110, 117, 255 ), 1.0f, 0 );
	g_pd3dDevice->BeginScene();
	
	//SETUP LIGHTS
	D3DMATERIAL9 mtrl;
	ZeroMemory( &mtrl, sizeof( D3DMATERIAL9 ) );
	mtrl.Diffuse = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
	mtrl.Ambient = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
	g_pd3dDevice->SetMaterial( &mtrl );

	D3DLIGHT9 light;
	ZeroMemory( &light, sizeof( D3DLIGHT9 ) );
	light.Type = D3DLIGHT_POINT;
	light.Diffuse = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);

	light.Position = D3DXVECTOR3( player1.position.x, player1.position.y, player1.position.z );
	light.Direction = player1.lookAtCoordinates();
	
	light.Range = 100.0f;
	light.Attenuation0 = 0.0f;
	light.Attenuation2 = 0.0f;
	if(player1.flashOn)
		light.Attenuation1 = 0.125f;
	else
		light.Attenuation1 = 0.525f;

	//light.Phi = D3DXToRadian(60.0f);
	//light.Theta = D3DXToRadian(40.0f);
	//light.Falloff = 1.0f;

	g_pd3dDevice->SetLight( 0, &light );
	g_pd3dDevice->LightEnable( 0, true );
	
	g_pd3dDevice->SetRenderState( D3DRS_LIGHTING, true );
	g_pd3dDevice->SetRenderState(D3DRS_NORMALIZENORMALS, true);
	g_pd3dDevice->SetRenderState( D3DRS_AMBIENT, D3DCOLOR_XRGB(96, 96, 96) );

	//SETUP MATRICES
	D3DXMATRIXA16 matWorld;
	D3DXMatrixIdentity( &matWorld );
	D3DXMatrixTranslation(&matWorld, -player1.position.x, -player1.position.y, -player1.position.z);
	g_pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );

	D3DXMATRIXA16 matView;
	D3DXVECTOR3 vEyePt(player1.position);
	D3DXVECTOR3 vLookatPt(player1.position + player1.lookAtCoordinates());
	D3DXVECTOR3 vUpVec( 0.0f, 1.0f, 0.0f );
	D3DXMatrixLookAtLH( &matView, &vEyePt, &vLookatPt, &vUpVec );
	g_pd3dDevice->SetTransform( D3DTS_VIEW, &matView );

	RECT rect;
	GetClientRect(hWnd, &rect);

	D3DXMATRIXA16 matProj;
	D3DXMatrixPerspectiveFovLH( &matProj, D3DXToRadian(player1.entityCamera->fov), FLOAT(rect.right - rect.left)/FLOAT(rect.bottom - rect.top), 1.0f, 100.0f );
	g_pd3dDevice->SetTransform( D3DTS_PROJECTION, &matProj );

	mainChunkContainer.Render();

	//CONTINUE
	
	DebugValue(L"X: ", player1.position.x, 0, 0);
	DebugValue(L"Y: ", player1.position.y, 0, 20);
	DebugValue(L"Z: ", player1.position.z, 0, 40);
	DebugValue(L"Yaw: ", player1.rotation.x, 0, 60);
	DebugValue(L"Pitch: ", player1.rotation.y, 0, 80);
	DebugValue(L"Seed: ", seed, 0, 100);

	g_pd3dDevice->EndScene();
	g_pd3dDevice->Present( NULL, NULL, NULL, NULL );
}

LRESULT WINAPI MsgProc( HWND hWnd, unsigned int msg, WPARAM wParam, LPARAM lParam )
{
	switch( msg )
	{
		case WM_LBUTTONDOWN:
		{
			::ShowCursor(FALSE);
			mainWindow.isFocused = true;
			return 0;
		}
		case WM_DESTROY:
		{
			mainChunkContainer.Release();
			if( g_pFont != NULL)		g_pFont->Release();
			if( g_pTexture != NULL)	g_pTexture->Release();
			if( g_pd3dDevice != NULL ) g_pd3dDevice->Release();
			if( g_pD3D != NULL )		g_pD3D->Release();
			PostQuitMessage( 0 );
			return 0;
		}
	}

	return DefWindowProc( hWnd, msg, wParam, lParam );
}

int WINAPI wWinMain( HINSTANCE hInst, HINSTANCE, LPWSTR, int )
{
	UNREFERENCED_PARAMETER( hInst );

	WNDCLASSEX wc =
	{
		sizeof( WNDCLASSEX ), CS_CLASSDC, MsgProc, 0L, 0L,
		GetModuleHandle( NULL ), NULL, NULL, NULL, NULL,
		L"D3D9 Game", NULL
	};
	RegisterClassEx( &wc );

	hWnd = CreateWindow( L"D3D9 Game", L"D3D9 Game Window", WS_OVERLAPPEDWINDOW, 100, 100, 1048, 768, NULL, NULL, wc.hInstance, NULL );
	g_pD3D = Direct3DCreate9( D3D_SDK_VERSION );

	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory( &d3dpp, sizeof( d3dpp ) );
	d3dpp.Windowed = true;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
	d3dpp.EnableAutoDepthStencil = true;
	d3dpp.AutoDepthStencilFormat = D3DFMT_D16;

	g_pD3D->CreateDevice( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &g_pd3dDevice );

	g_pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_CCW );
	g_pd3dDevice->SetRenderState( D3DRS_ZENABLE, true );

	g_pd3dDevice->SetSamplerState(0, D3DSAMP_MAXANISOTROPY, 8);
	g_pd3dDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
	g_pd3dDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	g_pd3dDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

	bool colorBlending = false;
	if(colorBlending)
	{
		g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, true);	// turn on the color blending

		g_pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVSRCALPHA);	// set source factor
		g_pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_DESTALPHA);	// set dest factor
		g_pd3dDevice->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_MAX);
	}

	D3DXCreateFont( g_pd3dDevice, 20, 0, FW_NORMAL, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Tahoma", &g_pFont);

	D3DXCreateTextureFromFile(g_pd3dDevice, L"terrain.png", &g_pTexture);

	ShowWindow( hWnd, SW_SHOWDEFAULT );
	UpdateWindow( hWnd );

	MSG msg;
	ZeroMemory( &msg, sizeof( msg ) );
	while( msg.message != WM_QUIT )
	{
		if( PeekMessage( &msg, NULL, 0U, 0U, PM_REMOVE ) )
		{
			TranslateMessage( &msg );
			DispatchMessage( &msg );
		}
		else
		{
			Tick();
			Render();
		}
	}

	UnregisterClass( L"D3D9 Game", wc.hInstance );
	return 0;
}