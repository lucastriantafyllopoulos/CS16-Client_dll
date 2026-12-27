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

//Third-person p_*.mdl attachment cache populated during rendering in GameStudioModelRenderer.cpp
extern vec3_t g_ThirdPersonAtt[33][4]; //g_ThirdPersonAtt[idx][0..3] World-space coordinates of up to 4 $attachment points from the player's p_*.mdl
extern int    g_ThirdPersonAttCount[33]; //g_ThirdPersonAttCount[idx] Number of attachments defined by the current p_*.mdl (e.g. 2 for rifles, 4 for Dual Elites)
extern float  g_ThirdPersonAttTime[33]; // g_ThirdPersonAttTime[idx] Last client timestamp when the player's p_*.mdl was rendered (used to ignore stale off-screen data)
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

/*EV_GetDefaultShellInfo

Determine shell ejection origin and velocity.
Modified from the original SDK signature: replaced "bool bReverseDirection" (last parameter) with
"int attachmentIndex" so weapons can read exact $attachment coordinates from both
first-person (v_*.mdl) and third-person (p_*.mdl), going back to legacy
eye-height offsets when no valid attachment is available.*/

void EV_GetDefaultShellInfo(event_args_t* args, float* origin, float* velocity, float* ShellVelocity, float* ShellOrigin, float* forward, float* right, float* up, float forwardScale, float upScale, float rightScale, int attachmentIndex)
{
	int idx = args->entindex;
	bool bIsLocalFirstPerson = EV_IsPlayer(idx) && EV_IsLocal(idx) && !IS_FIRSTPERSON_SPEC;
	
	//Adjusted ejection velocity ranges from the original SDK defaults
	//for a tighter, more realistic shell arc.
	float fR = gEngfuncs.pfnRandomFloat(20, 100); //Experimental values
	float fU = gEngfuncs.pfnRandomFloat(50, 110); //Experimental values
	float fF = gEngfuncs.pfnRandomFloat(50, 70); //Experimental values

	//First-person: rightScale > 0 ejects left (-1), rightScale <= 0 ejects right (+1).
	//Third-person: rightScale >= 0 ejects right (+1, default for all other weapons),
	//               rightScale < 0 ejects left (-1, used for the left Dual Elite pistol).

	//Determine lateral ejection direction based on perspective and rightScale sign.
	//In first-person, positive rightScale ejects left (-1.0) and negative ejects right (+1.0).
	//In third-person, models are held right-handed by default (+1.0), while a negative
	//rightScale explicitly flips ejection to the left (-1.0), e.g. for the left Dual Elite pistol.
	float fDirection = bIsLocalFirstPerson ? (rightScale > 0.0f ? -1.0f : 1.0f) : (rightScale < 0.0f ? -1.0f : 1.0f);

	for (int i = 0; i < 3; i++)
	{
		ShellVelocity[i] = velocity[i] * 0.5f + right[i] * fR * fDirection + up[i] * fU + forward[i] * fF;
	}

	//First-person viewmodel (v_*.mdl): read world-space coordinates directly from the
	//active viewmodel's $attachment slot, typically 1 for most weapons, or 2 or more (for dual wielding weapons or weapons with many attributes).
	if (bIsLocalFirstPerson && attachmentIndex >= 0 && attachmentIndex < 4)
	{
		cl_entity_t* pView = gEngfuncs.GetViewModel();
		if (pView)
		{
			VectorCopy(pView->attachment[attachmentIndex], ShellOrigin);
			return;
		}
	}

	//Third-person weapon model (p_*.mdl): read from our renderer cache instead of
	//cl_entity_t::attachment[], which the engine can overwrite with player origin.
	//Requires attachmentIndex > 0 (passing 0 skips directly to the legacy fallback)
	//and verifies the attachment exists on the model and was updated recently.
	if (!bIsLocalFirstPerson && attachmentIndex > 0 && attachmentIndex < 4 && idx > 0 && idx <= 32)
	{
		if (attachmentIndex < g_ThirdPersonAttCount[idx] && (gEngfuncs.GetClientTime() - g_ThirdPersonAttTime[idx]) < 0.2f)
		{
			VectorCopy(g_ThirdPersonAtt[idx][attachmentIndex], ShellOrigin);
			return;
		}
	}

	//Original fallback: used for unedited p_ models passing attachmentIndex 0, or when a
	//third-person player was not rendered recently enough to have fresh attachment data.
	vec3_t view_ofs = { 0, 0, DEFAULT_VIEWHEIGHT };

	if (EV_IsPlayer(idx))
	{
		if (bIsLocalFirstPerson)
		{
			gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);
		}
		else
		{
			if (args->ducking == 1)
				view_ofs[2] = VEC_DUCK_VIEW;

			//Raise third-person fallback height so shells spawn near weapon/chest level
			//rather than the player's abdomen when using standard negative upScale offsets.
			view_ofs[2] += 10.0f;
		}
	}

	for (int i = 0; i < 3; i++)
	{
		ShellOrigin[i] = velocity[i] * 0.1f + origin[i] + view_ofs[i] + upScale * up[i] + forwardScale * forward[i] + rightScale * right[i];
	}
}