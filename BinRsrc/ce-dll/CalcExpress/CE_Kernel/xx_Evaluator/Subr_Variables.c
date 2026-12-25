/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


#include <VMEngine_Routines.h>
#include <Identifier_Routines.h>
#include "Indexation\Indexation.h"

#include "Indexation\GetIndexedValue.c"
#include "Indexation\SetIndexedValue.c"

// ==============================
// >>> #CE_4.0.4 2026-12-14
__forceinline	void	__ClearVarPointer(_Operand* opd, _VarInfo *vip)
{
	if (!vip || (opd->vpnt == vip))
		opd->vpnt = NULL;
}
// <<< #CE_4.0.4 2026-12-14
// ==============================
__forceinline	void	__RefreshVarPointer(_Operand *opd, uChar *namePnt, int32 nameLen, _VarInfo *vip)
{
	if ((opd->type == OPTYPE_IDENT)	&& (opd->vpnt == NULL))
		if (LStr_CmpWithMem(getIdentString(opd), namePnt, nameLen))
			opd->vpnt = vip;
}
// ==============================
void	__fastcall	RefreshVarPointers(_CE_Instance *ip, _Operand *var)
{
	int32			i;
	_ExpresElement	*expData	= ip->expArrDat;			// >>> #CE_3.0.4 2026-06-22
	int32			expSize		= ip->expArrLen;			// >>> #CE_3.0.4 2026-06-22
	uChar			*namePnt	= LStrBuf(*getIdentString(var));
	int32			nameLen		= LStrLen(*getIdentString(var));

	// ### refresh the Expression Array
	for (i=0; i < expSize; i++) {
		if (!(expData[i].IsOps))
			__RefreshVarPointer(&(expData[i].opd), namePnt, nameLen, var->vpnt);
	}
	// ### refresh the Operand Stack
	if (ip->OpdNum > 0) {
		_Operand	*opd = OpdStack_EPnt(ip, 1) ;				// pointer to the 1-st (lowest) element in the stack
		_Operand	*end = OpdStack_EPnt(ip, ip->OpdNum);		// pointer to the top element in the stack
		while (opd <= end) {
			__RefreshVarPointer(opd++, namePnt, nameLen, var->vpnt);
		}
	}
	// ### refresh the temporary operands
	__RefreshVarPointer(&(ip->LOpd), namePnt, nameLen, var->vpnt);
	__RefreshVarPointer(&(ip->ROpd), namePnt, nameLen, var->vpnt);
}
// ==============================
void	__fastcall	ClearVarPointers(_CE_Instance *ip, _VarInfo* vip)
{
	int32			i;
	_ExpresElement	*expData	= ip->expArrDat;			// >>> #CE_3.0.4 2026-06-22
	int32			expSize		= ip->expArrLen;			// >>> #CE_3.0.4 2026-06-22

	// ### refresh the Expression Array
	for (i=0; i < expSize; i++) {
		if (!(expData[i].IsOps))
			__ClearVarPointer(&(expData[i].opd), vip);
	}
	// ### refresh the Operand Stack
	if (ip->OpdNum > 0) {
		_Operand	*opd = OpdStack_EPnt(ip, 1) ;				// pointer to the 1-st (lowest) element in the stack
		_Operand	*end = OpdStack_EPnt(ip, ip->OpdNum);		// pointer to the top element in the stack
		while (opd <= end) {
			__ClearVarPointer(opd++, vip);
		}
	}
	// ### refresh the temporary operands
	__ClearVarPointer(&(ip->LOpd), vip);
	__ClearVarPointer(&(ip->ROpd), vip);
}
// ==============================
__forceinline	Bool32	__fastcall	ClearVarPointersIfChangedVCH(_CE_Instance *ip)
{
	if (ip->VCHandle == ip->oldVCH) {
		if (__VC_IsValid(ip->VCHandle))	// >>> #CE_4.0.4-r2 2026-12-18
			return FALSE;
	}
	if (ip->oldVCH != 0) {
//DbgPrintf(__FUNCTION__"(): VCH Changed\n");
		ClearVarPointers(ip, NULL);
	}
	ip->oldVCH = ip->VCHandle;
	return TRUE;
}
// <<< #CE_3.0.2 2026-06-19

// ==============================

// @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

// >>> #CE_3.0.2 2026-06-19
// ===  New in CalcExpress 3.0.2  =================
// CE function to get the pointer to the variable inside VarMan
// Returns TRUE if success 
// Returns FALSE and makes an error message if error
// ------------
// IMPORTANT!!!
//	the function returns the variable pointer in the '**vip',
//	it uses and updates 'var->vpnt' as the storage of the variable pointers for local variables only!!!
//	for global variables, 'var->vpnt' is NULL to avoid double referencing to local and global variables with the same name.
// ================================================
Bool32 __fastcall	GetPointerToVariable2( _CE_Instance *ip, _VarInfo **vipp, _Operand *var, LVBoolean *err_f, uInt16 *err_c)
{
	LVBoolean	glob = LVTRUE;
	uInt16		errc = 0;

	if (var->vpnt) {
//		*vipp = var->vpnt;
//		return TRUE;
// >>> #CE_4.0.4 2026-12-14
		// ### check whether the variable is marked as deleted. It's safe because a deleted variable is not destroyed but put to the pending list
		if (!__VarInfoPnt_To_VarRecordPnt(var->vpnt)->deleted) {
			// use already known pointer to the variable
			*vipp = var->vpnt;
			return TRUE;
		}
		// if the variable is deleted, clear all references to it
		ClearVarPointers(ip, var->vpnt);
// <<< #CE_4.0.4 2026-12-14
	}
//DbgPrintf(__FUNCTION__"(): find '%H'\n", getIdentString(var));

	// ### Search for the variable in the VarMan
	if ( *vipp = __vmCmd_VarPointer( ip->VCHandle, &glob, getIdentString(var), &errc)) {
		// variable is found
		*err_f	= LVFALSE;
		if (!glob) {
			// refresh all references to the variable unless the variable resides in the Global Context
			// we don't save pointers to global variables to avoid name conflicts with ordinary variables
			var->vpnt = *vipp;
			RefreshVarPointers(ip, var);
		}
		return TRUE;	// !!! OK !!!
	}

	// ### ERROR: variable is not found
	*err_f	= LVTRUE;
	if (err_c) {
		// do not generate CE error, error is handled by the caller
		*err_c = errc;
	}
	else {
		if (errc == VM_ERR_ALIAS_NOTFOUND)
				CE_Error(ip, "Undefined alias \'%H\' ", getIdentString(var), NULL);
		else	CE_Error(ip, "Undefined variable \'%H\' ", getIdentString(var), NULL);
	}
	return FALSE;
}
// <<< #CE_3.0.2 2026-06-19

// >>> #CE_3.0.2 2026-06-19
// ===  New in CalcExpress 3.0.2  =================
// CE function to get the pointer to the variable inside VarMan
// Returns TRUE if success 
// Returns FALSE and makes an error message if error
// ------------
// IMPORTANT!!!
//	the function returns the variable pointer in the '**vip',
//	it uses and updates 'var->vpnt' as the storage of the variable pointers for local variables only!!!
//	for global variables, 'var->vpnt' is NULL to avoid double referencing to local and global variables with the same name.
// ================================================
Bool32 __fastcall	GetPointerToIndexedVar2( _CE_Instance *ip, _VarInfo **vipp, _Operand *var, LVBoolean *err_f)
{
	LVBoolean	glob = LVTRUE;
	uInt16		errc = 0;


	if (var->vpnt) {
//		*vipp = var->vpnt;
//		return TRUE;
// >>> #CE_4.0.4 2026-12-14
		// ### check whether the variable is marked as deleted. It's safe because a deleted variable is not destroyed but put to the pending list
		if (!__VarInfoPnt_To_VarRecordPnt(var->vpnt)->deleted) {
			// use already known pointer to the variable
			*vipp = var->vpnt;
			return TRUE;
		}
		// if the variable is deleted, clear all references to it
		ClearVarPointers(ip, var->vpnt);
	// <<< #CE_4.0.4 2026-12-14
	}
//DbgPrintf(__FUNCTION__"(): find '%H'\n", getIdentString(var));

	// ### Search for the variable in the VarMan
	if ( *vipp = __vmCmd_VarPointer( ip->VCHandle, &glob, getIdentString(var), &errc)) {
		*err_f	= LVFALSE;
		if (!glob) {
			// refresh all references to the variable unless the variable resides in the Global Context
			// we don't save pointers to global variables to avoid name conflicts with ordinary variables
			var->vpnt = *vipp;
			RefreshVarPointers(ip, var);
		}
//DbgPrintf(__FUNCTION__"(): found, glob=%d\n", glob);
		return TRUE;	// !!! OK !!!
	}

	// ### ERROR: variable is not found
//DbgPrintf(__FUNCTION__"(): not found\n");
	*err_f	= LVTRUE;
	if (errc == VM_ERR_ALIAS_NOTFOUND)
			CE_Error(ip, "Undefined alias \'%H\' in subscript operator: \'%H[..]\' ", getIdentString(var), getIdentString(var));
	else	CE_Error(ip, "Undefined variable \'%H\' in subscript operator: \'%H[..]\' ", getIdentString(var), getIdentString(var));

	return FALSE;
}
// << #CE_3.0.2 2026-06-19

// @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


// ===================================================================
// CalcExpress function to read variable values
// ===================================================================
// >>> #CE_3.0 2025-04-22 : if 'opd->str' is NULL, string data are not copied
MgErr __fastcall	GetVariable(
			_CE_Instance	*ip,
			_Operand		*var,
			_OperandBase	*value,
			LVBoolean		*err_f	)
{
	_OperandBase	*vip;
	MgErr			err = noErr;

	if (*err_f)	return noErr;

	// ### internal error check
	// --------------------------
	if (!(var->iip)) {
		err = CE_InternalError(ip, "var->iip == NULL",NULL,NULL);
		*err_f = LVTRUE;
		return err;
	}

	if (var->iip->qty) {		//	if (IsOperandIndexed(var)) {
		// ----------------------------------------------
		// ### get the value of an INDEXED variable
		// ----------------------------------------------
		if ( GetPointerToIndexedVar2(ip, &vip, var, err_f)) {
			CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), FALSE);		// >>> #CE_4.0.4 2026-12-10
			err = GetIndexedValue(ip, vip, value, var->iip, err_f);
			CE_VARMAN_UNLOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), FALSE);	// >>> #CE_4.0.4 2026-12-10
		}
	}
	else {
		// ------------------------------------------------
		// ### get the value of a NOT INDEXED variable
		// ------------------------------------------------
		if (GetPointerToVariable2(ip, &vip, var, err_f, NULL)) {
			CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), FALSE);		// >>> #CE_4.0.4 2026-12-10
			err = Var_Copy(value, vip);
			CE_VARMAN_UNLOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(vip), FALSE);	// >>> #CE_4.0.4 2026-12-10
		}
	}
	return err;
}


// ===================================================================
// CalcExpress function to write variable values
// ===================================================================
// >>> #CE_4.0.4-r2 2026-12-20 : REVAMPED
MgErr __fastcall	SetVarValue(
			_CE_Instance	*ip,
			_Operand		*var,
			_OperandBase	*value,
			LVBoolean		*err_f,
			Bool32			LockVariable,
			Bool32			LockValue )
{
	uInt16			errc;
	LVBoolean		glob = LVTRUE;
	enum { k_VAR_CREATE, k_VAR_SETVAL }	vm_cmd;
	MgErr			err = noErr;
	LStrHandle		name;
	_OperandBase	*vip;
	_VarRecord		*vp;

//	if (*err_f)	goto out;

	// ### error if not identifier
	// --------------------------------
	if (var->type != OPTYPE_IDENT) {
		err = CE_Error(ip, "Left operand in assignment must be a variable",NULL,NULL);
		*err_f = LVTRUE;
		return err;
	}

	// ###  internal errors check
	// ---------------------------------
	if (!(var->iip)) {
		err = CE_InternalError(ip, "var->iip == NULL",NULL,NULL);
		*err_f = LVTRUE;
		return err;
	}
	if (value->type == OPTYPE_IDENT) {
		err = CE_InternalError(ip, "value->type == OPTYPE_IDENT", NULL, NULL);
		*err_f = LVTRUE;
		return err;
	}

	if (var->iip->qty) {		//	if (IsOperandIndexed(var)) {
		// ----------------------------------------------
		// ### set value to an INDEXED variable
		// ----------------------------------------------
		if (GetPointerToIndexedVar2(ip, &vip, var, err_f)) {		// >>> #CE_3.0.2 2026-06-19

			vp = __VarInfoPnt_To_VarRecordPnt(vip);

			if (LockVariable && LockValue)	CE_VARMAN_LOCK_2VARIABLES(ip, vp, TRUE, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
			else if (LockVariable)			CE_VARMAN_LOCK_VARIABLE(ip, vp, TRUE);
			else if (LockValue)				CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);

			err = SetIndexedValue(ip, vip, value, var->iip, err_f);

			vp->writerID = ip->writerID;							// >>> #CE_3.0.7 2026-07-23
			__UpdateVarWritingTimeNow(vp);							// >>> #CE_3.1.0-r6 2026-09-17

			if (LockVariable && LockValue)	CE_VARMAN_UNLOCK_2VARIABLES(ip, vp, TRUE, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
			else if (LockVariable)			CE_VARMAN_UNLOCK_VARIABLE(ip, vp, TRUE);
			else if (LockValue)				CE_VARMAN_UNLOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
		}
		return err;
	}

	// ------------------------------------------------
	// ### set value to a NOT INDEXED variable
	// ------------------------------------------------
	name	= getIdentString(var);
	vm_cmd	= k_VAR_SETVAL;
vm:
	switch (vm_cmd) {

		case k_VAR_SETVAL:
			// ### Write value to the target variable
			// --------------------------------------
			if (GetPointerToVariable2(ip, &vip, var, err_f, &errc)) {

				vp = __VarInfoPnt_To_VarRecordPnt(vip);

				if (LockVariable && LockValue)	CE_VARMAN_LOCK_2VARIABLES(ip, vp, TRUE, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
				else if (LockVariable)			CE_VARMAN_LOCK_VARIABLE(ip, vp, TRUE);
				else if (LockValue)				CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);

				err = __vmCmd_Var_SetValue_Pnt(vip, value, ip->writerID, err_f, &errc);

				if (LockVariable && LockValue)	CE_VARMAN_UNLOCK_2VARIABLES(ip, vp, TRUE, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
				else if (LockVariable)			CE_VARMAN_UNLOCK_VARIABLE(ip, vp, TRUE);
				else if (LockValue)				CE_VARMAN_UNLOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
			}
			break;

		case k_VAR_CREATE:
			// ### Create the target variable with the given value
			// ---------------------------------------------------
			glob = LVFALSE;

			VARMAN_LOCK_EXCLUSIVE();
			if (LockValue)
				CE_VARMAN_LOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);

			err = __varCreate_CmdX (ip->VCHandle, &glob, name, (_VarInfo*)value, ip->writerID, NULL, NULL, NULL, &vip, err_f, &errc);

			if (LockValue)
				CE_VARMAN_UNLOCK_VARIABLE(ip, __VarInfoPnt_To_VarRecordPnt(value), FALSE);
			VARMAN_UNLOCK_EXCLUSIVE();

			if (!*err_f) {
				var->vpnt = vip;
				RefreshVarPointers(ip, var);
			}
			break;
	}
	// ### exit if LV Manager error
	// ----------------------------
	if (err)
		return err;

	// ### VarMan Error handling
	// ----------------------------
	switch(errc) {
		case VM_ERR_NOERROR :
		case VM_ERR_INPUTERROR :
			break;

		case VM_ERR_VAR_NOTFOUND :
		case VM_ERR_ALIAS_NOTFOUND:
			// ### If 'variable not found' error
			if ( (vm_cmd == k_VAR_SETVAL) && ip->procPars.autoVar) {
				// ### if auto creation of variales is enabled, let's create it
				vm_cmd	= k_VAR_CREATE;
				*err_f	= LVFALSE;
				errc	= 0;
				goto vm;
			}
			if (errc == VM_ERR_ALIAS_NOTFOUND)
					err = CE_Error(ip, "Undefined alias: \'%H\'", name,NULL);
			else	err = CE_Error(ip, "Undefined variable: \'%H\'", name,NULL);
			break;

		case VM_ERR_CTX_INVHANDLE :	// *** Invalid VC handle
			err = CE_Error(ip, "Undefined variable: \'%H\' (invalid VC Handle)", name,NULL);
			break;
		case VM_ERR_VAR_INVTYPE :	// *** Invalid type
			err = CE_Error(ip, "Datatype mismatch in assignment: %H", name,NULL);
			break;
		case VM_ERR_VAR_INVNAME :	// *** Invalid variable name
			err = CE_Error(ip, "Invalid variable name: \'%H\'", name,NULL);
			break;
		case VM_ERR_VAR_NONUNIQUE :	// *** Non-unique variable name
			err = CE_Error(ip, "Non-unique variable name: \'%H\'", name,NULL);
			break;
		case VM_ERR_ALIAS_INVNAME :	// *** Invalid alias name
			err = CE_Error(ip, "Invalid alias name: \'%H\'", name,NULL);
			break;
		case VM_ERR_ALIAS_NONUNIQUE :	// *** Non-unique alias name
			err = CE_Error(ip, "Non-unique alias name: \'%H\'", name,NULL);
			break;

		default :
			err = CE_Error(ip, "VarMan returned error %d on variable name specifier: \'%H\'", (LStrHandle)errc, name);
			break;
	}
	return err;
}
// <<< #CE_4.0.4-r2 2026-12-20 : REVAMPED
