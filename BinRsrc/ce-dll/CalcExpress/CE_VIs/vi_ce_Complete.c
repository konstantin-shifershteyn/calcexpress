/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// VI Interface:	Complete Calculation: Parsing -> Evaluation -> Result


#include <extcode.h>

#include <ceKernel.h>
#include <ceError.h>
#include <ceAccessContext.h>
#include <ceExpResult.h>

#include <celib\ceMemLib.h>

// =================================================================



// =================================================================

MgErr	__cdecl	viCEComp(
				int32				*VCHandle,
				LStrHandle			script,
				int32				*Index,
				_CEVI_CalcParams	*CalcPars,
				LVRefNum			*pRefNum,	//_CE_InstancePnt	*InstanceRef,
				int32				*OpdNum,
				LVBoolean			*NotEnd,

				float64				*num,
				LStrHandle			str,
				uInt32				*type,

				LVBoolean			*err_f,
				_CEVI_ParseParams	*ParsePars,
				int32				*RepeatCounter	)
{
	_CE_Instance		*ip;
	int32				cmd;
	_CEKernel_Par_Eval	ParEval;
	_CEKernel_Par_Parse	ParParse;
	MgErr				err = noErr;

//DbgPrintf("viCEComp(): RepeatCounter=%d. str is %s\n", *RepeatCounter, str == NULL ? "NULL" : "DEFINED");

	if (*RepeatCounter <= 0) {
QuickOut:	// don't modify *err_f !!!
		*num	= 0.0;
		*type	= OPTYPE_DBL;
		if (str && *str) {
			LStr_Clear(str);
		}
		*Index	= -1;
		*OpdNum	= 0;
		*NotEnd	= LVFALSE;
		return noErr;
	}

	// ***** Convert LVRefNum to Instance Reference (CE 3.0)
	if ( !(ip = (_CE_Instance*)ceref_GetRefData(*pRefNum, &err)) )
		goto err_InstanceReference;

	// ### Lock CE Instance Context
	// ----------------------------
	if (!_CEContext_Lock(ip)) {
err_InstanceReference:
		// *** IF INVALID INSTANCE REFERENCE ***
		*err_f	= LVTRUE;
		goto QuickOut;
	}

	// ### Prepare parameters for the CE Kernel
	// ------------------------------------------
	ParParse.in_Script			= script;
//	ParParse.in_enaNamedConst	= TRUE;							// >>> #CE_3.1.0-r6 2026-09-25
	ParParse.in_enaNamedConst	= ParsePars->fEnaNamedConst;	// >>> #CE_3.1.0-r6 2026-09-29

	ParEval.SetInPars		= TRUE;
	ParEval.in_VCHandle		= *VCHandle;
	ParEval.in_AutoVar		= (Bool32)CalcPars->autoVar;
	ParEval.in_EnaCpx		= (Bool32)CalcPars->en_cpx;
	ParEval.in_privateVars	= (Bool32)CalcPars->privateVars;	// [#CE_4.0.4-r2 2026-12-17]

//	ip->writerID = 0;		// >>> #CE_3.0.7 2026-07-25

	// ### if *Index > 0, do not parse expression
	// ### *Index can equal 0 on the first call of the master VI only
	if (*Index)	cmd = CEK_CMD_Exec_Script;
	else		cmd = CEK_CMD_Parse_Auto | CEK_CMD_Exec_Script;

// >>> #CE_4.0.4-r2 2026-12-18
	if (CalcPars->privateVars) {
		// ### mark Variable Context as busy
		__VC_SetOwner(*VCHandle, ip->runnerID);
	}
// <<< #CE_4.0.4-r2 2026-12-18

	// ### Call the CE Kernel to evaluate
	// ----------------------------------
	do {
		ParEval.io_ExpIndex	= *Index;

		err = cekrnl( cmd, &ip, &ParParse, &ParEval, err_f);

		*Index		= ParEval.io_ExpIndex;
		*OpdNum		= ParEval.out_NumOfFuncArgs;
		*NotEnd		= (LVBoolean)ParEval.out_NotEnd;

		if (*NotEnd || err) // if we need to call a FuncVI or a LV Manager error occurred,
			goto out;		// go to exit
		if (*err_f)			// if CE error occurred,
			break;			// we need get a result and the error message

		// ### Prepare to perform evaluation again (from the beginning of script)
		*Index	= 0;
		cmd	= CEK_CMD_Exec_Script;

	} while (--(*RepeatCounter) > 0);

	// ### Evaluation cycle finished - call the CE Result
	// --------------------------------------------------
	err = ceExpResult( ip, num, str, type, err_f);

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

	// ### Release CE Instance Context
	// -------------------------------
	_CEContext_UnlockReliable(ip);

	return err;
}
