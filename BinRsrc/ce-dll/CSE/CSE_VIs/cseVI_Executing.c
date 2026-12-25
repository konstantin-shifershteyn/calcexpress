/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// CSE Script Processor
// VI Interface:		Execute CSE Script
// -----------------------------------

#include <extcode.h>


#include <ceKernel.h>
#include <ceExpResult.h>
#include <ceError.h>

#include <CSE.h>
#include <CSE_AccessContext.h>

// #################################################################
//			TYPE DEFINITIONS
// #################################################################

// ----------------------------------------
// ===	Type describes execution parameters
// ----------------------------------------
typedef	struct {
	int32		pause_cnt;		// repeat counter
	int32		pause_ms;		// delay in ms (not used here)
	LVBoolean	autoVar;		// Enable auto creation of variables
	LVBoolean	en_cpx;			// Enable complex arithmetic
	LVBoolean	privateVars;	// [#CE_4.0.4-r2 2026-12-17]
} _ExecParams;

// -------------------------------------------------------
// ===	Type describes array of break-points (Stn Indeces)
// -------------------------------------------------------
typedef struct {
	int32		dimSize;
//#if defined(_M_X64)
//	int32		pad_1;		// >>> #CE_3.0 2024-12-11
//#endif
	int32		data[1];
} _BPArray, **_BPArrayHdl;

// -----------------------------
// ===	Enum specifies Run Modes
// -----------------------------
enum {
	modeExecute	= 0,	// Regular mode
	modeStop	= 1,	// Abort execution
	modeRun		= 2,	// This and follows are debugging modes
	modeStepInto,
	modeStepOver,
	modeStepOut,
	//--
	modeRunLM,
	modeStepIntoLM,
	modeStepOverLM,
	modeStepOutLM
};

// ------------------------------------------------
// ===	Enum specifies Stop Reason (debugging mode)
// ------------------------------------------------
enum {
	stopFirstCall = 0,	// Is only used in a Callback VI
	stopActionCompleted,
	stopPauseToBreath
};

// #################################################################
//	Helper function tests for breakpoints
// #################################################################
Bool32	TestForBreakPoint( int32 StmIndex, _BPArrayHdl bps )
{
	int32	size, *pnt;
	if ( size = (*bps)->dimSize )
		for ( pnt = &((*bps)->data[0]); size; size--)
			if (*pnt++ == StmIndex)
				return TRUE;
	return FALSE;
}

// >>> #CE_4.0.3 2026-11-20
// #################################################################
//	Callback functions for the LabVIEW CLFN (call lib node)
// #################################################################
MgErr	__cdecl	cseVIExecute_Callback_Reserve(InstanceDataPtr* pDllInstanceData)
{
	*pDllInstanceData = NULL;
	return noErr;
}
// -------------------
MgErr	__cdecl	cseVIExecute_Callback_Abort(InstanceDataPtr* pDllInstanceData)
{
	LVRefNum		CseRefNum;
	iPScrInstance	*iCSE;
	MgErr			err = noErr;

	CseRefNum = (LVRefNum)(size_t)*pDllInstanceData;

	CSE_ASYNCACC_LOCK_SHARED();			// shared lock for async access [#CE_4.0.3 2026-11-22]

	// ***** Convert LVRefNum to CSE Instance Reference
	if ((iCSE = (iPScrInstance*)ceref_GetRefData(CseRefNum, &err)) != NULL) {	// if RefNum is good, pointer should be correct
		// *** Don't lock the context (run asynchronously)
		if (iCSE->signature == CSE_CONTEXT_SIGNATURE) {
			if (iCSE->runnerID == (size_t)pDllInstanceData) {
				// runner ID holds the value of the Instance Data Pointer of the calling CLFN
				iCSE->runnerID = 0;
				iCSE->CancelTag = TRUE;
			}
		}
	}
	CSE_ASYNCACC_UNLOCK_SHARED();		// unlock [#CE_4.0.3 2026-11-22]

	return err;
}
// <<< #CE_4.0.3 2026-11-20

// >>> #CE_4.0.3 2026-11-20
// #################################################################
//	This function is called in "CSE - Is Script Running.vi"
// #################################################################
MgErr	__cdecl	cseVIGetExecStatus(	LVRefNum* pRefNum, LVBoolean *running)
{
	iPScrInstance	*iCSE;
	MgErr			err = noErr;

	CSE_ASYNCACC_LOCK_SHARED();			// shared lock for async access [#CE_4.0.3 2026-11-22]

	// *** Convert LVRefNum to CSE Instance Reference
	if ( !(iCSE = (iPScrInstance*)ceref_GetRefData(*pRefNum, NULL))) {
		*running = LVFALSE;
		err = CSE_ERR_INVINSTANCE;
	}
	else {
		// *** Don't lock the context (run asynchronously)
		if (iCSE->signature != CSE_CONTEXT_SIGNATURE) {
			*running = LVFALSE;
			err = CSE_ERR_INVINSTANCE;
		}
		else {
			*running = (iCSE->runnerID != 0) ? LVTRUE : LVFALSE;
		}
	}
	CSE_ASYNCACC_UNLOCK_SHARED();		// unlock [#CE_4.0.3 2026-11-22]

	return err;
}
// <<< #CE_4.0.3 2026-11-20


// #################################################################
//		SCRIPT EXECUTOR (THE MAIN FUNCTION)
// #################################################################
MgErr	__cdecl	cseVIExecute(
				LVRefNum		*pRefNum,				// in:  CSE Instance Refnum
				LVRefNum		*pCERefNum,				// out: CE Instance Refnum
				int32			*expVCHandle,			// in:  VC Handle
				_ExecParams		*execParams,			// in:  execution params
				int32			*expIdx,				// i/o: expression: index in ExpArray
				int32			*expNumOfArgs,			// out: expression: num of operands in a FuncVI call (incl. func name)
				LVBoolean		*expFuncVI,				// i/o: expression: call a FuncVI
				float64			*ReturnValue,			// out: return value
				int32			*ExecStatus,			// i/o:	execution status
				int32			*StatementIndex,		// i/o: statement index
				int32			*iRunMode_oStopReason,	// i/o: run mode / stop reason
				_BPArrayHdl		BreakPoints,			// in:  array of breakpoints
				LVBoolean		*fFirstStep,			// i/o: the first step flag
				LVBoolean		*STOP,					// out: stop the calling VI inner loop (does not mean the end of script processing)
				InstanceDataPtr	*pDllInstanceData		// in:	Instance Data Pointer of the calling CLFN [#CE_4.0.3 2026-11-20]
				)
{
	iPScrInstance		*iCSE;	//, *iTMP;
	iPScrElement		*pe	= NULL;		// required
	iPScrElement		*peArrPnt;		// >>> #CE_3.0.5 2026-07-16
	int32				peArrSize;
	_CEKernel_Par_Eval	ParEval;
	int32				RunMode;
	int32				StmIndex;
	float64				ExpressValue;
	uInt32				ExpressType;
	int32				RepeatCounter;
	LVBoolean			errf = LVFALSE;
	MgErr				err	= noErr;
	int32				i;

	// ---------------------------------
	// ***	Initialize working variables
	// ---------------------------------
	RunMode			= *iRunMode_oStopReason;
	StmIndex		= *StatementIndex;
	RepeatCounter	= execParams->pause_cnt;

	// -----------------------
	// ### Initialize outputs
	// -----------------------
//	*CEInstanceRef	= NULL;
	*pCERefNum		= __NotRefNum;
	*ReturnValue	= 0.0;
	*expNumOfArgs	= 0;
//		!!! FORBIDDEN HERE !!!		*expFuncVI		= LVFALSE;
	*STOP			= LVFALSE;
	*iRunMode_oStopReason	= stopActionCompleted;


	// ### Convert LVRefNum to CSE Instance Reference
	// -----------------------------------------------
	if ( !(iCSE = (iPScrInstance*)ceref_GetRefData(*pRefNum, &err)) ) {
		*ExecStatus = estInvalidRefNum;
exit_hard_err:
		*StatementIndex = -1;
		*expFuncVI = LVFALSE;
		*STOP = LVTRUE;
		return noErr;
	}
	// ---------------------------------------
	// ### Lock CSE Instance Context
	// ---------------------------------------
	if (!CSE_Context_Lock(iCSE)) {
		*ExecStatus = CSE_Context_Check(iCSE) ? estInstanceLocked : estInvalidRefNum;	// >>> #CE_4.0.3 2026-11-21
		goto exit_hard_err;
	}
	peArrSize = iPScrSize(*(iCSE->iPScr));	// number of statements

// >>> #CE_4.0.3 2026-11-20
	// ------------------------------------------
	// ### Check if the CSE Instance is currently in use
	// ### (another VI/CLFN instance might be running the script within it at the moment)
	// ------------------------------------------
	if (iCSE->runnerID != (size_t)pDllInstanceData) {
		if (iCSE->runnerID != 0) {
			CSE_Context_UnlockReliable(iCSE);
			*ExecStatus = estInstanceRunning;
			goto exit_hard_err;
		}
		iCSE->runnerID = (size_t)pDllInstanceData;					// runner ID is the value of the Instance Data Pointer of the calling CLFN
		*pDllInstanceData = (InstanceDataPtr*)(size_t)(*pRefNum);	// save LV RefNum of CSE Instance to be used in the Abort callback function
	}
// <<< #CE_4.0.3 2026-11-20

	// ************************
	iCSE->rtlRunMode	= RunMode;
	iCSE->rtlCallee		= NULL;						// pointer to a called CSE instance
	iCSE->privateVars	= execParams->privateVars;	// >>> #CE_4.0.4-r2 2026-12-17
// >>> #CE_4.0.4-r2 2026-12-18
	if (iCSE->privateVars) {
		__VC_SetOwner(*expVCHandle, iCSE->runnerID);	// mark Variable Context as busy
	}
// <<< #CE_4.0.4-r2 2026-12-18
	// ************************

	// ---------------------------------------------
	// ***	Exit if script was not parsed completely
	// ---------------------------------------------
	if ( !(iCSE->fScriptParsed)) {
		*ExecStatus	= iCSE->ErrCode;
		goto out;
	}
	// -------------------------------------------------
	// ***	Exit if error occurred during call of FuncVI
	// -------------------------------------------------
	if (*ExecStatus != estSuccess) {
		// ***	'pe' is NULL, it will be validated later if required
		goto out;
	}

	// =================================================
	// ###	Initializing on the first call
	// =================================================
	if (*fFirstStep && !(*StatementIndex) && !(*expIdx)) {
		iCSE->CancelTag	= FALSE;	// Cancel trigger
		iCSE->pCeCancelTag = NULL;	// >>> #CE_4.0.3 2026-11-29
		// ***	Error info
		iCSE->ErrCode	= estSuccess;
		iCSE->ErrIndex	= -1;
		LStr_Clear(iCSE->ErrMsg);
	}

	// ----------------------------------------
	// ***  Prepare parameters for CE Evaluator
	// ----------------------------------------
	ParEval.SetInPars		= TRUE;
	ParEval.in_VCHandle		= *expVCHandle;
	ParEval.in_AutoVar		= execParams->autoVar;
	ParEval.in_EnaCpx		= execParams->en_cpx;
//	ParEval.in_privateVars	= execParams->privateVars;	// [#CE_4.0.4-r2 2026-12-17]

	ParEval.io_ExpIndex	= *expIdx;

	// ----------------------------------------
	// ***	Validate StmIndex !!!
	// ----------------------------------------
	if ((StmIndex < 0) || (StmIndex >= peArrSize)) {
		// ***	'pe' is NULL here, it will be validated later if required
		goto EndOfScript;
	}

	peArrPnt = iPScrBuff(*(iCSE->iPScr));	// >>> #CE_3.0.5 2026-07-16

	// ---------------------------------------------------------
	// ### Resume evaluating expression after calliing a FuncVI
	// ---------------------------------------------------------
	if (*expFuncVI) {
		pe = &peArrPnt[StmIndex];			// >>> #CE_3.0.5 2026-07-16
		*expFuncVI = LVFALSE;	// ??? is not required
		goto	EvalExpression;
	}

start:
	iCSE->pCeCancelTag = NULL;	// >>> #CE_4.0.3 2026-11-29
	// ======================================================
	// ###	FIND EXECUTABLE STATEMENT
	// ======================================================
	i = peArrSize;		// >>> #CE_4.0.3 2026-11-23
	while ((StmIndex >= 0) && (StmIndex < peArrSize)) {
		pe = &peArrPnt[StmIndex];			// >>> #CE_3.0.5 2026-07-16

		if (RunMode == modeExecute) {
			if (pe->stmType <= STMTYPE_JUMP)
				goto ExecStatement;
		}
		else {
//			if (pe->stmType <= STMTYPE_SRCREF)
			if (pe->stmType <= STMTYPE_JUMPSTUB)
				goto ExecStatement;
		}
		StmIndex = pe->jumpIndex;
// >>> #CE_4.0.3 2026-11-23
		if (--i <= 0) {				// stub for infinite loops
			goto ExecStatement;
		}
// <<< #CE_4.0.3 2026-11-23
	}
EndOfScript:
	StmIndex	= -1;
	*ExecStatus	= estNormalTermination;
	goto out;


ExecStatement:
	// ==========================================================
	// ***	We are here only for STMTYPE_EXPRESS and STMTYPE_JUMP
	// ==========================================================
	// HERE: ParEval.io_ExpIndex == 0
	// and   StmIndex is updated
	// ==========================================================
	if (RunMode != modeExecute) {
		// --------------------------
		// ***	One of Debugging mode. Test for stop condition
		// --------------------------
		if (*fFirstStep) {
			iCSE->DbgStmLine = -10;	// *** non-line mode (any impossible value)
			switch(RunMode) {
				case modeStop :			goto ScriptAborted;
				case modeRunLM :		iCSE->DbgStmLine		= pe->stmLine;
				case modeRun :			break;
				case modeStepIntoLM :	iCSE->DbgStmLine		= pe->stmLine;
				case modeStepInto :		break;
				case modeStepOverLM :	iCSE->DbgStmLine		= pe->stmLine;
				case modeStepOver :		iCSE->DbgNestingLevel	= pe->NestingLevel;
										break;
				case modeStepOutLM :	iCSE->DbgStmLine		= pe->stmLine;
				case modeStepOut :		iCSE->DbgNestingLevel	= pe->NestingLevel;
										break;
			}
			*fFirstStep = FALSE;
		}
		else {
			// ***	check line mode condition
			if (pe->stmLine != iCSE->DbgStmLine) {
				// ---
				// *** Either non-line mode or statement is in new line
				// ---
				iCSE->DbgStmLine = -10;	// *** sign: new line was met (any impossible value)

				// ***	Test for breakpoints
				if (TestForBreakPoint(StmIndex, BreakPoints)) {
					*STOP = LVTRUE;	goto out;
				}
				// ***	Mode dependent actions
				switch(RunMode) {
					case modeStop :		goto ScriptAborted;

					case modeRunLM :
					case modeRun :		break;

					case modeStepIntoLM :
					case modeStepInto :	*STOP = LVTRUE;	goto out;

					case modeStepOverLM :
					case modeStepOver :
						if (pe->NestingLevel <= iCSE->DbgNestingLevel) {
							*STOP = LVTRUE;	goto out;
						}
						break;
					case modeStepOutLM :
					case modeStepOut :
						if (pe->NestingLevel < iCSE->DbgNestingLevel) {
							*STOP = LVTRUE;	goto out;
						}
						break;
				}
			}
		}
	}
	// ---------------------------------
	// ### Test for the 'Cancel' signal
	// ---------------------------------
	if (iCSE->CancelTag) {
ScriptAborted:
		iCSE->CancelTag	= FALSE;		// reset
		*ExecStatus	= estCancelled;
		goto out;
	}
	// ---------------------------------
	// ### Test the 'Repeat' counter
	// ---------------------------------
	if (--RepeatCounter < 0) {
		if (RunMode)			// if debugging mode
			*STOP = LVTRUE;		// stop to call a Callback VI
		*iRunMode_oStopReason = stopPauseToBreath;
		goto out;
	}

	// -------------------------------------------------------------
	// ### Perform a STMTYPE_JUMP statement:
	// ### break, continue, goto, return; ('return' w/o expression)
	// -------------------------------------------------------------
	if (pe->stmType != STMTYPE_EXPRESS) {
		StmIndex = pe->jumpIndex;
		goto start;
	}

EvalExpression:
	// ===============================================
	// ###  EVALUATE EXPRESSION (EXPRESSION-STATEMENT)
	// ===============================================
	pe->ip->VCHandle		= ParEval.in_VCHandle;
	pe->ip->procPars.autoVar= ParEval.in_AutoVar ? BitTRUE : BitFALSE;
	pe->ip->procPars.en_cpx	= ParEval.in_EnaCpx  ? BitTRUE : BitFALSE;
	pe->ip->writerID		= iCSE->writerID;		// >>> #CE_3.0.7 2026-07-25
	pe->ip->runnerID		= iCSE->runnerID;		// >>> #CE_4.0.3 2026-11-20
	pe->ip->privateVars		= iCSE->privateVars;	// >>> #CE_4.0.4-r2 2026-12-17
	iCSE->pCeCancelTag		= &(pe->ip->CancelTag);	// >>> #CE_4.0.3 2026-11-29
	err = CEKernel_Evaluator(pe->ip, &ParEval, &errf);
//	pe->ip->runnerID		= 0;					// >>> #CE_4.0.3 2026-11-20
	if (err || errf) {
//		*ExecStatus = estRuntimeError;
		*ExecStatus = pe->ip->ErrCode;				// >>> #CE_4.0.3 2026-11-25
		goto out;
	}
	if (iCSE->CancelTag)							// >>> #CE_4.0.3 2026-11-28
		goto ScriptAborted;

	iCSE->writerID = pe->ip->writerID;				// >>> #CE_3.0.7 2026-07-25

	// ***	assign and check a flag of FuncVI call
	if (*expFuncVI = (LVBoolean)ParEval.out_NotEnd)	{
		// ----------------------------------------------
		// ***	Evaluation of expression is not completed
		// ***	it is required to call a FuncVI function
		// ----------------------------------------------
		*pCERefNum		= ceref_GetRefnum((LVRefNumData)(pe->ip), NULL);	
		*expIdx			= ParEval.io_ExpIndex;
		*expNumOfArgs	= ParEval.out_NumOfFuncArgs;
		goto out;
	}
	// ***	expression was evaluated completely
	iCSE->pCeCancelTag	= NULL;		// >>> #CE_4.0.3 2026-11-29
	ParEval.io_ExpIndex	= 0;		// index within expression for next CE call

	// *** if it is just an expression-statement
	if (pe->jumpAction == JA_JUMP) {
		StmIndex = pe->jumpIndex;
		goto	start;
	}

	// ### come here for the 'return' and conditional jumps
	// *** take a value of the expression
	errf = LVFALSE;
	err = ceExpResult( pe->ip, &ExpressValue, NULL, &ExpressType, &errf);
	if (err || errf) {
		*ExecStatus = estRuntimeError;
		goto out;
	}
	// =====================================
	// *** The 'return' statement. do exit
	// =====================================
	if (pe->jumpAction == JA_STOP) {
		*ReturnValue	= ExpressValue;
		goto EndOfScript;
	}
	// =====================================
	// ***	Conditional jumps
	// =====================================
	if (ExpressType != OPTYPE_DBL) {
		err = CE_Error(pe->ip, "Non-scalar conditional expression", NULL, NULL);
		*ExecStatus = estRuntimeError;
		goto out;
	}
	// *** determine indext of the next statement
	StmIndex++;
	if (pe->jumpAction == JA_JUMP_IFF) {	// *** Jump if FALSE
		if ( ! _DblToI32(ExpressValue) )
			StmIndex = pe->jumpIndex;
	}
	else {									// *** Jump if TRUE
		if ( _DblToI32(ExpressValue) )
			StmIndex = pe->jumpIndex;
	}
	goto start;


	// ======================================================
	// ***	EXIT (with keeping error info, if any)
	// ======================================================
out:
	if (err) {
		// ***	return LabVIEW Manager Errors as CSE Execution Status
		*ExecStatus = err;
		iPScr_MinElements_RTData(iCSE->iPScr);	// minimize memory allocated during execution
	}
	iCSE->ErrCode	= *ExecStatus;
	switch(*ExecStatus) {

		case estSuccess :
				iCSE->ErrIndex	= -1;
				break;

		case estCancelled:				// >>> #CE_4.0.3 2026-11-26
		case estRuntimeError :
		case CE_ERR_FUNCVI_NOTFOUND :
		case CE_ERR_FUNCVI_INVALID :
		case CE_ERR_MAX_CALL_LEVEL :	// >>> #CE_4.0.3 2026-11-25
				iCSE->ErrIndex	= StmIndex;
				// ***	'pe' can be NULL if the error came from outside
				if (!pe) {
					if ((StmIndex < 0) || (StmIndex >= peArrSize)) {
						err = CSE_MakeErrorMessage(iCSE, iCSE->ErrIndex, 0, TRUE,
							"Unexpected Error: StmIndex is out of range (=%d)", (void*)(size_t)StmIndex, NULL);
						StmIndex = -1;
						break;
					}
					pe = iPScrEPnt(*(iCSE->iPScr), StmIndex);
				}
				//err = CSE_MakeErrorMessage(iCSE, iCSE->ErrIndex, 0, TRUE, "%H", pe->ip->ErrMsg, NULL);
// >>> #CE_4.0.3 2026-11-26
				if (*ExecStatus == estCancelled) {
					if (pe->ip == NULL)
						err = CSE_MakeErrorMessage(iCSE, iCSE->ErrIndex, estCancelled, TRUE, "", NULL, NULL);
					else
						err = CSE_MakeErrorMessage(iCSE, iCSE->ErrIndex, LStrLen(*(pe->ip->ErrMsg)) ? 0 : estCancelled, TRUE, "%H", pe->ip->ErrMsg, NULL);
				}
				else {
					err = CSE_MakeErrorMessage(iCSE, iCSE->ErrIndex, 0, TRUE, "%H", pe->ip->ErrMsg, NULL);
				}
// <<< #CE_4.0.3 2026-11-26
				StmIndex = -1;
				break;

		case estNormalTermination :
		default:
				StmIndex = -1;
				break;
	}

	// !!! Returned values !!! Here
	*expIdx		= ParEval.io_ExpIndex;
	*StatementIndex	= StmIndex;

	if (*ExecStatus) {		// (*ExecStatus || (StmIndex < 0))
		*STOP	= LVTRUE;
	}

// >>> #CE_4.0.3 2026-11-20
	if (*STOP && (*StatementIndex < 0)) {
		// ### mark the context as unbusy
		iCSE->runnerID = 0;
	}
// <<< #CE_4.0.3 2026-11-20

	// --------------------------------
	// ### Release CSE Instance Context
	// --------------------------------
	CSE_Context_UnlockReliable(iCSE);

// >>> #CE_4.0.4-r2 2026-12-18
	if (iCSE->privateVars) {
		__VC_SetOwner(*expVCHandle, 0);		// mark Variable Context as unbusy
	}
// <<< #CE_4.0.4-r2 2026-12-18
	return err;
}

