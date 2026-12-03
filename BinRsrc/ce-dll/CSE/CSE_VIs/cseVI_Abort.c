/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// CSE Script Processor
// VI Interface:		Access to Abort Trigger
// -----------------------------------

#include <extcode.h>

#include <CSE.h>
#include <CSE_AccessContext.h>
#include <RsrcManager\RsrcManager.h>

enum	{
	actTrigger = 0,
	actReset,
	actCheck,
	actFlip
};
// =================================================================
MgErr	__cdecl	cseVIAbort(	
				LVRefNum	*pRefNum,	// iPScrInstancePnt	*iCSE_Hdl,
				int32		action,
				LVBoolean	*state,
				int32		*ExecStatus)
{
	iPScrInstance		*iCSE, *iTMP;
	MgErr				err = noErr;

	if ( *ExecStatus )
		return noErr;

// >>> #CE_4.0.3 2026-11-22 : revamped code
	CSE_ASYNCACC_LOCK_SHARED();			// shared lock for async access

	// ***** Convert LVRefNum to CSE Instance Reference
	if (!(iCSE = (iPScrInstance*)ceref_GetRefData(*pRefNum, &err))) {
		*ExecStatus = estInvalidRefNum;
	}
	else {
		if (iCSE->signature != CSE_CONTEXT_SIGNATURE) {
			*ExecStatus = estInvalidRefNum;
		}
		else {
			switch(action) {
			case actTrigger:
				*state = LVTRUE;
				// ***	Propagate the abort signal to all caller and callee CSE instances
				for (iTMP = iCSE; iTMP != NULL; iTMP = iTMP->rtlCallee) {
					iTMP->CancelTag = TRUE;
					if (iTMP->pCeCancelTag != NULL)		// set an abort signal in a running CE instance [#CE_4.0.3 2026-11-29]
						*(iTMP->pCeCancelTag) = TRUE;
				}
				for (iTMP = iCSE->rtlCaller; iTMP != NULL; iTMP = iTMP->rtlCaller)
					iTMP->CancelTag = TRUE;
				break;
			case actReset:
				iCSE->CancelTag = FALSE;
				*state = LVFALSE;
				break;
			case actCheck:
				*state = iCSE->CancelTag ? LVTRUE : LVFALSE;
				break;
			case actFlip:
				*state = iCSE->CancelTag ? LVTRUE : LVFALSE;
				iCSE->CancelTag = FALSE;
				break;
			}
		}
	}
	CSE_ASYNCACC_UNLOCK_SHARED();		// unlock
// <<< #CE_4.0.3 2026-11-22

	return noErr;
}
