/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// VI Interface:	Destroy Context
// -----------------------------------

#include <extcode.h>

#include <ceKernel.h>
#include <ceAccessContext.h>

// =================================================================

MgErr	__cdecl	viCEDestroyInst(
				LVRefNum	*pRefNum,	//_CE_InstancePnt	*InstanceRef,
				LVBoolean	*Destroyed,
				LVBoolean	*err_f)
{
	_CE_Instance		*ip;
	int32				cmd;
	MgErr				err = noErr;

	// ### Convert LVRefNum to CE Instance Reference
	if ( !(ip = (_CE_Instance*)ceref_GetRefData(*pRefNum, &err)) )
		goto err_InstanceReference;

	// ---------------------------------------------------------
	// ### Destroy the Instance Context if it is registered in
	// ### the Resource Store (i.e., it was dynamically opened).
	// ### Otherwise, clean it up (free memory).
	// ---------------------------------------------------------
	if ( cerstor(cersCmd_TagRemove, cersOwner_CEInstance, (size_t*)&ip)) {
		cmd = CEK_CMD_Cntx_FreeMem;
		*Destroyed = LVFALSE;
	}
	else {
		cmd = CEK_CMD_Cntx_Destroy;
		*Destroyed = LVTRUE;
	}

	// ### Lock the Instance Context
	// -----------------------------
	if (!_CEContext_Lock(ip)) {
err_InstanceReference:
		// *** IF INVALID INSTANCE REFERENCE ***
		*Destroyed	= LVFALSE;
		*err_f		= LVTRUE;
		return noErr;
	}

	// ### call the CE Kernel
	// ------------------------
	err = cekrnl( cmd, &ip, NULL, NULL, err_f);

	// ### Release the Context (no problem if it has been destroyed)
	// -------------------------------------------------------------
	_CEContext_Unlock(ip);

	return noErr;
}
