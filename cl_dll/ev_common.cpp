#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"

#include "r_efx.h"

#include "eventscripts.h"
#include "event_api.h"
#include "pm_shared.h"
#include "events.h"

//Added variable g_iSniperShell to set a shell model for AWP and Steyr Scout
int g_iRShell, g_iPShell, g_iShotgunShell, g_iSniperShell;

/*
======================
Game_HookEvents

Associate script file name with callback functions.  Callback's must be extern "C" so
 the engine doesn't get confused about name mangling stuff.  Note that the format is
 always the same.  Of course, a clever mod team could actually embed parameters, behavior
 into the actual .sc files and create a .sc file parser and hook their functionality through
 that.. i.e., a scripting system.

That was what we were going to do, but we ran out of time...oh well.
======================
*/
void Game_HookEvents(void)
{
	HOOK_EVENT(ak47, FireAK47);
	HOOK_EVENT(aug, FireAUG);
	HOOK_EVENT(awp, FireAWP);
	HOOK_EVENT(createexplo, CreateExplo);
	HOOK_EVENT(createsmoke, CreateSmoke);
	HOOK_EVENT(deagle, FireDEAGLE);
	HOOK_EVENT(decal_reset, DecalReset);
	HOOK_EVENT(elite_left, FireEliteLeft);
	HOOK_EVENT(elite_right, FireEliteRight);
	HOOK_EVENT(famas, FireFAMAS);
	HOOK_EVENT(fiveseven, Fire57);
	HOOK_EVENT(g3sg1, FireG3SG1);
	HOOK_EVENT(galil, FireGALIL);
	HOOK_EVENT(glock18, Fireglock18);
	HOOK_EVENT(knife, Knife);
	HOOK_EVENT(m249, FireM249);
	HOOK_EVENT(m3, FireM3);
	HOOK_EVENT(m4a1, FireM4A1);
	HOOK_EVENT(mac10, FireMAC10);
	HOOK_EVENT(mp5n, FireMP5);
	HOOK_EVENT(p228, FireP228);
	HOOK_EVENT(p90, FireP90);
	HOOK_EVENT(scout, FireScout);
	HOOK_EVENT(sg550, FireSG550);
	HOOK_EVENT(sg552, FireSG552);
	HOOK_EVENT(tmp, FireTMP);
	HOOK_EVENT(ump45, FireUMP45);
	HOOK_EVENT(usp, FireUSP);
	HOOK_EVENT(vehicle, Vehicle);
	HOOK_EVENT(xm1014, FireXM1014);

	if (!stricmp(gEngfuncs.pfnGetGameDirectory(), "czeror"))
	{
		HOOK_EVENT(m60, FireM60);
		HOOK_EVENT(camera, FireCamera);
		HOOK_EVENT(fiberopticcamera, FireFiberOpticCamera);
		HOOK_EVENT(shieldgun, FireShieldGun);
		HOOK_EVENT(blowtorchholster, HolsterBlowtorch);
		HOOK_EVENT(blowtorchidle, IdleBlowtorch);
		HOOK_EVENT(blowtorch, FireBlowtorch);
		HOOK_EVENT(laws, FireLaws);
		HOOK_EVENT(briefcase, FireBriefcase);
		HOOK_EVENT(medkit, FireMedkit);
		HOOK_EVENT(syringe, FireSyringe);
		HOOK_EVENT(radio, FireRadio);
		HOOK_EVENT(zipline, FireZipline);
		HOOK_EVENT(create_glass, CreateGlass);
		HOOK_EVENT(explosion, GrenadeExplosion);
	}
}

/*
=================
EV_GetGunPosition

Figure out the height of the gun
=================
*/
void EV_GetGunPosition(event_args_t* args, Vector& pos, const Vector& origin)
{
	int idx;
	Vector view_ofs(0, 0, 0);

	idx = args->entindex;

	if (EV_IsPlayer(idx))
	{
		// in spec mode use entity viewheigh, not own
		if (EV_IsLocal(idx) && !IS_FIRSTPERSON_SPEC)
		{
			// Grab predicted result for local player
			gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);
		}
		else if (args->ducking == 1)
		{
			view_ofs[2] = VEC_DUCK_VIEW;
		}
	}
	else
	{
		view_ofs[2] = DEFAULT_VIEWHEIGHT;
	}

	pos = origin + view_ofs;
}

//Determine where to eject shells from
void EV_GetDefaultShellInfo(event_args_t* args, float* origin, float* velocity, float* ShellVelocity, float* ShellOrigin, float* forward, float* right, float* up, float forwardScale, float upScale, float rightScale, int attachmentIndex)
{
	int idx = args->entindex;

	//Changes
	//Adjusted random ejection speed ranges from the original SDK values
	//Experimental values
	float fR = gEngfuncs.pfnRandomFloat(20, 100);
	float fU = gEngfuncs.pfnRandomFloat(50, 110); //Lowered max upward arc
	float fF = gEngfuncs.pfnRandomFloat(50, 70);  //Reduced forward push
	float fDirection = rightScale > 0.0f ? -1.0f : 1.0f;

	//Original condition "if (bReverseDirection)" branch is no longer needed and was removed.
	//"fDirection" already flips lateral velocity based on "rightScale".
	for(int i = 0; i < 3; i++)
	{
		ShellVelocity[i] = velocity[i] * 0.5f + right[i] * fR * fDirection + up[i] * fU + forward[i] * fF;
	}

	//New Additions
	//New variable added to resolve which entity holds the model whose $attachment point we want to read.
	cl_entity_t *pEnt = NULL;

	if(EV_IsPlayer(idx))
	{
		if(EV_IsLocal(idx) && !IS_FIRSTPERSON_SPEC)
		{
			//If its local player in first-person, then use the active viewmodel entity (v_*.mdl).
			pEnt = gEngfuncs.GetViewModel();
		}
		else
		{
			//If its remote player or spectator target, then use the third-person player entity.
			pEnt = gEngfuncs.GetEntityByIndex(idx);
		}
	}

	//Read the world-space coordinates of the model's $attachment point directly.
	//The engine's StudioModelRenderer updates "pEnt->attachment[0..3]" every frame
	//typically index 0 is muzzleflash and index 1 is shell ejection port
	if (pEnt && attachmentIndex >= 0 && attachmentIndex < 4)
	{
		//Reading the coordinates of the model's $attachment
		ShellOrigin[0] = pEnt->attachment[attachmentIndex][0];
		ShellOrigin[1] = pEnt->attachment[attachmentIndex][1];
		ShellOrigin[2] = pEnt->attachment[attachmentIndex][2];
	}
	else
	{
		//Fallback (moved from the top of the original SDK function):
		//If no valid entity or attachment index (0..3) is available, compute the
		//shell origin using the legacy eye-height + hardcoded offset formula.
		vec3_t view_ofs = {0, 0, DEFAULT_VIEWHEIGHT};

		if(EV_IsPlayer(idx))
		{
			if (EV_IsLocal(idx))
			{
				gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);
			}
			else if(args->ducking == 1)
			{
				view_ofs[2] = VEC_DUCK_VIEW;
			}
		}

		for(int i = 0; i < 3; i++)
		{
			ShellOrigin[i] = velocity[i] * 0.1f + origin[i] + view_ofs[i] + upScale * up[i] + forwardScale * forward[i] + rightScale * right[i];
		}
	}
}