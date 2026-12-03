/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// VI Interface:	Abort Evaluation
// -----------------------------------

#include <extcode.h>

#include <ceAccessContext.h>


enum {
	actTrigger = 0,
	actReset,
	actCheck,
	actFlip
};
// =================================================================
MgErr	__cdecl	viCEAbort(
				LVRefNum	*pRefNum,	//_CE_InstancePnt *InstanceRef,
				int32		action,		// >>> #CE_4.0.3 2026-11-29
				LVBoolean	*state,		// >>> #CE_4.0.3 2026-11-29
				LVBoolean	*err_f)
{
	_CE_Instance	*ip;
	MgErr			err = noErr;

	if (*err_f)
		return err;

// >>> #CE_4.0.3 2026-11-22 : revamped code
	_CE_ASYNCACC_LOCK_SHARED();			// shared lock for async access

	// ***** Convert LVRefNum to CE Instance Reference
	if ((ip = (_CE_Instance*)ceref_GetRefData(*pRefNum, &err)) == NULL) {
		*err_f = LVTRUE;
	}
	else {
		if (ip->signature != CE_CONTEXT_SIGNATURE) {
			*err_f = LVTRUE;
		}
		else {
			//ip->CancelTag = TRUE;
// >>> #CE_4.0.3 2026-11-29
			switch(action) {
			case actTrigger:
				ip->CancelTag = TRUE;
				*state = LVTRUE;
				break;
			case actReset:
				ip->CancelTag = FALSE;
				*state = LVFALSE;
				break;
			case actCheck:
				*state = ip->CancelTag ? LVTRUE : LVFALSE;
				break;
			case actFlip:
				*state = ip->CancelTag ? LVTRUE : LVFALSE;
				ip->CancelTag = FALSE;
				break;
			}
// <<< #CE_4.0.3 2026-11-29
		}
	}
	_CE_ASYNCACC_UNLOCK_SHARED();		// unlock
// <<< #CE_4.0.3 2026-11-22

	return err;
}	
