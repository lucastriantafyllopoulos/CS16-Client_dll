#include "events.h"

//Nothing of the following content from this file will be used for client.dll
//The content below is Condition Zero Deleted Scenes exclusively, the base game
//im working is Counter-Strike 1.6 with Condition Zero attributes. I fixed some
//errors to avoid problems with compilation.
void EV_FireM60(event_args_t *args)
{
	vec3_t ShellVelocity, ShellOrigin;
	Vector vecSrc;

	int idx = args->entindex;
	Vector origin(args->origin);
	Vector angles(
		//Calculate the exact firing angles including recoil (punchangle).
		//To optimize network bandwidth, the server transmits the recoil pitch and yaw 
		//as integers (multiplied by 100). We divide by 100.0f here to decode them 
		//back into floats before adding them to the player's current view angles.
		args->iparam1 / 100.0f + args->angles[0],
		args->iparam2 / 100.0f + args->angles[1],
		args->angles[2]);
	Vector velocity(args->velocity);
	Vector forward, right, up;

	AngleVectors(angles, forward, right, up);

	if(EV_IsLocal(idx))
	{
		++g_iShotsFired;
		EV_MuzzleFlash();

		gEngfuncs.pEventAPI->EV_WeaponAnimation(Com_RandomLong(1,2), 2);

		if( !gHUD.cl_righthand->value )
		{
			//Local player (Left hand): We pass '1' as the last argument to EV_GetDefaultShellInfo.
			//Note: The engine's original function signature used a boolean (bReverseDirection) here. 
			//This was modified to accept an integer (attachmentIndex) in ev_common.cpp to dynamically fetch the 
			//precise ejection coordinates directly from the v_ (view) model's attachments.
			EV_GetDefaultShellInfo(args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20.0, -10.0, -13.0, 1);
		}
		else
		{
			//Local player (Right hand): Use attachment index 1
			EV_GetDefaultShellInfo(args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20.0, -10.0, 13.0, 1);
		}
	}
	else
	{
		//Third-person players (p_ models): Attachments are not defined by default, 
		//so we pass index 0 (or -1) to force the engine to use the hardcoded mathematical offsets
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20.0, -12.0, 4.0, 0);
	}

	//Construct a full 3D Vector for the shell's initial rotation.
	//This ensures the shell aligns with the weapon's barrel direction across all axes, 
	//while introducing a controlled random variance to simulate natural ejection physics.
	Vector shellAngles;

	//PITCH (Up/Down): Invert the player's pitch to match the shell model's origin orientation, 
	//and add a random variance for visual realism.
	shellAngles[0] = -angles[0] + gEngfuncs.pfnRandomFloat(-60.0f, 60.0f); 

	//YAW (Left/Right): Inherit the player's facing direction with minor random variance
	shellAngles[1] = angles[1] + gEngfuncs.pfnRandomFloat(-30.0f, 30.0f); 

	//ROLL (Tilt): Inherit the player's roll with variance to simulate tumbling
	shellAngles[2] = angles[2]  + gEngfuncs.pfnRandomFloat(-60.0f, 60.0f); 

	//Pass the complete Vector to the overloaded EV_EjectBrass function
	EV_EjectBrass(ShellOrigin, ShellVelocity, shellAngles, g_iRShell, TE_BOUNCE_SHELL);

	PLAY_EVENT_SOUND("weapons/m60-1.wav");

	EV_GetGunPosition(args, vecSrc, origin);

	Vector vSpread(args->fparam1, args->fparam2, 0.0f);
	EV_HLDM_FireBullets(idx, forward, right, up, 1, vecSrc, forward, vSpread, 8192.0, BULLET_PLAYER_762MM, 2);
}

void EV_FireCamera(event_args_t *args)
{
	int idx = args->entindex;
	Vector origin = args->origin;

	if(EV_IsLocal(idx))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(1, 2);
	}

	PLAY_EVENT_SOUND("weapons/camera-1.wav");
}
void EV_FireFiberOpticCamera( event_args_t *args )
{
	//ConsolePrint( "FIRE FIBER OPTIC CAMERA !!! !!! !!!\n");
}
void EV_FireShieldGun(event_args_t *args){}

int g_iBlowTorchFiring = 0;

void EV_HolsterBlowtorch(event_args_t *args)
{
	g_iBlowTorchFiring = 0;
}
void EV_IdleBlowtorch(event_args_t *args)
{
	g_iBlowTorchFiring = 1;
}

void EV_FireBlowtorch(event_args_t *args)
{
	Vector vecSrc;

	int idx = args->entindex;
	Vector origin = args->origin;
	Vector angles(
		//Calculate the exact firing angles including recoil (punchangle).
		//To optimize network bandwidth, the server transmits the recoil pitch and yaw 
		//as integers (multiplied by 100). We divide by 100.0f here to decode them 
		//back into floats before adding them to the player's current view angles.
		args->iparam1 / 100.0f + args->angles[0],
		args->iparam2 / 100.0f + args->angles[1],
		args->angles[2]);

	Vector forward, right, up;

	AngleVectors(angles, forward, right, up);

	EV_GetGunPosition( args, vecSrc, origin );

	if(EV_IsLocal(idx))
	{
	  gEngfuncs.pEventAPI->EV_WeaponAnimation(1, 2);
	}

	g_iBlowTorchFiring = 2;

	Vector vSpread( args->fparam1, args->fparam2, 0.0f );
	EV_HLDM_FireBullets(idx, forward, right, up, 1, vecSrc, forward, vSpread, 36.0, BULLET_PLAYER_BLOWTORCH, 2);

}
void EV_FireLaws(event_args_t *args){}

void EV_FireBriefcase(event_args_t *args)
{
	int idx = args->entindex;
	Vector origin = args->origin;

	if(EV_IsLocal( idx ))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(3, 2);
	}

	PLAY_EVENT_SOUND("weapons/briefcase_use.wav");
}

void EV_FireMedkit(event_args_t *args)
{
	int idx = args->entindex;
	Vector origin = args->origin;

	if(EV_IsLocal( idx ))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(2, 2);
	}

	PLAY_EVENT_SOUND("weapons/blowtorch-1.wav");

}

void EV_FireSyringe(event_args_t *args)
{
	int idx = args->entindex;
	Vector origin = args->origin;

	if(EV_IsLocal( idx ))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(2, 2);
	}

	PLAY_EVENT_SOUND("weapons/syringe_use.wav");

}

void EV_FireRadio(event_args_t *args)
{
	int idx = args->entindex;
	Vector origin = args->origin;

	if(EV_IsLocal(idx))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(1, 2);
	}

	PLAY_EVENT_SOUND("weapons/radio_activate.wav");
}

void EV_FireZipline(event_args_t *args)
{
	if (EV_IsLocal(args->entindex))
	{
		gEngfuncs.pEventAPI->EV_WeaponAnimation(3, 2);
	}
}

void EV_CreateGlass(event_args_t *args){}
void EV_GrenadeExplosion(event_args_t *args){}
