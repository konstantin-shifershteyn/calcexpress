/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// VI Interface:	Evaluator
// -----------------------------------

#include <extcode.h>

#include <ceKernel.h>
#include <ceError.h>
#include <ceExpResult.h>
#include <ceAccessContext.h>



// >>> #CE_4.0.3 2026-11-19
// -------------------
MgErr	__cdecl	viCEEval_Callback_Reserve(InstanceDataPtr *pDllInstanceData)
{
	*pDllInstanceData = NULL;
	return noErr;
}
// -------------------
MgErr	__cdecl	viCEEval_Callback_Abort(InstanceDataPtr *pDllInstanceData)
{
	LVRefNum		CeRefNum;
	_CE_Instance	*ip = NULL;
	MgErr			err = noErr;

	CeRefNum = (LVRefNum)(size_t)*pDllInstanceData;

	_CE_ASYNCACC_LOCK_SHARED();			// shared lock for async access [#CE_4.0.3 2026-11-22]

	// ***** Convert LVRefNum to CE Instance Reference
	if ((ip = (_CE_Instance*)ceref_GetRefData(CeRefNum, &err)) != NULL) {	// if RefNum is good, pointer should be correct
		// *** Don't lock the context (run asynchronously)
		if (ip->signature == CE_CONTEXT_SIGNATURE) {
			if (ip->runnerID == (size_t)pDllInstanceData) {
				// runner ID holds the value of the Instance Data Pointer of the calling CLFN
				ip->runnerID = 0;
				ip->CancelTag = TRUE;
			}
		}
	}
	_CE_ASYNCACC_UNLOCK_SHARED();		// unlock [#CE_4.0.3 2026-11-22]

	return err;
}
// <<< #CE_4.0.3 2026-11-19


// =================================================================

MgErr	__cdecl	viCEEval(
				LVRefNum			*pRefNum,			// in:  CE Instance RefNum
				int32				*VCHandle,			// in:  VC Handle
				int32				*Index,				// i/o:	index in ExpArray
				_CEVI_CalcParams	*CalcPars,			// in:  evaluation params
				int32				*OpdNum,			// out: number of operands in a FuncVI call (incl. func name)
				LVBoolean			*NotEnd,			// out: LVTRUE if to continue VI loop
				float64				*num,				// out: expression value (DBL)
				uInt32				*type,				// out: expression value datatype
				LVBoolean			*err_f,				// i/o: error flag
				int32				*RepeatCounter,		// i/o: repeat counter
				InstanceDataPtr		*pDllInstanceData,	// in:	Instance Data Pointer of the calling CLFN [#CE_4.0.3 2026-11-19]
				int32				*errctx				// out:	non-zero if the instance is busy by another evaluator [#CE_4.0.3 2026-11-19]
				)
{
	_CE_Instance		*ip;
	_CEKernel_Par_Eval	ParEval;
	MgErr				err = noErr;

	if (*RepeatCounter <= 0) {
QuickOut:	// don't modify *err_f !!!
		*num	= 0.0;
		*type	= OPTYPE_DBL;
		*Index	= -1;
		*OpdNum	= 0;
		*NotEnd	= LVFALSE;
		return noErr;
	}

	// ### Convert LVRefNum to Instance Reference (CE 3.0)
	// ---------------------------------------------------
	if ( !(ip = (_CE_Instance*)ceref_GetRefData(*pRefNum, &err)) ) {
		*errctx	= CE_ERR_INVINSTANCE;
		*err_f	= LVTRUE;
		goto QuickOut;
	}
	// ### Lock CE Instance Context
	// ----------------------------
	if (!_CEContext_Lock(ip)) {
		*errctx = _CEContext_Check(ip) ? CE_ERR_INSTLOCKED : CE_ERR_INVINSTANCE;	// >>> #CE_4.0.3 2026-11-21
		*err_f	= LVTRUE;
		goto QuickOut;
	}

// >>> #CE_4.0.3 2026-11-19
	// ###  Check if the CE Instance is currently in use
	// (another VI/CLFN instance might be evaluating the expression within it at the moment)
	// ---------------------------------------------------
	if (ip->runnerID != (size_t)pDllInstanceData) {
		if (ip->runnerID != 0) {
			_CEContext_UnlockReliable(ip);
			*errctx	= CE_ERR_INSTRUNNING;
			*err_f	= LVTRUE;
			goto QuickOut;
		}
		ip->runnerID = (size_t)pDllInstanceData;					// runner ID is the value of the Instance Data Pointer of the calling CLFN
		*pDllInstanceData = (InstanceDataPtr*)(size_t)(*pRefNum);	// save LV RefNum of CE Instance to be used in the Abort callback function
	}
// <<< #CE_4.0.3 2026-11-19


	// writerID can be overridden while execution by calling a relevant function within an expression/script
	//ip->writerID = CalcPars->writerID;		// >>> #CE_3.0.7 2026-07-25

// >>> #CE_4.0.4-r2 2026-12-18
	if (CalcPars->privateVars) {
		// ### mark Variable Context as busy
		__VC_SetOwner(*VCHandle, ip->runnerID);
	}
// <<< #CE_4.0.4-r2 2026-12-18

	// ### Call the CE Kernel to evaluate
	// ----------------------------------
	do {
		ParEval.SetInPars		= TRUE;
		ParEval.in_VCHandle		= *VCHandle;
		ParEval.in_AutoVar		= (Bool32)CalcPars->autoVar;
		ParEval.in_EnaCpx		= (Bool32)CalcPars->en_cpx;
		ParEval.in_privateVars	= (Bool32)CalcPars->privateVars;	// [#CE_4.0.4-r2 2026-12-17]
		ParEval.io_ExpIndex		= *Index;

		err = cekrnl( CEK_CMD_Exec_Script, &ip, NULL, &ParEval, err_f);

		*Index		= ParEval.io_ExpIndex;
		*OpdNum		= ParEval.out_NumOfFuncArgs;
		*NotEnd		= (LVBoolean)ParEval.out_NotEnd;

		if (*NotEnd || *err_f || err) {
			*num	= 0.0;
			*type	= OPTYPE_DBL;
			goto out;
		}
		// ### Prepare to perform evaluation again (from the beginning of script)
		*Index = 0;
	} while (--(*RepeatCounter) > 0);

	// ### Evaluation cycle finished - call the CE Result
	// --------------------------------------------------
	err = ceExpResult( ip, num, NULL, type, err_f);

out:
	if (err) {
		CE_Error_LVMgErr(ip, err, err_f);
	}

// >>> #CE_4.0.4-r2 2026-12-18
	if (CalcPars->privateVars) {
		// ### mark Variable Context as unbusy
		__VC_SetOwner(*VCHandle, 0);
	}
// <<< #CE_4.0.4-r2 2026-12-18

// >>> #CE_4.0.3 2026-11-19
	if (!(*NotEnd)) {
		// ### mark the CE Instance Context as unbusy
		ip->runnerID = 0;
	}
// <<< #CE_4.0.3 2026-11-19

	// ### Release CE Instance Context
	// -------------------------------
	_CEContext_UnlockReliable(ip);

	return err;
}
