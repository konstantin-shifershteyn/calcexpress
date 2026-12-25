/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


#include <extcode.h>

#include <CalcExpress.h>
#include <ceError.h>
#include <Operand_Routines.h>
#include "..\CE_Kernel\xx_Evaluator\Indexation\Indexation.h"

#include <celib\ceMemLib.h>

// ==================================================

MgErr __fastcall	OpdStack_Init( _CE_Instance *ip)
{
	ip->OpdNum = 0;
	return	noErr;
}

// =========================================================================

MgErr __fastcall	__operand_prepare(_Operand *op)
{
	op->type = OPTYPE_DBL;
	op->num  = 0.0;
	op->iip  = NULL;		// !!!!!!!!!!!!!
	op->vpnt = NULL;		// >>> #CE_3.0.2 2026-06-19
	op->deref= FALSE;		// >>> #CE_3.0.5 2025-07-14
	// *** создать строку
	return LStr_Create(&(op->str),0);
}

MgErr __fastcall	__operand_decrease(_Operand *op)
{
	op->type = OPTYPE_DBL;
	op->num  = 0.0;
	op->iip  = NULL;		// !!!!!!!!!!!!!
	op->vpnt = NULL;		// >>> #CE_3.0.2 2026-06-19
	op->deref= FALSE;		// >>> #CE_3.0.5 2025-07-14
	if (op->str)
		return	LStr_Clear(op->str);
	return	noErr;
}

MgErr __fastcall	__operand_dispose(_Operand *op)
{
	op->type = OPTYPE_DBL;
	op->num  = 0.0;
	op->iip  = NULL;		// !!!!!!!!!!!!!
	op->vpnt = NULL;		// >>> #CE_3.0.2 2026-06-19
	op->deref= FALSE;		// >>> #CE_3.0.5 2025-07-14
	if (op->str)
		return	LStr_Destroy(op->str);
	return	noErr;
}

// -----------------------------------------------
// Operates on elements in the Operand Stack
// -----------------------------------------------
MgErr __fastcall	OpdStack_ActOperands(
				_CE_Instance	*ip,
				int32			action,
				int32			beg,
				int32			end)
{
	_Operand	*ep;
	MgErr		err = noErr;

//	ep = &((*(ip->OpdStk))->data[beg]);
	ep = &(ip->OpdStkDat[beg]);		// >>> #CE_3.0.2 2026-06-20

	for ( ; beg < end ; beg++, ep++) {

		switch (action) {

		case opdsCmd_Prepare :	// allocates the string value
			err = __operand_prepare(ep);
			break;

		case opdsCmd_FreeMem :	// empties the string value
			err = __operand_decrease(ep);
			break;

		case opdsCmd_Dispose :	// destroys the string
			err = __operand_dispose(ep);
			break;
		}
		if (err) goto out;
	}
out:
	return err;
}

// ======================================================================================

// -------------------------------
// Creates the Operand Stack array
// -------------------------------
MgErr __fastcall	OpdStack_CreateStack( _CE_Instance *ip)
{
	MgErr		err = noErr;

	// ### create array
	// >>> #CE_3.0.4 2026-07-05
	ip->OpdStk = NULL;
	if (err = ce_CreateOrResizeAlignedArray((UHandle*)&(ip->OpdStk), OPDSTACK_BLKSIZE, sizeof(_Operand), sizeof(float64), offsetof(_OpdArray,data)))
		goto out;
//	(*(ip->OpdStk))->dimSize = OPDSTACK_BLKSIZE;	// no need, ce_CreateOrResizeAlignedArray sets DimSize
	ip->OpdStkDat = &((*(ip->OpdStk))->data[0]);	// >>> #CE_3.0.2 2026-06-20
	ip->OpdStkLen = OPDSTACK_BLKSIZE;				// >>> #CE_3.0.2 2026-06-20

	// Подготовить элементы стека
	err = OpdStack_ActOperands(ip, opdsCmd_Prepare, 0, OpdStack_Size(ip));
out:
	ip->OpdNum = 0;
	return err;
}

// ---------------------------------
// Destroys the Operand Stack array
// ---------------------------------
MgErr	__fastcall	OpdStack_DestroyStack(	_CE_Instance	*ip )
{
	MgErr		err = noErr;

	if (!(ip->OpdStk)) goto out;

	// ### destroy elements
	err = OpdStack_ActOperands(ip, opdsCmd_Dispose, 0, OpdStack_Size(ip));

	// ### destroy the array
	err = DSDisposeHandle(ip->OpdStk);
out:
	ip->OpdStkDat = NULL;		// >>> #CE_3.0.2 2026-06-20
	ip->OpdStkLen = 0;			// >>> #CE_3.0.2 2026-06-20
	ip->OpdStk = NULL;
	ip->OpdNum = 0;
	return err;
}

// ---------------------------------------
// Resizes the Operand Stack array
// ---------------------------------------
MgErr	__fastcall	OpdStack_ResizeStack( _CE_Instance *ip, int32 newsize )
{
	int32	size = OpdStack_Size(ip);
	MgErr	err = noErr;

	if (newsize == size)
		return noErr;

//DbgPrintf(__FUNCTION__"(): %s - %d\n", newsize < size ? "compress" : " expand ", newsize);

	// ### If the array decreases, release unused elements
	if (newsize < size) {
		err = OpdStack_ActOperands(ip, opdsCmd_Dispose, newsize, size);
	}

	// >>> #CE_3.0.4 2026-07-05
	if (err = ce_CreateOrResizeAlignedArray((UHandle*)&(ip->OpdStk), newsize, sizeof(_Operand), sizeof(float64), offsetof(_OpdArray,data)))
		goto out;
//	(*(ip->OpdStk))->dimSize = newsize;					// no need, ce_CreateOrResizeAlignedArray sets DimSize
	ip->OpdStkDat = &((*(ip->OpdStk))->data[0]);		// >>> #CE_3.0.2 2026-06-20
	ip->OpdStkLen = newsize;							// >>> #CE_3.0.2 2026-06-20

	// ### If the array expands, prepare new elements
	if (newsize > size) {
		err = OpdStack_ActOperands(ip, opdsCmd_Prepare, size, newsize);
	}
out:
	return err;
}

// ------------------------------------
// Adds an element to the Operand Stack
// ------------------------------------
MgErr __fastcall	OpdStack_PUSH( _CE_Instance *ip, _Operand *el)
{
	MgErr	err;

//	if (*err_f)	return noErr;

//DbgPrintf(__FUNCTION__"()\n");
//if (el->iip == NULL)	DbgPrintf(__FUNCTION__"(): op->iip == NULL, type == %d\n", el->type);
//if (el->str == NULL)	DbgPrintf(__FUNCTION__"(): op->str == NULL, type == %d\n", el->type);
	ip->OpdNum += 1;
	if (ip->OpdNum >= OpdStack_Size(ip)) {
		// ### if the array is full, extend it
		if (err = OpdStack_ResizeStack(ip, OpdStack_Size(ip) + OPDSTACK_BLKSIZE))
			goto out;
	}

	// >>> #CE_3.0.5 2026-07-16
	// actally, we need to reset indexation of an operand which is pushed to the Operand Stack
	// but _Operand.iip is a pointer which duplicates the value of respective _ExpressElement.opd.iip
	// so, we reset indexation in the source operand and then it will be pushed to the Operand Stack
	_IndexInfo_ResetIndexation(el);	
	// <<< #CE_3.0.5 2026-07-16

	// ### fill in the top element
	err = copy_operand( el, OpdStack_EPnt(ip, ip->OpdNum) );

//	_IndexInfo_ResetIndexation(el);		// >>> #CE_3.0.4 2026-07-05
out:
	return err;
}

// #######################################################
// >>> #CE_4.0.4-r2 2026-12-20 : REVAMPED
// if operand is an Identifier, check existanse of respective variable
Bool32	__fastcall	OpdStack_VerifyOperand(	_CE_Instance *ip, _Operand *opd, LVBoolean *err_f)
{
	_VarInfo	*vip;
	Bool32		fGood = TRUE;

	if (opd->type == OPTYPE_IDENT) {
		fGood = GetPointerToVariable2( ip, &vip, opd, err_f, NULL);		// >>> #CE_3.0.2 2026-06-19
		if (fGood) {
			fGood = !(__VarInfoPnt_To_VarRecordPnt(vip)->deleted);
		}
	}
	return fGood;
}
// <<< #CE_4.0.4-r2 2026-12-20 : REVAMPED

// #######################################################
// >>> #CE_4.0.4-r2 2026-12-20 : REVAMPED
// Used to get pointer to the operand value
MgErr	Operand_VarDataRef(	_CE_Instance	*ip,
								Bool32			enaVarRef,
								_Operand		*opd_in,
								_OperandBase	**val_out,
								LVBoolean		*err_f,
								uInt32			*pVMLock,
								uInt32			VMLock)
{
	_OperandBase	*vip;
	MgErr			err = noErr;

	*val_out = (_OperandBase*)opd_in;

	if (opd_in->type != OPTYPE_IDENT)
		return noErr;

	// ### the code below runs for variables only
	// ==========================================

	if (IsOperandIndexed(opd_in)) {
		// --------------------
		// ### indexed variable
		// --------------------
		// !!! copy indexed variable value !!!
		if ( GetPointerToIndexedVar2(ip, &vip, opd_in, err_f)) {
			if ((VMLock != OPDVARDATAREF_NOLOCK) && (*pVMLock == OPDVARDATAREF_NOLOCK)) {
				*pVMLock |= VMLock;
				CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), VMLock == OPDVARDATAREF_LOCKHARD);
			}
			err = GetIndexedValue(ip, vip, *val_out, opd_in->iip, err_f);
		}
	}
	else {
		// ------------------------
		// ### not indexed variable
		// ------------------------
		if (GetPointerToVariable2(ip, &vip, opd_in, err_f, NULL)) {
			if ((VMLock != OPDVARDATAREF_NOLOCK) && (*pVMLock == OPDVARDATAREF_NOLOCK)) {
				*pVMLock |= VMLock;
				CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), VMLock == OPDVARDATAREF_LOCKHARD);
			}
			if (enaVarRef) 	*val_out = vip;		// !!! don't copy variable value !!!
			else			err = Var_Copy(	*val_out, vip);	// !!! Copy variable value !!!
		}
	}
	return err;
}
// <<< #CE_4.0.4-r2 2026-12-20 : REVAMPED


// #######################################################
// >>> #CE_4.0.4-r2 2026-12-20
// Used to get pointers to values of two operands
MgErr	Operand_2VarsDataRef(
				_CE_Instance	*ip,
				Bool32			isAssign,
				_Operand		*Lopd,
				_OperandBase	**lValue,
				_Operand		*Ropd,
				_OperandBase	**rValue,
				LVBoolean		*err_f,
				uInt32			*pVMLock1,
				uInt32			*pVMLock2
			)
{
	uInt32		vmlock = 0;
	_VarInfo	*vip1 = NULL, *vip2 = NULL;
	MgErr		err = noErr;

	*lValue = (_OperandBase*)Lopd;
	*rValue = (_OperandBase*)Ropd;

	// ### the left-hand operand
	if (Lopd->type == OPTYPE_IDENT) {
		if (IsOperandIndexed(Lopd))
				GetPointerToIndexedVar2(ip, &vip1, Lopd, err_f);
		else	GetPointerToVariable2(ip, &vip1, Lopd, err_f, NULL);
		if (*err_f)
			return err;
	}

	// ### the right-hand operand
	if (Ropd->type == OPTYPE_IDENT) {
		if (IsOperandIndexed(Ropd))
				GetPointerToIndexedVar2(ip, &vip2, Ropd, err_f);
		else	GetPointerToVariable2(ip, &vip2, Ropd, err_f, NULL);
		if (*err_f)
			return err;
	}

	// ### lock variables
	// ### left-hand variable is locked exclusively when an assignment operator
	// ### right-hand variable is always locked shared 
	if (vip1)	*pVMLock1 = (isAssign ? OPDVARDATAREF_LOCKHARD : OPDVARDATAREF_LOCKSOFT);
	if (vip2)	*pVMLock2 = OPDVARDATAREF_LOCKSOFT;
	if (vip1 && vip2)	CE_VARMAN_LOCK_2VARIABLES(ip, __VarInfoPnt_To_VarRecordPnt(vip1), isAssign, __VarInfoPnt_To_VarRecordPnt(vip2), FALSE);
	else if (vip1)		CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip1), isAssign);
	else if (vip2)		CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip2), FALSE);

	if (vip1) {
		if (IsOperandIndexed(Lopd)) {
			err = GetIndexedValue(ip, vip1, *lValue, Lopd->iip, err_f);
		}
		else {
			if (isAssign)	*lValue = vip1;					// !!! don't copy variable value !!!
			else			err = Var_Copy(*lValue, vip1);	// !!! Copy variable value !!!
		}
		if (err || *err_f)
			return err;
	}
	if (vip2) {
		if (IsOperandIndexed(Ropd)) {
			err = GetIndexedValue(ip, vip2, *rValue, Ropd->iip, err_f);
		}
		else {
			*rValue = vip2;					// !!! don't copy variable value !!!
		}
//		if (err || *err_f)
//			return err;
	}
	return err;
}
// <<< #CE_4.0.4-r2 2026-12-20
