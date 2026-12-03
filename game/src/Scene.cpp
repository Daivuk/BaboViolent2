/*
	Copyright 2012 bitHeads inc.

	This file is part of the BaboViolent 2 source code.

	The BaboViolent 2 source code is free software: you can redistribute it and/or 
	modify it under the terms of the GNU General Public License as published by the 
	Free Software Foundation, either version 3 of the License, or (at your option) 
	any later version.

	The BaboViolent 2 source code is distributed in the hope that it will be useful, 
	but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or 
	FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

	You should have received a copy of the GNU General Public License along with the 
	BaboViolent 2 source code. If not, see http://www.gnu.org/licenses/.
*/

#include "SqlStatement.h"
#include "AssetRegistry.h"
#include "Paths.h"
#include "Scene.h"
#include "UiGrid.h"
#include "Console.h"
#include "GameVar.h"
#include "Helper.h"
#include "CStatus.h"
#ifndef CONSOLE
	#include "JoinGame.h"
#	include "ReleaseVersion.h"
#endif


extern char* bbNetVersion;

//int masterServerID = -1; // Make it extern



//
// Constructeur
//
Scene::Scene()
{
	frameID = 0;
#ifndef CONSOLE
	mainTab = 0;
	font = dkfCreateFont(bv2::assetPath("fonts/babo"));
	tex_crosshair = dktCreateTextureFromFile(bv2::assetPath("textures/Cross01"), DKT_FILTER_LINEAR);
	tex_menuCursor = dktCreateTextureFromFile(bv2::assetPath("textures/MenuCursor"), DKT_FILTER_LINEAR);
	//tex_miniHeadGames = dktCreateTextureFromFile("main/textures/miniHeadGames.tga", DKT_FILTER_LINEAR);
#endif
	server = 0;
#ifndef CONSOLE
	client = 0;
	editor = 0;

	IntroScreen::presentLoadingFrame(font);
#endif
	gameVar.loadModels();
#ifndef CONSOLE
	introScreen = new IntroScreen(font);
#endif
	serverInfoDelay = GAME_UPDATE_DELAY;
	masterReady = true;
#ifndef CONSOLE
	// Les menu seront toujours load� dans ram. Car on peut y aller pendant le jeu
//	menu = new Menu();
//	createMenu();
	
	//--- Overall control
	/*menuManager.root = new CControl();
	menuManager.root->font = font;
	menuManager.root->size.set(800,600);
	menuManager.root->backColor.set(.3f,.5f,.8f);
	menuManager.root->foreColor.set(1,1,1);
	menuManager.root->textShadow = true;
	menuManager.root->noFill = true;
	if(gameVar.r_animatedMenu)
	{
		menuManager.root->superPanel = true;
		menuManager.root->texture = dktCreateTextureFromFile("main/textures/Smoke2.tga", DKT_FILTER_NEAREST);
	}

//	menu->isReady = true;
	menuManager.root->enable = true;
	menuManager.root->visible = false; //--- Not now */
	dksSetSfxMasterVolume(gameVar.s_masterVolume);
//	dksPlayMusic("main/sounds/Menu.ogg", -1);

#endif
	// On reset el timer
	dkcJumpToFrame(0);
}



//
// Destructeur
//
Scene::~Scene()
{
	disconnect();
	gameVar.deleteModels();
#ifndef CONSOLE
	dkfDeleteFont(&font);
	dktDeleteTexture(&tex_crosshair);
	//dktDeleteTexture(&tex_miniHeadGames);
	dktDeleteTexture(&tex_menuCursor);
//	ZEVEN_SAFE_DELETE(menu);
	ZEVEN_SAFE_DELETE(introScreen);
	ZEVEN_SAFE_DELETE(mainTab);
#endif
}



//
// Update
//
void Scene::update(float delay)
{
#ifndef CONSOLE
	if (!gameVar.s_inGameMusic)
	{
		dksStopMusic();
	}
#endif
	frameID++;

	//--- Update master server client
	if (master) master->update(delay);
#ifndef CONSOLE
	if (mainTab)
	{
		// The master session now stays open between refreshes.
		mainTab->browser->btn_refresh->enable = true;
	}
	if (introScreen)
	{
		introScreen->update(delay);
	//	menu->update(delay); // ??? wtf
		if (introScreen->showDelay <= 0) 
		{
			ZEVEN_SAFE_DELETE(introScreen);
			if (gameVar.s_inGameMusic)
				dksPlayMusic(bv2::assetPath("sounds/Menu"), -1);
			createMenu();
			menuManager.root->visible = true;
		}
	}
	else
#endif
	{
#ifndef CONSOLE
		if (mainTab) mainTab->update(delay);
#endif

		// On update le server, tr�s important
		if (server)
		{
			server->update(delay);
			if (server->needToShutDown)
			{
				disconnect();
				return;
			}
		}

		//--- Update master server client
	//	if (master) master->update(delay);

#ifndef CONSOLE
		// On update le client, tr�s important aussi
		if (client)
		{
			// On set le volume avec �a :D:D trop hot
			if (client->game)
			{
				dksSetSfxMasterVolume((255.0f - client->game->viewShake*100.0f)/255.0f*gameVar.s_masterVolume);
			}
			else
			{
				dksSetSfxMasterVolume(gameVar.s_masterVolume);
			}

			client->update(delay);
			if (client->needToShutDown)
			{
				disconnect();
				return;
			}
		}
		else
		{
			dksSetSfxMasterVolume(gameVar.s_masterVolume);
		}

		// On update l'editor
		if (editor)
		{
			editor->update(delay);
			if (editor->needToShutDown)
			{
				disconnect();
				return;
			}
		}

		// On update les menu
		if ((menuManager.root))
		{
			if (menuManager.root->visible)
			{
				menuManager.update(delay);
			}
		}
		menuManager.updateDialogs(delay);
#endif
	}

#ifndef CONSOLE
	gameVar.ro_nbParticle = dkpUpdate(delay);
#endif
}


#ifndef CONSOLE
//
// Renderer
//
void Scene::render()
{
	CVector2i res = IntroScreen::beginFrame();

	if (introScreen)
	{
		introScreen->render();
	}
	else
	{
		// On render le server (sert pas � grand chose)
		if (server) server->render();

		// On render le client
		float alphaScope = 0;
		if (client) client->render(alphaScope);

#ifndef CONSOLE
		// On render l'editor
		if (editor) editor->render();
#endif
		// On render les menus
		if ((menuManager.root) && (menuManager.root->visible))
		{
			menuManager.render();
			dkwClipMouse( false );
		}
		menuManager.renderDialogs();

/*		if (menu->isShowing) menu->render();
		else if (menu->soundPlayChannel >= 0)
		{
			dksStopSound(menu->soundPlayChannel);
			menu->soundPlayChannel = -1;
		}*/

		// On afficher le fps
		dkglPushOrtho((float)res[0], (float)res[1]);
			glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
				glEnable(GL_TEXTURE_2D);
				glEnable(GL_BLEND);
				glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
				dkfBindFont(font);

				glColor3f(1,1,1);
				//--- Render if logged in or not
				if (status)
				{
					if (status->get() == CStatus::ONLINE)
					{
						glColor3f(0,1,0);
						printLeftText(10, (float)res[1] - 20, 20, CString("\x2 Current user: ") + gameVar.cl_accountUsername);
					}
					else if (status->get() == CStatus::OFFLINE)
					{
						glColor3f(1,0,0);
						printLeftText(10, (float)res[1] - 20, 20, " Offline");
					}
				}

				glColor3f(1,1,1);
				if (gameVar.r_showStats)
				{
					printRightText((float)res[0], 0, 20, CString("FPS : %i", (int)dkcGetFPS()));
				//dkfPrint(20,0, 0, 0, CString("FPS : %i", (int)dkcGetFPS()).s);
               //(size,x-width,y,0,text.s);
					//printRightText((float)res[0], 32, 32, CString("NB PARTICLE : %i", gameVar.ro_nbParticle));
				//	unsigned long byteSent = (client)?bb_clientGetBytesSent(client->uniqueClientID) + bb_serverGetBytesSent() + bb_peerGetBytesSent():0;
				//	unsigned long byteRecv = (client)?bb_clientGetBytesReceived(client->uniqueClientID) + bb_serverGetBytesReceived() + bb_peerGetBytesReceived():0;
				//	printRightText((float)res[0], 64, 32, CString("NET BYTE SENT : %i Kb", (int)byteSent / 1024));
				//	printRightText((float)res[0], 96, 32, CString("NET BYTE RECV : %i Kb", (int)byteRecv / 1024));
				}

				// On affiche la version du jeu
				if (!editor && !client)
				{
					printRightText((float)res[0] - 5, (float)res[1] - 32 - 5, 32, CString(gameVar.lang_version.s, g_releaseVersion));

					//--- Copyrights (replaced by head games logo)
				//	printRightText((float)res[0]-5, (float)res[1]-100-5, 16, CString("Copyright (c) RndLabs Inc. 2006-2007"));
				//	printRightText((float)res[0]-5, (float)res[1]-100-5+16, 16, CString("All Rights Reserved"));
					
				//	printRightText((float)res[0]-5, (float)res[1]-32-5-32, 32, CString("server version %01i.%02i.%02i", (int)GAME_VERSION_SV/10000, (int)(GAME_VERSION_SV%1000)/100, ((int)GAME_VERSION_SV%100)));
				//	printRightText((float)res[0]-5, (float)res[1]-32-5-64, 32, CString("Babonet version %s", bbNetVersion));
				}
			glPopAttrib();
		dkglPopOrtho();

		// Render la console sur toute
		console->render();

		// Non, le curseur sur TOUUTEEE
		int xM = ui::cursorX();
		int yM = ui::cursorY();
		ui::pushOrtho(ui::ANCHOR_LEFT);
		glPushAttrib((GLbitfield)GL_ENABLE_BIT | (GLbitfield)GL_CURRENT_BIT);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		if (menuManager.root)
			if (!menuManager.root->visible && client)
			{
				if (client->showMenu)
				{
					glColor3f(1, 1, 1);
					//	glColor3f(1,1,.6f);
						renderTexturedQuad(xM,yM,32,32,tex_menuCursor);
					}
					else
					{
						glColor4f(0,0,0,1-alphaScope);
						renderTexturedQuad(xM-15,yM-15,32,32,tex_crosshair);
					//	glColor4f(1,1,.6f,1-alphaScope);
						glColor4f(1,1,1,1-alphaScope);
						renderTexturedQuad(xM-16,yM-16,32,32,tex_crosshair);
					}
			}
				else
				{
					glColor3f(1,1,1);
				//	glColor3f(1,1,.6f);
					renderTexturedQuad(xM,yM,32,32,tex_menuCursor);
				}
			glPopAttrib();
			ui::popOrtho();
	}
}
#endif

