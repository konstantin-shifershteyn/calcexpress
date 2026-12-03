/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// CSE Script Processor
// VI Interface:		Destroy Context
// -----------------------------------

#include <extcode.h>

#include <CSE.h>
#include <CSE_AccessContext.h>
#include <RsrcManager.h>

// =================================================================

MgErr	__cdecl	cseVIDestroyInst(	
					LVRefNum	*pRefNum,		// iPScrInstancePnt	*iCSE_Hdl,
					LVBoolean	*Destroyed,
					int32		*ExecStatus)
{
	iPScrInstance	*iCSE;
	MgErr			err = noErr;

	// ### Convert LVRefNum to CSE Instance Reference
	if ( !(iCSE = (iPScrInstance*)ceref_GetRefData(*pRefNum, &err)) ) {
		*ExecStatus	= estInvalidRefNum;
		*Destroyed	= FALSE;
		return noErr;
	}

	// ---------------------------------------------------------
	// ### Destroy the Instance Context if it is registered in
	// ### the Resource Store (i.e., it was dynamically opened).
	// ### Otherwise, clean it up (free memory).
	// ---------------------------------------------------------

	*Destroyed  = !cerstor(cersCmd_TagRemove, CSE_RESSTOR_OWNER, (size_t*)&iCSE);
	*ExecStatus = estSuccess;

	// ### Lock the Instance Context
	// -----------------------------
	if (!CSE_Context_Lock(iCSE)) {
		//*ExecStatus = estInvalidRefNum;
		*ExecStatus = CSE_Context_Check(iCSE) ? estInstanceLocked : estInvalidRefNum;	// >>> #CE_4.0.3 2026-11-21
		*Destroyed  = FALSE;
		return noErr;
	}

	iCSE->runnerID = 0;				// >>> #CE_4.0.3 2026-11-20

	if (*Destroyed)
			err = CSE_InstDestroy(iCSE);	// to destroy
	else	err = CSE_InstFreeMem(iCSE);	// to free memory


	// ### Release the Context (no problem if it has been destroyed)
	// -------------------------------------------------------------
	CSE_Context_Unlock(iCSE);

	// ### Return LabVIEW Manager Errors as CSE Execution Status
	if (err) {
		*ExecStatus = err;
	}
	return err;
}
